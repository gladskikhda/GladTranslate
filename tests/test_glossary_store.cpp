#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <QUrl>

#include "config/GlossaryListModel.h"
#include "config/GlossaryStore.h"

using gladtranslate::Glossary;
using gladtranslate::GlossaryEntry;
using gladtranslate::GlossaryStore;

class TestGlossaryStore : public QObject
{
    Q_OBJECT

private slots:
    void crudAndReloadFromDisk()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        QString id;
        {
            GlossaryStore store(dir.path());
            id = store.createGlossary(QStringLiteral("Medical"));
            QVERIFY(!id.isEmpty());
            QCOMPARE(store.listModel()->rowCount(), 1);
            QCOMPARE(store.listModel()->rowOfId(id), 0);

            const QList<GlossaryEntry> entries = {
                {QStringLiteral("heart rate"), QStringLiteral("частота сердечных сокращений"), QStringLiteral("clinical")},
                {QStringLiteral("API"), QStringLiteral("API"), QString()},
            };
            QVERIFY(store.updateEntries(id, entries));
            QVERIFY(QFile::exists(dir.filePath(id + QStringLiteral(".json"))));
        }

        {
            GlossaryStore reloaded(dir.path());
            QCOMPARE(reloaded.listModel()->rowCount(), 1);
            const auto found = reloaded.findById(id);
            QVERIFY(found.has_value());
            QCOMPARE(found->name, QStringLiteral("Medical"));
            QCOMPARE(found->entries.size(), 2);
            QCOMPARE(found->entries.at(0).source, QStringLiteral("heart rate"));
            QCOMPARE(found->entries.at(0).target, QStringLiteral("частота сердечных сокращений"));
            QCOMPARE(found->entries.at(0).note, QStringLiteral("clinical"));

            QVERIFY(reloaded.renameGlossary(id, QStringLiteral("Clinical")));
            QCOMPARE(reloaded.findById(id)->name, QStringLiteral("Clinical"));
            QCOMPARE(reloaded.listModel()->data(reloaded.listModel()->index(0), gladtranslate::GlossaryListModel::NameRole).toString(), QStringLiteral("Clinical"));

            QVERIFY(reloaded.deleteGlossary(id));
            QVERIFY(!reloaded.findById(id).has_value());
            QCOMPARE(reloaded.listModel()->rowCount(), 0);
            QVERIFY(!QFile::exists(dir.filePath(id + QStringLiteral(".json"))));
        }
    }

    void importExportTsvAndCsv()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        GlossaryStore store(dir.path());
        const QString id = store.createGlossary(QStringLiteral("Terms"));
        const QList<GlossaryEntry> entries = {
            {QStringLiteral("cloud, public"), QStringLiteral("публичное облако"), QStringLiteral("infra")},
            {QStringLiteral("token"), QStringLiteral("токен"), QString()},
        };
        QVERIFY(store.updateEntries(id, entries));

        const QString tsvPath = dir.filePath(QStringLiteral("export.tsv"));
        const QString csvPath = dir.filePath(QStringLiteral("export.csv"));
        QVERIFY(store.exportFile(id, QUrl::fromLocalFile(tsvPath)));
        QVERIFY(store.exportFile(id, QUrl::fromLocalFile(csvPath)));

        const QString tsvId = store.createGlossary(QStringLiteral("FromTSV"));
        QVERIFY(store.importFile(tsvId, QUrl::fromLocalFile(tsvPath)));
        QCOMPARE(store.findById(tsvId)->entries, entries);

        const QString csvId = store.createGlossary(QStringLiteral("FromCSV"));
        QVERIFY(store.importFile(csvId, QUrl::fromLocalFile(csvPath)));
        QCOMPARE(store.findById(csvId)->entries, entries);
    }
};

QTEST_MAIN(TestGlossaryStore)
#include "test_glossary_store.moc"
