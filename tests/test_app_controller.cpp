#include <QElapsedTimer>
#include <QFile>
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
        {QStringLiteral("default"), QStringLiteral("Default"), QStringLiteral("По умолчанию"), QString()},
        {QStringLiteral("formal"), QStringLiteral("Formal"), QStringLiteral("Официальный"), QStringLiteral("Use formal tone.")},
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
    role.autoDetectSource = true;
    role.languageMode = QStringLiteral("list");
    role.languageCodes = {QStringLiteral("en"), QStringLiteral("ru"), QStringLiteral("es")};
    role.stylesSupported = true;
    role.styles = {
        {QStringLiteral("neutral"), QStringLiteral("Neutral"), QStringLiteral("Нейтральный"), QString()},
    };
    role.glossarySupported = true;
    role.glossaryHeader = QStringLiteral("Glossary:");
    role.glossaryEntryTemplate = QStringLiteral("{source} -> {target}");
    role.glossarySeparator = QStringLiteral("\n");
    role.systemPrompt = QStringLiteral("Translate.");
    role.userPrompt = QStringLiteral("{source_text}");
    role.userPromptWithSource = QStringLiteral("{source_text}");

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

        controller.translate();
        QVERIFY(controller.busy());

        QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 10000);
        QVERIFY(controller.errorMessage().isEmpty());
        QCOMPARE(controller.currentChunk(), 2);
        QCOMPARE(controller.totalChunks(), 2);
        QCOMPARE(controller.targetText(), QStringLiteral("SELFTEST_OK\n\nSELFTEST_OK"));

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
};

QTEST_MAIN(TestAppController)
#include "test_app_controller.moc"
