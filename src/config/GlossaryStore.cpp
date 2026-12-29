#include "config/GlossaryStore.h"

#include "config/GlossaryListModel.h"

#include <algorithm>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>
#include <QVariantMap>

namespace gladtranslate {

namespace {

constexpr int kSchemaVersion = 1;

QString localPathFromUrl(const QUrl &url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

bool parseJsonGlossary(const QByteArray &raw, QString &nameOut, QList<GlossaryEntry> &entriesOut, QString &errorOut)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        errorOut = GlossaryStore::tr("Glossary file is not valid JSON: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonValue entriesVal = root.value(QStringLiteral("entries"));
    if (!entriesVal.isArray()) {
        errorOut = GlossaryStore::tr("Glossary JSON file must contain an entries array");
        return false;
    }

    nameOut = root.value(QStringLiteral("name")).toString();
    const QJsonArray arr = entriesVal.toArray();
    entriesOut.clear();
    entriesOut.reserve(arr.size());
    for (const QJsonValue &val : arr) {
        if (!val.isObject())
            continue;
        const QJsonObject obj = val.toObject();
        GlossaryEntry entry;
        entry.source = obj.value(QStringLiteral("source")).toString();
        entry.target = obj.value(QStringLiteral("target")).toString();
        entry.note = obj.value(QStringLiteral("note")).toString();
        if (!entry.source.isEmpty())
            entriesOut.append(entry);
    }
    return true;
}

}  // namespace

GlossaryStore::GlossaryStore(const QString &storageDir, QObject *parent)
    : QObject(parent), m_storageDir(storageDir.isEmpty() ? defaultStorageDir() : storageDir), m_listModel(new GlossaryListModel(this))
{
    reload();
}

QString GlossaryStore::defaultStorageDir()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(base).filePath(QStringLiteral("glossaries"));
}

QChar GlossaryStore::delimiterForPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("csv"))
        return QLatin1Char(',');
    return QLatin1Char('\t');
}

QChar GlossaryStore::delimiterForContent(const QString &path, const QString &content)
{
    if (QFileInfo(path).suffix().toLower() != QLatin1String("csv"))
        return QLatin1Char('\t');

    const QStringList lines = content.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty())
            continue;
        if (trimmed.contains(QLatin1Char(';')) && !trimmed.contains(QLatin1Char(',')))
            return QLatin1Char(';');
        break;
    }
    return QLatin1Char(',');
}

QString GlossaryStore::uniqueNameFor(const QString &baseName) const
{
    auto nameExists = [this](const QString &candidate) {
        for (const Glossary &glossary : m_glossaries) {
            if (glossary.name.compare(candidate, Qt::CaseInsensitive) == 0)
                return true;
        }
        return false;
    };

    if (!nameExists(baseName))
        return baseName;
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1 (%2)").arg(baseName).arg(n);
        if (!nameExists(candidate))
            return candidate;
    }
}

QString GlossaryStore::filePathFor(const QString &id) const
{
    return QDir(m_storageDir).filePath(id + QStringLiteral(".json"));
}

void GlossaryStore::setLastError(const QString &error)
{
    if (m_lastError == error)
        return;
    m_lastError = error;
    emit lastErrorChanged();
}

int GlossaryStore::indexOf(const QString &id) const
{
    for (int i = 0; i < m_glossaries.size(); ++i) {
        if (m_glossaries.at(i).id == id)
            return i;
    }
    return -1;
}

void GlossaryStore::refreshModel()
{
    m_listModel->resetFrom(m_glossaries);
}

