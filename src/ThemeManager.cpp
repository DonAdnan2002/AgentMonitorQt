#include "ThemeManager.hpp"

#include <QPalette>

ThemeColors ThemeManager::colors(bool darkMode) {
    if (darkMode) {
        return ThemeColors{
            QColor("#64748b"),
            QColor("#38bdf8"),
            QColor("#818cf8"),
            QColor("#34d399"),
            QColor("#fb7185"),
            QColor("#fbbf24"),
            QColor("#c084fc"),
            QColor("#fbbf24"),
            QColor("#f43f5e"),
            QColor("#38bdf8"),
            QColor("#22d3ee"),
            QColor("#38bdf8")
        };
    }
    return ThemeColors{
        QColor("#64748b"),
        QColor("#0284c7"),
        QColor("#4f46e5"),
        QColor("#059669"),
        QColor("#e11d48"),
        QColor("#d97706"),
        QColor("#7c3aed"),
        QColor("#d97706"),
        QColor("#e11d48"),
        QColor("#0284c7"),
        QColor("#4f46e5"),
        QColor("#0284c7")
    };
}

void ThemeManager::applyTheme(QApplication* app, bool darkMode, bool isRtl) {
    if (!app) return;

    QPalette pal;
    if (darkMode) {
        pal.setColor(QPalette::Window, QColor("#0b0f19"));
        pal.setColor(QPalette::WindowText, QColor("#e2e8f0"));
        pal.setColor(QPalette::Base, QColor("#0f172a"));
        pal.setColor(QPalette::AlternateBase, QColor("#151f34"));
        pal.setColor(QPalette::Text, QColor("#e2e8f0"));
        pal.setColor(QPalette::Button, QColor("#1e293b"));
        pal.setColor(QPalette::ButtonText, QColor("#f1f5f9"));
        pal.setColor(QPalette::Highlight, QColor("#4f46e5"));
        pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
        pal.setColor(QPalette::PlaceholderText, QColor("#64748b"));
        pal.setColor(QPalette::ToolTipBase, QColor("#1e293b"));
        pal.setColor(QPalette::ToolTipText, QColor("#f8fafc"));
    } else {
        pal.setColor(QPalette::Window, QColor("#f1f5f9"));
        pal.setColor(QPalette::WindowText, QColor("#0f172a"));
        pal.setColor(QPalette::Base, QColor("#ffffff"));
        pal.setColor(QPalette::AlternateBase, QColor("#f8fafc"));
        pal.setColor(QPalette::Text, QColor("#0f172a"));
        pal.setColor(QPalette::Button, QColor("#ffffff"));
        pal.setColor(QPalette::ButtonText, QColor("#0f172a"));
        pal.setColor(QPalette::Highlight, QColor("#4f46e5"));
        pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
        pal.setColor(QPalette::PlaceholderText, QColor("#94a3b8"));
        pal.setColor(QPalette::ToolTipBase, QColor("#0f172a"));
        pal.setColor(QPalette::ToolTipText, QColor("#f8fafc"));
    }

    app->setPalette(pal);
    app->setStyleSheet(darkMode ? darkStyleSheet(isRtl) : lightStyleSheet(isRtl));
}

QString ThemeManager::darkStyleSheet(bool isRtl) {
    const QString groupAlign = isRtl ? QStringLiteral("top right") : QStringLiteral("top left");
    const QString tabMargin = isRtl ? QStringLiteral("margin-left: 4px;") : QStringLiteral("margin-right: 4px;");

    QString qss = QString::fromUtf8(R"QSS(
QMainWindow, QDialog { background-color: #0b0f19; color: #e2e8f0; }
QWidget { color: #e2e8f0; selection-background-color: #4f46e5; selection-color: #ffffff; }

QFrame#headerBar {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #111827, stop:0.5 #151e34, stop:1 #111827);
    border: 1px solid #243049;
    border-radius: 14px;
}
QLabel#appTitle { font-size: 15px; font-weight: 700; color: #f8fafc; }
QLabel#versionBadge {
    background-color: rgba(99, 102, 241, 0.22); color: #a5b4fc;
    border: 1px solid rgba(99, 102, 241, 0.45); border-radius: 9px;
    padding: 2px 9px; font-size: 11px; font-weight: 600;
}
QLabel#pillOnline {
    background-color: rgba(16, 185, 129, 0.14); color: #34d399;
    border: 1px solid rgba(16, 185, 129, 0.35); border-radius: 10px;
    padding: 4px 10px; font-size: 11px; font-weight: 600;
}
QLabel#pillCyan {
    background-color: rgba(34, 211, 238, 0.12); color: #38bdf8;
    border: 1px solid rgba(34, 211, 238, 0.35); border-radius: 10px;
    padding: 4px 10px; font-size: 11px; font-weight: 600;
}

