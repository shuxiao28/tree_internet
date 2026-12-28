#include "theme.hpp"

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QString>

void applyApplicationTheme(QApplication& application) {
    application.setStyle(QString::fromUtf8("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(248, 250, 252));
    palette.setColor(QPalette::WindowText, QColor(30, 41, 59));
    palette.setColor(QPalette::Base, QColor(255, 255, 255));
    palette.setColor(QPalette::AlternateBase, QColor(241, 245, 249));
    palette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
    palette.setColor(QPalette::ToolTipText, QColor(30, 41, 59));
    palette.setColor(QPalette::Text, QColor(30, 41, 59));
    palette.setColor(QPalette::Button, QColor(255, 255, 255));
    palette.setColor(QPalette::ButtonText, QColor(30, 41, 59));
    palette.setColor(QPalette::BrightText, QColor(220, 38, 38));
    palette.setColor(QPalette::Link, QColor(37, 99, 235));
    palette.setColor(QPalette::Highlight, QColor(37, 99, 235));
    palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    palette.setColor(QPalette::PlaceholderText, QColor(148, 163, 184));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(148, 163, 184));
    palette.setColor(
        QPalette::Disabled, QPalette::ButtonText, QColor(148, 163, 184));
    application.setPalette(palette);

    application.setStyleSheet(QString::fromUtf8(R"(
        QMainWindow { background: #f8fafc; }
        QToolBar {
            background: #ffffff;
            border-bottom: 1px solid #cbd5e1;
            spacing: 6px;
            padding: 4px;
        }
        QToolButton {
            color: #1e293b;
            padding: 4px 8px;
        }
        QPushButton {
            color: #1e293b;
            padding: 6px 12px;
            border: 1px solid #cbd5e1;
            border-radius: 5px;
            background: #ffffff;
        }
        QPushButton:hover { background: #e2e8f0; }
        QPushButton:pressed { background: #cbd5e1; }
        QTextEdit {
            color: #1e293b;
            background: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 5px;
        }
        QComboBox {
            color: #1e293b;
            background: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 4px;
            padding: 3px 6px;
        }
        QTabBar::tab {
            color: #334155;
            background: #e2e8f0;
            padding: 6px 12px;
            border: 1px solid #cbd5e1;
            border-bottom: none;
        }
        QTabBar::tab:selected {
            color: #1e293b;
            background: #ffffff;
            font-weight: 600;
        }
        QTabWidget::pane {
            border: 1px solid #cbd5e1;
            border-radius: 5px;
            background: #ffffff;
        }
        QGroupBox {
            margin-top: 10px;
            padding-top: 8px;
            border: 1px solid #dbe3ee;
            border-radius: 6px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 8px;
            padding: 0 4px;
            color: #334155;
        }
    )"));
}
