#include <QtTest>

#include "core/Glossary.h"

using gladtranslate::Glossary;
using gladtranslate::GlossaryEntry;

class TestGlossary : public QObject
{
    Q_OBJECT

private slots:
    void wordBoundaryAndCjkMatching()
    {
        Glossary g;
        g.id = QStringLiteral("tech");
        g.name = QStringLiteral("Tech");
        g.entries = {
            {QStringLiteral("art"), QStringLiteral("искусство"), {}},
            {QStringLiteral("API"), QStringLiteral("API"), QStringLiteral("leave untranslated")},
            {QStringLiteral("大模型"), QStringLiteral("LLM"), {}},
        };

        const QList<GlossaryEntry> noArt = g.matchForText(QStringLiteral("The article is ready."));
        QVERIFY(noArt.isEmpty());

        const QList<GlossaryEntry> withArt = g.matchForText(QStringLiteral("Modern Art."));
        QCOMPARE(withArt.size(), 1);
        QCOMPARE(withArt.first().source, QStringLiteral("art"));

        const QList<GlossaryEntry> withApi = g.matchForText(QStringLiteral("Please call API, then return."));
        QCOMPARE(withApi.size(), 1);
        QCOMPARE(withApi.first().source, QStringLiteral("API"));

        const QList<GlossaryEntry> withCjk = g.matchForText(QStringLiteral("本地大模型翻译"));
        QCOMPARE(withCjk.size(), 1);
        QCOMPARE(withCjk.first().source, QStringLiteral("大模型"));
    }

    void parseDelimitedHandlesUtf8BomQuotesAndEmptyLines()
    {
        const QString tsv = QStringLiteral("\uFEFFart\tискусство\tgeneral\n\nAPI\tAPI\n\"a\tb\"\t\"c, d\"\t\"note \"\"1\"\"\"\n");
        const QList<GlossaryEntry> tsvEntries = Glossary::parseDelimited(tsv, QLatin1Char('\t'));
        QCOMPARE(tsvEntries.size(), 3);
        QCOMPARE(tsvEntries[0].source, QStringLiteral("art"));
        QCOMPARE(tsvEntries[0].target, QStringLiteral("искусство"));
        QCOMPARE(tsvEntries[0].note, QStringLiteral("general"));
        QCOMPARE(tsvEntries[1].source, QStringLiteral("API"));
        QCOMPARE(tsvEntries[1].target, QStringLiteral("API"));
        QVERIFY(tsvEntries[1].note.isEmpty());
        QCOMPARE(tsvEntries[2].source, QStringLiteral("a\tb"));
        QCOMPARE(tsvEntries[2].target, QStringLiteral("c, d"));
        QCOMPARE(tsvEntries[2].note, QStringLiteral("note \"1\""));

        const QString tsvOut = Glossary::toDelimited(tsvEntries, QLatin1Char('\t'));
        QCOMPARE(Glossary::parseDelimited(tsvOut, QLatin1Char('\t')), tsvEntries);

        const QString csvOut = Glossary::toDelimited(tsvEntries, QLatin1Char(','));
        QCOMPARE(Glossary::parseDelimited(csvOut, QLatin1Char(',')), tsvEntries);
    }
};

QTEST_MAIN(TestGlossary)
#include "test_glossary.moc"
