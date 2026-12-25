#pragma once

#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

#ifdef GLADTRANSLATE_TEST_ISOLATE_SECRETS
#include "config/SecretStore.h"
#include "config/SettingsStore.h"
#endif

// Redirects QSettings to a private temporary INI directory and, when compiled
// with GLADTRANSLATE_TEST_ISOLATE_SECRETS, isolates OS secret-store keys under
// a test prefix so unit tests never read or overwrite the user's real
// GladTranslate profile or keychain items.
// Must be declared as the FIRST member of any test class using SettingsStore.
class TestSettingsIsolation
{
public:
    TestSettingsIsolation()
    {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
        QSettings::setDefaultFormat(QSettings::IniFormat);
#ifdef GLADTRANSLATE_TEST_ISOLATE_SECRETS
        gladtranslate::SettingsStore::setSecretNamespace(kSecretNamespace);
#endif
    }

    TestSettingsIsolation(const TestSettingsIsolation &) = delete;
    TestSettingsIsolation &operator=(const TestSettingsIsolation &) = delete;

    void clearSecrets()
    {
#ifdef GLADTRANSLATE_TEST_ISOLATE_SECRETS
        for (const QString &id : secretIds())
            gladtranslate::SecretStore::remove(kSecretNamespace + id);
        gladtranslate::SecretStore::forgetAllCached();
#endif
    }

    QString dirPath() const { return m_dir.path(); }
    static QString secretNamespace() { return kSecretNamespace; }

private:
    static QStringList secretIds()
    {
        return {
            QStringLiteral("provider/apiKey"),
            QStringLiteral("hf/token"),
            QStringLiteral("provider/apiKey/translate"),
        };
    }

    static const QString kSecretNamespace;

    QTemporaryDir m_dir;
};

inline const QString TestSettingsIsolation::kSecretNamespace = QStringLiteral("gladtranslate-test/");
