#include "main_window.hpp"
#include "theme.hpp"

#include <QApplication>
#include <QComboBox>
#include <QPushButton>
#include <QString>
#include <QTabWidget>
#include <QTimer>

namespace {

QPushButton* findButton(QWidget* root, const QString& text, int index = 0) {
    int seen = 0;
    for (QPushButton* button : root->findChildren<QPushButton*>()) {
        if (button->text() == text) {
            if (seen == index) {
                return button;
            }
            ++seen;
        }
    }
    return nullptr;
}

}  // namespace

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    applyApplicationTheme(application);
    MainWindow window;
    window.show();

    QTimer::singleShot(600, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_initial.png"));
        if (QPushButton* button =
                findButton(&window, QString::fromUtf8("Prim 动画"))) {
            button->click();
        }
    });
    QTimer::singleShot(9000, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_prim.png"));
        if (QTabWidget* tabs = window.findChild<QTabWidget*>()) {
            tabs->setCurrentIndex(1);
        }
        if (QPushButton* button = findButton(
                &window, QString::fromUtf8("分析桥边与冗余度"))) {
            button->click();
        }
    });
    QTimer::singleShot(9800, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_reliability.png"));
        if (QComboBox* edgeCombo =
                window.findChildren<QComboBox*>().value(0)) {
            edgeCombo->setCurrentIndex(1);
        }
        if (QPushButton* button =
                findButton(&window, QString::fromUtf8("分析"), 0)) {
            button->click();
        }
    });
    QTimer::singleShot(10600, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_edge_failure.png"));
        if (QComboBox* vertexCombo =
                window.findChildren<QComboBox*>().value(1)) {
            vertexCombo->setCurrentIndex(2);
        }
        if (QPushButton* button =
                findButton(&window, QString::fromUtf8("分析"), 1)) {
            button->click();
        }
    });
    QTimer::singleShot(11400, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_vertex_failure.png"));
        if (QPushButton* button =
                findButton(&window, QString::fromUtf8("严格次小"))) {
            button->click();
        }
    });
    QTimer::singleShot(12200, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_second_mst.png"));
        if (QTabWidget* tabs = window.findChild<QTabWidget*>()) {
            tabs->setCurrentIndex(2);
        }
        if (QPushButton* button = findButton(
                &window, QString::fromUtf8("运行稀疏/稠密性能实验"))) {
            button->click();
        }
    });
    QTimer::singleShot(14500, &window, [&]() {
        window.grab().save(QString::fromUtf8("build/gui_benchmark.png"));
        application.quit();
    });

    return application.exec();
}
