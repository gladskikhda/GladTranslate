#include <QtTest>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "core/LanguageCatalog.h"
#include "core/ModelProfiles.h"

using gladtranslate::LanguageCatalog;
using gladtranslate::ModelProfiles;

class TestModelProfiles : public QObject
{
    Q_OBJECT

private:
    static bool writeFile(const QString &path, const QByteArray &content)
    {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        return file.write(content) == content.size();
    }

    static QByteArray chatListProfileJson()
    {
        return R"({
  "schemaVersion": 1,
  "id": "hy-mt3-7b",
  "title": "Hy-MT3-7B",
  "minBuild": "b5000",
  "license": "Apache-2.0",
  "files": {
    "repo": "tencent/Hy-MT3-7B-GGUF",
    "revision": "abc123",
    "quants": [
      { "id": "q4_k_m", "file": "Hy-MT3-7B-Q4_K_M.gguf", "sha256": "deadbeef", "sizeBytes": 4500000000 }
    ]
  },
  "memory": {
    "nLayer": 32,
    "nKvLayers": 32,
    "nHead": 32,
    "nKvHead": 8,
    "headDim": 128,
    "nEmbd": 4096,
    "nFf": 14336
  },
  "roles": {
    "translate": {
      "alias": "gladtranslate-translate",
      "default": true,
      "defaultRank": 1,
      "wireProtocol": "chat",
      "endpoint": "/v1/chat/completions",
      "maxOutput": 4096,
      "maxContextTokens": 8192,
      "vision": { "supported": false },
      "languages": {
        "autoDetectSource": true,
        "mode": "list",
        "codes": ["en", "ru", "zh", "de"]
      },
      "styles": {
        "supported": true,
        "presets": [
          { "id": "default", "titleEn": "Standard", "titleRu": "Стандартный", "prompt": "" },
          { "id": "formal", "titleEn": "Formal", "titleRu": "Формальный", "prompt": "Use formal tone." }
        ]
      },
      "glossary": {
        "supported": true,
        "header": "Refer to:\n",
        "entryTemplate": "{source} -> {target}",
        "separator": "\n",
        "footer": "\n\n"
      },
      "prompts": {
        "system": "",
        "user": "{glossary_block}{style_block}Translate into {target_lang}:\n{source_text}",
        "userWithSource": "{glossary_block}{style_block}Translate from {source_lang} into {target_lang}:\n{source_text}"
      },
      "launch": [
        { "order": 1, "name": "ctx-size", "value": 8192 }
      ],
      "request": [
        { "order": 1, "name": "temperature", "value": 0.7 }
      ]
    }
  }
})";
    }

    static QByteArray completionPairsProfileJson()
    {
        return R"({
  "schemaVersion": 1,
  "id": "yandex-8b-wmt26",
  "title": "Yandex-8B-WMT26",
  "provenance": {
    "source": { "repo": "yandex/Yandex-8B-WMT26", "license": "YandexGPT-5-Lite-8B License" },
    "converter": { "tool": "llama.cpp", "ref": "scripts/convert-hf-gguf.py" },
    "published": { "repo": "gladskikh/Yandex-8B-WMT26-GGUF" }
  },
  "roles": {
    "translate": {
      "alias": "gladtranslate-translate",
      "default": false,
      "defaultRank": 0,
      "wireProtocol": "completion",
      "endpoint": "/v1/completions",
      "maxOutput": 2048,
      "maxContextTokens": 4096,
      "languages": {
        "autoDetectSource": false,
        "mode": "pairs",
        "pairs": [["en", "ru"], ["en", "be"]],
        "targetHeaders": {
          "ru": "Текст для перевода на русский:",
          "be": "Текст для перевода на белорусский:"
        }
      },
      "styles": {
        "supported": true,
        "presets": [
          { "id": "default", "titleEn": "Default", "titleRu": "Обычный", "prompt": "" },
          { "id": "news", "titleEn": "News", "titleRu": "Новости", "prompt": "Стиль новостей." }
        ]
      },
      "glossary": { "supported": false },
      "prompts": {
        "completion": "{style_block}{target_header}\n{source_text}"
      },
      "request": [
        { "order": 1, "name": "temperature", "value": 0.0 }
      ]
    }
  }
})";
    }

