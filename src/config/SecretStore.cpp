#include "config/SecretStore.h"

#include <QCoreApplication>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>

namespace gladtranslate {

namespace {

thread_local QString g_lastError;
thread_local SecretStore::Status g_lastStatus = SecretStore::Status::Ok;

QMutex g_cacheMutex;
QHash<QString, QString> g_cache;
quint64 g_cacheGeneration = 0;

}  // namespace

void secretStoreSetError(const QString &message)
{
    g_lastError = message;
}

QString SecretStore::backendName()
{
    return secretStoreBackendAvailable() ? secretStoreBackendName() : QString();
}

bool SecretStore::isAvailable()
{
    return secretStoreBackendAvailable();
}

bool SecretStore::exists(const QString &id)
{
    {
        QMutexLocker locker(&g_cacheMutex);
        const auto cached = g_cache.constFind(id);
        if (cached != g_cache.constEnd() && !cached.value().isEmpty())
            return true;
    }
    // Passive existence probes must not clobber status/error from explicit read/write calls.
    const Status prevStatus = g_lastStatus;
    const QString prevError = g_lastError;
    const Status status = secretStoreBackendExists(id);
    g_lastStatus = prevStatus;
    g_lastError = prevError;
    return status == Status::Ok;
}

bool SecretStore::read(const QString &id, QString *value, QString *error)
{
    if (id.isEmpty()) {
        secretStoreSetError(QCoreApplication::translate("SecretStore", "The secret has no name"));
        g_lastStatus = Status::Failed;
        if (error)
            *error = g_lastError;
        return false;
    }

    quint64 generation = 0;
    {
        QMutexLocker locker(&g_cacheMutex);
        const auto cached = g_cache.constFind(id);
        if (cached != g_cache.constEnd()) {
            if (value)
                *value = cached.value();
            secretStoreSetError(QString());
            g_lastStatus = cached.value().isEmpty() ? Status::NotFound : Status::Ok;
            if (error)
                error->clear();
            return !cached.value().isEmpty();
        }
        generation = g_cacheGeneration;
    }

    QString stored;
    const Status status = secretStoreBackendRead(id, &stored);
    g_lastStatus = status;
    if (status != Status::Ok) {
        if (error)
            *error = g_lastError;
        return false;
    }

    {
        QMutexLocker locker(&g_cacheMutex);
        if (g_cacheGeneration == generation)
            g_cache.insert(id, stored);
    }
    if (value)
        *value = stored;
    secretStoreSetError(QString());
    if (error)
        error->clear();
    return true;
}

SecretStore::ReadResult SecretStore::read(const QString &id)
{
    ReadResult result;
    read(id, &result.value, &result.error);
    result.status = g_lastStatus;
    return result;
}

bool SecretStore::write(const QString &id, const QString &value)
{
    if (id.isEmpty()) {
        secretStoreSetError(QCoreApplication::translate("SecretStore", "The secret has no name"));
        g_lastStatus = Status::Failed;
        return false;
    }

    const Status status = secretStoreBackendWrite(id, value);
    g_lastStatus = status;

    {
        QMutexLocker locker(&g_cacheMutex);
        ++g_cacheGeneration;
        g_cache.insert(id, value);
    }

    if (status != Status::Ok)
        return false;

    // Read directly from backend to verify the store persisted a readable item.
    QString readBack;
    const Status back = secretStoreBackendRead(id, &readBack);
    if (back == Status::Refused || back == Status::Unavailable) {
        g_lastStatus = back;
        return false;
    }
    if (back != Status::Ok || readBack != value) {
        secretStoreSetError(QCoreApplication::translate("SecretStore", "The secret store took the key but did not give it back"));
        g_lastStatus = Status::Failed;
        return false;
    }
    secretStoreSetError(QString());
    g_lastStatus = Status::Ok;
    return true;
}

bool SecretStore::remove(const QString &id)
{
    {
        QMutexLocker locker(&g_cacheMutex);
        ++g_cacheGeneration;
        g_cache.remove(id);
    }
    const Status status = secretStoreBackendRemove(id);
    {
        QMutexLocker locker(&g_cacheMutex);
        ++g_cacheGeneration;
        g_cache.remove(id);
    }
    g_lastStatus = status;
    return status == Status::Ok;
}

bool SecretStore::readFirst(const QStringList &ids, QString *value, QString *error)
{
    Status failure = Status::NotFound;
    QString reason;
    for (const QString &id : ids) {
        QString stored;
        QString why;
        if (read(id, &stored, &why) && !stored.isEmpty()) {
            if (value)
                *value = stored;
            g_lastStatus = Status::Ok;
            if (error)
                error->clear();
            return true;
        }
        if (!why.isEmpty() && failure == Status::NotFound) {
            failure = g_lastStatus;
            reason = why;
        }
    }
    if (value)
        value->clear();
    g_lastStatus = failure;
    if (error)
        *error = reason;
    return false;
}

void SecretStore::forgetAllCached()
{
    QMutexLocker locker(&g_cacheMutex);
    ++g_cacheGeneration;
    g_cache.clear();
}

QString SecretStore::lastError()
{
    return g_lastError;
}

SecretStore::Status SecretStore::lastStatus()
{
    return g_lastStatus;
}

}  // namespace gladtranslate