void GlossaryStore::reload()
{
    m_glossaries.clear();
    QDir dir(m_storageDir);
    if (!dir.exists()) {
        refreshModel();
        return;
    }

    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QString &fileName : files) {
        QFile file(dir.filePath(fileName));
        if (!file.open(QIODevice::ReadOnly))
            continue;

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
            continue;

        const QJsonObject root = doc.object();
        Glossary glossary;
        glossary.id = root.value(QStringLiteral("id")).toString();
        if (glossary.id.isEmpty())
            glossary.id = QFileInfo(fileName).completeBaseName();
        glossary.name = root.value(QStringLiteral("name")).toString();
        if (glossary.name.isEmpty())
            glossary.name = glossary.id;

        const QJsonArray arr = root.value(QStringLiteral("entries")).toArray();
        glossary.entries.reserve(arr.size());
        for (const QJsonValue &val : arr) {
            if (!val.isObject())
                continue;
            const QJsonObject obj = val.toObject();
            GlossaryEntry entry;
            entry.source = obj.value(QStringLiteral("source")).toString();
            entry.target = obj.value(QStringLiteral("target")).toString();
            entry.note = obj.value(QStringLiteral("note")).toString();
            if (!entry.source.isEmpty())
                glossary.entries.append(entry);
        }

        m_glossaries.append(glossary);
    }

    std::sort(m_glossaries.begin(), m_glossaries.end(), [](const Glossary &a, const Glossary &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    refreshModel();
}

bool GlossaryStore::writeGlossaryFile(const Glossary &glossary)
{
    QDir dir(m_storageDir);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        setLastError(tr("Could not create glossary directory: %1").arg(m_storageDir));
        return false;
    }

    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), kSchemaVersion);
    root.insert(QStringLiteral("id"), glossary.id);
    root.insert(QStringLiteral("name"), glossary.name);

    QJsonArray arr;
    for (const GlossaryEntry &entry : glossary.entries) {
        QJsonObject obj;
        obj.insert(QStringLiteral("source"), entry.source);
        obj.insert(QStringLiteral("target"), entry.target);
        if (!entry.note.isEmpty())
            obj.insert(QStringLiteral("note"), entry.note);
        arr.append(obj);
    }
    root.insert(QStringLiteral("entries"), arr);

    QSaveFile file(filePathFor(glossary.id));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setLastError(file.errorString());
        return false;
    }

    const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(data) != data.size() || !file.commit()) {
        setLastError(file.errorString());
        return false;
    }

    setLastError(QString());
    return true;
}

QString GlossaryStore::createGlossary(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        setLastError(tr("Glossary name cannot be empty"));
        return QString();
    }

    Glossary glossary;
    glossary.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    glossary.name = trimmed;

    if (!writeGlossaryFile(glossary))
        return QString();

    m_glossaries.append(glossary);
    refreshModel();
    emit glossariesChanged();
    return glossary.id;
}

bool GlossaryStore::renameGlossary(const QString &id, const QString &name)
{
    const int idx = indexOf(id);
    const QString trimmed = name.trimmed();
    if (idx < 0 || trimmed.isEmpty())
        return false;

    Glossary updated = m_glossaries.at(idx);
    updated.name = trimmed;
    if (!writeGlossaryFile(updated))
        return false;

    m_glossaries[idx] = updated;
    refreshModel();
    emit glossariesChanged();
    return true;
}

bool GlossaryStore::deleteGlossary(const QString &id)
{
    const int idx = indexOf(id);
    if (idx < 0)
        return false;

    const QString path = filePathFor(id);
    if (QFile::exists(path) && !QFile::remove(path)) {
        setLastError(tr("Could not remove glossary file: %1").arg(path));
        return false;
    }

    m_glossaries.removeAt(idx);
    refreshModel();
    emit glossariesChanged();
    setLastError(QString());
    return true;
}

bool GlossaryStore::updateEntries(const QString &id, const QList<GlossaryEntry> &entries)
{
    const int idx = indexOf(id);
    if (idx < 0)
        return false;

    Glossary updated = m_glossaries.at(idx);
    updated.entries = entries;
    if (!writeGlossaryFile(updated))
        return false;

    m_glossaries[idx] = updated;
    refreshModel();
    emit glossariesChanged();
    return true;
}

bool GlossaryStore::updateEntriesVariant(const QString &id, const QVariantList &entries)
{
    QList<GlossaryEntry> list;
    list.reserve(entries.size());
    for (const QVariant &item : entries) {
        const QVariantMap map = item.toMap();
        GlossaryEntry entry;
        entry.source = map.value(QStringLiteral("source")).toString();
        entry.target = map.value(QStringLiteral("target")).toString();
        entry.note = map.value(QStringLiteral("note")).toString();
        if (!entry.source.isEmpty())
            list.append(entry);
    }
    return updateEntries(id, list);
}

