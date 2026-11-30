#include "ModulePage.h"
#include "AdbClient.h"
#include "StaticAnalyzer.h"

#include <QCryptographicHash>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QNetworkInterface>
#include <QPushButton>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSettings>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QTextBrowser>
#include <QPlainTextEdit>
#include <QDoubleSpinBox>
#include <QDir>
#include <QSaveFile>
#include <QProcess>
#include <QStandardPaths>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QCoreApplication>
#endif

namespace {
void showReport(QWidget *parent, const QString &title, const QString &body) {
    QDialog dialog(parent); dialog.setWindowTitle(title); dialog.resize(560, 650);
    auto *layout = new QVBoxLayout(&dialog); auto *text = new QTextEdit(&dialog);
    text->setReadOnly(true); text->setPlainText(body); layout->addWidget(text);
    auto *close = new QPushButton(QStringLiteral("关闭"), &dialog);
    QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept); layout->addWidget(close); dialog.exec();
}
QString deviceReport() {
    QString out = QStringLiteral("ZERO 设备诊断报告\n时间：") + QDateTime::currentDateTime().toString(Qt::ISODate) + "\n";
    out += QStringLiteral("产品：") + QSysInfo::prettyProductName() + "\n系统：";
    out += QSysInfo::kernelType() + " " + QSysInfo::kernelVersion() + "\nCPU：";
    out += QSysInfo::currentCpuArchitecture() + "\nABI：" + QSysInfo::buildAbi() + "\n";
    const QStorageInfo st = QStorageInfo::root();
    if (st.isValid() && st.isReady()) out += QStringLiteral("存储：%1 MiB 总计，%2 MiB 可用\n").arg(st.bytesTotal()/1048576).arg(st.bytesAvailable()/1048576);
    for (const auto &iface : QNetworkInterface::allInterfaces()) if (iface.flags() & QNetworkInterface::IsUp)
        for (const auto &entry : iface.addressEntries()) out += iface.humanReadableName()+" "+entry.ip().toString()+"\n";
    return out;
}
QString fileAnalysis(const QString &path) { return StaticAnalyzer::analyzePe(path); }
void scanFile(QWidget *parent) {
    const QString p=QFileDialog::getOpenFileName(parent,"选择分析文件"); if(p.isEmpty())return;
    showReport(parent,"文件静态分析",fileAnalysis(p));
}
}
ModulePage::ModulePage(const QString &title,const QString &description,const QStringList &features,QWidget *parent):QWidget(parent) {
    auto *layout=new QVBoxLayout(this); layout->setContentsMargins(16,16,16,20); layout->setSpacing(10);
    auto *heading=new QLabel(title,this); heading->setStyleSheet("font-size:23px;font-weight:700;color:#edf4ff;"); layout->addWidget(heading);
    auto *desc=new QLabel(description,this); desc->setWordWrap(true); desc->setStyleSheet("color:#a9bad0;"); layout->addWidget(desc);
    if(title.contains("Android") || title.contains("ADB") || title.contains("Shell")) {
        auto *host=new QLineEdit(this); host->setPlaceholderText("运行 ADB Server 的电脑 IP，例如 192.168.1.20");
        auto *port=new QLineEdit("5037",this); port->setMaximumWidth(90); auto *serial=new QComboBox(this);
        auto *row=new QHBoxLayout; row->addWidget(host,1); row->addWidget(port); layout->addLayout(row);
        auto parsePort=[port](){bool ok=false;int p=port->text().toInt(&ok);return quint16(ok&&p>0&&p<=65535?p:5037);};
        auto *refresh=new QPushButton("连接 ADB Server / 刷新设备",this); layout->addWidget(refresh);
        auto *cmd=new QLineEdit("getprop ro.product.model",this); cmd->setPlaceholderText("只读命令：getprop、id、df、dumpsys battery、logcat -d -t 300");
        auto *run=new QPushButton("执行只读 Shell 命令",this); auto *log=new QPushButton("读取最近 300 行 Logcat",this);
        layout->addWidget(serial); layout->addWidget(cmd); layout->addWidget(run); layout->addWidget(log);
        auto *out=new QTextEdit(this); out->setReadOnly(true); out->setPlaceholderText("ADB 输出和错误信息"); layout->addWidget(out,1);
        auto *deviceInfo=new QPushButton("查看本机设备 / 存储 / 网络诊断",this);
        auto *exportInfo=new QPushButton("导出设备诊断 TXT",this);
        layout->addWidget(deviceInfo);layout->addWidget(exportInfo);
        connect(deviceInfo,&QPushButton::clicked,this,[out]{out->setPlainText(deviceReport());});
        connect(exportInfo,&QPushButton::clicked,this,[this,out]{
            const QString path=QFileDialog::getSaveFileName(this,"导出设备诊断","ZERO-device-report.txt","Text (*.txt)");
            if(path.isEmpty())return;
            QSaveFile file(path);
            if(!file.open(QIODevice::WriteOnly)||file.write(deviceReport().toUtf8())<0||!file.commit())
                QMessageBox::warning(this,"导出失败",file.errorString());
            else out->setPlainText("设备诊断报告已导出：\n"+path);
        });
        auto *installApk=new QPushButton("选择 APK：查看包名/权限并安装",this);
        auto *packageName=new QLineEdit(this);packageName->setPlaceholderText("卸载包名，例如 com.example.app");
        auto *uninstallApk=new QPushButton("请求系统确认卸载",this);
        layout->addWidget(installApk);layout->addWidget(packageName);layout->addWidget(uninstallApk);
        connect(installApk,&QPushButton::clicked,this,[]{
#ifdef Q_OS_ANDROID
            QJniObject activity=QNativeInterface::QAndroidApplication::context();
            QJniObject::callStaticMethod<void>("com/zero/toolbox/ApkInstallerActivity","launchInstall","(Landroid/app/Activity;)V",activity.object<jobject>());
#else
            QMessageBox::information(nullptr,"APK 安装","此功能仅在 Android 上调用系统 PackageInstaller。");
#endif
        });
        connect(uninstallApk,&QPushButton::clicked,this,[packageName]{
#ifdef Q_OS_ANDROID
            QJniObject activity=QNativeInterface::QAndroidApplication::context();
            QJniObject pkg=QJniObject::fromString(packageName->text().trimmed());
            QJniObject::callStaticMethod<void>("com/zero/toolbox/ApkInstallerActivity","launchUninstall","(Landroid/app/Activity;Ljava/lang/String;)V",activity.object<jobject>(),pkg.object<jstring>());
#else
            QMessageBox::information(nullptr,"APK 卸载","此功能仅在 Android 上调用系统卸载确认界面。");
#endif
        });
        auto *pairIp=new QLineEdit(this);pairIp->setPlaceholderText("无线调试设备 IP，例如 192.168.1.35");
        auto *pairPort=new QLineEdit(this);pairPort->setPlaceholderText("配对端口");
        auto *connectPort=new QLineEdit(this);connectPort->setPlaceholderText("连接端口");
        auto *pairCode=new QLineEdit(this);pairCode->setEchoMode(QLineEdit::Password);pairCode->setPlaceholderText("六位无线调试配对码");
        auto *pairButton=new QPushButton("ADB 无线配对并连接",this);
        layout->addWidget(pairIp);layout->addWidget(pairPort);layout->addWidget(connectPort);layout->addWidget(pairCode);layout->addWidget(pairButton);
        connect(pairButton,&QPushButton::clicked,this,[host,parsePort,pairIp,pairPort,connectPort,pairCode,out,serial]{
            bool pOk=false,cOk=false;int pp=pairPort->text().toInt(&pOk),cp=connectPort->text().toInt(&cOk);
            if(!pOk||!cOk||pp<1||pp>65535||cp<1||cp>65535){out->setPlainText("配对端口或连接端口无效。");return;}
            QString err;const QString result=AdbClient::pairAndConnect(host->text().trimmed(),parsePort(),pairIp->text().trimmed(),quint16(pp),quint16(cp),pairCode->text().trimmed(),&err);
            out->setPlainText(err.isEmpty()?result:err);
            if(err.isEmpty()){const auto devices=AdbClient::devices(host->text().trimmed(),parsePort(),&err);serial->clear();serial->addItems(devices);if(!err.isEmpty())out->append(err);}
        });
        auto *notice=new QLabel("无线配对通过已连接的电脑 ADB Server 执行 host:pair，再执行 host:connect。配对端口与连接端口不同；目标设备需打开开发者选项中的无线调试配对码界面。ADB Server 仅应在可信局域网开放。",this);
        notice->setWordWrap(true); notice->setStyleSheet("color:#e4bd75;font-size:12px;"); layout->addWidget(notice);

        connect(refresh,&QPushButton::clicked,this,[host,parsePort,serial,out]{
            QString err; const auto list=AdbClient::devices(host->text().trimmed(),parsePort(),&err);
            serial->clear(); serial->addItems(list); out->setPlainText(err.isEmpty()?(list.isEmpty()?"未发现设备。请检查电脑 ADB Server 是否监听局域网地址。":"发现设备："+list.join("\n")):err);
        });
        auto execute=[host,parsePort,serial,cmd,out](QString command){if(serial->currentText().isEmpty()){out->setPlainText("请先刷新设备并选择设备。");return;}
            QString err; const QString result=AdbClient::shell(host->text().trimmed(),parsePort(),serial->currentText(),command,&err);out->setPlainText(err.isEmpty()?result:err);};
        connect(run,&QPushButton::clicked,this,[execute,cmd]{execute(cmd->text().trimmed());});
        connect(log,&QPushButton::clicked,this,[execute]{execute("logcat -d -t 300");});
    } else if(title.contains("逆向") || title.contains("病毒") || title.contains("PE")) {
        auto *scan=new QPushButton("选择文件：PE 节表、架构、入口点、导入 DLL",this); layout->addWidget(scan);
        connect(scan,&QPushButton::clicked,this,[this]{scanFile(this);});
        auto *sample=new QLineEdit(this);sample->setPlaceholderText("样本文件路径");
        auto *pickSample=new QPushButton("选择样本文件",this);
        auto *rules=new QLineEdit(this);rules->setPlaceholderText(".yar / .yara 规则文件路径");
        auto *pickRules=new QPushButton("选择规则文件",this);
        auto *run=new QPushButton("执行规则扫描",this);auto *out=new QTextEdit(this);out->setReadOnly(true);out->setMaximumHeight(190);
        layout->addWidget(sample);layout->addWidget(pickSample);layout->addWidget(rules);layout->addWidget(pickRules);layout->addWidget(run);layout->addWidget(out);
        connect(pickSample,&QPushButton::clicked,this,[sample,this]{auto p=QFileDialog::getOpenFileName(this,"选择样本");if(!p.isEmpty())sample->setText(p);});
        connect(pickRules,&QPushButton::clicked,this,[rules,this]{auto p=QFileDialog::getOpenFileName(this,"选择规则",QString(),"YARA (*.yar *.yara);;All files (*)");if(!p.isEmpty())rules->setText(p);});
        connect(run,&QPushButton::clicked,this,[sample,rules,out]{if(sample->text().isEmpty()||rules->text().isEmpty()){out->setPlainText("请先选择样本和规则文件。");return;}out->setPlainText(StaticAnalyzer::scanYaraSubset(sample->text(),rules->text()));});
#ifdef ZERO_HAS_YARA
        auto *tip=new QLabel("支持 PE COFF/Optional Header、节表、导入 DLL、ASCII 字符串和 Capstone 入口点反汇编。Android APK 集成官方 YARA 4.5.5；不会执行样本。",this);
#else
        auto *tip=new QLabel("支持 PE COFF/Optional Header、节表、导入 DLL、ASCII 字符串和 Capstone 入口点反汇编。Windows 构建使用受限 YARA 规则子集；不会执行样本。",this);
#endif
        tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("AI 编程")) {
        auto *endpoint=new QLineEdit("https://api.openai.com/v1/chat/completions",this);
        auto *model=new QLineEdit("gpt-4o-mini",this);
        auto *key=new QLineEdit(this);key->setEchoMode(QLineEdit::Password);key->setPlaceholderText("API Key（仅保存在本次运行内存，不写入配置）");
        auto *mode=new QComboBox(this);mode->addItems({"日常模式","ADB 模式","代码模式","网页构建模式","软件构建模式"});
        auto *prompt=new QTextEdit(this);prompt->setPlaceholderText("输入问题、代码或构建需求...");
        auto *send=new QPushButton("发送 AI 请求",this);auto *answer=new QTextEdit(this);answer->setReadOnly(true);
        layout->addWidget(new QLabel("OpenAI-compatible API 地址",this));layout->addWidget(endpoint);
        layout->addWidget(new QLabel("模型名称",this));layout->addWidget(model);layout->addWidget(new QLabel("API Key",this));layout->addWidget(key);
        layout->addWidget(mode);layout->addWidget(prompt);layout->addWidget(send);layout->addWidget(answer,1);
        auto *manager=new QNetworkAccessManager(this);
        connect(send,&QPushButton::clicked,this,[endpoint,model,key,mode,prompt,answer,manager,send]{
            if(key->text().trimmed().isEmpty()||prompt->toPlainText().trimmed().isEmpty()){answer->setPlainText("请填写 API Key 和问题。");return;}
            QUrl url(endpoint->text().trimmed());if(!url.isValid()||url.scheme().isEmpty()){answer->setPlainText("API 地址无效。");return;}
            QString role="You are a helpful assistant.";
            if(mode->currentText()=="ADB 模式")role="You are an Android ADB troubleshooting assistant. Prefer safe, read-only commands.";
            else if(mode->currentText()=="代码模式")role="You are a senior software engineer. Explain and produce correct code.";
            else if(mode->currentText()=="网页构建模式")role="You are a frontend engineer. Produce complete HTML, CSS and JavaScript.";
            else if(mode->currentText()=="软件构建模式")role="You are a software architect. Provide buildable project files and verification steps.";
            QJsonArray messages;messages.append(QJsonObject{{"role","system"},{"content",role}});messages.append(QJsonObject{{"role","user"},{"content",prompt->toPlainText()}});
            QJsonObject payload{{"model",model->text().trimmed()},{"messages",messages}};
            QNetworkRequest req(url);req.setTransferTimeout(90000);req.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");req.setRawHeader("Authorization",("Bearer "+key->text().trimmed()).toUtf8());
            send->setEnabled(false);answer->setPlainText("请求发送中…");
            QNetworkReply *reply=manager->post(req,QJsonDocument(payload).toJson(QJsonDocument::Compact));
            connect(reply,&QNetworkReply::finished,answer,[reply,answer,send]{
                const QByteArray raw=reply->readAll();const auto doc=QJsonDocument::fromJson(raw);QString result;
                if(reply->error()!=QNetworkReply::NoError)result="网络/API 错误："+reply->errorString()+"\n"+QString::fromUtf8(raw.left(3000));
                else if(doc.isObject()){const auto choices=doc.object().value("choices").toArray();if(!choices.isEmpty())result=choices.first().toObject().value("message").toObject().value("content").toString();else result="API 返回格式不包含 choices：\n"+QString::fromUtf8(raw.left(3000));}
                else result="API 返回了无效 JSON。";
                answer->setPlainText(result);send->setEnabled(true);reply->deleteLater();
            });
        });
        auto *tip=new QLabel("使用你自己的兼容 API 服务。API Key 不持久化；请求会发送到你填写的服务端。",this);tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("网页开发")) {
        auto *editor=new QPlainTextEdit(this);editor->setPlaceholderText("<!doctype html>...");
        editor->setPlainText(R"HTML(<!doctype html>
<html lang="zh-CN">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>ZERO 页面</title></head>
<body><h1>ZERO 网页工作区</h1><p>开始编辑 HTML。</p></body>
</html>)HTML");
        auto *preview=new QTextBrowser(this);preview->setOpenExternalLinks(false);
        auto *open=new QPushButton("打开 HTML",this);auto *save=new QPushButton("保存 HTML",this);auto *render=new QPushButton("刷新预览",this);
        auto *buttons=new QHBoxLayout;buttons->addWidget(open);buttons->addWidget(save);buttons->addWidget(render);layout->addLayout(buttons);
        layout->addWidget(editor,2);layout->addWidget(preview,2);
        connect(open,&QPushButton::clicked,this,[editor,this]{QString p=QFileDialog::getOpenFileName(this,"打开网页",QString(),"HTML (*.html *.htm)");if(p.isEmpty())return;QFile f(p);if(f.open(QIODevice::ReadOnly))editor->setPlainText(QString::fromUtf8(f.readAll()));});
        connect(save,&QPushButton::clicked,this,[editor,this]{QString p=QFileDialog::getSaveFileName(this,"保存网页","index.html","HTML (*.html)");if(p.isEmpty())return;QSaveFile f(p);if(f.open(QIODevice::WriteOnly)){f.write(editor->toPlainText().toUtf8());if(!f.commit())QMessageBox::warning(this,"保存失败",f.errorString());}});
        connect(render,&QPushButton::clicked,this,[editor,preview]{preview->setHtml(editor->toPlainText());});
        auto *tip=new QLabel("预览使用 Qt QTextBrowser；支持 HTML/CSS 基础预览，不执行网页 JavaScript。",this);tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("Mod 管理")) {
        auto *name=new QLineEdit("MyMod",this);auto *version=new QLineEdit("1.0.0",this);auto *author=new QLineEdit(this);auto *desc=new QLineEdit(this);
        auto *json=new QTextEdit(this);json->setPlainText(R"JSON({
  "id": "mymod",
  "version": "1.0.0"
})JSON");
        auto *make=new QPushButton("生成并验证 Mod JSON",this);auto *save=new QPushButton("保存 manifest.json",this);
        layout->addWidget(new QLabel("Mod 名称",this));layout->addWidget(name);layout->addWidget(new QLabel("版本",this));layout->addWidget(version);layout->addWidget(new QLabel("作者",this));layout->addWidget(author);layout->addWidget(new QLabel("说明",this));layout->addWidget(desc);layout->addWidget(make);layout->addWidget(json,1);layout->addWidget(save);
        connect(make,&QPushButton::clicked,this,[name,version,author,desc,json]{QJsonObject o{{"id",name->text().trimmed().toLower().replace(" ","-")},{"name",name->text()},{"version",version->text()},{"author",author->text()},{"description",desc->text()}};json->setPlainText(QJsonDocument(o).toJson(QJsonDocument::Indented));});
        connect(save,&QPushButton::clicked,this,[json,this]{auto d=QJsonDocument::fromJson(json->toPlainText().toUtf8());if(!d.isObject()){QMessageBox::warning(this,"JSON 无效","manifest 必须是 JSON object。");return;}QString p=QFileDialog::getSaveFileName(this,"保存 Mod manifest","manifest.json","JSON (*.json)");if(p.isEmpty())return;QSaveFile f(p);if(f.open(QIODevice::WriteOnly)&&f.write(d.toJson(QJsonDocument::Indented))>=0&&f.commit())QMessageBox::information(this,"完成","manifest.json 已保存。");else QMessageBox::warning(this,"失败","无法保存 manifest。");});
        auto *installMod=new QPushButton("安装单个 Mod 文件（备份原文件）",this);
        auto *removeMod=new QPushButton("卸载 Mod 文件（移动到备份）",this);
        layout->addWidget(installMod);layout->addWidget(removeMod);
        connect(installMod,&QPushButton::clicked,this,[this]{
            const QString source=QFileDialog::getOpenFileName(this,"选择 Mod 文件");if(source.isEmpty())return;
            const QString dir=QFileDialog::getExistingDirectory(this,"选择目标 Mod 目录");if(dir.isEmpty())return;
            const QString target=QDir(dir).filePath(QFileInfo(source).fileName());
            QString backup;
            if(QFile::exists(target)){
                if(QMessageBox::question(this,"替换文件","目标文件已存在。先备份再替换？")!=QMessageBox::Yes)return;
                backup=target+".zero-backup-"+QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
                if(!QFile::copy(target,backup)){QMessageBox::warning(this,"失败","无法备份现有文件。");return;}
                if(!QFile::remove(target)){QMessageBox::warning(this,"失败","备份完成但无法替换目标文件。备份："+backup);return;}
            }
            if(!QFile::copy(source,target)){
                if(!backup.isEmpty()){QFile::copy(backup,target);}
                QMessageBox::warning(this,"安装失败","复制失败；若原文件存在已尝试恢复备份。");return;
            }
            QMessageBox::information(this,"安装完成",backup.isEmpty()?"Mod 文件已复制到目标目录。":"Mod 已安装，原文件备份在："+backup);
        });
        connect(removeMod,&QPushButton::clicked,this,[this]{
            const QString target=QFileDialog::getOpenFileName(this,"选择要卸载的 Mod 文件");if(target.isEmpty())return;
            const QString backup=target+".zero-removed-"+QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
            if(QFile::rename(target,backup))QMessageBox::information(this,"卸载完成","文件已移入备份："+backup);
            else QMessageBox::warning(this,"卸载失败","无法移动文件，可能没有写入权限。");
        });
        auto *tip=new QLabel("当前实现 Mod 元数据生成与 JSON 校验；不会向第三方游戏进程注入或绕过反作弊。",this);tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("Windows C++")) {
        auto *folder=new QLineEdit(this);folder->setPlaceholderText("项目输出目录");auto *pick=new QPushButton("选择目录",this);auto *generate=new QPushButton("生成 C++20 / CMake 项目",this);
        layout->addWidget(folder);layout->addWidget(pick);layout->addWidget(generate);
        connect(pick,&QPushButton::clicked,this,[folder,this]{QString p=QFileDialog::getExistingDirectory(this,"选择项目目录");if(!p.isEmpty())folder->setText(p);});
        connect(generate,&QPushButton::clicked,this,[folder,this]{
            QDir dir(folder->text());if(folder->text().isEmpty()||!dir.exists()){QMessageBox::warning(this,"目录无效","请先选择已存在的项目目录。");return;}
            const QString cm=QStringList{"cmake_minimum_required(VERSION 3.21)","project(MyWindowsApp LANGUAGES CXX)","set(CMAKE_CXX_STANDARD 20)","set(CMAKE_CXX_STANDARD_REQUIRED ON)","add_executable(MyWindowsApp main.cpp)"}.join(QChar(10))+QChar(10);
            const QString src=QStringList{"#include <iostream>", QString("int main(){ std::cout << ")+QChar(34)+"ZERO C++20 project"+QChar(92)+"n"+QChar(34)+"; return 0; }"}.join(QChar(10))+QChar(10);
            auto write=[&](const QString&file,const QString&data){QSaveFile f(dir.filePath(file));return f.open(QIODevice::WriteOnly)&&f.write(data.toUtf8())>=0&&f.commit();};
            if(write("CMakeLists.txt",cm)&&write("main.cpp",src)&&write("README.txt",QStringList{"Build: cmake -S . -B build && cmake --build build"}.join(QChar(10))+QChar(10)))QMessageBox::information(this,"完成","CMakeLists.txt、main.cpp 和 README.txt 已生成。请在 Windows 上使用 Visual Studio / CMake 构建。");
            else QMessageBox::warning(this,"失败","项目文件写入失败。");
        });
        auto *cmakeExe=new QLineEdit(QStandardPaths::findExecutable("cmake"),this);cmakeExe->setPlaceholderText("cmake.exe 完整路径或 PATH 中的 cmake");
        auto *configure=new QPushButton("配置 CMake 工程",this);auto *buildButton=new QPushButton("编译 Release",this);auto *runButton=new QPushButton("运行生成的 EXE",this);
        auto *buildLog=new QTextEdit(this);buildLog->setReadOnly(true);buildLog->setMaximumHeight(180);
        layout->addWidget(new QLabel("Windows 本机 CMake",this));layout->addWidget(cmakeExe);layout->addWidget(configure);layout->addWidget(buildButton);layout->addWidget(runButton);layout->addWidget(buildLog);
        auto startProcess=[this,folder,cmakeExe,buildLog](const QString &program,const QStringList &args,const QString &workDir){
            if(program.isEmpty()){buildLog->append("未找到可执行文件，请填写完整路径。");return;}
            auto *proc=new QProcess(this);proc->setWorkingDirectory(workDir);
            connect(proc,&QProcess::readyReadStandardOutput,buildLog,[proc,buildLog]{buildLog->append(QString::fromLocal8Bit(proc->readAllStandardOutput()));});
            connect(proc,&QProcess::readyReadStandardError,buildLog,[proc,buildLog]{buildLog->append(QString::fromLocal8Bit(proc->readAllStandardError()));});
            connect(proc,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),buildLog,[proc,buildLog](int code,QProcess::ExitStatus){buildLog->append(QString("进程结束，退出码：%1").arg(code));proc->deleteLater();});
            proc->start(program,args);if(!proc->waitForStarted(3000))buildLog->append("启动失败："+proc->errorString());
        };
        connect(configure,&QPushButton::clicked,this,[folder,cmakeExe,buildLog,startProcess]{
            if(folder->text().isEmpty()){buildLog->append("请先选择工程目录。");return;}
            const QString dir=QDir(folder->text()).absolutePath();buildLog->append("配置 CMake...");
            startProcess(cmakeExe->text().trimmed(),{"-S",dir,"-B",QDir(dir).filePath("build")},dir);
        });
        connect(buildButton,&QPushButton::clicked,this,[folder,cmakeExe,buildLog,startProcess]{
            if(folder->text().isEmpty()){buildLog->append("请先选择工程目录。");return;}
            const QString dir=QDir(folder->text()).absolutePath();buildLog->append("编译 Release...");
            startProcess(cmakeExe->text().trimmed(),{"--build",QDir(dir).filePath("build"),"--config","Release","--parallel"},dir);
        });
        connect(runButton,&QPushButton::clicked,this,[folder,buildLog,startProcess]{
            if(folder->text().isEmpty())return;const QString dir=QDir(folder->text()).absolutePath();
            QString exe=QDir(dir).filePath("build/Release/MyWindowsApp.exe");if(!QFile::exists(exe))exe=QDir(dir).filePath("build/MyWindowsApp.exe");
            if(!QFile::exists(exe)){buildLog->append("未找到 EXE，请先成功编译。");return;}
            startProcess(exe,{},QFileInfo(exe).absolutePath());
        });
        auto *tip=new QLabel("Windows 运行包可调用本机已安装的 CMake/编译器配置工程、编译并运行生成的 EXE。Android 版只能生成项目文件，不能在手机上执行 Windows 程序。",this);tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("游戏辅助")) {
        auto *overlay=new QPushButton("显示 / 关闭系统悬浮窗（需授权）",this);layout->addWidget(overlay);
        connect(overlay,&QPushButton::clicked,this,[]{
#ifdef Q_OS_ANDROID
            QJniObject activity=QNativeInterface::QAndroidApplication::context();
            QJniObject::callStaticMethod<void>("com/zero/toolbox/OverlayHelper","toggle","(Landroid/app/Activity;)V",activity.object<jobject>());
#else
            QMessageBox::information(nullptr,"ZERO Overlay","系统级悬浮窗功能仅在 Android 设备上使用。");
#endif
        });

        auto *srcDpi=new QDoubleSpinBox(this);srcDpi->setRange(1,100000);srcDpi->setValue(800);
        auto *srcSens=new QDoubleSpinBox(this);srcSens->setRange(0.001,10000);srcSens->setDecimals(4);srcSens->setValue(1.0);
        auto *dstDpi=new QDoubleSpinBox(this);dstDpi->setRange(1,100000);dstDpi->setValue(1600);
        auto *result=new QLabel("目标灵敏度：0.5000",this);
        auto *calc=new QPushButton("换算 eDPI 灵敏度",this);
        layout->addWidget(new QLabel("原 DPI",this));layout->addWidget(srcDpi);layout->addWidget(new QLabel("原灵敏度",this));layout->addWidget(srcSens);layout->addWidget(new QLabel("目标 DPI",this));layout->addWidget(dstDpi);layout->addWidget(calc);layout->addWidget(result);
        connect(calc,&QPushButton::clicked,this,[srcDpi,srcSens,dstDpi,result]{double v=srcSens->value()*srcDpi->value()/dstDpi->value();result->setText(QString("目标灵敏度：%1（保持相同 eDPI）").arg(v,0,'f',4));});
        auto *tip=new QLabel("提供离线灵敏度换算，不读取或修改游戏进程，不包含作弊注入功能。",this);tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("设置")) {
        auto *info=new QLabel("ZERO 2.0.0\nAndroid ARM64\nADB 通过局域网连接外部 ADB Server。",this);layout->addWidget(info);
    } else {
        auto *notice=new QLabel("本页目前不提供完整系统级执行能力。下方为模块规划；尚未接入的能力不会标记为已完成。",this);
        notice->setWordWrap(true); notice->setStyleSheet("color:#e4bd75;"); layout->addWidget(notice);
    }
    auto *items=new QTextEdit(this);items->setReadOnly(true);items->setMaximumHeight(150);items->setPlainText(features.join("\n"));layout->addWidget(items);
}
