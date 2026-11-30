#include "MainWindow.h"
#include "StaticAnalyzer.h"
#include <QApplication>
#include <QFont>
#include <QDebug>
#include <cstring>

int main(int argc, char *argv[])
{
    if (argc > 1 && std::strcmp(argv[1], "--self-test") == 0) { QString error; if (StaticAnalyzer::selfTest(&error)) return 0; qCritical().noquote() << error; return 2; }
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