QVariantList GlossaryStore::entriesVariant(const QString &id) const
{
    const auto found = findById(id);
    if (!found.has_value())
        return {};
    QVariantList list;
    list.reserve(found->entries.size());
    for (const GlossaryEntry &entry : found->entries) {
        list.append(QVariantMap{
            {QStringLiteral("source"), entry.source},
            {QStringLiteral("target"), entry.target},
            {QStringLiteral("note"), entry.note},
        });
    }
    return list;
}

bool GlossaryStore::importFile(const QString &id, const QUrl &fileUrl)
{
    if (indexOf(id) < 0)
        return false;

    const QString path = localPathFromUrl(fileUrl);
    const QFileInfo info(path);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setLastError(tr("Unable to open %1: %2").arg(info.fileName(), file.errorString()));
        return false;
    }

    const QByteArray raw = file.readAll();
    QList<GlossaryEntry> parsed;
    if (info.suffix().toLower() == QLatin1String("json")) {
        QString unusedName;
        QString parseError;
        if (!parseJsonGlossary(raw, unusedName, parsed, parseError)) {
            setLastError(parseError);
            return false;
        }
    } else {
        const QString content = QString::fromUtf8(raw);
        parsed = Glossary::parseDelimited(content, delimiterForContent(path, content));
    }
    return updateEntries(id, parsed);
}

QString GlossaryStore::importGlossaryFile(const QUrl &fileUrl)
{
    const QString path = localPathFromUrl(fileUrl);
    const QFileInfo info(path);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setLastError(tr("Unable to open %1: %2").arg(info.fileName(), file.errorString()));
        return QString();
    }

    const QByteArray raw = file.readAll();
    QString jsonName;
    QList<GlossaryEntry> entries;
    if (info.suffix().toLower() == QLatin1String("json")) {
        QString parseError;
        if (!parseJsonGlossary(raw, jsonName, entries, parseError)) {
            setLastError(parseError);
            return QString();
        }
    } else {
        const QString content = QString::fromUtf8(raw);
        entries = Glossary::parseDelimited(content, delimiterForContent(path, content));
    }

    if (entries.isEmpty()) {
        setLastError(tr("No glossary entries found in %1").arg(info.fileName()));
        return QString();
    }

    QString baseName = jsonName.trimmed();
    if (baseName.isEmpty())
        baseName = info.completeBaseName().trimmed();
    if (baseName.isEmpty())
        baseName = tr("Imported glossary");

    Glossary glossary;
    glossary.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    glossary.name = uniqueNameFor(baseName);
    glossary.entries = std::move(entries);

    if (!writeGlossaryFile(glossary))
        return QString();

    m_glossaries.append(glossary);
    refreshModel();
    emit glossariesChanged();
    return glossary.id;
}

bool GlossaryStore::exportFile(const QString &id, const QUrl &fileUrl)
{
    const auto found = findById(id);
    if (!found.has_value())
        return false;

    const QString path = localPathFromUrl(fileUrl);
    const QFileInfo info(path);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setLastError(tr("Unable to save %1: %2").arg(info.fileName(), file.errorString()));
        return false;
    }

    QByteArray data;
    if (info.suffix().toLower() == QLatin1String("json")) {
        QJsonObject root;
        root.insert(QStringLiteral("schemaVersion"), kSchemaVersion);
        root.insert(QStringLiteral("name"), found->name);
        QJsonArray arr;
        for (const GlossaryEntry &entry : found->entries) {
            QJsonObject obj;
            obj.insert(QStringLiteral("source"), entry.source);
            obj.insert(QStringLiteral("target"), entry.target);
            if (!entry.note.isEmpty())
                obj.insert(QStringLiteral("note"), entry.note);
            arr.append(obj);
        }
        root.insert(QStringLiteral("entries"), arr);
        data = QJsonDocument(root).toJson(QJsonDocument::Indented);
    } else {
        data = Glossary::toDelimited(found->entries, delimiterForPath(path)).toUtf8();
    }

    if (file.write(data) != data.size() || !file.commit()) {
        setLastError(tr("Unable to save %1: %2").arg(info.fileName(), file.errorString()));
        return false;
    }
    setLastError(QString());
    return true;
}

std::optional<Glossary> GlossaryStore::findById(const QString &id) const
{
    const int idx = indexOf(id);
    if (idx < 0)
        return std::nullopt;
    return m_glossaries.at(idx);
}

}  // namespace gladtranslate
