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
#include <QSet>
#include <QStandardPaths>
#include <QUuid>
#include <QVariantMap>

namespace gladtranslate {

namespace {

constexpr int kSchemaVersion = 1;
constexpr qint64 kMaxGlossaryFileBytes = 10 * 1024 * 1024;

QString localPathFromUrl(const QUrl &url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

void parseEntriesArray(const QJsonArray &arr, QList<GlossaryEntry> &entriesOut)
{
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
}

QJsonArray serializeEntriesArray(const QList<GlossaryEntry> &entries)
{
    QJsonArray arr;
    for (const GlossaryEntry &entry : entries) {
        QJsonObject obj;
        obj.insert(QStringLiteral("source"), entry.source);
        obj.insert(QStringLiteral("target"), entry.target);
        if (!entry.note.isEmpty())
            obj.insert(QStringLiteral("note"), entry.note);
        arr.append(obj);
    }
    return arr;
}

bool checkSchemaVersion(const QJsonObject &root, QString &errorOut)
{
    const QJsonValue versionVal = root.value(QStringLiteral("schemaVersion"));
    if (versionVal.isUndefined() || versionVal.isNull())
        return true;
    const int version = versionVal.toInt(-1);
    if (version < 1 || version > kSchemaVersion) {
        errorOut = GlossaryStore::tr("Unsupported glossary schema version: %1").arg(version);
        return false;
    }
    return true;
}

bool parseJsonGlossary(const QByteArray &raw, QString &nameOut, QList<GlossaryEntry> &entriesOut, QString &errorOut)
{
    QJsonParseError parseError = {};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        errorOut = GlossaryStore::tr("Glossary file is not valid JSON: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = doc.object();
    if (!checkSchemaVersion(root, errorOut))
        return false;

    const QJsonValue entriesVal = root.value(QStringLiteral("entries"));
    if (!entriesVal.isArray()) {
        errorOut = GlossaryStore::tr("Glossary JSON file must contain an entries array");
        return false;
    }

    nameOut = root.value(QStringLiteral("name")).toString();
    parseEntriesArray(entriesVal.toArray(), entriesOut);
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

bool GlossaryStore::isSafeGlossaryId(const QString &id)
{
    if (id.isEmpty() || id == QLatin1String(".") || id == QLatin1String("..") || id.contains(QLatin1String("..")))
        return false;
    for (const QChar ch : id) {
        if (ch == QLatin1Char('/') || ch == QLatin1Char('\\') || ch == QLatin1Char(':'))
            return false;
        if (!(ch.isLetterOrNumber() || ch == QLatin1Char('-') || ch == QLatin1Char('_') || ch == QLatin1Char('.')))
            return false;
    }
    return true;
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

    for (const QStringView line : QStringView(content).tokenize(QLatin1Char('\n'))) {
        const QStringView trimmed = line.trimmed();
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
        QString candidate = QStringLiteral("%1 (%2)").arg(baseName).arg(n);
        if (!nameExists(candidate))
            return candidate;
    }
}

QString GlossaryStore::filePathFor(const QString &id) const
{
    if (!isSafeGlossaryId(id))
        return QString();
    const QDir dir(m_storageDir);
    const QString candidate = QDir::cleanPath(dir.filePath(id + QStringLiteral(".json")));
    const QString root = QDir::cleanPath(dir.absolutePath());
    const QString prefix = root.endsWith(QLatin1Char('/')) ? root : (root + QLatin1Char('/'));
    if (!candidate.startsWith(prefix))
        return QString();
    return candidate;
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
    QSet<QString> seenIds;
    for (const QString &fileName : files) {
        QFile file(dir.filePath(fileName));
        if (!file.open(QIODevice::ReadOnly))
            continue;

        QJsonParseError parseError = {};
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
            continue;

        const QJsonObject root = doc.object();
        QString schemaError;
        if (!checkSchemaVersion(root, schemaError))
            continue;

        Glossary glossary;
        const QString fileStem = QFileInfo(fileName).completeBaseName();
        const QString rawId = root.value(QStringLiteral("id")).toString();
        glossary.id = isSafeGlossaryId(rawId) ? rawId : fileStem;
        if (!isSafeGlossaryId(glossary.id) || seenIds.contains(glossary.id))
            continue;
        seenIds.insert(glossary.id);

        glossary.name = root.value(QStringLiteral("name")).toString();
        if (glossary.name.isEmpty())
            glossary.name = glossary.id;

        parseEntriesArray(root.value(QStringLiteral("entries")).toArray(), glossary.entries);
        m_glossaries.append(glossary);
    }

    std::sort(m_glossaries.begin(), m_glossaries.end(), [](const Glossary &a, const Glossary &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    refreshModel();
}

bool GlossaryStore::writeGlossaryFile(const Glossary &glossary)
{
    const QString targetPath = filePathFor(glossary.id);
    if (targetPath.isEmpty()) {
        setLastError(tr("Invalid glossary identifier: %1").arg(glossary.id));
        return false;
    }

    QDir dir(m_storageDir);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        setLastError(tr("Could not create glossary directory: %1").arg(m_storageDir));
        return false;
    }

    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), kSchemaVersion);
    root.insert(QStringLiteral("id"), glossary.id);
    root.insert(QStringLiteral("name"), glossary.name);
    root.insert(QStringLiteral("entries"), serializeEntriesArray(glossary.entries));

    QSaveFile file(targetPath);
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
    m_listModel->appendGlossary(glossary);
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
    m_listModel->updateGlossary(idx, updated);
    emit glossariesChanged();
    return true;
}

bool GlossaryStore::deleteGlossary(const QString &id)
{
    const int idx = indexOf(id);
    if (idx < 0)
        return false;

    const QString path = filePathFor(id);
    if (path.isEmpty()) {
        setLastError(tr("Invalid glossary identifier: %1").arg(id));
        return false;
    }
    if (QFile::exists(path) && !QFile::remove(path)) {
        setLastError(tr("Could not remove glossary file: %1").arg(path));
        return false;
    }

    m_glossaries.removeAt(idx);
    m_listModel->removeGlossaryAt(idx);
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
    m_listModel->updateGlossary(idx, updated);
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

bool GlossaryStore::readImportFile(const QUrl &fileUrl, QString &jsonNameOut, QList<GlossaryEntry> &entriesOut)
{
    const QString path = localPathFromUrl(fileUrl);
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        setLastError(tr("Unable to open %1: not a regular file").arg(info.fileName()));
        return false;
    }
    if (info.size() > kMaxGlossaryFileBytes) {
        setLastError(tr("Glossary file %1 is too large (maximum %2 MB)").arg(info.fileName()).arg(kMaxGlossaryFileBytes / (1024 * 1024)));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setLastError(tr("Unable to open %1: %2").arg(info.fileName(), file.errorString()));
        return false;
    }

    const QByteArray raw = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        setLastError(tr("Unable to read %1: %2").arg(info.fileName(), file.errorString()));
        return false;
    }

    jsonNameOut.clear();
    entriesOut.clear();
    if (info.suffix().toLower() == QLatin1String("json")) {
        QString parseError;
        if (!parseJsonGlossary(raw, jsonNameOut, entriesOut, parseError)) {
            setLastError(parseError);
            return false;
        }
    } else {
        const QString content = QString::fromUtf8(raw);
        entriesOut = Glossary::parseDelimited(content, delimiterForContent(path, content));
    }

    if (entriesOut.isEmpty()) {
        setLastError(tr("No glossary entries found in %1").arg(info.fileName()));
        return false;
    }
    return true;
}

bool GlossaryStore::importFile(const QString &id, const QUrl &fileUrl)
{
    if (indexOf(id) < 0)
        return false;

    QString unusedName;
    QList<GlossaryEntry> parsed;
    if (!readImportFile(fileUrl, unusedName, parsed))
        return false;
    return updateEntries(id, parsed);
}

QString GlossaryStore::importGlossaryFile(const QUrl &fileUrl)
{
    const QFileInfo info(localPathFromUrl(fileUrl));
    QString jsonName;
    QList<GlossaryEntry> entries;
    if (!readImportFile(fileUrl, jsonName, entries))
        return QString();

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
    m_listModel->appendGlossary(glossary);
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
        root.insert(QStringLiteral("entries"), serializeEntriesArray(found->entries));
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
