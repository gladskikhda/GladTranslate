#pragma once

#include <QString>
#include <QStringList>

namespace gladtranslate {

// OS secret store: macOS Keychain, Windows Credential Manager, and Linux
// Secret Service. There is no encrypted-file fallback: when the OS store is
// missing or refuses a write, the key lives in process memory until exit and
// the UI surfaces that status.
class SecretStore
{
public:
    enum class Status {
        Ok,
        NotFound,
        Refused,
        Unavailable,
        Failed,
    };

    struct ReadResult {
        Status status = Status::NotFound;
        QString value;
        QString error;
    };

    static QString backendName();
    static bool isAvailable();
    static bool exists(const QString &id);

    static bool read(const QString &id, QString *value, QString *error = nullptr);
    static ReadResult read(const QString &id);
    static bool write(const QString &id, const QString &value);
    static bool remove(const QString &id);
    static bool readFirst(const QStringList &ids, QString *value, QString *error = nullptr);

    static QString lastError();
    static Status lastStatus();
    static void forgetAllCached();
};

void secretStoreSetError(const QString &message);

bool secretStoreBackendAvailable();
QString secretStoreBackendName();
SecretStore::Status secretStoreBackendExists(const QString &id);
SecretStore::Status secretStoreBackendRead(const QString &id, QString *value);
SecretStore::Status secretStoreBackendWrite(const QString &id, const QString &value);
SecretStore::Status secretStoreBackendRemove(const QString &id);

}  // namespace gladtranslate
