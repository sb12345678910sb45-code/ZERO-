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
bool readExact(QTcpSocket &s, QByteArray &out, qsizetype count, QString *error, int timeout = 5000) {
    while (out.size() < count) {
        if (s.bytesAvailable() == 0 && !s.waitForReadyRead(timeout)) {
            if (error) *error = s.errorString().isEmpty() ? QStringLiteral("ADB 服务响应超时") : s.errorString();
            return false;
        }
        const QByteArray chunk = s.read(count - out.size());
        if (chunk.isEmpty() && s.state() == QAbstractSocket::UnconnectedState) {
            if (error) *error = QStringLiteral("ADB 服务在响应未完整时关闭连接");
            return false;
        }
        out += chunk;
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
bool status(QTcpSocket &s, QString *error, int timeout = 5000) {
    QByteArray code;
    if (!readExact(s, code, 4, error, timeout)) return false;
    if (code == "OKAY") return true;
    if (code == "FAIL") {
        QByteArray len;
        if (readExact(s, len, 4, error, timeout)) {
            bool ok = false; const int n = len.toInt(&ok, 16);
            QByteArray msg; if (ok && n >= 0 && n < 65536) readExact(s, msg, n, error, timeout);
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
QString AdbClient::pairAndConnect(const QString &adbHost, quint16 adbPort,
                                      const QString &deviceHost, quint16 pairingPort,
                                      quint16 connectPort, const QString &pairingCode,
                                      QString *error) {
    static const QRegularExpression hostPattern("^[A-Za-z0-9.-]+$");
    if (!hostPattern.match(deviceHost).hasMatch() || pairingPort == 0 || connectPort == 0 ||
        !QRegularExpression("^[0-9]{6}$").match(pairingCode).hasMatch()) {
        if (error) *error = "设备地址、端口或六位配对码格式无效";
        return {};
    }
    QString result;
    {
        QTcpSocket s;
        const QString request = "host:pair:" + pairingCode + ":" + deviceHost + ":" + QString::number(pairingPort);
        if (!connectServer(s, adbHost, adbPort, error) ||
            !writeRequest(s, request, error) || !status(s, error, 30000)) return {};
        QByteArray len;
        if (!readExact(s, len, 4, error, 30000)) return {};
        bool ok = false; const int n = len.toInt(&ok, 16);
        if (!ok || n < 0 || n > 65536) { if (error) *error = "ADB 配对响应长度无效"; return {}; }
        QByteArray payload;
        if (!readExact(s, payload, n, error, 30000)) return {};
        result = QString::fromUtf8(payload);
    }
    {
        QTcpSocket s;
        if (!connectServer(s, adbHost, adbPort, error) ||
            !writeRequest(s, "host:connect:" + deviceHost + ":" + QString::number(connectPort), error) ||
            !status(s, error, 15000)) return {};
        QByteArray len;
        if (!readExact(s, len, 4, error, 15000)) return {};
        bool ok = false; const int n = len.toInt(&ok, 16);
        if (!ok || n < 0 || n > 65536) { if (error) *error = "ADB connect 响应长度无效"; return {}; }
        QByteArray payload;
        if (!readExact(s, payload, n, error, 15000)) return {};
        result += "\n" + QString::fromUtf8(payload);
    }
    return result;
}
namespace {
bool isSafeReadOnlyCommand(const QString &command) {
    static const QRegularExpression getprop(R"(^getprop(?: [A-Za-z0-9_.-]{1,128})?$)");
    static const QRegularExpression settings(R"(^settings get (?:system|secure|global) [A-Za-z0-9_.-]{1,128}$)");
    static const QRegularExpression packages(R"(^pm list packages(?: -(?:3|s|f))?$)");
    if (command == "id" || command == "uname" || command == "uname -a" ||
        command == "df" || command == "df -h" || command == "dumpsys battery" ||
        command == "dumpsys window" || command == "logcat -d -t 300") return true;
    return getprop.match(command).hasMatch() ||
           settings.match(command).hasMatch() ||
           packages.match(command).hasMatch();
}
}

QString AdbClient::shell(const QString &host, quint16 port, const QString &serial,
                         const QString &command, QString *error) {
    if (!isSafeReadOnlyCommand(command)) {
        if (error) *error = "命令不在只读白名单中。仅允许 getprop、id、uname、df、pm list packages、dumpsys battery/window、logcat -d -t 300 和 settings get 的受限参数。";
        return {};
    }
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
