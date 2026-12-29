#include "core/Glossary.h"

namespace gladtranslate {

namespace {

bool isCjkCodePoint(char32_t cp)
{
    return (cp >= 0x3040 && cp <= 0x30FF) ||  // Hiragana & Katakana
           (cp >= 0x3400 && cp <= 0x4DBF) ||  // CJK Unified Extension A
           (cp >= 0x4E00 && cp <= 0x9FFF) ||  // CJK Unified Ideographs
           (cp >= 0xAC00 && cp <= 0xD7AF) ||  // Hangul Syllables
           (cp >= 0xF900 && cp <= 0xFAFF) ||  // CJK Compatibility Ideographs
           (cp >= 0x20000 && cp <= 0x2CEAF);  // CJK Extensions B-E
}

bool containsCjk(const QString &text)
{
    const qsizetype n = text.size();
    for (qsizetype i = 0; i < n; ++i) {
        const QChar ch = text.at(i);
        char32_t cp = ch.unicode();
        if (ch.isHighSurrogate() && i + 1 < n && text.at(i + 1).isLowSurrogate()) {
            cp = QChar::surrogateToUcs4(ch, text.at(i + 1));
            ++i;
        }
        if (isCjkCodePoint(cp))
            return true;
    }
    return false;
}

bool matchesWithWordBoundaries(const QString &text, const QString &term)
{
    qsizetype pos = 0;
    while (pos <= text.size() - term.size()) {
        const qsizetype idx = text.indexOf(term, pos, Qt::CaseInsensitive);
        if (idx < 0)
            return false;
        const bool leftOk = (idx == 0) || !text.at(idx - 1).isLetterOrNumber();
        const qsizetype endIdx = idx + term.size();
        const bool rightOk = (endIdx >= text.size()) || !text.at(endIdx).isLetterOrNumber();
        if (leftOk && rightOk)
            return true;
        pos = idx + 1;
    }
    return false;
}

QString escapeDelimitedField(const QString &field, QChar sep)
{
    const bool needsQuote = field.contains(sep) || field.contains(QLatin1Char('"')) || field.contains(QLatin1Char('\n')) || field.contains(QLatin1Char('\r'));
    if (!needsQuote)
        return field;
    QString escaped = field;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

}  // namespace

QList<GlossaryEntry> Glossary::matchForText(const QString &text) const
{
    QList<GlossaryEntry> matched;
    if (text.isEmpty())
        return matched;
    for (const GlossaryEntry &entry : entries) {
        if (entry.source.isEmpty())
            continue;
        const bool hit = containsCjk(entry.source) ? text.contains(entry.source, Qt::CaseInsensitive) : matchesWithWordBoundaries(text, entry.source);
        if (hit)
            matched.append(entry);
    }
    return matched;
}

QList<GlossaryEntry> Glossary::parseDelimited(const QString &content, QChar sep)
{
    QString input = content;
    if (input.startsWith(QChar(0xFEFF)))
        input.remove(0, 1);

    QList<GlossaryEntry> out;
    QStringList row;
    QString field;
    bool inQuotes = false;

    auto flushRow = [&]() {
        if (row.size() >= 1 && !row[0].trimmed().isEmpty()) {
            GlossaryEntry entry;
            entry.source = row[0];
            if (row.size() >= 2)
                entry.target = row[1];
            if (row.size() >= 3)
                entry.note = row[2];
            out.append(entry);
        }
        row.clear();
    };

    for (qsizetype i = 0; i < input.size(); ++i) {
        const QChar ch = input.at(i);
        if (inQuotes) {
            if (ch == QLatin1Char('"')) {
                if (i + 1 < input.size() && input.at(i + 1) == QLatin1Char('"')) {
                    field.append(QLatin1Char('"'));
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field.append(ch);
            }
            continue;
        }

        if (ch == QLatin1Char('"') && field.isEmpty()) {
            inQuotes = true;
        } else if (ch == sep) {
            row.append(field);
            field.clear();
        } else if (ch == QLatin1Char('\r') || ch == QLatin1Char('\n')) {
            if (ch == QLatin1Char('\r') && i + 1 < input.size() && input.at(i + 1) == QLatin1Char('\n'))
                ++i;
            row.append(field);
            field.clear();
            flushRow();
        } else {
            field.append(ch);
        }
    }

    if (!field.isEmpty() || !row.isEmpty()) {
        row.append(field);
        flushRow();
    }

    return out;
}

QString Glossary::toDelimited(const QList<GlossaryEntry> &entries, QChar sep)
{
    QStringList lines;
    lines.reserve(entries.size());
    for (const GlossaryEntry &entry : entries) {
        QStringList cols;
        cols.append(escapeDelimitedField(entry.source, sep));
        cols.append(escapeDelimitedField(entry.target, sep));
        if (!entry.note.isEmpty())
            cols.append(escapeDelimitedField(entry.note, sep));
        lines.append(cols.join(sep));
    }
    return lines.join(QLatin1Char('\n'));
}

}  // namespace gladtranslate
