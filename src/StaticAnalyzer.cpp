#include "StaticAnalyzer.h"
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QVector>
#include <QStringList>
#include <QTemporaryFile>
#include <capstone/capstone.h>
#include <cstdint>
#ifdef ZERO_HAS_YARA
#include <yara.h>
#endif
namespace {
quint16 r16(const QByteArray&b,qsizetype p){return p>=0&&p+2<=b.size()?quint16(quint8(b[p])|(quint16(quint8(b[p+1]))<<8)):0;}
quint32 r32(const QByteArray&b,qsizetype p){return quint32(r16(b,p))|(quint32(r16(b,p+2))<<16);}
quint64 r64(const QByteArray&b,qsizetype p){return quint64(r32(b,p))|(quint64(r32(b,p+4))<<32);}
struct Sec{QString n;quint32 va,vs,raw,rs,flags;};
bool load(const QString&p,QByteArray&b,QString&e){QFile f(p);if(!f.open(QIODevice::ReadOnly)){e=f.errorString();return false;}if(f.size()>256LL*1024*1024){e="文件超过 256 MiB 安全上限";return false;}b=f.readAll();if(f.error()!=QFileDevice::NoError){e=f.errorString();return false;}return true;}
bool mapRva(quint32 r,const QVector<Sec>&ss,quint32 hdr,qsizetype sz,qsizetype&o){if(r<hdr&&r<quint32(sz)){o=r;return true;}for(const auto&s:ss){quint64 span=qMax(s.vs,s.rs);if(r>=s.va&&quint64(r)<quint64(s.va)+span){quint64 x=quint64(s.raw)+r-s.va;if(x<quint64(sz)&&x<quint64(s.raw)+s.rs){o=qsizetype(x);return true;}}}return false;}
QString arch(quint16 m){switch(m){case 0x14c:return "x86";case 0x8664:return "x86-64";case 0xaa64:return "ARM64";case 0x1c0:return "ARM";case 0x1c4:return "ARMv7";default:return QString("未知 (0x%1)").arg(m,4,16,QChar('0'));}}
}

#ifdef ZERO_HAS_YARA
namespace {
struct YaraCompileLog { QStringList messages; };
struct YaraMatchLog { int matches = 0; };
void yaraCompilerMessage(int level,const char *file,int line,const YR_RULE *,const char *message,void *user) {
    auto *log=static_cast<YaraCompileLog *>(user);
    log->messages << QString("%1:%2: %3").arg(QString::fromUtf8(file ? file : "<rules>")).arg(line).arg(QString::fromUtf8(message ? message : ""));
    Q_UNUSED(level);
}
int yaraScanMessage(YR_SCAN_CONTEXT *,int message,void *,void *user) {
    if(message==CALLBACK_MSG_RULE_MATCHING) ++static_cast<YaraMatchLog *>(user)->matches;
    return CALLBACK_CONTINUE;
}
}
#endif

