#pragma once
#include <QString>
#include <QStringList>

class AdbClient final {
public:
    static QStringList devices(const QString &host, quint16 port, QString *error);
    static QString pairAndConnect(const QString &adbHost, quint16 adbPort,
                                   const QString &deviceHost, quint16 pairingPort,
                                   quint16 connectPort, const QString &pairingCode,
                                   QString *error);
    static QString shell(const QString &host, quint16 port, const QString &serial,
                         const QString &command, QString *error);
};
