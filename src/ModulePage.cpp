#include "ModulePage.h"

#include <QCryptographicHash>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QNetworkInterface>
#include <QPushButton>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QMessageBox>

namespace {
void showReport(QWidget *parent, const QString &title, const QString &body)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.resize(520, 620);
    auto *layout = new QVBoxLayout(&dialog);
    auto *text = new QTextEdit(&dialog);
    text->setReadOnly(true);
    text->setPlainText(body);
    layout->addWidget(text);
    auto *close = new QPushButton(QStringLiteral("关闭"), &dialog);
    QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(close);
    dialog.exec();
}

QString deviceReport()
{
    QString out = QStringLiteral("ZERO 设备诊断报告\n");
    out += QStringLiteral("时间：") + QDateTime::currentDateTime().toString(Qt::ISODate) + "\n\n";
    out += QStringLiteral("产品：") + QSysInfo::prettyProductName() + "\n";
    out += QStringLiteral("系统内核：") + QSysInfo::kernelType() + " " + QSysInfo::kernelVersion() + "\n";
    out += QStringLiteral("CPU 架构：") + QSysInfo::currentCpuArchitecture() + "\n";
    out += QStringLiteral("主机名：") + QSysInfo::machineHostName() + "\n";
    out += QStringLiteral("构建 ABI：") + QSysInfo::buildAbi() + "\n";
    const QStorageInfo storage = QStorageInfo::root();
    out += QStringLiteral("\n存储信息\n");
    if (storage.isValid() && storage.isReady()) {
        out += QStringLiteral("文件系统：") + QString::fromLatin1(storage.fileSystemType()) + "\n";
        out += QStringLiteral("总空间：%1 MiB\n").arg(storage.bytesTotal() / (1024 * 1024));
        out += QStringLiteral("可用空间：%1 MiB\n").arg(storage.bytesAvailable() / (1024 * 1024));
    } else out += QStringLiteral("系统未向应用提供根存储信息。\n");
    out += QStringLiteral("\n网络接口\n");
    for (const auto &iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsUp)) continue;
        out += iface.humanReadableName() + " [" + iface.hardwareAddress() + "]\n";
        for (const auto &entry : iface.addressEntries())
            out += QStringLiteral("  ") + entry.ip().toString() + "\n";
    }
    return out;
}

void scanFile(QWidget *parent)
{
    const QString path = QFileDialog::getOpenFileName(parent, QStringLiteral("选择待分析文件"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(parent, QStringLiteral("读取失败"), file.errorString());
        return;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        const QByteArray chunk = file.read(1024 * 1024);
        if (chunk.isEmpty() && file.error() != QFileDevice::NoError) {
            QMessageBox::warning(parent, QStringLiteral("读取失败"), file.errorString());
            return;
        }
        hash.addData(chunk);
    }
    const QFileInfo info(path);
    const QString report = QStringLiteral("静态文件检查结果\n\n文件：%1\n大小：%2 bytes\n修改时间：%3\nSHA-256：\n%4\n\n说明：本功能只计算文件哈希和基础元数据，不会执行样本，也不代表已完成恶意软件判定。")
        .arg(info.fileName()).arg(info.size())
        .arg(info.lastModified().toString(Qt::ISODate))
        .arg(QString::fromLatin1(hash.result().toHex()));
    showReport(parent, QStringLiteral("文件静态分析"), report);
}
}

ModulePage::ModulePage(const QString &title, const QString &description,
                       const QStringList &features, QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 22);
    layout->setSpacing(14);

    auto *heading = new QLabel(title, this);
    heading->setStyleSheet("font-size:24px;font-weight:700;color:#edf4ff;");
    layout->addWidget(heading);

    auto *desc = new QLabel(description, this);
    desc->setWordWrap(true);
    desc->setStyleSheet("color:#a9bad0;font-size:14px;");
    layout->addWidget(desc);

    auto *status = new QLabel(QStringLiteral("本页提供真实的本机诊断/文件分析操作；未接入的功能会明确标注。"), this);
    status->setWordWrap(true);
    status->setStyleSheet("padding:10px;background:#183b32;color:#9be2bd;border-radius:8px;");
    layout->addWidget(status);

    if (title.contains(QStringLiteral("Android")) || title.contains(QStringLiteral("ADB"))) {
        auto *device = new QPushButton(QStringLiteral("读取设备信息 / 存储 / 网络"), this);
        auto *exportButton = new QPushButton(QStringLiteral("导出设备诊断报告"), this);
        device->setMinimumHeight(48);
        exportButton->setMinimumHeight(48);
        connect(device, &QPushButton::clicked, this, [this] {
            showReport(this, QStringLiteral("设备诊断"), deviceReport());
        });
        connect(exportButton, &QPushButton::clicked, this, [this] {
            const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存诊断报告"), QStringLiteral("ZERO-device-report.txt"), QStringLiteral("文本文件 (*.txt)"));
            if (path.isEmpty()) return;
            QFile file(path);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QMessageBox::warning(this, QStringLiteral("保存失败"), file.errorString());
                return;
            }
            file.write(deviceReport().toUtf8());
            QMessageBox::information(this, QStringLiteral("导出完成"), QStringLiteral("诊断报告已保存。"));
        });
        layout->addWidget(device);
        layout->addWidget(exportButton);
        auto *notice = new QLabel(QStringLiteral("注意：当前尚未包含 ADB 客户端协议。这些按钮读取应用可访问的本机系统信息，不会伪称已连接 ADB。"), this);
        notice->setWordWrap(true);
        notice->setStyleSheet("color:#e4bd75;font-size:12px;");
        layout->addWidget(notice);
    } else if (title.contains(QStringLiteral("病毒")) || title.contains(QStringLiteral("逆向"))) {
        auto *scan = new QPushButton(QStringLiteral("选择文件并计算 SHA-256"), this);
        scan->setMinimumHeight(48);
        connect(scan, &QPushButton::clicked, this, [this] { scanFile(this); });
        layout->addWidget(scan);
        auto *notice = new QLabel(QStringLiteral("当前实现为静态元数据与哈希检查，不执行文件，也不代表病毒检测结论。"), this);
        notice->setWordWrap(true);
        notice->setStyleSheet("color:#e4bd75;font-size:12px;");
        layout->addWidget(notice);
    } else {
        auto *notice = new QLabel(QStringLiteral("此模块的真实业务功能尚未实现；下面的列表仅为规划项。"), this);
        notice->setWordWrap(true);
        notice->setStyleSheet("color:#e4bd75;font-size:12px;");
        layout->addWidget(notice);
    }

    auto *listTitle = new QLabel(QStringLiteral("功能规划"), this);
    listTitle->setStyleSheet("font-size:16px;font-weight:700;color:#edf4ff;");
    layout->addWidget(listTitle);
    auto *items = new QTextEdit(this);
    items->setReadOnly(true);
    items->setMaximumHeight(190);
    items->setPlainText(features.join(QStringLiteral("\n")));
    items->setStyleSheet("background:#121d2a;border:1px solid #29394d;border-radius:10px;padding:8px;color:#e6eef8;");
    layout->addWidget(items, 1);

    auto *foot = new QLabel(QStringLiteral("ZERO · 仅将有实际回调的操作标记为已实现。"), this);
    foot->setWordWrap(true);
    foot->setStyleSheet("color:#8193a9;font-size:11px;");
    layout->addWidget(foot);
}
