#include <QProcess>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "config/SettingsStore.h"
#include "core/ModelProfiles.h"
#include "gladllm/ModelQuantModel.h"
#include "runtime/RuntimeHost.h"
#include "runtime/RuntimeSettingsAdapter.h"
#include "runtime/SelfTestController.h"
#include "testsettings.h"

using namespace gladtranslate;

namespace {

ModelProfiles::Profile makeFixtureProfile(const QString &id, int defaultRank, const QString &repo, const QString &quantId)
{
    ModelProfiles::Profile profile;
    profile.id = id;
    profile.title = id;
    profile.isDefault = defaultRank > 0;
    profile.files.repo = repo;
    profile.files.revision = QStringLiteral("main");
    ModelProfiles::Quant quant;
    quant.id = quantId;
    quant.file = quantId + QStringLiteral(".gguf");
    quant.sizeBytes = 1024;
    profile.files.quants.append(quant);
    profile.memory.valid = true;
    profile.memory.nLayer = 24;
    profile.memory.nHead = 16;
    profile.memory.nKvHead = 4;
    profile.memory.headDim = 128;
    profile.memory.nEmbd = 2048;
    profile.memory.nFf = 5504;
    profile.provenance.sourceRepo = repo;
    profile.provenance.sourceLicense = QStringLiteral("Apache-2.0");

    ModelProfiles::TranslateRole role;
    role.alias = id;
    role.isDefault = defaultRank > 0;
    role.defaultRank = defaultRank;
    role.wireProtocol = QStringLiteral("chat");
    role.endpoint = QStringLiteral("/v1/chat/completions");
    role.systemPrompt = QStringLiteral("Translate {source_lang} to {target_lang}.");
    role.userPrompt = QStringLiteral("{source_text}");
    role.userPromptWithSource = QStringLiteral("{source_text}");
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

class TestRuntimeHost : public QObject
{
    Q_OBJECT

private:
    TestSettingsIsolation m_settingsIsolation;

private slots:
    void init() { m_settingsIsolation.clearSecrets(); }

    void cleanupTestCase() { m_settingsIsolation.clearSecrets(); }

    void registersSingleTranslateTaskAndMapsDefaultRank()
    {
        SettingsStore settings;
        const QList<ModelProfiles::Profile> profiles = {
            makeFixtureProfile(QStringLiteral("hy-mt3-1.8b"), 2, QStringLiteral("org/hy-mt3-1.8b"), QStringLiteral("Q4_K_M")),
            makeFixtureProfile(QStringLiteral("hy-mt3-7b"), 1, QStringLiteral("org/hy-mt3-7b"), QStringLiteral("Q4_K_M")),
            makeFixtureProfile(QStringLiteral("other-model"), 0, QStringLiteral("org/other"), QStringLiteral("Q4_K_M")),
        };

        RuntimeHost host(settings, profiles);
        QCOMPARE(host.tasks().taskIds(), QStringList{QStringLiteral("translate")});
        QCOMPARE(host.tasks().defaultTask(), QStringLiteral("translate"));
        QCOMPARE(host.knownModels().defaultIdsForTask(QStringLiteral("translate")), (QStringList{QStringLiteral("hy-mt3-7b"), QStringLiteral("hy-mt3-1.8b")}));

        const gladllm::ModelDescriptor *desc = host.knownModels().find(QStringLiteral("hy-mt3-7b"));
        QVERIFY(desc != nullptr);
        QCOMPARE(desc->files.repo, QStringLiteral("org/hy-mt3-7b"));
        QVERIFY(desc->memory.valid);
        QVERIFY(!desc->provenance.isEmpty());
        const gladllm::ModelTaskBinding *binding = host.knownModels().binding(QStringLiteral("hy-mt3-7b"), QStringLiteral("translate"));
        QVERIFY(binding != nullptr);
        QCOMPARE(binding->defaultRank, 1);
    }

    void modelInstallerExposesTranslateQuantModelAndDefaults()
    {
        QTemporaryDir runtimeDir;
        QVERIFY(runtimeDir.isValid());

        SettingsStore settings;
        settings.setRuntimeRootDir(runtimeDir.path());
        settings.setRuntimeModelsDir(runtimeDir.filePath(QStringLiteral("models")));
        settings.setRuntimeModeForAllRoles(QStringLiteral("managed"));

        ModelProfiles::Profile externalOnly;
        externalOnly.id = QStringLiteral("external-universal");
        externalOnly.title = QStringLiteral("External");
        externalOnly.externalOnly = true;
        ModelProfiles::TranslateRole externalRole;
        externalRole.alias = externalOnly.id;
        externalRole.wireProtocol = QStringLiteral("chat");
        externalRole.endpoint = QStringLiteral("/v1/chat/completions");
        externalOnly.roles.insert(QStringLiteral("translate"), externalRole);

        const QList<ModelProfiles::Profile> profiles = {
            makeFixtureProfile(QStringLiteral("hy-mt3-1.8b"), 2, QStringLiteral("org/hy-mt3-1.8b"), QStringLiteral("Q4_K_M")),
            makeFixtureProfile(QStringLiteral("hy-mt3-7b"), 1, QStringLiteral("org/hy-mt3-7b"), QStringLiteral("Q4_K_M")),
            externalOnly,
        };

        RuntimeHost host(settings, profiles);
        auto *qm = qobject_cast<gladllm::ModelQuantModel *>(host.modelInstaller().quantModel(QStringLiteral("translate")));
        QVERIFY(qm != nullptr);
        QCOMPARE(qm->rowCount(), 2);

        const QVariantList defaults = host.modelInstaller().defaultTaskChoices(16LL * 1024 * 1024 * 1024);
        QCOMPARE(defaults.size(), 1);
        const QVariantMap picked = defaults.first().toMap();
        QCOMPARE(picked.value(QStringLiteral("task")).toString(), QStringLiteral("translate"));
        QCOMPARE(picked.value(QStringLiteral("key")).toString(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(picked.value(QStringLiteral("quantId")).toString(), QStringLiteral("Q4_K_M"));

        const QVariantList missing = host.modelInstaller().applyTaskChoices(defaults);
        QCOMPARE(missing.size(), 1);
        const QVariantMap item = missing.first().toMap();
        QCOMPARE(item.value(QStringLiteral("key")).toString(), QStringLiteral("hy-mt3-7b"));
        QCOMPARE(item.value(QStringLiteral("quantId")).toString(), QStringLiteral("Q4_K_M"));
    }

    void selfTestSucceedsAgainstMockServer()
    {
        MockServerGuard server;
        const QString baseUrl = server.start({QStringLiteral("--stream-chunks"), QStringLiteral("2")});
        QVERIFY2(!baseUrl.isEmpty(), "mock_llama_server failed to start");

        SettingsStore settings;
        settings.setRuntimeModeForAllRoles(QStringLiteral("external"));
        settings.setBaseUrl(baseUrl);
        settings.setModelName(QStringLiteral("hy-mt3-1.8b"));
        settings.setModelId(QStringLiteral("hy-mt3-1.8b"));

        const QList<ModelProfiles::Profile> profiles = {
            makeFixtureProfile(QStringLiteral("hy-mt3-1.8b"), 1, QStringLiteral("org/hy-mt3-1.8b"), QStringLiteral("Q4_K_M")),
        };

        RuntimeHost host(settings, profiles);
        SelfTestController selfTest(settings, host.runtime(), profiles);
        QCOMPARE(selfTest.state(), SelfTestController::State::Idle);

        QSignalSpy finishedSpy(&selfTest, &SelfTestController::selftestFinished);
        selfTest.run();

        QTRY_VERIFY_WITH_TIMEOUT(selfTest.state() != SelfTestController::State::Idle && selfTest.state() != SelfTestController::State::Running, 10000);
        QCOMPARE(selfTest.state(), SelfTestController::State::Passed);
        QVERIFY(selfTest.selftestOk());
        QVERIFY(!selfTest.selftestMessage().trimmed().isEmpty());
        QVERIFY(finishedSpy.count() >= 1);
    }

    void runtimeSettingsAdapterIgnoresUiOnlySignals()
    {
        SettingsStore settings;
        RuntimeSettingsAdapter adapter(settings);
        QSignalSpy changedSpy(&adapter, &gladllm::RuntimeSettings::changed);

        settings.setWindowX(100);
        settings.setWindowWidth(900);
        settings.setThemeMode(2);
        settings.setSourceLang(QStringLiteral("en"));
        settings.setTargetLang(QStringLiteral("de"));
        settings.setStyleId(QStringLiteral("formal"));
        settings.setGlossaryId(QStringLiteral("g1"));
        QCOMPARE(changedSpy.count(), 0);

        settings.setBaseUrl(QStringLiteral("http://127.0.0.1:9999"));
        QCOMPARE(changedSpy.count(), 1);
    }

    void visionRoleSetsWholePageBindingAndHonorsVisionTokens()
    {
        SettingsStore settings;
        ModelProfiles::Profile vision = makeFixtureProfile(QStringLiteral("index-translate-2b"), 0, QStringLiteral("IndexTeam/Index-Translate-2B-GGUF"), QStringLiteral("Q4_K_M"));
        vision.memory.visionTokens = 2048;
        vision.memory.visionBytesPerToken = 110600;
        vision.roles[QStringLiteral("translate")].visionSupported = true;

        ModelProfiles::Profile textOnly = makeFixtureProfile(QStringLiteral("hy-mt3-7b"), 1, QStringLiteral("tencent/Hy-MT3-7B-GGUF"), QStringLiteral("Q4_K_M"));

        RuntimeHost host(settings, {vision, textOnly});
        const gladllm::ModelDescriptor *visionDesc = host.knownModels().find(QStringLiteral("index-translate-2b"));
        QVERIFY(visionDesc != nullptr);
        const gladllm::ModelTaskBinding *visionBinding = host.knownModels().binding(QStringLiteral("index-translate-2b"), QStringLiteral("translate"));
        QVERIFY(visionBinding != nullptr);
        QVERIFY(visionBinding->fullVisionBudget);
        QCOMPARE(host.knownModels().visionTokensFor(*visionDesc, QStringLiteral("translate")), 2048);

        const gladllm::ModelTaskBinding *textBinding = host.knownModels().binding(QStringLiteral("hy-mt3-7b"), QStringLiteral("translate"));
        QVERIFY(textBinding != nullptr);
        QVERIFY(!textBinding->fullVisionBudget);
    }
};

QTEST_MAIN(TestRuntimeHost)
#include "test_runtime_host.moc"
