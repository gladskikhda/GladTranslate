#pragma once

#include <QList>
#include <QString>

namespace gladtranslate {

struct TextChunk {
    QString text;
    QString trailingSeparator;
};

class TextChunker
{
public:
    static QList<TextChunk> split(const QString &input, int maxChunkChars);
    static int estimateTokens(const QString &text);
};

}  // namespace gladtranslate
