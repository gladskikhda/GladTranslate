#include <QtTest>

#include "gladllm/TaskRegistry.h"
#include "testsettings.h"

class TestSmoke : public QObject
{
    Q_OBJECT

private:
    TestSettingsIsolation m_settingsIsolation;

private slots:
    void linksGladLlmAndIsolatesSettings()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("gladtranslate"));
        QCoreApplication::setApplicationName(QStringLiteral("GladTranslate"));
        QSettings probe;
        QCOMPARE(probe.format(), QSettings::IniFormat);
        QVERIFY2(QDir::cleanPath(probe.fileName()).startsWith(QDir::cleanPath(m_settingsIsolation.dirPath())), qPrintable(probe.fileName()));

        gladllm::TaskRegistry registry;
        registry.registerTask(QStringLiteral("translate"), QStringLiteral("Translation"));
        registry.setDefaultTask(QStringLiteral("translate"));
        QCOMPARE(registry.taskIds(), QStringList{QStringLiteral("translate")});
        QCOMPARE(registry.displayName(QStringLiteral("translate")), QStringLiteral("Translation"));
        QCOMPARE(registry.defaultTask(), QStringLiteral("translate"));
    }
};

QTEST_MAIN(TestSmoke)
#include "test_smoke.moc"
