#include "MainWindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("ZERO");
    QApplication::setApplicationVersion(ZERO_VERSION);
    QApplication::setOrganizationName("ZERO Project");
#ifdef Q_OS_ANDROID
    app.setFont(QFont("Noto Sans CJK SC", 10));
#else
    app.setFont(QFont("Microsoft YaHei UI", 10));
#endif
    MainWindow window;
    window.show();
    return app.exec();
}
