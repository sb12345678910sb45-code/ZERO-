#include "ModulePage.h"
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

ModulePage::ModulePage(const QString &title,
                       const QString &description,
                       const QStringList &features,
                       QWidget *parent)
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

    auto *status = new QLabel("模块状态：界面已就绪 · 功能按模块逐步接入", this);
    status->setStyleSheet("padding:10px;background:#183b32;color:#9be2bd;border-radius:8px;");
    layout->addWidget(status);

    auto *list = new QListWidget(this);
    list->setStyleSheet("QListWidget{background:#121d2a;border:1px solid #29394d;border-radius:10px;padding:8px;color:#e6eef8;} QListWidget::item{padding:13px;border-bottom:1px solid #263548;}");
    for (const auto &feature : features)
        list->addItem(feature);
    layout->addWidget(list, 1);

    auto *foot = new QLabel("ZERO 1.0.0 · 当前为模块化基础版本，尚未接入真实设备执行接口。", this);
    foot->setWordWrap(true);
    foot->setStyleSheet("color:#8193a9;font-size:11px;");
    layout->addWidget(foot);
}
