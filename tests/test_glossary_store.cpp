#include <QFile>
#include <QSignalSpy>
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

    void importGlossaryFileCreatesAndRoundTripsJsonTsvCsv()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        GlossaryStore store(dir.filePath(QStringLiteral("store")));

        const QString tsvPath = dir.filePath(QStringLiteral("legal_terms.tsv"));
        {
            QFile f(tsvPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("agreement\tдоговор\tcontract\nliability\tответственность\n");
            f.close();
        }
        const QString tsvId = store.importGlossaryFile(QUrl::fromLocalFile(tsvPath));
        QVERIFY(!tsvId.isEmpty());
        QVERIFY(store.lastError().isEmpty());
        QCOMPARE(store.findById(tsvId)->name, QStringLiteral("legal_terms"));
        QCOMPARE(store.findById(tsvId)->entries.size(), 2);
        QCOMPARE(store.findById(tsvId)->entries.at(0).note, QStringLiteral("contract"));

        const QString semiCsvPath = dir.filePath(QStringLiteral("excel_ru.csv"));
        {
            QFile f(semiCsvPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("cloud;облако;infra\ntoken;токен\n");
            f.close();
        }
        const QString semiId = store.importGlossaryFile(QUrl::fromLocalFile(semiCsvPath));
        QVERIFY(!semiId.isEmpty());
        QCOMPARE(store.findById(semiId)->name, QStringLiteral("excel_ru"));
        QCOMPARE(store.findById(semiId)->entries.size(), 2);
        QCOMPARE(store.findById(semiId)->entries.at(0).target, QStringLiteral("облако"));
        QCOMPARE(store.findById(semiId)->entries.at(0).note, QStringLiteral("infra"));

        const QString jsonPath = dir.filePath(QStringLiteral("legal_export.json"));
        QVERIFY(store.exportFile(tsvId, QUrl::fromLocalFile(jsonPath)));
        const QString jsonId = store.importGlossaryFile(QUrl::fromLocalFile(jsonPath));
        QVERIFY(!jsonId.isEmpty());
        QCOMPARE(store.findById(jsonId)->name, QStringLiteral("legal_terms (2)"));
        QCOMPARE(store.findById(jsonId)->entries, store.findById(tsvId)->entries);

        const int countBeforeErrors = store.listModel()->rowCount();

        const QString emptyPath = dir.filePath(QStringLiteral("empty.tsv"));
        {
            QFile f(emptyPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("   \n\n");
            f.close();
        }
        QVERIFY(store.importGlossaryFile(QUrl::fromLocalFile(emptyPath)).isEmpty());
        QVERIFY(!store.lastError().isEmpty());
        QCOMPARE(store.listModel()->rowCount(), countBeforeErrors);

        const QString badJsonPath = dir.filePath(QStringLiteral("bad.json"));
        {
            QFile f(badJsonPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("{invalid");
            f.close();
        }
        QVERIFY(store.importGlossaryFile(QUrl::fromLocalFile(badJsonPath)).isEmpty());
        QVERIFY(!store.lastError().isEmpty());
        QCOMPARE(store.listModel()->rowCount(), countBeforeErrors);

        QVERIFY(!store.exportFile(tsvId, QUrl::fromLocalFile(dir.filePath(QStringLiteral("missing_dir/out.json")))));
        QVERIFY(!store.lastError().isEmpty());
    }

    void rejectsTraversalIdsSchemaVersionAndEmptyImportWithoutResettingModel()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString storeDir = dir.filePath(QStringLiteral("glossaries"));
        QVERIFY(QDir().mkpath(storeDir));
        const QString outsidePath = dir.filePath(QStringLiteral("victim.json"));
        {
            QFile victim(outsidePath);
            QVERIFY(victim.open(QIODevice::WriteOnly | QIODevice::Truncate));
            victim.write("{\"keep\":true}");
        }
        {
            QFile evil(storeDir + QStringLiteral("/safe_name.json"));
            QVERIFY(evil.open(QIODevice::WriteOnly | QIODevice::Truncate));
            evil.write(R"({"schemaVersion":1,"id":"../victim","name":"Evil","entries":[{"source":"a","target":"b"}]})");
        }
        {
            QFile future(storeDir + QStringLiteral("/future.json"));
            QVERIFY(future.open(QIODevice::WriteOnly | QIODevice::Truncate));
            future.write(R"({"schemaVersion":99,"id":"future","name":"Future","entries":[{"source":"a","target":"b"}]})");
        }

        GlossaryStore store(storeDir);
        QCOMPARE(store.listModel()->rowCount(), 1);
        QVERIFY(store.findById(QStringLiteral("safe_name")).has_value());
        QVERIFY(!store.findById(QStringLiteral("../victim")).has_value());
        QVERIFY(!store.findById(QStringLiteral("future")).has_value());

        QVERIFY(store.deleteGlossary(QStringLiteral("safe_name")));
        QVERIFY(QFile::exists(outsidePath));

        const QString id = store.createGlossary(QStringLiteral("KeepMe"));
        QVERIFY(store.updateEntries(id, {{QStringLiteral("foo"), QStringLiteral("bar"), QString()}}));

        QSignalSpy resetSpy(store.listModel(), &QAbstractItemModel::modelReset);
        QSignalSpy dataSpy(store.listModel(), &QAbstractItemModel::dataChanged);
        QVERIFY(store.renameGlossary(id, QStringLiteral("Renamed")));
        QCOMPARE(resetSpy.count(), 0);
        QCOMPARE(dataSpy.count(), 1);

        const QString emptyTsv = dir.filePath(QStringLiteral("empty.tsv"));
        {
            QFile f(emptyTsv);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("\n  \n");
        }
        QVERIFY(!store.importFile(id, QUrl::fromLocalFile(emptyTsv)));
        QCOMPARE(store.findById(id)->entries.size(), 1);
    }
};

QTEST_MAIN(TestGlossaryStore)
#include "test_glossary_store.moc"
