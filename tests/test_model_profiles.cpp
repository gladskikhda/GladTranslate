#include <QtTest>

#include <QDir>
#include <QFile>
#include <QRegularExpression>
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

    void builtInProfilesAndYandexTemplateAreValid()
    {
        QString error;
        const QList<ModelProfiles::Profile> builtIn = ModelProfiles::loadBuiltIn(error);
        QVERIFY2(error.isEmpty(), qPrintable(error));

        const QRegularExpression sha256Re(QStringLiteral("^[0-9a-f]{64}$"));
        const QRegularExpression revisionRe(QStringLiteral("^[0-9a-f]{40}$"));

        auto verifyPinnedHyMt3 = [&](const QString &id, bool expectDefault, int expectRank) {
            const ModelProfiles::Profile *profile = ModelProfiles::find(builtIn, id);
            QVERIFY2(profile != nullptr, qPrintable(QStringLiteral("Missing built-in profile: %1").arg(id)));
            QVERIFY(!profile->externalOnly);
            QVERIFY(profile->memory.valid);
            QVERIFY(!profile->files.repo.isEmpty());
            QVERIFY2(revisionRe.match(profile->files.revision).hasMatch(), qPrintable(profile->files.revision));
            QVERIFY(!profile->files.quants.isEmpty());
            for (const ModelProfiles::Quant &quant : profile->files.quants) {
                QVERIFY(!quant.id.isEmpty());
                QVERIFY(!quant.file.isEmpty());
                QVERIFY2(sha256Re.match(quant.sha256).hasMatch(), qPrintable(quant.sha256));
                QVERIFY(quant.sizeBytes > 0);
            }
            const ModelProfiles::TranslateRole *role = ModelProfiles::translateRole(*profile);
            QVERIFY(role != nullptr);
            QCOMPARE(role->isDefault, expectDefault);
            QCOMPARE(role->defaultRank, expectRank);
            QCOMPARE(role->wireProtocol, QStringLiteral("chat"));
            QCOMPARE(role->endpoint, QStringLiteral("/v1/chat/completions"));
            QVERIFY(role->autoDetectSource);
            QVERIFY(role->stylesSupported);
            QVERIFY(role->glossarySupported);
            QCOMPARE(role->languageCodes.size(), 102);
            for (const QString &code : role->languageCodes) {
                QVERIFY2(LanguageCatalog::find(code) != nullptr, qPrintable(QStringLiteral("Language code missing from LanguageCatalog: %1").arg(code)));
            }
        };

        verifyPinnedHyMt3(QStringLiteral("hy-mt3-7b"), true, 1);
        verifyPinnedHyMt3(QStringLiteral("hy-mt3-1.8b"), false, 2);

        const ModelProfiles::Profile *external = ModelProfiles::find(builtIn, QStringLiteral("external-universal"));
        QVERIFY(external != nullptr);
        QVERIFY(external->externalOnly);
        const ModelProfiles::TranslateRole *externalRole = ModelProfiles::translateRole(*external);
        QVERIFY(externalRole != nullptr);
        QVERIFY(externalRole->visionSupported);
        QVERIFY(!externalRole->imageUserPrompt.isEmpty());
        QVERIFY(!externalRole->imageUserPromptWithSource.isEmpty());

        auto verifyPinnedPlamo = [&](const QString &id, int expectLayers, int expectEmbd, int expectQuants) {
            const ModelProfiles::Profile *profile = ModelProfiles::find(builtIn, id);
            QVERIFY2(profile != nullptr, qPrintable(QStringLiteral("Missing built-in profile: %1").arg(id)));
            QVERIFY(!profile->externalOnly);
            QCOMPARE(profile->minBuild, QStringLiteral("b11960"));
            QVERIFY(profile->memory.valid);
            QCOMPARE(profile->memory.nLayer, expectLayers);
            QCOMPARE(profile->memory.nEmbd, expectEmbd);
            QVERIFY2(revisionRe.match(profile->files.revision).hasMatch(), qPrintable(profile->files.revision));
            QCOMPARE(profile->files.quants.size(), expectQuants);
            for (const ModelProfiles::Quant &quant : profile->files.quants) {
                QVERIFY2(sha256Re.match(quant.sha256).hasMatch(), qPrintable(quant.sha256));
                QVERIFY(quant.sizeBytes > 0);
            }
            const ModelProfiles::TranslateRole *role = ModelProfiles::translateRole(*profile);
            QVERIFY(role != nullptr);
            QVERIFY(!role->isDefault);
            QCOMPARE(role->defaultRank, 0);
            QCOMPARE(role->wireProtocol, QStringLiteral("completion"));
            QCOMPARE(role->endpoint, QStringLiteral("/v1/completions"));
            QVERIFY(!role->trimsLeadingWhitespace);
            QVERIFY(!role->visionSupported);
            QVERIFY(role->autoDetectSource);
            QCOMPARE(role->languageCodes.size(), 53);
            for (const QString &code : role->languageCodes)
                QVERIFY2(LanguageCatalog::find(code) != nullptr, qPrintable(QStringLiteral("Language code missing from LanguageCatalog: %1").arg(code)));
            QVERIFY(role->stylesSupported);
            QCOMPARE(role->styles.size(), 3);
            QCOMPARE(role->styles[1].targetLangs, QStringList{QStringLiteral("ja")});
            QCOMPARE(role->styles[2].targetLangs, QStringList{QStringLiteral("ja")});
            QVERIFY(role->glossarySupported);
            QVERIFY(role->completionPrompt.contains(QStringLiteral("{target_code}")));
            QVERIFY(role->completionPromptWithSource.contains(QStringLiteral("{source_code}")));
            bool hasStop = false;
            for (const gladtranslate::RequestParameter &param : role->request) {
                if (param.name == QLatin1String("stop"))
                    hasStop = true;
            }
            QVERIFY(hasStop);
        };

        verifyPinnedPlamo(QStringLiteral("plamo-3-translate-8b"), 32, 4096, 3);
        verifyPinnedPlamo(QStringLiteral("plamo-3-translate-2b"), 24, 2560, 4);
        verifyPinnedPlamo(QStringLiteral("plamo-3-translate-0.8b"), 16, 1536, 4);

        auto verifyPinnedIndex = [&](const QString &id, int expectLayers, int expectEmbd) {
            const ModelProfiles::Profile *profile = ModelProfiles::find(builtIn, id);
            QVERIFY2(profile != nullptr, qPrintable(QStringLiteral("Missing built-in profile: %1").arg(id)));
            QVERIFY(!profile->externalOnly);
            QCOMPARE(profile->minBuild, QStringLiteral("b8200"));
            QVERIFY(profile->memory.valid);
            QCOMPARE(profile->memory.nLayer, expectLayers);
            QCOMPARE(profile->memory.nKvLayers, expectLayers / 4);
            QCOMPARE(profile->memory.nEmbd, expectEmbd);
            QCOMPARE(profile->memory.visionTokens, 2048);
            QCOMPARE(profile->memory.visionBytesPerToken, 110600LL);
            QVERIFY2(revisionRe.match(profile->files.revision).hasMatch(), qPrintable(profile->files.revision));
            QCOMPARE(profile->files.quants.size(), 4);
            for (const ModelProfiles::Quant &quant : profile->files.quants) {
                QVERIFY2(sha256Re.match(quant.sha256).hasMatch(), qPrintable(quant.sha256));
                QVERIFY(quant.sizeBytes > 0);
            }
            QVERIFY(!profile->files.mmproj.file.isEmpty());
            QVERIFY2(sha256Re.match(profile->files.mmproj.sha256).hasMatch(), qPrintable(profile->files.mmproj.sha256));
            QVERIFY(profile->files.mmproj.sizeBytes > 0);
            const ModelProfiles::TranslateRole *role = ModelProfiles::translateRole(*profile);
            QVERIFY(role != nullptr);
            QVERIFY(!role->isDefault);
            QCOMPARE(role->defaultRank, 0);
            QCOMPARE(role->wireProtocol, QStringLiteral("chat"));
            QCOMPARE(role->endpoint, QStringLiteral("/v1/chat/completions"));
            QVERIFY(role->visionSupported);
            QVERIFY(role->autoDetectSource);
            QVERIFY(!role->languageCodes.isEmpty());
            for (const QString &code : role->languageCodes)
                QVERIFY2(LanguageCatalog::find(code) != nullptr, qPrintable(QStringLiteral("Language code missing from LanguageCatalog: %1").arg(code)));
            QVERIFY(!role->imageUserPrompt.isEmpty());
            QVERIFY(!role->imageUserPromptWithSource.isEmpty());
            bool hasJinja = false;
            bool hasReasoningZero = false;
            for (const gladllm::LaunchParameter &param : role->launch) {
                if (param.name == QLatin1String("jinja"))
                    hasJinja = true;
                if (param.name == QLatin1String("reasoning-budget") && param.value.toDouble() == 0.0)
                    hasReasoningZero = true;
            }
            QVERIFY(hasJinja);
            QVERIFY(hasReasoningZero);
        };

        verifyPinnedIndex(QStringLiteral("index-translate-9b"), 32, 4096);
        verifyPinnedIndex(QStringLiteral("index-translate-2b"), 24, 2048);

        const ModelProfiles::Profile *yandex = ModelProfiles::find(builtIn, QStringLiteral("yandex-8b-wmt26"));
        QVERIFY2(yandex != nullptr, "Missing built-in profile: yandex-8b-wmt26");
        QVERIFY(!yandex->externalOnly);
        QVERIFY(yandex->memory.valid);
        QCOMPARE(yandex->memory.nLayer, 32);
        QCOMPARE(yandex->memory.nKvLayers, 32);
        QCOMPARE(yandex->memory.nHead, 32);
        QCOMPARE(yandex->memory.nKvHead, 8);
        QCOMPARE(yandex->memory.headDim, 128);
        QCOMPARE(yandex->memory.nEmbd, 4096);
        QCOMPARE(yandex->memory.nFf, 14336);
        QCOMPARE(yandex->files.repo, QStringLiteral("gladskikh/Yandex-8B-WMT26-GGUF"));
        QVERIFY2(revisionRe.match(yandex->files.revision).hasMatch(), qPrintable(yandex->files.revision));
        QCOMPARE(yandex->provenance.publishedRevision, yandex->files.revision);
        QCOMPARE(yandex->files.quants.size(), 2);
        QCOMPARE(yandex->files.quants[0].id, QStringLiteral("q8_0"));
        QCOMPARE(yandex->files.quants[0].file, QStringLiteral("Yandex-8B-WMT26.Q8_0.gguf"));
        QCOMPARE(yandex->files.quants[1].id, QStringLiteral("q4_k_m"));
        QCOMPARE(yandex->files.quants[1].file, QStringLiteral("Yandex-8B-WMT26.Q4_K_M.gguf"));
        for (const ModelProfiles::Quant &quant : yandex->files.quants) {
            QVERIFY2(sha256Re.match(quant.sha256).hasMatch(), qPrintable(quant.sha256));
            QVERIFY(quant.sizeBytes > 0);
        }
        QVERIFY(ModelProfiles::provenanceLine(*yandex).contains(QStringLiteral("yandex/Yandex-8B-WMT26")));
        const ModelProfiles::TranslateRole *yandexRole = ModelProfiles::translateRole(*yandex);
        QVERIFY(yandexRole != nullptr);
        QVERIFY(!yandexRole->isDefault);
        QCOMPARE(yandexRole->defaultRank, 0);
        QCOMPARE(yandexRole->wireProtocol, QStringLiteral("completion"));
        QCOMPARE(yandexRole->endpoint, QStringLiteral("/v1/completions"));
        QVERIFY(!yandexRole->autoDetectSource);
        QVERIFY(!yandexRole->glossarySupported);
        QVERIFY(!yandexRole->visionSupported);
        QCOMPARE(yandexRole->languageMode, QStringLiteral("pairs"));
        QCOMPARE(ModelProfiles::sourceLanguagesFor(*yandexRole), (QStringList{QStringLiteral("en")}));
        const QStringList yandexTargets = ModelProfiles::targetLanguagesFor(*yandexRole, QStringLiteral("en"));
        QCOMPARE(yandexTargets, (QStringList{QStringLiteral("ru"), QStringLiteral("be"), QStringLiteral("kk"), QStringLiteral("hy")}));
        for (const QString &code : yandexTargets) {
            QVERIFY2(LanguageCatalog::find(code) != nullptr, qPrintable(QStringLiteral("Language code missing from LanguageCatalog: %1").arg(code)));
            QVERIFY(yandexRole->targetHeaders.contains(code));
        }
        QVERIFY(yandexRole->stylesSupported);
        QStringList styleIds;
        for (const ModelProfiles::StylePreset &preset : yandexRole->styles) {
            styleIds.append(preset.id);
            if (preset.id != QLatin1String("default")) {
                QVERIFY2(preset.prompt.endsWith(QLatin1Char('\n')) && !preset.prompt.endsWith(QLatin1String("\n\n")), qPrintable(preset.id));
            }
        }
        QCOMPARE(styleIds, (QStringList{QStringLiteral("default"), QStringLiteral("news"), QStringLiteral("social"), QStringLiteral("speech"), QStringLiteral("software")}));

        QHash<QString, double> reqDefaults;
        for (const gladtranslate::RequestParameter &param : yandexRole->request)
            reqDefaults.insert(param.name, param.value.toDouble());
        QVERIFY(reqDefaults.contains(QStringLiteral("temperature")));
        QCOMPARE(reqDefaults.value(QStringLiteral("temperature")), 0.0);
        QCOMPARE(reqDefaults.value(QStringLiteral("max_tokens")), 2048.0);
        QCOMPARE(reqDefaults.value(QStringLiteral("repeat_penalty")), 1.0);

        QCOMPARE(ModelProfiles::defaultIdForRole(builtIn), QStringLiteral("hy-mt3-7b"));

        const QString templatePath = QStringLiteral(GLADTRANSLATE_SOURCE_DIR "/docs/profiles/yandex-8b-wmt26.template.json");
        QFile templateFile(templatePath);
        QVERIFY2(templateFile.open(QIODevice::ReadOnly), qPrintable(templatePath));
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        QVERIFY(writeFile(tempDir.filePath(QStringLiteral("yandex-8b-wmt26.json")), templateFile.readAll()));
        QString templateError;
        const QList<ModelProfiles::Profile> templates = ModelProfiles::loadFrom(tempDir.path(), templateError);
        QVERIFY2(templateError.isEmpty(), qPrintable(templateError));
        QCOMPARE(templates.size(), 1);
        QCOMPARE(templates.first().id, QStringLiteral("yandex-8b-wmt26"));
    }

    void loadInstanceMergesUserProfilesAndResets()
    {
        QTemporaryDir userDir;
        QVERIFY(userDir.isValid());
        QVERIFY(writeFile(userDir.filePath(QStringLiteral("broken.json")), "{ not valid json"));
        QByteArray customJson = completionPairsProfileJson();
        customJson.replace("yandex-8b-wmt26", "custom-user-model");
        QVERIFY(writeFile(userDir.filePath(QStringLiteral("custom-user-model.json")), customJson));

        QStringList warnings;
        const QList<ModelProfiles::Profile> merged = ModelProfiles::loadInstance(userDir.path(), &warnings);
        QVERIFY2(!warnings.isEmpty(), "Expected a warning for corrupt user profile");
        QVERIFY(ModelProfiles::find(merged, QStringLiteral("hy-mt3-7b")) != nullptr);
        QVERIFY(ModelProfiles::find(merged, QStringLiteral("external-universal")) != nullptr);
        QVERIFY(ModelProfiles::find(ModelProfiles::instance(), QStringLiteral("custom-user-model")) != nullptr);
        QVERIFY(ModelProfiles::translateRole(QStringLiteral("custom-user-model")) != nullptr);

        QCOMPARE(ModelProfiles::defaultExternalIdForRole(merged), QStringLiteral("external-universal"));
        QCOMPARE(ModelProfiles::defaultIdForRole(merged), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(ModelProfiles::resolveForMode(merged, QStringLiteral("hy-mt3-7b"), false)->id, QStringLiteral("external-universal"));
        QCOMPARE(ModelProfiles::resolveForMode(merged, QStringLiteral("external-universal"), true)->id, QStringLiteral("hy-mt3-7b"));

        ModelProfiles::resetInstance();
        QVERIFY(ModelProfiles::find(ModelProfiles::instance(), QStringLiteral("custom-user-model")) == nullptr);
        QVERIFY(ModelProfiles::find(ModelProfiles::instance(), QStringLiteral("hy-mt3-7b")) != nullptr);
        QVERIFY(ModelProfiles::find(ModelProfiles::instance(), QStringLiteral("external-universal")) != nullptr);
    }

    void rejectsInvalidWireProtocolAndRelativeEndpoint()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        QByteArray badProto = chatListProfileJson();
        badProto.replace("\"wireProtocol\": \"chat\"", "\"wireProtocol\": \"completions\"");
        QVERIFY(writeFile(dir.filePath(QStringLiteral("bad_proto.json")), badProto));

        QString error;
        QVERIFY(ModelProfiles::loadFrom(dir.path(), error).isEmpty());
        QVERIFY(!error.isEmpty());

        QFile::remove(dir.filePath(QStringLiteral("bad_proto.json")));
        QByteArray badEndpoint = chatListProfileJson();
        badEndpoint.replace("\"/v1/chat/completions\"", "\"v1/chat/completions\"");
        QVERIFY(writeFile(dir.filePath(QStringLiteral("bad_ep.json")), badEndpoint));

        error.clear();
        QVERIFY(ModelProfiles::loadFrom(dir.path(), error).isEmpty());
        QVERIFY(!error.isEmpty());
    }

    void parsesStyleTargetLangsImagePromptsAndWhitespaceFlag()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QByteArray pfmlJson = R"({
  "schemaVersion": 1,
  "id": "pfml-test",
  "title": "PFML Test",
  "roles": {
    "translate": {
      "alias": "pfml-test",
      "wireProtocol": "completion",
      "endpoint": "/v1/completions",
      "trimsLeadingWhitespace": false,
      "languages": {
        "autoDetectSource": true,
        "mode": "list",
        "codes": ["en", "ja", "zh-Hans"]
      },
      "styles": {
        "supported": true,
        "presets": [
          { "id": "default", "titleEn": "Standard", "titleRu": "Стандартный", "prompt": "" },
          { "id": "polite", "titleEn": "Polite", "titleRu": "Вежливый", "targetLangs": ["ja"], "prompt": "<|plamo:key|>form<|plamo:val|>polite" }
        ]
      },
      "prompts": {
        "completion": "AUTO {target_code} {style_block} {source_text}",
        "completionWithSource": "SRC {source_code}->{target_code} {style_block} {source_text}"
      }
    }
  }
})";
        QVERIFY(writeFile(dir.filePath(QStringLiteral("pfml-test.json")), pfmlJson));
        QVERIFY(writeFile(dir.filePath(QStringLiteral("chat-test.json")), chatListProfileJson()));
        QVERIFY(writeFile(dir.filePath(QStringLiteral("comp-default-test.json")), completionPairsProfileJson()));

        QString error;
        const QList<ModelProfiles::Profile> profiles = ModelProfiles::loadFrom(dir.path(), error);
        QVERIFY2(error.isEmpty(), qPrintable(error));

        const ModelProfiles::TranslateRole *pfml = ModelProfiles::translateRole(*ModelProfiles::find(profiles, QStringLiteral("pfml-test")));
        QVERIFY(pfml != nullptr);
        QCOMPARE(pfml->trimsLeadingWhitespace, false);
        QCOMPARE(pfml->completionPromptWithSource, QStringLiteral("SRC {source_code}->{target_code} {style_block} {source_text}"));
        QCOMPARE(pfml->styles.size(), 2);
        QCOMPARE(pfml->styles[1].targetLangs, QStringList{QStringLiteral("ja")});
        QVERIFY(ModelProfiles::styleAppliesToTarget(pfml->styles[0], QStringLiteral("en")));
        QVERIFY(ModelProfiles::styleAppliesToTarget(pfml->styles[1], QStringLiteral("ja")));
        QVERIFY(ModelProfiles::styleAppliesToTarget(pfml->styles[1], QStringLiteral("JA")));
        QVERIFY(!ModelProfiles::styleAppliesToTarget(pfml->styles[1], QStringLiteral("en")));

        const ModelProfiles::TranslateRole *chatRole = ModelProfiles::translateRole(*ModelProfiles::find(profiles, QStringLiteral("hy-mt3-7b")));
        QVERIFY(chatRole != nullptr);
        QCOMPARE(chatRole->trimsLeadingWhitespace, false);

        const ModelProfiles::TranslateRole *compDefault = ModelProfiles::translateRole(*ModelProfiles::find(profiles, QStringLiteral("yandex-8b-wmt26")));
        QVERIFY(compDefault != nullptr);
        QCOMPARE(compDefault->trimsLeadingWhitespace, true);

        QByteArray visionJson = chatListProfileJson();
        visionJson.replace("\"userWithSource\": \"{glossary_block}{style_block}Translate from {source_lang} into {target_lang}:\\n{source_text}\"",
                           "\"userWithSource\": \"{glossary_block}{style_block}Translate from {source_lang} into {target_lang}:\\n{source_text}\","
                           "\n        \"imageUser\": \"IMG {target_lang}\","
                           "\n        \"imageUserWithSource\": \"IMG {source_lang}->{target_lang}\"");
        QTemporaryDir visionDir;
        QVERIFY(visionDir.isValid());
        QVERIFY(writeFile(visionDir.filePath(QStringLiteral("vision.json")), visionJson));
        const QList<ModelProfiles::Profile> visionProfiles = ModelProfiles::loadFrom(visionDir.path(), error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        const ModelProfiles::TranslateRole *visionRole = ModelProfiles::translateRole(visionProfiles.first());
        QVERIFY(visionRole != nullptr);
        QCOMPARE(visionRole->imageUserPrompt, QStringLiteral("IMG {target_lang}"));
        QCOMPARE(visionRole->imageUserPromptWithSource, QStringLiteral("IMG {source_lang}->{target_lang}"));
    }
};

QTEST_MAIN(TestModelProfiles)
#include "test_model_profiles.moc"
