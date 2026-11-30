#include "AdbClient.h"
#include <QTcpSocket>
#include <QRegularExpression>

namespace {
bool writeRequest(QTcpSocket &s, const QString &request, QString *error) {
    const QByteArray body = request.toUtf8();
    const QByteArray header = QByteArray::number(body.size(), 16).rightJustified(4, '0');
    if (s.write(header + body) != header.size() + body.size() || !s.waitForBytesWritten(5000)) {
        if (error) *error = s.errorString();
        return false;
    }
    return true;
}
bool readExact(QTcpSocket &s, QByteArray &out, qsizetype count, QString *error) {
    while (out.size() < count) {
        if (!s.waitForReadyRead(5000)) {
            if (error) *error = s.errorString().isEmpty() ? QStringLiteral("ADB 服务响应超时") : s.errorString();
            return false;
        }
        out += s.read(count - out.size());
    }
    return true;
}
bool connectServer(QTcpSocket &s, const QString &host, quint16 port, QString *error) {
    s.connectToHost(host, port);
    if (!s.waitForConnected(4000)) {
        if (error) *error = QStringLiteral("无法连接 ADB Server：") + s.errorString();
        return false;
    }
    return true;
}
bool status(QTcpSocket &s, QString *error) {
    QByteArray code;
    if (!readExact(s, code, 4, error)) return false;
    if (code == "OKAY") return true;
    if (code == "FAIL") {
        QByteArray len;
        if (readExact(s, len, 4, error)) {
            bool ok = false; const int n = len.toInt(&ok, 16);
            QByteArray msg; if (ok && n >= 0 && n < 65536) readExact(s, msg, n, error);
            if (error) *error = QStringLiteral("ADB 返回错误：") + QString::fromUtf8(msg);
        }
        return false;
    }
    if (error) *error = QStringLiteral("无效的 ADB 响应");
    return false;
}
}
QStringList AdbClient::devices(const QString &host, quint16 port, QString *error) {
    QTcpSocket s;
    if (!connectServer(s, host, port, error) || !writeRequest(s, "host:devices-l", error) || !status(s, error)) return {};
    QByteArray len;
    if (!readExact(s, len, 4, error)) return {};
    bool ok = false; const int n = len.toInt(&ok, 16);
    if (!ok || n < 0 || n > 1024 * 1024) { if(error)*error="ADB 设备列表长度无效"; return {}; }
    QByteArray data;
    if (!readExact(s, data, n, error)) return {};
    QStringList result;
    for (const QString &line : QString::fromUtf8(data).split('\n', Qt::SkipEmptyParts)) {
        const QString serial = line.section('\t', 0, 0).trimmed();
        if (!serial.isEmpty()) result << serial;
    }
    return result;
}
QString AdbClient::shell(const QString &host, quint16 port, const QString &serial,
                         const QString &command, QString *error) {
    static const QStringList allowed = {
        "getprop", "id", "uname", "df", "pm list packages", "dumpsys battery",
        "dumpsys window", "logcat -d -t 300", "settings get"
    };
    bool permitted = false;
    for (const QString &prefix : allowed) if (command == prefix || command.startsWith(prefix + " ")) permitted = true;
    if (!permitted) { if(error)*error="为避免误操作，仅允许只读诊断命令"; return {}; }
    QTcpSocket s;
    if (!connectServer(s, host, port, error) ||
        !writeRequest(s, "host:transport:" + serial, error) || !status(s, error) ||
        !writeRequest(s, "shell:" + command, error) || !status(s, error)) return {};
    QByteArray output;
    while (output.size() < 2 * 1024 * 1024) {
        if (s.bytesAvailable()) output += s.readAll();
        if (s.state() == QAbstractSocket::UnconnectedState) break;
        if (!s.waitForReadyRead(1200)) {
            if (s.state() == QAbstractSocket::UnconnectedState) break;
            if (output.isEmpty()) { if(error)*error="命令无响应或 ADB 主机未关闭 shell 通道"; return {}; }
            break;
        }
    }
    return QString::fromUtf8(output);
}
