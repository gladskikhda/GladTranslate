#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QProcess>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <QUrl>

#include "app/AppController.h"
#include "app/UiController.h"
#include "config/GlossaryStore.h"
#include "config/RequestProfileStore.h"
#include "config/SettingsStore.h"
#include "core/ModelProfiles.h"
#include "runtime/RuntimeHost.h"
#include "testsettings.h"

using namespace gladtranslate;

namespace {

ModelProfiles::Profile makeWideProfile(int maxOutput = 0)
{
    ModelProfiles::Profile profile;
    profile.id = QStringLiteral("hy-mt3-7b");
    profile.title = QStringLiteral("HY-MT3 7B");
    profile.isDefault = true;
    profile.files.repo = QStringLiteral("org/hy-mt3-7b");
    profile.files.revision = QStringLiteral("main");
    ModelProfiles::Quant quant;
    quant.id = QStringLiteral("Q4_K_M");
    quant.file = QStringLiteral("hy-mt3-7b-Q4_K_M.gguf");
    quant.sizeBytes = 1024;
    profile.files.quants.append(quant);

    ModelProfiles::TranslateRole role;
    role.alias = profile.id;
    role.isDefault = true;
    role.defaultRank = 1;
    role.wireProtocol = QStringLiteral("chat");
    role.endpoint = QStringLiteral("/v1/chat/completions");
    role.maxOutput = maxOutput;
    role.autoDetectSource = true;
    role.languageMode = QStringLiteral("list");
    role.languageCodes = {QStringLiteral("en"), QStringLiteral("ru"), QStringLiteral("de"), QStringLiteral("fr")};
    role.stylesSupported = true;
    role.styles = {
        {QStringLiteral("default"), QStringLiteral("Default"), QStringLiteral("По умолчанию"), QString(), {}},
        {QStringLiteral("formal"), QStringLiteral("Formal"), QStringLiteral("Официальный"), QStringLiteral("Use formal tone."), {}},
    };
    role.glossarySupported = true;
    role.glossaryHeader = QStringLiteral("Glossary:");
    role.glossaryEntryTemplate = QStringLiteral("{source} -> {target}");
    role.glossarySeparator = QStringLiteral("\n");
    role.systemPrompt = QStringLiteral("Translate {source_lang} to {target_lang}.");
    role.userPrompt = QStringLiteral("{source_text}");
    role.userPromptWithSource = QStringLiteral("{source_text}");
    profile.roles.insert(QStringLiteral("translate"), role);
    return profile;
}

ModelProfiles::Profile makeNarrowProfile()
{
    ModelProfiles::Profile profile;
    profile.id = QStringLiteral("yandex-8b-wmt26");
    profile.title = QStringLiteral("Yandex 8B WMT26");
    profile.files.repo = QStringLiteral("org/yandex-8b-wmt26");
    profile.files.revision = QStringLiteral("main");
    ModelProfiles::Quant quant;
    quant.id = QStringLiteral("Q4_K_M");
    quant.file = QStringLiteral("yandex-8b-wmt26-Q4_K_M.gguf");
    quant.sizeBytes = 1024;
    profile.files.quants.append(quant);

    ModelProfiles::TranslateRole role;
    role.alias = profile.id;
    role.wireProtocol = QStringLiteral("chat");
    role.endpoint = QStringLiteral("/v1/chat/completions");
    role.autoDetectSource = false;
    role.languageMode = QStringLiteral("pairs");
    role.languagePairs = {
        {QStringLiteral("en"), QStringLiteral("ru")},
        {QStringLiteral("en"), QStringLiteral("be")},
        {QStringLiteral("en"), QStringLiteral("kk")},
        {QStringLiteral("en"), QStringLiteral("hy")},
    };
    role.stylesSupported = false;
    role.glossarySupported = false;
    role.systemPrompt = QStringLiteral("Translate {source_lang} to {target_lang}.");
    role.userPrompt = QStringLiteral("{source_text}");
    role.userPromptWithSource = QStringLiteral("{source_text}");
    profile.roles.insert(QStringLiteral("translate"), role);
    return profile;
}

ModelProfiles::Profile makeExternalProfile()
{
    ModelProfiles::Profile profile;
    profile.id = QStringLiteral("external-universal");
    profile.title = QStringLiteral("External OpenAI-compatible");
    profile.externalOnly = true;

    ModelProfiles::TranslateRole role;
    role.alias = profile.id;
    role.defaultRank = 100;
    role.wireProtocol = QStringLiteral("chat");
    role.endpoint = QStringLiteral("/v1/chat/completions");
    role.visionSupported = true;
    role.autoDetectSource = true;
    role.languageMode = QStringLiteral("list");
    role.languageCodes = {QStringLiteral("en"), QStringLiteral("ru"), QStringLiteral("es")};
    role.stylesSupported = true;
    role.styles = {
        {QStringLiteral("neutral"), QStringLiteral("Neutral"), QStringLiteral("Нейтральный"), QString(), {}},
    };
    role.glossarySupported = true;
    role.glossaryHeader = QStringLiteral("Glossary:");
    role.glossaryEntryTemplate = QStringLiteral("{source} -> {target}");
    role.glossarySeparator = QStringLiteral("\n");
    role.systemPrompt = QStringLiteral("Translate.");
    role.userPrompt = QStringLiteral("{source_text}");
    role.userPromptWithSource = QStringLiteral("{source_text}");
    role.imageUserPrompt = QStringLiteral("Translate image to {target_lang}.");
    role.imageUserPromptWithSource = QStringLiteral("Translate {source_lang} image to {target_lang}.");

    RequestParameter temp;
    temp.name = QStringLiteral("temperature");
    temp.order = 1;
    temp.kind = RequestValueKind::Number;
    temp.value = 0.2;
    role.request.append(temp);

    profile.roles.insert(QStringLiteral("translate"), role);
    return profile;
}

class MockServerGuard
{
public:
    ~MockServerGuard()
    {
        if (m_process.state() != QProcess::NotRunning) {
            m_process.terminate();
            if (!m_process.waitForFinished(2000)) {
                m_process.kill();
                m_process.waitForFinished(2000);
            }
        }
    }

