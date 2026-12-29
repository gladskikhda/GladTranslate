#pragma once

#include <optional>

#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>

#include "core/Glossary.h"

namespace gladtranslate {

class GlossaryListModel;

class GlossaryStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(gladtranslate::GlossaryListModel *listModel READ listModel CONSTANT)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit GlossaryStore(const QString &storageDir = QString(), QObject *parent = nullptr);

    Q_INVOKABLE QString createGlossary(const QString &name);
    Q_INVOKABLE bool renameGlossary(const QString &id, const QString &name);
    Q_INVOKABLE bool deleteGlossary(const QString &id);
    bool updateEntries(const QString &id, const QList<GlossaryEntry> &entries);
    Q_INVOKABLE bool updateEntriesVariant(const QString &id, const QVariantList &entries);
    Q_INVOKABLE QVariantList entriesVariant(const QString &id) const;

    Q_INVOKABLE bool importFile(const QString &id, const QUrl &fileUrl);
    Q_INVOKABLE QString importGlossaryFile(const QUrl &fileUrl);
    Q_INVOKABLE bool exportFile(const QString &id, const QUrl &fileUrl);

    std::optional<Glossary> findById(const QString &id) const;
    QList<Glossary> glossaries() const { return m_glossaries; }
    GlossaryListModel *listModel() const { return m_listModel; }
    QString storageDir() const { return m_storageDir; }
    QString lastError() const { return m_lastError; }

    void reload();

signals:
    void glossariesChanged();
    void lastErrorChanged();

private:
    static QString defaultStorageDir();
    static bool isSafeGlossaryId(const QString &id);
    static QChar delimiterForPath(const QString &path);
    static QChar delimiterForContent(const QString &path, const QString &content);
    bool readImportFile(const QUrl &fileUrl, QString &jsonNameOut, QList<GlossaryEntry> &entriesOut);
    QString uniqueNameFor(const QString &baseName) const;
    QString filePathFor(const QString &id) const;
    bool writeGlossaryFile(const Glossary &glossary);
    void setLastError(const QString &error);
    int indexOf(const QString &id) const;
    void refreshModel();

    QString m_storageDir;
    QList<Glossary> m_glossaries;
    GlossaryListModel *m_listModel = nullptr;
    QString m_lastError;
};

}  // namespace gladtranslate