namespace StaticAnalyzer {
QString analyzePe(const QString&path){
 QByteArray b;QString e;if(!load(path,b,e))return "读取失败："+e;
 QString o=QString("文件：%1\n大小：%2 bytes\nSHA-256：%3\n").arg(QFileInfo(path).fileName()).arg(b.size()).arg(QString::fromLatin1(QCryptographicHash::hash(b,QCryptographicHash::Sha256).toHex()));
 if(b.size()<64||b.left(2)!="MZ")return o+"不是有效 DOS/PE 文件。";
 quint32 pe=r32(b,0x3c);if(quint64(pe)+24>quint64(b.size())||b.mid(pe,4)!=QByteArray("PE\0\0",4))return o+"PE 签名无效或文件截断。";
 quint16 mach=r16(b,pe+4),n=r16(b,pe+6),os=r16(b,pe+20),ch=r16(b,pe+22);qsizetype op=pe+24;
 if(!n||n>96||quint64(op)+os>quint64(b.size()))return o+"COFF/Optional Header 字段异常，停止解析。";
 quint16 magic=r16(b,op);bool x64=magic==0x20b;if(!x64&&magic!=0x10b)return o+"Optional Header 类型不支持。";
 quint32 entry=r32(b,op+16),image=r32(b,op+56),hdr=r32(b,op+60);quint64 base=x64?r64(b,op+24):r32(b,op+28);
 o+=QString("\n[COFF]\n架构：%1\n节数量：%2\nCharacteristics：0x%3\n[Optional Header]\n类型：%4\n入口 RVA：0x%5\nImageBase：0x%6\nSizeOfImage：%7\n")
 .arg(arch(mach)).arg(n).arg(ch,4,16,QChar('0')).arg(x64?"PE32+":"PE32").arg(entry,8,16,QChar('0')).arg(base,0,16).arg(image);
 qsizetype st=op+os;if(quint64(st)+quint64(n)*40>quint64(b.size()))return o+"节表越界。";
 QVector<Sec> ss;o+="\n[Sections]\n";
 for(int i=0;i<n;++i){qsizetype p=st+i*40;Sec s{QString::fromLatin1(b.mid(p,8)).trimmed(),r32(b,p+12),r32(b,p+8),r32(b,p+20),r32(b,p+16),r32(b,p+36)};ss<<s;o+=QString("%1 RVA=0x%2 Raw=0x%3 Size=%4 Flags=0x%5\n").arg(s.n).arg(s.va,8,16,QChar('0')).arg(s.raw,8,16,QChar('0')).arg(s.rs).arg(s.flags,8,16,QChar('0'));if(s.rs&&quint64(s.raw)+s.rs>quint64(b.size()))o+="  [警告] 节原始范围越界\n";}
 quint32 dirs=r32(b,op+(x64?108:92));qsizetype dd=op+(x64?112:96);
 if(dirs>0&&dd+8<=op+os){
  quint32 exportRva=r32(b,dd);qsizetype expOff=0;
  if(exportRva&&mapRva(exportRva,ss,hdr,b.size(),expOff)&&expOff+40<=b.size()){
   quint32 ordinalBase=r32(b,expOff+16),functionCount=r32(b,expOff+20),nameCount=r32(b,expOff+24);
   quint32 namesRva=r32(b,expOff+32),ordinalsRva=r32(b,expOff+36),functionsRva=r32(b,expOff+28);
   qsizetype namesOff=0,ordinalsOff=0,functionsOff=0;
   if(nameCount<=10000&&functionCount<=100000&&mapRva(namesRva,ss,hdr,b.size(),namesOff)&&mapRva(ordinalsRva,ss,hdr,b.size(),ordinalsOff)&&mapRva(functionsRva,ss,hdr,b.size(),functionsOff)&&quint64(functionsOff)+quint64(functionCount)*4<=quint64(b.size())){
    o+="\n[Export names]\n";
    for(quint32 i=0;i<nameCount;++i){
     if(quint64(namesOff)+quint64(i)*4+4>quint64(b.size())||quint64(ordinalsOff)+quint64(i)*2+2>quint64(b.size()))break;
     quint32 nameRva=r32(b,namesOff+qsizetype(i)*4);quint16 ordinalIndex=r16(b,ordinalsOff+qsizetype(i)*2);qsizetype nameOff=0;
     if(ordinalIndex>=functionCount||!mapRva(nameRva,ss,hdr,b.size(),nameOff))continue;
     qsizetype end=b.indexOf('\0',nameOff);if(end<=nameOff||end-nameOff>512)continue;
     quint32 functionRva=r32(b,functionsOff+qsizetype(ordinalIndex)*4);
     o+=QString("%1  ordinal=%2  RVA=0x%3\n").arg(QString::fromLatin1(b.mid(nameOff,end-nameOff))).arg(ordinalBase+ordinalIndex).arg(functionRva,8,16,QChar('0'));
    }
   }else o+="\n导出表数组无效或超出安全上限。\n";
  }
 }
 if(dirs>1&&dd+16<=op+os){
  quint32 importRva=r32(b,dd+8);qsizetype p=0;
  if(importRva&&mapRva(importRva,ss,hdr,b.size(),p)){
   o+="\n[Import DLLs / Functions]\n";int importCount=0;
   while(p+20<=b.size()&&importCount++<2048){
    quint32 originalThunk=r32(b,p),nameRva=r32(b,p+12),firstThunk=r32(b,p+16);
    if(!(originalThunk|nameRva|firstThunk))break;
    qsizetype dllOff=0;QString dll;
    if(mapRva(nameRva,ss,hdr,b.size(),dllOff)){qsizetype end=b.indexOf('\0',dllOff);if(end>dllOff&&end-dllOff<512)dll=QString::fromLatin1(b.mid(dllOff,end-dllOff));}
    if(!dll.isEmpty())o+=dll+"\n";
    qsizetype thunkOff=0;quint32 thunkRva=originalThunk?originalThunk:firstThunk;
    if(mapRva(thunkRva,ss,hdr,b.size(),thunkOff)){
     const int width=x64?8:4;const quint64 ordinalMask=x64?0x8000000000000000ULL:0x80000000ULL;
     for(int k=0;k<4096;++k){
      qsizetype item=thunkOff+qsizetype(k)*width;if(item+width>b.size())break;
      quint64 value=x64?r64(b,item):r32(b,item);if(!value)break;
      if(value&ordinalMask)o+=QString("  ordinal #%1\n").arg(value&0xffff);
      else{qsizetype functionOff=0;if(mapRva(quint32(value),ss,hdr,b.size(),functionOff)&&functionOff+2<b.size()){
       qsizetype end=b.indexOf('\0',functionOff+2);if(end>functionOff+2&&end-functionOff<512)o+="  "+QString::fromLatin1(b.mid(functionOff+2,end-functionOff-2))+"\n";
      }}
     }
    }
    p+=20;
   }
  }
 }
 o+="\n[ASCII strings]\n";QByteArray run;int count=0;for(unsigned char c:b){if(c>=32&&c<=126)run+=char(c);else{if(run.size()>=5&&count++<200)o+=QString::fromLatin1(run)+"\n";run.clear();}}
  qsizetype entryOffset=0;
  if(entry&&mapRva(entry,ss,hdr,b.size(),entryOffset)){
   cs_arch capArch=CS_ARCH_X86;cs_mode capMode=CS_MODE_32;bool supported=true;
   if(mach==0x8664)capMode=CS_MODE_64;
   else if(mach==0x14c)capMode=CS_MODE_32;
   else if(mach==0xaa64){capArch=CS_ARCH_ARM64;capMode=CS_MODE_LITTLE_ENDIAN;}
   else if(mach==0x1c0||mach==0x1c4){capArch=CS_ARCH_ARM;capMode=static_cast<cs_mode>(CS_MODE_ARM|CS_MODE_LITTLE_ENDIAN);}
   else supported=false;
   if(supported){
    csh handle=0;
    if(cs_open(capArch,capMode,&handle)==CS_ERR_OK){
     cs_option(handle,CS_OPT_SKIPDATA,CS_OPT_ON);cs_insn *instructions=nullptr;
     const size_t byteCount=static_cast<size_t>(qMin<qsizetype>(512,b.size()-entryOffset));
     const size_t instructionCount=cs_disasm(handle,reinterpret_cast<const uint8_t*>(b.constData()+entryOffset),byteCount,base+entry,64,&instructions);
     o+="\n[Entry-point disassembly]\n";
     if(!instructionCount)o+="无法解码入口点字节。\n";
     for(size_t i=0;i<instructionCount;++i)o+=QString("0x%1: %2 %3\n").arg(qulonglong(instructions[i].address),0,16).arg(QString::fromLatin1(instructions[i].mnemonic)).arg(QString::fromLatin1(instructions[i].op_str));
     if(instructions)cs_free(instructions,instructionCount);
     cs_close(&handle);
    }else o+="\nCapstone 初始化失败。\n";
   }else o+="\n该 PE 架构暂不支持反汇编。\n";
  }else o+="\n入口点 RVA 无法映射到文件数据。\n";
 o+="\n静态分析结果，不执行样本，不构成恶意软件判定。";return o;
}
QString scanYaraSubset(const QString&samplePath,const QString&rulesPath){
#ifdef ZERO_HAS_YARA
 QFile rulesFile(rulesPath);
 if(!rulesFile.open(QIODevice::ReadOnly))return "规则读取失败："+rulesFile.errorString();
 QByteArray ruleText=rulesFile.readAll();ruleText.append('\0');
 if(yr_initialize()!=ERROR_SUCCESS)return "YARA 初始化失败。";
 YR_COMPILER *compiler=nullptr;YR_RULES *compiled=nullptr;YaraCompileLog compileLog;YaraMatchLog matchLog;
 int result=yr_compiler_create(&compiler);
 if(result==ERROR_SUCCESS){
  yr_compiler_set_callback(compiler,yaraCompilerMessage,&compileLog);
  const int errors=yr_compiler_add_string(compiler,ruleText.constData(),nullptr);
  if(errors==0)result=yr_compiler_get_rules(compiler,&compiled);
  else result=ERROR_INVALID_FILE;
 }
 QString report;
 if(result==ERROR_SUCCESS&&compiled){
  const QByteArray sampleName=QFile::encodeName(samplePath);
  result=yr_rules_scan_file(compiled,sampleName.constData(),SCAN_FLAGS_REPORT_RULES_MATCHING,yaraScanMessage,&matchLog,60);
  report=QString("官方 YARA 4.5.5 扫描完成\n样本：%1\n命中规则数：%2\n扫描返回码：%3")
      .arg(QFileInfo(samplePath).fileName()).arg(matchLog.matches).arg(result);
 }else{
  char errorMessage[1024]={0};
  if(compiler)yr_compiler_get_error_message(compiler,errorMessage,sizeof(errorMessage));
  report="YARA 规则编译失败：\n"+QString::fromUtf8(errorMessage)+"\n"+compileLog.messages.join("\n");
 }
 if(compiled)yr_rules_destroy(compiled);
 if(compiler)yr_compiler_destroy(compiler);
 yr_finalize();
 return report;
#else

 QByteArray sample,rules;QString e;if(!load(samplePath,sample,e))return "样本读取失败："+e;if(!load(rulesPath,rules,e))return "规则读取失败："+e;
 QString src=QString::fromUtf8(rules);QRegularExpression rr(R"(rule\s+([A-Za-z_][A-Za-z0-9_]*)\s*\{([\s\S]*?)\})");auto it=rr.globalMatch(src);QStringList out;int totalRules=0,matched=0;
 while(it.hasNext()){auto m=it.next();++totalRules;QString body=m.captured(2);int sp=body.indexOf(QRegularExpression(R"(\bstrings\s*:)")),cp=body.indexOf(QRegularExpression(R"(\bcondition\s*:)"));if(sp<0||cp<=sp){out<<m.captured(1)+": 无效规则结构";continue;}
 QString sb=body.mid(sp,cp-sp),cond=body.mid(cp+body.mid(cp).indexOf(':')+1).trimmed();QRegularExpression sr(R"YARA(\$([A-Za-z_][A-Za-z0-9_]*)\s*=\s*"((?:\\.|[^"])*)"(\s+nocase)?)YARA");auto si=sr.globalMatch(sb);int n=0,h=0;QStringList ids;
 while(si.hasNext()){auto s=si.next();++n;QByteArray needle=s.captured(2).toUtf8();needle.replace("\n","\n");needle.replace("\\r","\r");bool found=s.captured(3).contains("nocase")?sample.toLower().contains(needle.toLower()):sample.contains(needle);if(found){++h;ids<<"$"+s.captured(1);}}
 bool yes=false;if(cond.contains(QRegularExpression(R"(\bany\s+of\s+them\b)")))yes=h>0;else if(cond.contains(QRegularExpression(R"(\ball\s+of\s+them\b)")))yes=n>0&&h==n;else{QRegularExpression ir(R"(\$([A-Za-z_][A-Za-z0-9_]*))");auto ii=ir.globalMatch(cond);int refs=0,hit=0;while(ii.hasNext()){auto x=ii.next();++refs;if(ids.contains("$"+x.captured(1)))++hit;}if(refs&&cond.contains("and"))yes=refs==hit;else if(refs&&cond.contains("or"))yes=hit>0;else if(refs==1)yes=hit==1;else{out<<m.captured(1)+": 不支持的 condition";continue;}}
 out<<QString("%1: %2（字符串命中 %3/%4）").arg(m.captured(1),yes?"MATCH":"no match").arg(h).arg(n);if(yes)++matched;
 }
 if(!totalRules)return "没有识别到规则。";return QString("ZERO 规则扫描\n样本：%1\n规则数：%2\n命中：%3\n\n%4\n\n支持子集：ASCII 字符串、nocase、any/all of them、简单 $a and/or $b。不是完整官方 YARA，不支持模块、正则、hex 通配符和复杂表达式。").arg(QFileInfo(samplePath).fileName()).arg(totalRules).arg(matched).arg(out.join("\n"));

#endif
}
bool selfTest(QString*error){
 QByteArray b("MZ");b.resize(1024);b[0]='M';b[1]='Z';
 auto p16=[&](int p,int v){b[p]=char(v);b[p+1]=char(v>>8);};
 auto p32=[&](int p,quint32 v){p16(p,int(v));p16(p+2,int(v>>16));};
 p32(0x3c,0x80);b.replace(0x80,4,QByteArray("PE\0\0",4));p16(0x84,0x8664);p16(0x86,1);p16(0x94,0xf0);p16(0x98,0x20b);p32(0x98+16,0x1000);p32(0x98+56,0x2000);p32(0x98+60,0x200);
 const int section=0x80+24+0xf0;
 b.replace(section,5,".text");p32(section+8,0x100);p32(section+12,0x1000);p32(section+16,0x200);p32(section+20,0x200);p32(section+36,0x60000020);
 b[0x200]=char(0x48);b[0x201]=char(0x89);b[0x202]=char(0xd8);b[0x203]=char(0xc3);
 QTemporaryFile sample; if(!sample.open()||sample.write(b)!=b.size()||!sample.flush()){if(error)*error="无法创建 PE 测试样本";return false;}
 const QString samplePath=sample.fileName();sample.close();
  const QString report=analyzePe(samplePath);
 if(!report.contains("x86-64")||!report.contains("SHA-256")||!report.contains("[Entry-point disassembly]")||!report.contains("mov")){if(error)*error="PE / Capstone 入口点分析自检失败："+report;return false;}
 QTemporaryFile rules;if(!rules.open()){if(error)*error="无法创建规则测试文件";return false;}
 const QByteArray rule("rule TestRule { strings: $a = \"MZ\" condition: $a }");
 if(rules.write(rule)!=rule.size()||!rules.flush()){if(error)*error="无法写入规则测试文件";return false;}
 const QString rulesPath=rules.fileName();rules.close();
  const QString scan=scanYaraSubset(samplePath,rulesPath);
 #ifdef ZERO_HAS_YARA
 if(!scan.contains("命中规则数：1")){if(error)*error="官方 YARA 扫描自检失败："+scan;return false;}
#else
 if(!scan.contains("TestRule: MATCH")){if(error)*error="YARA 规则扫描自检失败："+scan;return false;}
#endif
 csh h=0;
 if(cs_open(CS_ARCH_X86,CS_MODE_64,&h)!=CS_ERR_OK){if(error)*error="Capstone 初始化失败";return false;}
 const uint8_t code[]={0x48,0x89,0xd8};cs_insn *decoded=nullptr;
 const size_t decodedCount=cs_disasm(h,code,sizeof(code),0x1000,1,&decoded);
 if(decoded)cs_free(decoded,decodedCount);cs_close(&h);
 if(decodedCount==0){if(error)*error="Capstone 指令解码自检失败";return false;}
 return true;
}

}
