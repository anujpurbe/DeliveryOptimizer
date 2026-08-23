#include <QApplication>
#include <QPalette>
#include "Theme.h"
#include "DeliveryPlannerWindow.h"

static void applyDarkTheme(QApplication &app)
{
    app.setStyle("Fusion");

    QPalette pal;
    pal.setColor(QPalette::Window, QColor(Theme::BG));
    pal.setColor(QPalette::WindowText, QColor(Theme::TEXT));
    pal.setColor(QPalette::Base, QColor(Theme::BG_PANEL));
    pal.setColor(QPalette::AlternateBase, QColor(Theme::BG_ELEV));
    pal.setColor(QPalette::Text, QColor(Theme::TEXT));
    pal.setColor(QPalette::Button, QColor(Theme::BG_ELEV));
    pal.setColor(QPalette::ButtonText, QColor(Theme::TEXT));
    pal.setColor(QPalette::Highlight, QColor(Theme::BLUE_DEEP));
    pal.setColor(QPalette::HighlightedText, QColor(Theme::TEXT));
    pal.setColor(QPalette::ToolTipBase, QColor(Theme::BG_ELEV));
    pal.setColor(QPalette::ToolTipText, QColor(Theme::TEXT));
    pal.setColor(QPalette::PlaceholderText, QColor(Theme::TEXT_MUTED));
    pal.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#64748B"));
    pal.setColor(QPalette::Disabled, QPalette::Text, QColor("#64748B"));
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#64748B"));
    app.setPalette(pal);

    const QString base = Theme::qstr(Theme::BG);
    const QString panel = Theme::qstr(Theme::BG_PANEL);
    const QString elev = Theme::qstr(Theme::BG_ELEV);
    const QString border = Theme::qstr(Theme::BORDER);
    const QString text = Theme::qstr(Theme::TEXT);
    const QString soft = Theme::qstr(Theme::TEXT_SOFT);
    const QString muted = Theme::qstr(Theme::TEXT_MUTED);
    const QString blue = Theme::qstr(Theme::BLUE);

    app.setStyleSheet(QString(
        "QWidget { background-color: %1; color: %2; font-family: 'Segoe UI', 'Ubuntu', Arial, sans-serif; font-size: 12px; }"

        "QGroupBox { background-color: %3; border: 1px solid %4; border-radius: 8px;"
        "  margin-top: 14px; padding: 8px 6px 6px 6px; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px;"
        "  color: %5; font-size: 11px; letter-spacing: 1px; }"

        "QPushButton { background-color: %6; color: %2; border: 1px solid #475569;"
        "  border-radius: 6px; padding: 6px 12px; font-weight: bold; }"
        "QPushButton:hover { background-color: #475569; border-color: #64748B; }"
        "QPushButton:pressed { background-color: #334155; }"
        "QPushButton:disabled { color: #64748B; background-color: %3; border-color: %4; }"

        "QCheckBox { color: %7; spacing: 6px; background: transparent; }"
        "QCheckBox::indicator { width: 15px; height: 15px; border: 1px solid #475569;"
        "  border-radius: 3px; background-color: %1; }"
        "QCheckBox::indicator:hover { border-color: #64748B; }"
        "QCheckBox::indicator:checked { background-color: %8; border-color: %5; }"
        "QCheckBox:disabled { color: #64748B; }"

        "QComboBox { background-color: %6; color: %2; border: 1px solid #475569;"
        "  border-radius: 6px; padding: 3px 8px; }"
        "QComboBox QAbstractItemView { background-color: %3; color: %2;"
        "  selection-background-color: %8; selection-color: %2; }"

        "QTabWidget::pane { border: 1px solid %4; border-radius: 6px; top: -1px; }"
        "QTabBar::tab { background: %3; color: %9; padding: 8px 20px;"
        "  border: 1px solid %4; border-bottom: none;"
        "  border-top-left-radius: 6px; border-top-right-radius: 6px; margin-right: 2px; }"
        "QTabBar::tab:selected { background: %6; color: %2; font-weight: bold; }"
        "QTabBar::tab:hover:!selected { color: %2; }"

        "QProgressBar { background-color: %1; border: 1px solid %4; border-radius: 5px;"
        "  color: %2; text-align: center; }"
        "QProgressBar::chunk { background-color: %8; border-radius: 4px; }"

        "QTextEdit, QTextBrowser { background-color: %3; color: %7;"
        "  border: 1px solid %4; border-radius: 6px; padding: 4px; }"

        "QScrollArea { border: none; background: transparent; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        "QScrollBar:vertical { background: %1; width: 10px; margin: 0; }"
        "QScrollBar::handle:vertical { background: #475569; border-radius: 5px; min-height: 24px; }"
        "QScrollBar::handle:vertical:hover { background: #64748B; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar:horizontal { background: %1; height: 10px; margin: 0; }"
        "QScrollBar::handle:horizontal { background: #475569; border-radius: 5px; min-width: 24px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"

        "QMessageBox { background-color: %3; }"
        "QToolTip { background-color: %6; color: %2; border: 1px solid %4; padding: 3px; }")
        .arg(base, text, panel, border, blue, elev, soft,
             Theme::qstr(Theme::BLUE_DEEP), muted));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    applyDarkTheme(app);

    DeliveryPlannerWindow window;
    window.show();
    return app.exec();
}
