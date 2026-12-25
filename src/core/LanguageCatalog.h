#pragma once

#include <QList>
#include <QString>

namespace gladtranslate {

struct LanguageInfo {
    QString code;
    QString englishName;
    QString russianName;
};

class LanguageCatalog
{
public:
    static const QList<LanguageInfo> &all();
    static const LanguageInfo *find(const QString &code);
    static QString nameFor(const QString &code, const QString &uiLang);
    static QString englishNameFor(const QString &code);
    static QString russianNameFor(const QString &code);
};

}  // namespace gladtranslate