QFrame#kpiCard { background-color: #121929; border: 1px solid #222e46; border-radius: 12px; }
QFrame#kpiCard:hover { border-color: #3b4f7a; background-color: #151e32; }
QLabel#kpiTitle { color: #94a3b8; font-size: 11px; font-weight: 600; }
QLabel#kpiValueEmerald { color: #34d399; font-size: 18px; font-weight: 700; }
QLabel#kpiValueCyan    { color: #38bdf8; font-size: 18px; font-weight: 700; }
QLabel#kpiValueViolet  { color: #c084fc; font-size: 15px; font-weight: 700; }
QLabel#kpiValueIndigo  { color: #a5b4fc; font-size: 18px; font-weight: 700; }
QLabel#kpiValueAmber   { color: #fbbf24; font-size: 18px; font-weight: 700; }

QFrame#card { background-color: #111827; border: 1px solid #1f2b42; border-radius: 14px; }
QLabel#sectionTitle { font-size: 13px; font-weight: 700; color: #f1f5f9; padding: 2px 0; }
QLabel#mutedLabel { color: #94a3b8; font-size: 11px; }
QLabel#signatureLabel { color: #94a3b8; font-size: 11px; padding: 0 6px; }

QPushButton {
    background-color: #1e293b; color: #e2e8f0;
    border: 1px solid #334155; border-radius: 9px;
    padding: 6px 12px; font-weight: 600;
}
QPushButton:hover { background-color: #27354d; border-color: #6366f1; color: #ffffff; }
QPushButton:pressed { background-color: #1a2335; }
QPushButton#primaryBtn {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6366f1, stop:1 #3b82f6);
    color: #ffffff; border: none;
}
QPushButton#primaryBtn:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #818cf8, stop:1 #60a5fa);
}
QPushButton#accentBtn {
    background-color: rgba(34, 211, 238, 0.14); color: #67e8f9;
    border: 1px solid rgba(34, 211, 238, 0.40);
}
QPushButton#accentBtn:hover { background-color: rgba(34, 211, 238, 0.28); color: #ffffff; border-color: #22d3ee; }
QPushButton#dangerBtn {
    background-color: rgba(244, 63, 94, 0.14); color: #fda4af;
    border: 1px solid rgba(244, 63, 94, 0.40);
}
QPushButton#dangerBtn:hover { background-color: #e11d48; color: #ffffff; border-color: #f43f5e; }
QPushButton#themeBtn {
    background-color: rgba(251, 191, 36, 0.12); color: #fde68a;
    border: 1px solid rgba(251, 191, 36, 0.35); border-radius: 9px; padding: 6px 11px;
}
QPushButton#themeBtn:hover { background-color: rgba(251, 191, 36, 0.24); border-color: #fbbf24; }