private slots:
    void loadsChatListAndCompletionPairsProfiles()
    {
        QTemporaryDir builtIn;
        QVERIFY(builtIn.isValid());
        QVERIFY(writeFile(builtIn.filePath(QStringLiteral("hy-mt3-7b.json")), chatListProfileJson()));
        QVERIFY(writeFile(builtIn.filePath(QStringLiteral("yandex-8b-wmt26.json")), completionPairsProfileJson()));

        QStringList warnings;
        const QList<ModelProfiles::Profile> profiles = ModelProfiles::loadMerged(builtIn.path(), QString(), warnings);
        QVERIFY(warnings.isEmpty());
        QCOMPARE(profiles.size(), 2);

        const ModelProfiles::Profile *hy = ModelProfiles::find(profiles, QStringLiteral("hy-mt3-7b"));
        QVERIFY(hy != nullptr);
        QVERIFY(hy->memory.valid);
        const ModelProfiles::TranslateRole *hyRole = ModelProfiles::translateRole(*hy);
        QVERIFY(hyRole != nullptr);
        QVERIFY(hyRole->isDefault);
        QCOMPARE(hyRole->defaultRank, 1);
        QCOMPARE(hyRole->wireProtocol, QStringLiteral("chat"));
        QCOMPARE(hyRole->languageMode, QStringLiteral("list"));
        QVERIFY(hyRole->autoDetectSource);
        QVERIFY(hyRole->stylesSupported);
        QCOMPARE(hyRole->styles.size(), 2);
        QVERIFY(hyRole->glossarySupported);
        QCOMPARE(hyRole->glossaryEntryTemplate, QStringLiteral("{source} -> {target}"));
        QVERIFY(ModelProfiles::canSwap(*hyRole, QStringLiteral("en"), QStringLiteral("ru")));
        QCOMPARE(ModelProfiles::sourceLanguagesFor(*hyRole), (QStringList{QStringLiteral("en"), QStringLiteral("ru"), QStringLiteral("zh"), QStringLiteral("de")}));
        QCOMPARE(ModelProfiles::targetLanguagesFor(*hyRole, QStringLiteral("en")), (QStringList{QStringLiteral("en"), QStringLiteral("ru"), QStringLiteral("zh"), QStringLiteral("de")}));

        const ModelProfiles::Profile *yandex = ModelProfiles::find(profiles, QStringLiteral("yandex-8b-wmt26"));
        QVERIFY(yandex != nullptr);
        QVERIFY(ModelProfiles::provenanceLine(*yandex).contains(QStringLiteral("yandex/Yandex-8B-WMT26")));
        const ModelProfiles::TranslateRole *yandexRole = ModelProfiles::translateRole(*yandex);
        QVERIFY(yandexRole != nullptr);
        QCOMPARE(yandexRole->wireProtocol, QStringLiteral("completion"));
        QCOMPARE(yandexRole->languageMode, QStringLiteral("pairs"));
        QVERIFY(!yandexRole->autoDetectSource);
        QVERIFY(!yandexRole->glossarySupported);
        QCOMPARE(ModelProfiles::sourceLanguagesFor(*yandexRole), (QStringList{QStringLiteral("en")}));
        QCOMPARE(ModelProfiles::targetLanguagesFor(*yandexRole, QStringLiteral("en")), (QStringList{QStringLiteral("ru"), QStringLiteral("be")}));
        QVERIFY(!ModelProfiles::canSwap(*yandexRole, QStringLiteral("en"), QStringLiteral("ru")));
        QCOMPARE(yandexRole->targetHeaders.value(QStringLiteral("ru")), QStringLiteral("Текст для перевода на русский:"));
        QCOMPARE(yandexRole->completionPrompt, QStringLiteral("{style_block}{target_header}\n{source_text}"));

        QCOMPARE(LanguageCatalog::englishNameFor(QStringLiteral("be")), QStringLiteral("Belarusian"));
        QCOMPARE(LanguageCatalog::nameFor(QStringLiteral("ru"), QStringLiteral("ru")), QStringLiteral("Русский"));
        QCOMPARE(LanguageCatalog::englishNameFor(QStringLiteral("xx-unknown")), QStringLiteral("xx-unknown"));
    }

    void corruptUserProfileDoesNotBreakBuiltIn()
    {
        QTemporaryDir builtIn;
        QTemporaryDir userDir;
        QVERIFY(builtIn.isValid());
        QVERIFY(userDir.isValid());
        QVERIFY(writeFile(builtIn.filePath(QStringLiteral("hy-mt3-7b.json")), chatListProfileJson()));
        QVERIFY(writeFile(userDir.filePath(QStringLiteral("broken.json")), "{ not valid json"));

        QByteArray overrideJson = chatListProfileJson();
        overrideJson.replace("\"Hy-MT3-7B\"", "\"Hy-MT3-7B Custom\"");
        QVERIFY(writeFile(userDir.filePath(QStringLiteral("hy-mt3-7b.json")), overrideJson));

        QStringList warnings;
        const QList<ModelProfiles::Profile> profiles = ModelProfiles::loadMerged(builtIn.path(), userDir.path(), warnings);
        QVERIFY2(!warnings.isEmpty(), "Expected a warning for corrupt user profile");
        QCOMPARE(profiles.size(), 1);
        const ModelProfiles::Profile *hy = ModelProfiles::find(profiles, QStringLiteral("hy-mt3-7b"));
        QVERIFY(hy != nullptr);
        QCOMPARE(hy->title, QStringLiteral("Hy-MT3-7B Custom"));
    }
};

QTEST_MAIN(TestModelProfiles)
#include "test_model_profiles.moc"
