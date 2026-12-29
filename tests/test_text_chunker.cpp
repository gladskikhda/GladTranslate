#include <QtTest>

#include "core/TextChunker.h"

using gladtranslate::TextChunk;
using gladtranslate::TextChunker;

class TestTextChunker : public QObject
{
    Q_OBJECT

private:
    static QString reconstruct(const QList<TextChunk> &chunks)
    {
        QString out;
        for (const TextChunk &chunk : chunks)
            out += chunk.text + chunk.trailingSeparator;
        return out;
    }

private slots:
    void shortTextStaysSingleChunk()
    {
        const QString input = QStringLiteral("Hello, world! This is a short paragraph.");
        const QList<TextChunk> chunks = TextChunker::split(input, 500);
        QCOMPARE(chunks.size(), 1);
        QCOMPARE(chunks.first().text, input);
        QVERIFY(chunks.first().trailingSeparator.isEmpty());
        QCOMPARE(reconstruct(chunks), input);
        QCOMPARE(TextChunker::estimateTokens(QString()), 0);
        QVERIFY(TextChunker::estimateTokens(input) > 0);
    }

    void splitsAtParagraphsPreservingSeparators()
    {
        const QString input = QStringLiteral("First paragraph here.\n\nSecond paragraph here.\n\n\nThird paragraph here.\n");
        const QList<TextChunk> chunks = TextChunker::split(input, 30);
        QVERIFY(chunks.size() >= 2);
        QCOMPARE(reconstruct(chunks), input);
        for (const TextChunk &chunk : chunks)
            QVERIFY(chunk.text.size() <= 30);
    }

    void neverSplitsInsideFencedCodeBlock()
    {
        const QString codeBlock = QStringLiteral("```cpp\n"
                                                 "int main() {\n"
                                                 "\n"
                                                 "    return 0;\n"
                                                 "}\n"
                                                 "```");
        const QString input = QStringLiteral("Intro text.\n\n") + codeBlock + QStringLiteral("\n\nOutro text.");
        const QList<TextChunk> chunks = TextChunker::split(input, 45);
        QCOMPARE(reconstruct(chunks), input);
        bool foundWholeFence = false;
        for (const TextChunk &chunk : chunks) {
            if (chunk.text.contains(codeBlock))
                foundWholeFence = true;
        }
        QVERIFY2(foundWholeFence, "Fenced code block with blank lines must stay intact in a single chunk");
    }

    void oversizedParagraphAndUnclosedFence()
    {
        QString longParagraph;
        for (int i = 0; i < 200; ++i)
            longParagraph += QStringLiteral("Sentence number %1 is here with some extra words to fill length. ").arg(i);
        QVERIFY(longParagraph.size() > 10000);

        const QList<TextChunk> paragraphChunks = TextChunker::split(longParagraph, 400);
        QVERIFY(paragraphChunks.size() > 20);
        QCOMPARE(reconstruct(paragraphChunks), longParagraph);
        for (const TextChunk &chunk : paragraphChunks)
            QVERIFY2(chunk.text.size() <= 400, qPrintable(QStringLiteral("Chunk exceeded budget: %1").arg(chunk.text.size())));

        const QString unclosed = QStringLiteral("Header.\n\n```python\ndef foo():\n\n    return 42\n");
        const QList<TextChunk> unclosedChunks = TextChunker::split(unclosed, 25);
        QVERIFY(!unclosedChunks.isEmpty());
        QCOMPARE(reconstruct(unclosedChunks), unclosed);
    }

    void neverSplitsSurrogatePair()
    {
        const QString emoji = QString::fromUcs4(U"\U0001F600", 1);
        const QString input = QStringLiteral("a") + emoji + QStringLiteral("b") + emoji + QStringLiteral("c");
        const QList<TextChunk> chunks = TextChunker::split(input, 2);
        QCOMPARE(reconstruct(chunks), input);
        for (const TextChunk &chunk : chunks) {
            QVERIFY(!chunk.text.isEmpty());
            QVERIFY2(!chunk.text.back().isHighSurrogate(), "Chunk ended on a dangling high surrogate");
            QVERIFY2(!chunk.text.front().isLowSurrogate(), "Chunk started on a dangling low surrogate");
        }
    }

    void leadingBlankLinesDoNotEmitEmptyChunks()
    {
        const QString input = QStringLiteral("\n\n\n") + QStringLiteral("First long paragraph that exceeds the chunk budget easily. Second sentence here.");
        const QList<TextChunk> chunks = TextChunker::split(input, 35);
        QVERIFY(chunks.size() >= 2);
        QCOMPARE(reconstruct(chunks), input);
        for (const TextChunk &chunk : chunks)
            QVERIFY2(!chunk.text.trimmed().isEmpty(), "Chunk text must not be empty/whitespace-only");
    }
};

QTEST_MAIN(TestTextChunker)
#include "test_text_chunker.moc"
