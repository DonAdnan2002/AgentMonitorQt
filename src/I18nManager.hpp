#pragma once

#include <QString>
#include <QVector>

struct LanguageEntry {
    QString code;
    QString nativeName;
    QString englishName;
    bool isRtl = false;
};

class I18nManager {
public:
    static const QVector<LanguageEntry>& supportedLanguages();
    static QString detectSystemLanguage();
    static QString resolveLanguage(const QString& prefOrAuto);
    static bool isRightToLeft(const QString& langCode);
    static QString displayLabel(const QString& langCode);
    static QString tr(const QString& langCode, const char* key);
};
