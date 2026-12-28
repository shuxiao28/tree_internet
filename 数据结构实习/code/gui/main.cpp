#include "main_window.hpp"
#include "theme.hpp"

#include <QApplication>
#include <QString>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    application.setApplicationName(
        QString::fromUtf8("动态最小生成树与网络可靠性分析"));
    applyApplicationTheme(application);

    MainWindow window;
    window.show();
    return application.exec();
}
