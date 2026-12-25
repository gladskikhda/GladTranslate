#include <QFile>
#include <QSettings>
#include <QtTest>

#include "config/SecretStore.h"
#include "config/SettingsStore.h"
#include "testsettings.h"

using gladtranslate::SecretStore;
using gladtranslate::SettingsStore;

class TestSettingsStore : public QObject
{
    Q_OBJECT

private:
    TestSettingsIsolation m_settingsIsolation;

private slots:
    void cleanupTestCase() { m_settingsIsolation.clearSecrets(); }

    void persistsAndReloadsCoreSettings()
    {
        {
            SettingsStore settings;
            settings.setRuntimeMode(QStringLiteral("managed"));
            settings.setModelId(QStringLiteral("hunyuan-mt-1.5-7b"));
            settings.setSourceLang(QStringLiteral("en"));
            settings.setTargetLang(QStringLiteral("ru"));
            settings.setStyleId(QStringLiteral("formal"));
            settings.setGlossaryId(QStringLiteral("tech-glossary"));
            settings.setThemeMode(2);
            settings.setLanguage(QStringLiteral("ru"));
            settings.forceSave();
        }

        {
            SettingsStore reloaded;
            QCOMPARE(reloaded.runtimeMode(), QStringLiteral("managed"));
            QCOMPARE(reloaded.connectionMode(), QStringLiteral("managed"));
            QCOMPARE(reloaded.modelId(), QStringLiteral("hunyuan-mt-1.5-7b"));
            QCOMPARE(reloaded.sourceLang(), QStringLiteral("en"));
            QCOMPARE(reloaded.targetLang(), QStringLiteral("ru"));
            QCOMPARE(reloaded.styleId(), QStringLiteral("formal"));
            QCOMPARE(reloaded.glossaryId(), QStringLiteral("tech-glossary"));
            QCOMPARE(reloaded.themeMode(), 2);
            QCOMPARE(reloaded.language(), QStringLiteral("ru"));
        }
    }

    void apiKeyNeverTouchesQSettingsIni()
    {
        const QString secret = QStringLiteral("sk-secret-test");
        SettingsStore settings;
        settings.setApiKey(secret);
        settings.forceSave();

        if (SecretStore::isAvailable()) {
            QVERIFY2(settings.lastKeyPersisted(), qPrintable(settings.secretError()));
            QCOMPARE(SecretStore::lastStatus(), SecretStore::Status::Ok);
            SecretStore::forgetAllCached();
            QCOMPARE(settings.apiKey(), secret);
            QCOMPARE(SecretStore::lastStatus(), SecretStore::Status::Ok);
        } else {
            QCOMPARE(settings.apiKey(), secret);
        }
        QVERIFY(settings.apiKeySet());

        QSettings probe;
        QFile iniFile(probe.fileName());
        QVERIFY2(iniFile.open(QIODevice::ReadOnly | QIODevice::Text), qPrintable(probe.fileName()));
        const QString iniContent = QString::fromUtf8(iniFile.readAll());
        QVERIFY2(!iniContent.contains(secret), "API key leaked into QSettings INI file");
        QVERIFY2(!iniContent.contains(QStringLiteral("provider/apiKey")), "provider/apiKey leaked into QSettings INI file");

        settings.clearApiKey();
        QVERIFY(settings.apiKey().isEmpty());
    }

    void detectsPlaintextKeyEndpoints()
    {
        QVERIFY(!SettingsStore::isPlaintextKeyEndpoint(QStringLiteral("http://127.0.0.1:8080")));
        QVERIFY(!SettingsStore::isPlaintextKeyEndpoint(QStringLiteral("http://localhost:8080")));
        QVERIFY(!SettingsStore::isPlaintextKeyEndpoint(QStringLiteral("http://[::1]:8080")));
        QVERIFY(!SettingsStore::isPlaintextKeyEndpoint(QStringLiteral("https://api.example.com/v1")));
        QVERIFY(SettingsStore::isPlaintextKeyEndpoint(QStringLiteral("http://api.example.com/v1")));
        QVERIFY(!SettingsStore::isPlaintextKeyEndpoint(QStringLiteral("not-a-url")));
    }

    void singleTaskTranslateRole()
    {
        SettingsStore settings;
        QCOMPARE(settings.taskRoles(), QStringList{QStringLiteral("translate")});
        settings.setBaseUrl(QStringLiteral("http://localhost:8080"));
        QCOMPARE(settings.effectiveBaseUrlForRole(QStringLiteral("translate")), QStringLiteral("http://localhost:8080"));
        settings.setBaseUrlForRole(QStringLiteral("translate"), QStringLiteral("http://localhost:9090"));
        QCOMPARE(settings.effectiveBaseUrlForRole(QStringLiteral("translate")), QStringLiteral("http://localhost:9090"));
    }
};

QTEST_MAIN(TestSettingsStore)
#include "test_settings_store.moc"