QTableWidget {
    background-color: #0d1322; alternate-background-color: #121a2e;
    border: 1px solid #1e293b; border-radius: 10px; gridline-color: transparent; outline: 0;
}
QTableWidget::item { padding: 6px 8px; border-bottom: 1px solid #182236; }
QTableWidget::item:hover { background-color: rgba(99, 102, 241, 0.12); }
QTableWidget::item:selected { background-color: rgba(99, 102, 241, 0.30); color: #ffffff; }
QHeaderView::section {
    background-color: #161f33; color: #94a3b8;
    padding: 8px 8px; border: none; border-bottom: 1px solid #26344f;
    font-weight: 700; font-size: 11px;
}

QTabWidget::pane { border: 1px solid #1f2b42; border-radius: 12px; background-color: #111827; top: -1px; }
QTabBar::tab {
    background-color: transparent; color: #94a3b8;
    padding: 9px 16px; %TAB_MARGIN% border-bottom: 2px solid transparent; font-weight: 600;
}
QTabBar::tab:hover { color: #e2e8f0; }
QTabBar::tab:selected {
    color: #38bdf8; border-bottom: 2px solid #38bdf8;
    background-color: rgba(56, 189, 248, 0.08);
    border-top-left-radius: 8px; border-top-right-radius: 8px;
}

QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
    background-color: #0d1322; color: #f1f5f9;
    border: 1px solid #27354f; border-radius: 8px; padding: 6px 10px;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border-color: #6366f1; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
    background-color: #131c31; border: 1px solid #334155;
    selection-background-color: #4f46e5; color: #f1f5f9;
}
QCheckBox { spacing: 8px; }

QPlainTextEdit {
    background-color: #080c15; color: #e2e8f0;
    border: 1px solid #1e293b; border-radius: 10px; padding: 8px;
    font-family: "JetBrains Mono", "Fira Code", "Ubuntu Mono", monospace; font-size: 12px;
}
QSplitter::handle { background-color: transparent; width: 6px; height: 6px; }
QSplitter::handle:hover { background-color: rgba(99, 102, 241, 0.35); border-radius: 3px; }

QScrollBar:vertical { background: transparent; width: 9px; margin: 2px; }
QScrollBar::handle:vertical { background: #2b3954; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #4f46e5; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; height: 0px; }
QScrollBar:horizontal { background: transparent; height: 9px; margin: 2px; }
QScrollBar::handle:horizontal { background: #2b3954; border-radius: 4px; min-width: 28px; }
QScrollBar::handle:horizontal:hover { background: #4f46e5; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: none; width: 0px; }

QMenu { background-color: #131c31; border: 1px solid #2a3956; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 7px 16px; border-radius: 6px; }
QMenu::item:selected { background-color: #4f46e5; color: #ffffff; }
QStatusBar { background-color: #0d1322; color: #94a3b8; border-top: 1px solid #1e293b; font-size: 11px; }
QStatusBar::item { border: none; }
QGroupBox {
    border: 1px solid #243049; border-radius: 10px;
    margin-top: 14px; padding: 14px 12px 10px 12px;
    font-weight: 700; color: #a5b4fc;
}
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: %GROUP_ALIGN%; padding: 0 8px; }
)QSS");

    qss.replace("%GROUP_ALIGN%", groupAlign);
    qss.replace("%TAB_MARGIN%", tabMargin);
    return qss;
}

QString ThemeManager::lightStyleSheet(bool isRtl) {
    const QString groupAlign = isRtl ? QStringLiteral("top right") : QStringLiteral("top left");
    const QString tabMargin = isRtl ? QStringLiteral("margin-left: 4px;") : QStringLiteral("margin-right: 4px;");

    QString qss = QString::fromUtf8(R"QSS(
QMainWindow, QDialog { background-color: #f1f5f9; color: #0f172a; }
QWidget { color: #0f172a; selection-background-color: #4f46e5; selection-color: #ffffff; }

QFrame#headerBar {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #ffffff, stop:0.5 #f8faff, stop:1 #ffffff);
    border: 1px solid #dbe4f0; border-radius: 14px;
}
QLabel#appTitle { font-size: 15px; font-weight: 700; color: #0f172a; }
QLabel#versionBadge {
    background-color: #eef2ff; color: #4338ca;
    border: 1px solid #c7d2fe; border-radius: 9px;
    padding: 2px 9px; font-size: 11px; font-weight: 600;
}
QLabel#pillOnline {
    background-color: #ecfdf5; color: #047857;
    border: 1px solid #a7f3d0; border-radius: 10px;
    padding: 4px 10px; font-size: 11px; font-weight: 600;
}
QLabel#pillCyan {
    background-color: #f0f9ff; color: #0369a1;
    border: 1px solid #bae6fd; border-radius: 10px;
    padding: 4px 10px; font-size: 11px; font-weight: 600;
}

QFrame#kpiCard { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 12px; }
QFrame#kpiCard:hover { border-color: #a5b4fc; background-color: #fafcff; }
QLabel#kpiTitle { color: #64748b; font-size: 11px; font-weight: 600; }
QLabel#kpiValueEmerald { color: #059669; font-size: 18px; font-weight: 700; }
QLabel#kpiValueCyan    { color: #0284c7; font-size: 18px; font-weight: 700; }
QLabel#kpiValueViolet  { color: #7c3aed; font-size: 15px; font-weight: 700; }
QLabel#kpiValueIndigo  { color: #4f46e5; font-size: 18px; font-weight: 700; }
QLabel#kpiValueAmber   { color: #d97706; font-size: 18px; font-weight: 700; }

QFrame#card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 14px; }
QLabel#sectionTitle { font-size: 13px; font-weight: 700; color: #0f172a; padding: 2px 0; }
QLabel#mutedLabel { color: #64748b; font-size: 11px; }
QLabel#signatureLabel { color: #475569; font-size: 11px; padding: 0 6px; }

QPushButton {
    background-color: #ffffff; color: #1e293b;
    border: 1px solid #cbd5e1; border-radius: 9px;
    padding: 6px 12px; font-weight: 600;
}
QPushButton:hover { background-color: #f8fafc; border-color: #4f46e5; color: #4f46e5; }
QPushButton:pressed { background-color: #eef2ff; }
QPushButton#primaryBtn {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #4f46e5, stop:1 #2563eb);
    color: #ffffff; border: none;
}
QPushButton#primaryBtn:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #4338ca, stop:1 #1d4ed8);
}
QPushButton#accentBtn { background-color: #f0f9ff; color: #0369a1; border: 1px solid #bae6fd; }
QPushButton#accentBtn:hover { background-color: #e0f2fe; border-color: #0284c7; }
QPushButton#dangerBtn { background-color: #fff1f2; color: #be123c; border: 1px solid #fecdd3; }
QPushButton#dangerBtn:hover { background-color: #e11d48; color: #ffffff; border-color: #e11d48; }
QPushButton#themeBtn {
    background-color: #eef2ff; color: #3730a3;
    border: 1px solid #c7d2fe; border-radius: 9px; padding: 6px 11px;
}
QPushButton#themeBtn:hover { background-color: #e0e7ff; border-color: #4f46e5; }

QTableWidget {
    background-color: #ffffff; alternate-background-color: #f8fafc;
    border: 1px solid #e2e8f0; border-radius: 10px; gridline-color: transparent; outline: 0;
}
QTableWidget::item { padding: 6px 8px; border-bottom: 1px solid #f1f5f9; }
QTableWidget::item:hover { background-color: #eef2ff; }
QTableWidget::item:selected { background-color: #e0e7ff; color: #1e1b4b; }
QHeaderView::section {
    background-color: #f8fafc; color: #475569;
    padding: 8px 8px; border: none; border-bottom: 1px solid #e2e8f0;
    font-weight: 700; font-size: 11px;
}

QTabWidget::pane { border: 1px solid #e2e8f0; border-radius: 12px; background-color: #ffffff; top: -1px; }
QTabBar::tab {
    background-color: transparent; color: #64748b;
    padding: 9px 16px; %TAB_MARGIN% border-bottom: 2px solid transparent; font-weight: 600;
}
QTabBar::tab:hover { color: #0f172a; }
QTabBar::tab:selected {
    color: #4f46e5; border-bottom: 2px solid #4f46e5;
    background-color: #eef2ff; border-top-left-radius: 8px; border-top-right-radius: 8px;
}

QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
    background-color: #ffffff; color: #0f172a;
    border: 1px solid #cbd5e1; border-radius: 8px; padding: 6px 10px;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border-color: #4f46e5; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
    background-color: #ffffff; border: 1px solid #cbd5e1;
    selection-background-color: #4f46e5; selection-color: #ffffff; color: #0f172a;
}
QCheckBox { spacing: 8px; }

QPlainTextEdit {
    background-color: #f8fafc; color: #0f172a;
    border: 1px solid #e2e8f0; border-radius: 10px; padding: 8px;
    font-family: "JetBrains Mono", "Fira Code", "Ubuntu Mono", monospace; font-size: 12px;
}
QSplitter::handle { background-color: transparent; width: 6px; height: 6px; }
QSplitter::handle:hover { background-color: rgba(79, 70, 229, 0.25); border-radius: 3px; }

QScrollBar:vertical { background: transparent; width: 9px; margin: 2px; }
QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #6366f1; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; height: 0px; }
QScrollBar:horizontal { background: transparent; height: 9px; margin: 2px; }
QScrollBar::handle:horizontal { background: #cbd5e1; border-radius: 4px; min-width: 28px; }
QScrollBar::handle:horizontal:hover { background: #6366f1; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: none; width: 0px; }

QMenu { background-color: #ffffff; border: 1px solid #cbd5e1; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 7px 16px; border-radius: 6px; }
QMenu::item:selected { background-color: #4f46e5; color: #ffffff; }
QStatusBar { background-color: #ffffff; color: #64748b; border-top: 1px solid #e2e8f0; font-size: 11px; }
QStatusBar::item { border: none; }
QGroupBox {
    border: 1px solid #cbd5e1; border-radius: 10px;
    margin-top: 14px; padding: 14px 12px 10px 12px;
    font-weight: 700; color: #4338ca;
}
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: %GROUP_ALIGN%; padding: 0 8px; }
)QSS");

    qss.replace("%GROUP_ALIGN%", groupAlign);
    qss.replace("%TAB_MARGIN%", tabMargin);
    return qss;
}
