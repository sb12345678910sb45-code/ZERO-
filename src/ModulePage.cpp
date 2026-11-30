#include "ModulePage.h"
#include "AdbClient.h"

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
QString fileAnalysis(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QStringLiteral("读取失败：") + f.errorString();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    QByteArray head = f.read(4096);
    hash.addData(head);
    while (!f.atEnd()) {
        const QByteArray chunk = f.read(1024 * 1024);
        if (chunk.isEmpty() && f.error() != QFileDevice::NoError) return QStringLiteral("读取失败：") + f.errorString();
        hash.addData(chunk);
    }
    const QFileInfo info(path);
    QString out = QStringLiteral("文件：%1\\n大小：%2 bytes\\nSHA-256：%3\\n")
        .arg(info.fileName()).arg(info.size()).arg(QString::fromLatin1(hash.result().toHex()));
    if (head.startsWith("MZ") && head.size() >= 64) {
        auto u16 = [](const QByteArray &b, int p) -> quint16 {
            return quint16(quint8(b[p])) | (quint16(quint8(b[p + 1])) << 8);
        };
        auto u32 = [&](const QByteArray &b, int p) -> quint32 {
            return quint32(u16(b, p)) | (quint32(u16(b, p + 2)) << 16);
        };
        const quint32 peOffset = u32(head, 0x3c);
        out += QStringLiteral("\\nPE 静态头检查：");
        if (peOffset <= quint32(info.size()) && quint64(peOffset) + 24 <= quint64(info.size()) &&
            f.seek(peOffset)) {
            const QByteArray pe = f.read(24);
            if (pe.size() == 24 && pe.left(4) == QByteArray("PE\\0\\0", 4)) {
                const quint16 machine = u16(pe, 4), sections = u16(pe, 6), optionalSize = u16(pe, 20);
                out += QStringLiteral("\\n签名有效\\nMachine: 0x%1\\n节数量：%2\\nOptionalHeader 大小：%3\\n")
                    .arg(machine, 4, 16, QChar('0')).arg(sections).arg(optionalSize);
                out += (machine == 0x8664 ? "架构：x86-64\\n" :
                        machine == 0x14c ? "架构：x86\\n" : "架构：其他/未知\\n");
                if (optionalSize >= 2 && f.seek(quint64(peOffset) + 24)) {
                    const QByteArray magic = f.read(2);
                    if (magic.size() == 2) {
                        const quint16 kind = u16(magic, 0);
                        out += kind == 0x20b ? "Optional Header：PE32+\\n" :
                               kind == 0x10b ? "Optional Header：PE32\\n" : "Optional Header：未知格式\\n";
                    }
                }
            } else out += QStringLiteral("\\nPE 签名无效。\\n");
        } else out += QStringLiteral("\\nPE 头偏移超出文件范围。\\n");
    } else out += QStringLiteral("\\n不是标准 MZ/PE 文件。\\n");
    out += QStringLiteral("\\n说明：静态头字段检查，不执行文件，不代表恶意软件判定。");
    return out;
}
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
        auto *refresh=new QPushButton("连接 ADB Server / 刷新设备",this); layout->addWidget(refresh);
        auto *cmd=new QLineEdit("getprop ro.product.model",this); cmd->setPlaceholderText("只读命令：getprop、id、df、dumpsys battery、logcat -d -t 300");
        auto *run=new QPushButton("执行只读 Shell 命令",this); auto *log=new QPushButton("读取最近 300 行 Logcat",this);
        layout->addWidget(serial); layout->addWidget(cmd); layout->addWidget(run); layout->addWidget(log);
        auto *out=new QTextEdit(this); out->setReadOnly(true); out->setPlaceholderText("ADB 输出和错误信息"); layout->addWidget(out,1);
        auto *notice=new QLabel("连接方式：连接到同一网络中已启动且允许远程访问的电脑 ADB Server（TCP 5037）。请勿将 ADB Server 暴露到公网。此功能不是 Android 无线配对向导。",this);
        notice->setWordWrap(true); notice->setStyleSheet("color:#e4bd75;font-size:12px;"); layout->addWidget(notice);
        auto parsePort=[port](){bool ok=false;int p=port->text().toInt(&ok);return quint16(ok&&p>0&&p<=65535?p:5037);};
        connect(refresh,&QPushButton::clicked,this,[host,parsePort,serial,out]{
            QString err; const auto list=AdbClient::devices(host->text().trimmed(),parsePort(),&err);
            serial->clear(); serial->addItems(list); out->setPlainText(err.isEmpty()?(list.isEmpty()?"未发现设备。请检查电脑 ADB Server 是否监听局域网地址。":"发现设备："+list.join("\n")):err);
        });
        auto execute=[host,parsePort,serial,cmd,out](QString command){if(serial->currentText().isEmpty()){out->setPlainText("请先刷新设备并选择设备。");return;}
            QString err; const QString result=AdbClient::shell(host->text().trimmed(),parsePort(),serial->currentText(),command,&err);out->setPlainText(err.isEmpty()?result:err);};
        connect(run,&QPushButton::clicked,this,[execute,cmd]{execute(cmd->text().trimmed());});
        connect(log,&QPushButton::clicked,this,[execute]{execute("logcat -d -t 300");});
    } else if(title.contains("逆向") || title.contains("病毒") || title.contains("PE")) {
        auto *scan=new QPushButton("选择文件：SHA-256 + PE 头静态解析",this); layout->addWidget(scan);
        connect(scan,&QPushButton::clicked,this,[this]{scanFile(this);});
        auto *tip=new QLabel("支持哈希和基础 PE/DOS 头字段检查。当前不是完整反汇编器，也不是 YARA 官方引擎。",this);tip->setWordWrap(true);layout->addWidget(tip);
    } else if(title.contains("设置")) {
        auto *info=new QLabel("ZERO 2.0.0\nAndroid ARM64\nADB 通过局域网连接外部 ADB Server。",this);layout->addWidget(info);
    } else {
        auto *notice=new QLabel("本页目前不提供完整系统级执行能力。下方为模块规划；尚未接入的能力不会标记为已完成。",this);
        notice->setWordWrap(true); notice->setStyleSheet("color:#e4bd75;"); layout->addWidget(notice);
    }
    auto *items=new QTextEdit(this);items->setReadOnly(true);items->setMaximumHeight(150);items->setPlainText(features.join("\n"));layout->addWidget(items);
}
