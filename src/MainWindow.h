#pragma once

#include <QMainWindow>
#include <QMap>
#include <QStringList>

class QStackedWidget;
class QComboBox;
class QLabel;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void addPage(const QString &key, const QString &title,
                 const QString &description, const QStringList &items);
    QWidget *makeDashboard();

    QStackedWidget *stack_{};
    QComboBox *navigation_{};
    QLabel *heading_{};
    QMap<QString, int> pageIndex_;
};
