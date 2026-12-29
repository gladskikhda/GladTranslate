#include "core/TextChunker.h"

namespace gladtranslate {

namespace {

struct Line {
    QString content;
    QString ending;

    QString full() const { return content + ending; }
};

struct Block {
    QString text;
    QString trailingSeparator;
    bool isFence = false;
};

QList<Line> splitLinesPreservingEndings(const QString &input)
{
    QList<Line> lines;
    qsizetype start = 0;
    const qsizetype n = input.size();
    while (start < n) {
        qsizetype pos = start;
        while (pos < n && input.at(pos) != QLatin1Char('\n') && input.at(pos) != QLatin1Char('\r'))
            ++pos;
        QString content = input.mid(start, pos - start);
        QString ending;
        if (pos < n) {
            if (input.at(pos) == QLatin1Char('\r') && pos + 1 < n && input.at(pos + 1) == QLatin1Char('\n')) {
                ending = input.mid(pos, 2);
                pos += 2;
            } else {
                ending = input.mid(pos, 1);
                ++pos;
            }
        }
        lines.append({content, ending});
        start = pos;
    }
    return lines;
}

bool isBlankLine(const QString &content)
{
    for (QChar ch : content) {
        if (!ch.isSpace())
            return false;
    }
    return true;
}

bool matchFenceOpen(const QString &content, QChar &fenceChar, int &fenceLen)
{
    qsizetype i = 0;
    while (i < content.size() && i < 3 && content.at(i) == QLatin1Char(' '))
        ++i;
    if (i >= content.size())
        return false;
    const QChar ch = content.at(i);
    if (ch != QLatin1Char('`') && ch != QLatin1Char('~'))
        return false;
    qsizetype j = i;
    while (j < content.size() && content.at(j) == ch)
        ++j;
    const int len = static_cast<int>(j - i);
    if (len < 3)
        return false;
    if (ch == QLatin1Char('`') && content.mid(j).contains(QLatin1Char('`')))
        return false;
    fenceChar = ch;
    fenceLen = len;
    return true;
}

bool matchFenceClose(const QString &content, QChar fenceChar, int fenceLen)
{
    qsizetype i = 0;
    while (i < content.size() && i < 3 && content.at(i) == QLatin1Char(' '))
        ++i;
    qsizetype j = i;
    while (j < content.size() && content.at(j) == fenceChar)
        ++j;
    if (static_cast<int>(j - i) < fenceLen)
        return false;
    return isBlankLine(content.mid(j));
}

QList<Block> parseBlocks(const QString &input)
{
    const QList<Line> lines = splitLinesPreservingEndings(input);
    QList<Block> blocks;

    int i = 0;
    while (i < lines.size()) {
        if (isBlankLine(lines[i].content)) {
            QString blanks;
            while (i < lines.size() && isBlankLine(lines[i].content)) {
                blanks += lines[i].full();
                ++i;
            }
            if (!blocks.isEmpty())
                blocks.last().trailingSeparator += blanks;
            else
                blocks.append({QString(), blanks, false});
            continue;
        }

        QChar fenceChar;
        int fenceLen = 0;
        if (matchFenceOpen(lines[i].content, fenceChar, fenceLen)) {
            QString text = lines[i].full();
            bool closed = false;
            ++i;
            while (i < lines.size()) {
                text += lines[i].content;
                const bool closing = matchFenceClose(lines[i].content, fenceChar, fenceLen);
                const QString ending = lines[i].ending;
                ++i;
                if (closing) {
                    blocks.append({text, ending, true});
                    closed = true;
                    break;
                }
                text += ending;
            }
            if (!closed)
                blocks.append({text, QString(), true});
            continue;
        }

        QString text;
        QString lastEnding;
        while (i < lines.size() && !isBlankLine(lines[i].content)) {
            QChar nextFenceChar;
            int nextFenceLen = 0;
            if (!text.isEmpty() && matchFenceOpen(lines[i].content, nextFenceChar, nextFenceLen))
                break;
            text += lastEnding;
            text += lines[i].content;
            lastEnding = lines[i].ending;
            ++i;
        }
        blocks.append({text, lastEnding, false});
    }

    return blocks;
}

bool isSentencePunctuation(QChar ch)
{
    return ch == QLatin1Char('.') || ch == QLatin1Char('!') || ch == QLatin1Char('?') || ch == QChar(0x3002) || ch == QChar(0xFF01) || ch == QChar(0xFF1F);
}

QList<TextChunk> splitOversizedText(const QString &text, const QString &finalSeparator, int maxChunkChars)
{
    QList<TextChunk> out;
    qsizetype pos = 0;
    const qsizetype n = text.size();
    while (pos < n) {
        if (n - pos <= maxChunkChars) {
            out.append({text.mid(pos), finalSeparator});
            break;
        }

        const qsizetype limit = pos + maxChunkChars;
        qsizetype splitEnd = -1;
        qsizetype nextPos = -1;

        for (qsizetype k = limit; k > pos; --k) {
            const QChar prev = text.at(k - 1);
            if (isSentencePunctuation(prev)) {
                if (k < n && text.at(k).isSpace()) {
                    splitEnd = k;
                    qsizetype s = k;
                    while (s < n && text.at(s).isSpace())
                        ++s;
                    nextPos = s;
                    break;
                }
                if (prev == QChar(0x3002) || prev == QChar(0xFF01) || prev == QChar(0xFF1F)) {
                    splitEnd = k;
                    nextPos = k;
                    break;
                }
            }
        }

        if (splitEnd < 0) {
            for (qsizetype k = limit; k > pos + 1; --k) {
                if (text.at(k - 1) == QLatin1Char('\n') && !QStringView(text).mid(pos, k - 1 - pos).trimmed().isEmpty()) {
                    splitEnd = k - 1;
                    nextPos = k;
                    break;
                }
            }
        }

        if (splitEnd < 0) {
            for (qsizetype k = limit; k > pos; --k) {
                if (text.at(k - 1).isSpace()) {
                    qsizetype end = k - 1;
                    while (end > pos && text.at(end - 1).isSpace())
                        --end;
                    if (end > pos) {
                        splitEnd = end;
                        nextPos = k;
                        break;
                    }
                }
            }
        }

        if (splitEnd < 0) {
            splitEnd = limit;
            if (splitEnd > pos + 1 && text.at(splitEnd - 1).isHighSurrogate())
                --splitEnd;
            nextPos = splitEnd;
        }

        const QString chunkText = text.mid(pos, splitEnd - pos);
        const QString sep = text.mid(splitEnd, nextPos - splitEnd);
        out.append({chunkText, sep});
        pos = nextPos;
    }
    return out;
}

}  // namespace

QList<TextChunk> TextChunker::split(const QString &input, int maxChunkChars)
{
    if (input.isEmpty())
        return {};
    if (maxChunkChars <= 0 || input.size() <= maxChunkChars)
        return {{input, QString()}};

    const QList<Block> blocks = parseBlocks(input);
    QList<TextChunk> chunks;
    QString pendingLeading;

    for (const Block &block : blocks) {
        if (block.text.isEmpty()) {
            if (!chunks.isEmpty())
                chunks.last().trailingSeparator += block.trailingSeparator;
            else
                pendingLeading += block.trailingSeparator;
            continue;
        }

        const QString blockText = pendingLeading.isEmpty() ? block.text : (pendingLeading + block.text);
        pendingLeading.clear();

        if (!block.isFence && blockText.size() > maxChunkChars) {
            const QList<TextChunk> pieces = splitOversizedText(blockText, block.trailingSeparator, maxChunkChars);
            chunks.append(pieces);
            continue;
        }

        if (!chunks.isEmpty()) {
            const qsizetype combined = chunks.last().text.size() + chunks.last().trailingSeparator.size() + blockText.size();
            if (combined <= maxChunkChars) {
                chunks.last().text += chunks.last().trailingSeparator + blockText;
                chunks.last().trailingSeparator = block.trailingSeparator;
                continue;
            }
        }

        chunks.append({blockText, block.trailingSeparator});
    }

    if (!pendingLeading.isEmpty())
        chunks.append({pendingLeading, QString()});

    return chunks;
}

int TextChunker::estimateTokens(const QString &text)
{
    if (text.isEmpty())
        return 0;
    return static_cast<int>((text.size() + 2) / 3);
}

}  // namespace gladtranslate
