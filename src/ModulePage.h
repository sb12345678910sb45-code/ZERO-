#pragma once

#include <QWidget>
#include <QStringList>

class ModulePage final : public QWidget
{
    Q_OBJECT
public:
    explicit ModulePage(const QString &title,
                        const QString &description,
                        const QStringList &features,
                        QWidget *parent = nullptr);
};
