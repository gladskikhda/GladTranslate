#pragma once

#include <QChar>
#include <QList>
#include <QString>

namespace gladtranslate {

struct GlossaryEntry {
    QString source;
    QString target;
    QString note;

    bool operator==(const GlossaryEntry &other) const { return source == other.source && target == other.target && note == other.note; }
    bool operator!=(const GlossaryEntry &other) const { return !(*this == other); }
};

struct Glossary {
    QString id;
    QString name;
    QList<GlossaryEntry> entries;

    QList<GlossaryEntry> matchForText(const QString &text) const;

    static QList<GlossaryEntry> parseDelimited(const QString &content, QChar sep);
    static QString toDelimited(const QList<GlossaryEntry> &entries, QChar sep);
};

}  // namespace gladtranslate