    QString start(const QStringList &extraArgs = {})
    {
        m_process.setProgram(QString::fromUtf8(GLADTRANSLATE_MOCK_SERVER));
        m_process.setArguments(extraArgs);
        m_process.start();
        if (!m_process.waitForStarted(5000))
            return {};

        QByteArray stderrBuf;
        QElapsedTimer timer;
        timer.start();
        static const QRegularExpression kListenRe(QStringLiteral(R"(listening on (http://127\.0\.0\.1:\d+))"));
        while (timer.elapsed() < 5000) {
            m_process.waitForReadyRead(100);
            stderrBuf += m_process.readAllStandardError();
            const QRegularExpressionMatch match = kListenRe.match(QString::fromUtf8(stderrBuf));
            if (match.hasMatch())
                return match.captured(1);
        }
        return {};
    }

private:
    QProcess m_process;
};

}  // namespace

class TestAppController : public QObject
{
    Q_OBJECT

private:
    TestSettingsIsolation m_settingsIsolation;

private slots:
    void init() { m_settingsIsolation.clearSecrets(); }

    void cleanupTestCase() { m_settingsIsolation.clearSecrets(); }

    void doesNotAutoTranslateOnSourceChangeOrFileOpen()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString mdPath = dir.filePath(QStringLiteral("note.md"));
        QFile mdFile(mdPath);
        QVERIFY(mdFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        mdFile.write("# Hello\n\nWorld");
        mdFile.close();

        const QString pdfPath = dir.filePath(QStringLiteral("scan.pdf"));
        QFile pdfFile(pdfPath);
        QVERIFY(pdfFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        pdfFile.write("%PDF-1.4");
        pdfFile.close();

        SettingsStore settings;
        const QList<ModelProfiles::Profile> profiles = {makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        controller.setSourceText(QStringLiteral("Initial text"));
        QCOMPARE(controller.sourceText(), QStringLiteral("Initial text"));
        QCOMPARE(controller.busy(), false);
        QVERIFY(controller.targetText().isEmpty());

        controller.openFile(QUrl::fromLocalFile(mdPath));
        QCOMPARE(controller.sourceText(), QStringLiteral("# Hello\n\nWorld"));
        QCOMPARE(controller.sourceFileName(), QStringLiteral("note.md"));
        QCOMPARE(controller.busy(), false);
        QVERIFY(controller.targetText().isEmpty());
        QVERIFY(controller.errorMessage().isEmpty());

        controller.openFile(QUrl::fromLocalFile(pdfPath));
        QVERIFY(!controller.errorMessage().isEmpty());
        QCOMPARE(controller.sourceText(), QStringLiteral("# Hello\n\nWorld"));
        QCOMPARE(controller.sourceFileName(), QStringLiteral("note.md"));
        QCOMPARE(controller.busy(), false);
    }

    void switchModelCoercesUnsupportedPairAndOptions()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        settings.setModelId(QStringLiteral("hy-mt3-7b"));
        settings.setSourceLang(QStringLiteral("auto"));
        settings.setTargetLang(QStringLiteral("de"));
        settings.setStyleId(QStringLiteral("formal"));
        settings.setGlossaryId(QStringLiteral("g1"));

        const QList<ModelProfiles::Profile> profiles = {makeWideProfile(), makeNarrowProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QCOMPARE(controller.activeModelId(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(controller.sourceLang(), QStringLiteral("auto"));
        QCOMPARE(controller.targetLang(), QStringLiteral("de"));
        QCOMPARE(controller.styleId(), QStringLiteral("formal"));
        QCOMPARE(controller.glossarySupported(), true);
        QCOMPARE(controller.glossaryId(), QStringLiteral("g1"));
        QCOMPARE(controller.canSwapLanguages(), false);

        controller.setTargetLang(QStringLiteral("ru"));
        controller.setSourceLang(QStringLiteral("ru"));
        QCOMPARE(controller.sourceLang(), QStringLiteral("ru"));
        QVERIFY(controller.targetLang() != QStringLiteral("ru"));
        QCOMPARE(controller.targetLang(), QStringLiteral("en"));

        settings.setModelId(QStringLiteral("yandex-8b-wmt26"));

        QCOMPARE(controller.activeModelId(), QStringLiteral("yandex-8b-wmt26"));
        QCOMPARE(controller.sourceLang(), QStringLiteral("en"));
        QCOMPARE(controller.targetLang(), QStringLiteral("ru"));
        QCOMPARE(controller.styleId(), QStringLiteral("default"));
        QCOMPARE(controller.stylesSupported(), false);
        QCOMPARE(controller.canSwapLanguages(), false);
        QCOMPARE(controller.glossarySupported(), false);
        QVERIFY(controller.glossaryId().isEmpty());
    }

    void multiChunkStreamingAppendsAndReportsProgress()
    {
        MockServerGuard server;
        const QString baseUrl = server.start({QStringLiteral("--stream-chunks"), QStringLiteral("2")});
        QVERIFY2(!baseUrl.isEmpty(), "mock_llama_server failed to start");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        settings.setConnectionMode(QStringLiteral("external"));
        settings.setBaseUrl(baseUrl);
        settings.setModelId(QStringLiteral("hy-mt3-7b"));
        settings.setModelName(QStringLiteral("hy-mt3-7b"));
        settings.setSourceLang(QStringLiteral("en"));
        settings.setTargetLang(QStringLiteral("ru"));

        const QList<ModelProfiles::Profile> profiles = {makeWideProfile(12)};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        const QString p1 = QStringLiteral("First paragraph long enough.");
        const QString p2 = QStringLiteral("Second paragraph long enough.");
        controller.setSourceText(p1 + QStringLiteral("\n\n") + p2);

        QSignalSpy deltaSpy(&controller, &AppController::targetTextDelta);

        controller.translate();
        QVERIFY(controller.busy());

        QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 10000);
        QVERIFY(controller.errorMessage().isEmpty());
        QCOMPARE(controller.currentChunk(), 2);
        QCOMPARE(controller.totalChunks(), 2);
        QCOMPARE(controller.targetText(), QStringLiteral("SELFTEST_OK\n\nSELFTEST_OK"));

        QString joinedDeltas;
        for (const QList<QVariant> &call : deltaSpy)
            joinedDeltas += call.at(0).toString();
        QCOMPARE(joinedDeltas, controller.targetText());

        const QString outPath = dir.filePath(QStringLiteral("translated.md"));
        controller.saveTranslation(QUrl::fromLocalFile(outPath));
        QFile outFile(outPath);
        QVERIFY(outFile.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(outFile.readAll()), controller.targetText());
    }

    void stopMidStreamPreservesPartialOutput()
    {
        MockServerGuard server;
        const QString baseUrl = server.start({
            QStringLiteral("--stream-chunks"),
            QStringLiteral("3"),
            QStringLiteral("--stream-delay-ms"),
            QStringLiteral("250"),
        });
        QVERIFY2(!baseUrl.isEmpty(), "mock_llama_server failed to start");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        settings.setConnectionMode(QStringLiteral("external"));
        settings.setBaseUrl(baseUrl);
        settings.setModelId(QStringLiteral("hy-mt3-7b"));
        settings.setModelName(QStringLiteral("hy-mt3-7b"));
        settings.setSourceLang(QStringLiteral("en"));
        settings.setTargetLang(QStringLiteral("ru"));

        const QList<ModelProfiles::Profile> profiles = {makeWideProfile(12)};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        const QString p1 = QStringLiteral("First paragraph long enough.");
        const QString p2 = QStringLiteral("Second paragraph long enough.");
        const QString p3 = QStringLiteral("Third paragraph long enough.");
        controller.setSourceText(p1 + QStringLiteral("\n\n") + p2 + QStringLiteral("\n\n") + p3);

        bool stopped = false;
        const QString expectedPrefix = QStringLiteral("SELFTEST_1_OK\n\nSELFTEST_");
        connect(&controller, &AppController::targetTextChanged, this, [&]() {
            if (!stopped && controller.targetText().startsWith(expectedPrefix)) {
                stopped = true;
                controller.stop();
            }
        });

        controller.translate();
        QTRY_VERIFY_WITH_TIMEOUT(stopped, 10000);
        QCOMPARE(controller.busy(), false);

        const QString captured = controller.targetText();
        QVERIFY(captured.startsWith(expectedPrefix));
        QVERIFY(controller.currentChunk() == 2);
        QCOMPARE(controller.totalChunks(), 3);

        QTest::qWait(400);
        QCOMPARE(controller.targetText(), captured);
        QCOMPARE(controller.currentChunk(), 2);
        QCOMPARE(controller.busy(), false);
    }

    void editedTargetTextIsSaved()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        const QList<ModelProfiles::Profile> profiles = {makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QSignalSpy spy(&controller, &AppController::targetTextChanged);
        controller.setTargetText(QStringLiteral("Edited translation"));
        QCOMPARE(controller.targetText(), QStringLiteral("Edited translation"));
        QCOMPARE(spy.count(), 1);
        controller.setTargetText(QStringLiteral("Edited translation"));
        QCOMPARE(spy.count(), 1);

        const QString outPath = dir.filePath(QStringLiteral("out.md"));
        controller.saveTranslation(QUrl::fromLocalFile(outPath));
        QFile file(outPath);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(file.readAll()), QStringLiteral("Edited translation"));
    }

    void externalAndManagedModesSwitchActiveProfile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        const QList<ModelProfiles::Profile> profiles = {makeExternalProfile(), makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QCOMPARE(settings.connectionMode(), QStringLiteral("external"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("external-universal"));
        QCOMPARE(requestProfiles.activeProfileId(), QStringLiteral("external-universal"));
        QCOMPARE(requestProfiles.draftProfileId(), QStringLiteral("external-universal"));
        QCOMPARE(controller.styleId(), QStringLiteral("neutral"));

        QSignalSpy capsSpy(&controller, &AppController::modelCapabilitiesChanged);
        QSignalSpy draftSpy(&requestProfiles, &RequestProfileStore::draftProfileChanged);

        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(requestProfiles.activeProfileId(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(requestProfiles.draftProfileId(), QStringLiteral("hy-mt3-7b"));
        QVERIFY(capsSpy.count() >= 1);
        QVERIFY(draftSpy.count() >= 1);

        settings.setModelId(QStringLiteral("hy-mt3-7b"));
        settings.setRequestProfileId(QStringLiteral("hy-mt3-7b"));
        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("external-universal"));
        QCOMPARE(requestProfiles.activeProfileId(), QStringLiteral("external-universal"));
        QCOMPARE(requestProfiles.draftProfileId(), QStringLiteral("external-universal"));

        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(requestProfiles.activeProfileId(), QStringLiteral("hy-mt3-7b"));
    }

    void perModelRequestDraftsSaveAndCancelIndependently()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        settings.setRuntimeRootDir(dir.path());

        ModelProfiles::Profile localProfile = makeWideProfile();
        RequestParameter localTemp;
        localTemp.name = QStringLiteral("temperature");
        localTemp.order = 1;
        localTemp.kind = RequestValueKind::Number;
        localTemp.value = 0.7;
        localProfile.roles[QStringLiteral("translate")].request.append(localTemp);

        const QList<ModelProfiles::Profile> profiles = {makeExternalProfile(), localProfile};
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);

        auto valueTextAt = [&](int row) { return requestProfiles.draftModel()->data(requestProfiles.draftModel()->index(row, 0), RequestParametersModel::ValueTextRole).toString(); };
        auto activeTemperature = [&]() {
            const QList<RequestParameter> params = requestProfiles.activeProfile().parameters;
            return params.isEmpty() ? -1.0 : params.first().value.toDouble();
        };

        QCOMPARE(requestProfiles.externalProfileId(), QStringLiteral("external-universal"));

        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        QCOMPARE(activeTemperature(), 0.7);

        requestProfiles.selectDraftProfile(QStringLiteral("hy-mt3-7b"));
        QVERIFY(requestProfiles.setDraftValue(0, QStringLiteral("0.4")));

        requestProfiles.selectDraftProfile(QStringLiteral("external-universal"));
        QCOMPARE(valueTextAt(0), QStringLiteral("0.2"));
        QVERIFY(requestProfiles.setDraftValue(0, QStringLiteral("0.1")));

        requestProfiles.selectDraftProfile(QStringLiteral("hy-mt3-7b"));
        QCOMPARE(valueTextAt(0), QStringLiteral("0.4"));
        QCOMPARE(activeTemperature(), 0.7);

        requestProfiles.reloadDraft();
        requestProfiles.selectDraftProfile(QStringLiteral("hy-mt3-7b"));
        QCOMPARE(valueTextAt(0), QStringLiteral("0.7"));
        requestProfiles.selectDraftProfile(QStringLiteral("external-universal"));
        QCOMPARE(valueTextAt(0), QStringLiteral("0.2"));

        requestProfiles.selectDraftProfile(QStringLiteral("hy-mt3-7b"));
        QVERIFY(requestProfiles.setDraftValue(0, QStringLiteral("0.4")));
        requestProfiles.selectDraftProfile(QStringLiteral("external-universal"));
        QVERIFY(requestProfiles.setDraftValue(0, QStringLiteral("0.1")));
        requestProfiles.saveDraft();

        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        QCOMPARE(activeTemperature(), 0.4);
        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));
        QCOMPARE(activeTemperature(), 0.1);

        requestProfiles.resetToDefaults();
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        QCOMPARE(activeTemperature(), 0.7);
        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));
        QCOMPARE(activeTemperature(), 0.2);
    }

    void installedModelsListAndSwitch()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString modelsDir = dir.filePath(QStringLiteral("models"));
        const auto writeDummyGguf = [&](const QString &repoDir, const QString &fileName) -> QString {
            const QString subDir = modelsDir + QLatin1Char('/') + repoDir;
            if (!QDir().mkpath(subDir))
                return {};
            QFile file(subDir + QLatin1Char('/') + fileName);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
                return {};
            file.write("GGUF");
            file.close();
            return file.fileName();
        };

        const QString wideQ4Path = writeDummyGguf(QStringLiteral("org__hy-mt3-7b"), QStringLiteral("hy-mt3-7b-Q4_K_M.gguf"));
        QVERIFY(!wideQ4Path.isEmpty());
        const QString narrowQ4Path = writeDummyGguf(QStringLiteral("org__yandex-8b-wmt26"), QStringLiteral("yandex-8b-wmt26-Q4_K_M.gguf"));
        QVERIFY(!narrowQ4Path.isEmpty());

        ModelProfiles::Profile wide = makeWideProfile();
        ModelProfiles::Quant wideQ8;
        wideQ8.id = QStringLiteral("Q8_0");
        wideQ8.file = QStringLiteral("hy-mt3-7b-Q8_0.gguf");
        wideQ8.sizeBytes = 2048;
        wide.files.quants.append(wideQ8);

        SettingsStore settings;
        settings.setRuntimeRootDir(dir.path());
        settings.setRuntimeModelsDir(modelsDir);
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        settings.setModelId(QStringLiteral("hy-mt3-7b"));
        settings.setModelPath(wideQ4Path);

        const QList<ModelProfiles::Profile> profiles = {wide, makeNarrowProfile()};
        RuntimeHost runtime(settings, profiles);
        runtime.modelInstaller().rescanRegistry();
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QCOMPARE(controller.installedModels().size(), 2);
        QCOMPARE(controller.installedModels().at(0).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("HY-MT3 7B"));
        QCOMPARE(controller.installedModels().at(1).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Yandex 8B WMT26"));
        QCOMPARE(controller.activeInstalledModelIndex(), 0);
        QCOMPARE(controller.activeModelId(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(controller.stylesSupported(), true);
        QCOMPARE(controller.glossarySupported(), true);

        controller.selectInstalledModel(QStringLiteral("yandex-8b-wmt26"), QStringLiteral("Q4_K_M"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("yandex-8b-wmt26"));
        QCOMPARE(QFileInfo(settings.modelPath()).canonicalFilePath(), QFileInfo(narrowQ4Path).canonicalFilePath());
        QCOMPARE(controller.activeInstalledModelIndex(), 1);
        QCOMPARE(controller.stylesSupported(), false);
        QCOMPARE(controller.glossarySupported(), false);

        // Uninstalled quant must be ignored without changing active model.
        controller.selectInstalledModel(QStringLiteral("hy-mt3-7b"), QStringLiteral("Q8_0"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("yandex-8b-wmt26"));
        QCOMPARE(QFileInfo(settings.modelPath()).canonicalFilePath(), QFileInfo(narrowQ4Path).canonicalFilePath());

        // Adding a second quant for one model appends the quant suffix to both entries.
        const QString wideQ8Path = writeDummyGguf(QStringLiteral("org__hy-mt3-7b"), QStringLiteral("hy-mt3-7b-Q8_0.gguf"));
        QVERIFY(!wideQ8Path.isEmpty());
        runtime.modelInstaller().rescanRegistry();
        QCOMPARE(controller.installedModels().size(), 3);
        QCOMPARE(controller.installedModels().at(0).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("HY-MT3 7B · Q4_K_M"));
        QCOMPARE(controller.installedModels().at(1).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("HY-MT3 7B · Q8_0"));
        QCOMPARE(controller.installedModels().at(2).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Yandex 8B WMT26"));

        controller.selectInstalledModel(QStringLiteral("hy-mt3-7b"), QStringLiteral("Q8_0"));
        QCOMPARE(controller.activeModelId(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(QFileInfo(settings.modelPath()).canonicalFilePath(), QFileInfo(wideQ8Path).canonicalFilePath());
        QCOMPARE(controller.activeInstalledModelIndex(), 1);

        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));
        QVERIFY(controller.installedModels().isEmpty());
        QCOMPARE(controller.activeInstalledModelIndex(), -1);
    }

    void languagesAreSortedAlphabeticallyWithAutoFirst()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        settings.setLanguage(QStringLiteral("en"));
        const QList<ModelProfiles::Profile> profiles = {makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        auto codesOf = [](const QVariantList &list) {
            QStringList codes;
            for (const QVariant &v : list)
                codes.append(v.toMap().value(QStringLiteral("code")).toString());
            return codes;
        };
        auto labelsOf = [](const QVariantList &list) {
            QStringList labels;
            for (const QVariant &v : list)
                labels.append(v.toMap().value(QStringLiteral("label")).toString());
            return labels;
        };

        QCOMPARE(codesOf(controller.sourceLanguages()), (QStringList{QStringLiteral("auto"), QStringLiteral("en"), QStringLiteral("fr"), QStringLiteral("de"), QStringLiteral("ru")}));
        QCOMPARE(labelsOf(controller.sourceLanguages()),
                 (QStringList{QStringLiteral("Auto-detect"), QStringLiteral("English"), QStringLiteral("French"), QStringLiteral("German"), QStringLiteral("Russian")}));
        QCOMPARE(codesOf(controller.targetLanguages()), (QStringList{QStringLiteral("en"), QStringLiteral("fr"), QStringLiteral("de"), QStringLiteral("ru")}));

        for (const QVariant &v : controller.sourceLanguages()) {
            const QVariantMap item = v.toMap();
            const QString searchText = item.value(QStringLiteral("searchText")).toString();
            QVERIFY(!searchText.isEmpty());
            QCOMPARE(searchText, searchText.toLower());
            QVERIFY(searchText.contains(item.value(QStringLiteral("code")).toString().toLower()));
            QVERIFY(searchText.contains(item.value(QStringLiteral("label")).toString().toLower()));
        }

        settings.setLanguage(QStringLiteral("ru"));
        QCOMPARE(codesOf(controller.sourceLanguages()), (QStringList{QStringLiteral("auto"), QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("ru"), QStringLiteral("fr")}));
        QCOMPARE(codesOf(controller.targetLanguages()), (QStringList{QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("ru"), QStringLiteral("fr")}));
    }

    void destroyAppControllerMidTranslationIsSafe()
    {
        MockServerGuard server;
        const QString baseUrl = server.start({
            QStringLiteral("--stream-chunks"),
            QStringLiteral("3"),
            QStringLiteral("--stream-delay-ms"),
            QStringLiteral("400"),
        });
        QVERIFY2(!baseUrl.isEmpty(), "mock_llama_server failed to start");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        settings.setConnectionMode(QStringLiteral("external"));
        settings.setBaseUrl(baseUrl);
        settings.setModelId(QStringLiteral("hy-mt3-7b"));
        settings.setModelName(QStringLiteral("hy-mt3-7b"));

        const QList<ModelProfiles::Profile> profiles = {makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);

        {
            AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);
            controller.setSourceText(QStringLiteral("Hello world"));
            controller.translate();
            QVERIFY(controller.busy());
            // openFile must be ignored while busy
            const QString txtPath = dir.filePath(QStringLiteral("other.txt"));
            QFile f(txtPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("replaced");
            f.close();
            controller.openFile(QUrl::fromLocalFile(txtPath));
            QCOMPARE(controller.sourceText(), QStringLiteral("Hello world"));
        }
        QTest::qWait(50);
    }

    void uiControllerTracksThemeModeSettingAndClampsInvalid()
    {
        SettingsStore settings;
        settings.setThemeMode(99);
        UiController ui(settings);
        QCOMPARE(ui.mode(), UiController::System);

        QSignalSpy modeSpy(&ui, &UiController::modeChanged);
        QSignalSpy darkSpy(&ui, &UiController::darkChanged);
        settings.setThemeMode(UiController::Dark);
        QCOMPARE(ui.mode(), UiController::Dark);
        QCOMPARE(ui.dark(), true);
        QCOMPARE(modeSpy.count(), 1);
        QCOMPARE(darkSpy.count(), 1);
    }

    void hasTargetTextAndTranslatableSourceEmitOnlyOnTransitions()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        SettingsStore settings;
        const QList<ModelProfiles::Profile> profiles = {makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QSignalSpy srcSpy(&controller, &AppController::hasTranslatableSourceChanged);
        QSignalSpy dstSpy(&controller, &AppController::hasTargetTextChanged);
        QSignalSpy capsSpy(&controller, &AppController::modelCapabilitiesChanged);

        controller.setSourceText(QStringLiteral("   "));
        QCOMPARE(controller.hasTranslatableSource(), false);
        QCOMPARE(srcSpy.count(), 0);
        controller.setSourceText(QStringLiteral("Hello"));
        QCOMPARE(controller.hasTranslatableSource(), true);
        QCOMPARE(srcSpy.count(), 1);
        controller.setSourceText(QStringLiteral("Hello world"));
        QCOMPARE(srcSpy.count(), 1);

        controller.setTargetText(QStringLiteral("A"));
        QCOMPARE(controller.hasTargetText(), true);
        QCOMPARE(dstSpy.count(), 1);
        controller.setTargetText(QStringLiteral("AB"));
        QCOMPARE(dstSpy.count(), 1);
        controller.setTargetText(QString());
        QCOMPARE(controller.hasTargetText(), false);
        QCOMPARE(dstSpy.count(), 2);

        // Changing language in list mode must not rebuild or re-emit modelCapabilitiesChanged.
        controller.setTargetLang(QStringLiteral("de"));
        QCOMPARE(capsSpy.count(), 0);
    }

    void targetScopedStylesShowOnlyForMatchingTargetLang()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        ModelProfiles::Profile plamo = makeWideProfile();
        plamo.id = QStringLiteral("plamo-3-translate-8b");
        plamo.title = QStringLiteral("PLaMo-3-Translate-8B");
        auto &role = plamo.roles[QStringLiteral("translate")];
        role.languageCodes = {QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("ja")};
        role.styles = {
            {QStringLiteral("default"), QStringLiteral("Standard"), QStringLiteral("Стандартный"), QString(), {}},
            {QStringLiteral("polite"), QStringLiteral("Polite"), QStringLiteral("Вежливый"), QStringLiteral("polite"), {QStringLiteral("ja")}},
            {QStringLiteral("plain"), QStringLiteral("Plain"), QStringLiteral("Простой"), QStringLiteral("plain"), {QStringLiteral("ja")}},
        };

        SettingsStore settings;
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        settings.setSourceLang(QStringLiteral("en"));
        settings.setTargetLang(QStringLiteral("de"));
        settings.setModelId(plamo.id);

        RuntimeHost runtime(settings, {plamo});
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles({plamo});
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QCOMPARE(controller.targetLang(), QStringLiteral("de"));
        QCOMPARE(controller.stylesSupported(), false);
        controller.setTargetLang(QStringLiteral("ja"));
        QCOMPARE(controller.stylesSupported(), true);
        QCOMPARE(controller.styles().size(), 3);
        controller.setStyleId(QStringLiteral("polite"));
        QCOMPARE(controller.styleId(), QStringLiteral("polite"));
        controller.setTargetLang(QStringLiteral("de"));
        QCOMPARE(controller.stylesSupported(), false);
    }

    void opensAndTranslatesImageOnVisionModelViaMockServer()
    {
        MockServerGuard server;
        const QString baseUrl = server.start({QStringLiteral("--stream-chunks"), QStringLiteral("2")});
        QVERIFY2(!baseUrl.isEmpty(), "mock_llama_server failed to start");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString imgPath = dir.filePath(QStringLiteral("sample.png"));
        QImage img(80, 60, QImage::Format_RGB32);
        img.fill(Qt::white);
        QVERIFY(img.save(imgPath, "PNG"));

        ModelProfiles::Profile vision = makeWideProfile();
        vision.id = QStringLiteral("index-translate-2b");
        vision.title = QStringLiteral("Index-Translate-2B");
        vision.roles[QStringLiteral("translate")].visionSupported = true;
        vision.roles[QStringLiteral("translate")].imageUserPrompt = QStringLiteral("Translate image to {target_lang}.");

        SettingsStore settings;
        settings.setConnectionMode(QStringLiteral("external"));
        settings.setBaseUrl(baseUrl);
        settings.setModelId(vision.id);
        settings.setModelName(vision.id);
        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));

        ModelProfiles::Profile extVision = makeWideProfile();
        extVision.id = QStringLiteral("index-translate-2b");
        extVision.title = QStringLiteral("Index-Translate-2B");
        extVision.externalOnly = true;
        extVision.roles[QStringLiteral("translate")].visionSupported = true;
        extVision.roles[QStringLiteral("translate")].imageUserPrompt = QStringLiteral("Translate image to {target_lang}.");

        const QList<ModelProfiles::Profile> extProfiles = {extVision};
        RuntimeHost extRuntime(settings, extProfiles);
        RequestProfileStore extReqProfiles(settings);
        extReqProfiles.setModelProfiles(extProfiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);

        AppController controller(settings, extRuntime, extReqProfiles, glossaryStore, ui);
        QVERIFY(controller.visionSupported());
        QSignalSpy imgSpy(&controller, &AppController::sourceImageChanged);

        controller.openFile(QUrl::fromLocalFile(imgPath));
        QVERIFY(controller.hasSourceImage());
        QCOMPARE(controller.sourceImageWidth(), 80);
        QCOMPARE(controller.sourceImageHeight(), 60);
        QCOMPARE(controller.sourceImageLabel(), QStringLiteral("sample.png"));
        QVERIFY(controller.sourceImageUrl().startsWith(QStringLiteral("image://source/current?")));
        QVERIFY(controller.hasTranslatableSource());
        QVERIFY(!controller.imageUnsupportedByActiveModel());
        QVERIFY(imgSpy.count() >= 1);

        controller.translate();
        QVERIFY(controller.busy());
        QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 10000);
        QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
        QCOMPARE(controller.targetText(), QStringLiteral("SELFTEST_OK"));

        controller.clearSource();
        QVERIFY(!controller.hasSourceImage());
        QVERIFY(controller.sourceImageUrl().isEmpty());
        QVERIFY(!controller.hasTranslatableSource());
    }

    void switchingFromVisionToTextModelMarksImageUnsupportedAndBlocksTranslate()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString imgPath = dir.filePath(QStringLiteral("sample.png"));
        QImage img(40, 30, QImage::Format_RGB32);
        img.fill(Qt::black);
        QVERIFY(img.save(imgPath, "PNG"));

        ModelProfiles::Profile vision = makeWideProfile();
        vision.id = QStringLiteral("index-translate-2b");
        vision.title = QStringLiteral("Index-Translate-2B");
        vision.roles[QStringLiteral("translate")].visionSupported = true;
        vision.roles[QStringLiteral("translate")].imageUserPrompt = QStringLiteral("Translate image.");

        ModelProfiles::Profile textOnly = makeNarrowProfile();
        textOnly.id = QStringLiteral("plamo-text");
        textOnly.title = QStringLiteral("PLaMo Text");
        textOnly.roles[QStringLiteral("translate")].visionSupported = false;

        SettingsStore settings;
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        settings.setModelId(vision.id);

        const QList<ModelProfiles::Profile> profiles = {vision, textOnly};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        controller.openFile(QUrl::fromLocalFile(imgPath));
        QVERIFY(controller.hasSourceImage());
        QVERIFY(controller.hasTranslatableSource());

        settings.setModelId(textOnly.id);
        QVERIFY(!controller.visionSupported());
        QVERIFY(controller.hasSourceImage());
        QVERIFY(controller.imageUnsupportedByActiveModel());
        QVERIFY(!controller.hasTranslatableSource());

        controller.translate();
        QVERIFY(!controller.busy());
        QVERIFY(!controller.errorMessage().isEmpty());
    }

    void openingImageOnTextOnlyModelReportsErrorWithoutClearingText()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString imgPath = dir.filePath(QStringLiteral("sample.png"));
        QImage img(32, 32, QImage::Format_RGB32);
        img.fill(Qt::red);
        QVERIFY(img.save(imgPath, "PNG"));

        SettingsStore settings;
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        settings.setModelId(QStringLiteral("hy-mt3-7b"));

        const QList<ModelProfiles::Profile> profiles = {makeWideProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        controller.setSourceText(QStringLiteral("Keep me"));
        controller.openFile(QUrl::fromLocalFile(imgPath));
        QVERIFY(!controller.errorMessage().isEmpty());
        QVERIFY(!controller.hasSourceImage());
        QCOMPARE(controller.sourceText(), QStringLiteral("Keep me"));
    }

    void openingTextFileClearsLoadedImage()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString imgPath = dir.filePath(QStringLiteral("sample.png"));
        QImage img(24, 24, QImage::Format_RGB32);
        img.fill(Qt::blue);
        QVERIFY(img.save(imgPath, "PNG"));

        const QString txtPath = dir.filePath(QStringLiteral("notes.txt"));
        QFile txtFile(txtPath);
        QVERIFY(txtFile.open(QIODevice::WriteOnly));
        txtFile.write("Hello from file");
        txtFile.close();

        ModelProfiles::Profile vision = makeWideProfile();
        vision.roles[QStringLiteral("translate")].visionSupported = true;
        vision.roles[QStringLiteral("translate")].imageUserPrompt = QStringLiteral("Translate image.");

        SettingsStore settings;
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));
        settings.setModelId(vision.id);

        const QList<ModelProfiles::Profile> profiles = {vision};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        controller.openFile(QUrl::fromLocalFile(imgPath));
        QVERIFY(controller.hasSourceImage());

        controller.openFile(QUrl::fromLocalFile(txtPath));
        QVERIFY(!controller.hasSourceImage());
        QCOMPARE(controller.sourceText(), QStringLiteral("Hello from file"));
    }

    void externalModeSupportsImageTranslation()
    {
        MockServerGuard server;
        const QString baseUrl = server.start({QStringLiteral("--stream-chunks"), QStringLiteral("2")});
        QVERIFY2(!baseUrl.isEmpty(), "mock_llama_server failed to start");

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString imgPath = dir.filePath(QStringLiteral("ext.png"));
        QImage img(50, 40, QImage::Format_RGB32);
        img.fill(Qt::green);
        QVERIFY(img.save(imgPath, "PNG"));

        SettingsStore settings;
        settings.setConnectionMode(QStringLiteral("external"));
        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));
        settings.setBaseUrl(baseUrl);
        settings.setModelName(QStringLiteral("gpt-4o-mini"));

        const QList<ModelProfiles::Profile> profiles = {makeWideProfile(), makeExternalProfile()};
        RuntimeHost runtime(settings, profiles);
        RequestProfileStore requestProfiles(settings);
        requestProfiles.setModelProfiles(profiles);
        GlossaryStore glossaryStore(dir.filePath(QStringLiteral("glossaries")));
        UiController ui(settings);
        AppController controller(settings, runtime, requestProfiles, glossaryStore, ui);

        QCOMPARE(controller.activeModelId(), QStringLiteral("external-universal"));
        QVERIFY(controller.visionSupported());
        controller.openFile(QUrl::fromLocalFile(imgPath));
        QVERIFY(controller.hasSourceImage());
        controller.translate();
        QVERIFY(controller.busy());
        QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 10000);
        QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
        QCOMPARE(controller.targetText(), QStringLiteral("SELFTEST_OK"));
    }
};

QTEST_MAIN(TestAppController)
#include "test_app_controller.moc"
