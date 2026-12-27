#pragma once

#include <QApplication>
#include <QColor>
#include <QString>

struct ThemeColors {
    QColor timestamp;
    QColor agentTag;
    QColor reqTag;
    QColor resTag;
    QColor errTag;
    QColor dbTag;
    QColor keyHighlight;
    QColor ramWarn;
    QColor ramCrit;
    QColor cloudBadge;
    QColor sparklineStroke;
    QColor linkColor;
};

class ThemeManager {
public:
    static void applyTheme(QApplication* app, bool darkMode, bool isRtl);
    static ThemeColors colors(bool darkMode);

private:
    static QString darkStyleSheet(bool isRtl);
    static QString lightStyleSheet(bool isRtl);
};
