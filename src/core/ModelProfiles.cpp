#include "core/ModelProfiles.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QObject>
#include <QSet>

using gladllm::LaunchProfile;

namespace gladtranslate {

namespace {

QString trProfile(const char *text)
{
    return QCoreApplication::translate("ModelProfiles", text);
}

ModelProfiles::Module readModule(const QJsonObject &object, QString &error)
{
    ModelProfiles::Module module;
    if (object.isEmpty())
        return module;
    module.id = object.value(QStringLiteral("id")).toString();
    module.file = object.value(QStringLiteral("file")).toString();
    module.sha256 = object.value(QStringLiteral("sha256")).toString().toLower();
    module.repo = object.value(QStringLiteral("repo")).toString();
    module.revision = object.value(QStringLiteral("revision")).toString();
    module.sizeBytes = static_cast<qint64>(object.value(QStringLiteral("sizeBytes")).toDouble(0));
    if (module.sizeBytes < 0) {
        error = trProfile("Model profile %1 has a module with negative sizeBytes").arg(module.id);
        return module;
    }
    if (module.file.isEmpty()) {
        error = trProfile("Model profile %1 has a module without a file name").arg(module.id);
        return module;
    }
    return module;
}

ModelProfiles::Files readFiles(const QJsonObject &root, const QString &profileId, QString &error)
{
    ModelProfiles::Files files;
    const QJsonObject object = root.value(QStringLiteral("files")).toObject();
    if (object.isEmpty())
        return files;

    files.repo = object.value(QStringLiteral("repo")).toString();
    files.revision = object.value(QStringLiteral("revision")).toString();
    if (files.repo.isEmpty()) {
        error = trProfile("Model profile %1 has files without a repo").arg(profileId);
        return files;
    }

    const QJsonArray quantsArray = object.value(QStringLiteral("quants")).toArray();
    for (const QJsonValue &value : quantsArray) {
        const QJsonObject entry = value.toObject();
        ModelProfiles::Quant quant;
        quant.id = entry.value(QStringLiteral("id")).toString();
        quant.file = entry.value(QStringLiteral("file")).toString();
        quant.sha256 = entry.value(QStringLiteral("sha256")).toString().toLower();
        quant.sizeBytes = static_cast<qint64>(entry.value(QStringLiteral("sizeBytes")).toDouble(0));
        if (quant.id.isEmpty() || quant.file.isEmpty() || quant.sizeBytes < 0) {
            error = trProfile("Model profile %1 has an invalid quantization entry").arg(profileId);
            return files;
        }
        files.quants.append(quant);
    }
    if (files.quants.isEmpty()) {
        error = trProfile("Model profile %1 has no quantizations").arg(profileId);
        return files;
    }

    files.mmproj = readModule(object.value(QStringLiteral("mmproj")).toObject(), error);
    if (!error.isEmpty())
        return files;
    files.mtp = readModule(object.value(QStringLiteral("mtp")).toObject(), error);
    return files;
}

ModelProfiles::Memory readMemory(const QJsonObject &root)
{
    ModelProfiles::Memory memory;
    const QJsonObject object = root.value(QStringLiteral("memory")).toObject();
    if (object.isEmpty())
        return memory;
    memory.nLayer = object.value(QStringLiteral("nLayer")).toInt(0);
    memory.nKvLayers = object.value(QStringLiteral("nKvLayers")).toInt(0);
    memory.nHead = object.value(QStringLiteral("nHead")).toInt(0);
    memory.nKvHead = object.value(QStringLiteral("nKvHead")).toInt(0);
    memory.headDim = object.value(QStringLiteral("headDim")).toInt(0);
    memory.nEmbd = object.value(QStringLiteral("nEmbd")).toInt(0);
    memory.nFf = object.value(QStringLiteral("nFf")).toInt(0);
    memory.nMoeLayers = object.value(QStringLiteral("nMoeLayers")).toInt(0);
    memory.nExpertUsed = object.value(QStringLiteral("nExpertUsed")).toInt(0);
    memory.nExpertFf = object.value(QStringLiteral("nExpertFf")).toInt(0);
    memory.visionTokens = object.value(QStringLiteral("visionTokens")).toInt(0);
    memory.visionBytesPerToken = static_cast<qint64>(object.value(QStringLiteral("visionBytesPerToken")).toDouble(0));
    memory.visionBufferBytes = static_cast<qint64>(object.value(QStringLiteral("visionBufferBytes")).toDouble(0));
    memory.workingSetBytesPerToken = static_cast<qint64>(object.value(QStringLiteral("workingSetBytesPerToken")).toDouble(0));
    memory.workingSetContextBytes = static_cast<qint64>(object.value(QStringLiteral("workingSetContextBytes")).toDouble(0));
    memory.kvBytesPerToken = static_cast<qint64>(object.value(QStringLiteral("kvBytesPerToken")).toDouble(0));
    memory.kvBytesFixed = static_cast<qint64>(object.value(QStringLiteral("kvBytesFixed")).toDouble(0));
    memory.draftBytes = static_cast<qint64>(object.value(QStringLiteral("draftBytes")).toDouble(0));
    memory.draftKvBytesPerToken = static_cast<qint64>(object.value(QStringLiteral("draftKvBytesPerToken")).toDouble(0));
    memory.draftContextBytes = static_cast<qint64>(object.value(QStringLiteral("draftContextBytes")).toDouble(0));
    memory.cpuOffload = object.value(QStringLiteral("cpuOffload")).toBool(false);
    memory.ramHeadroomBytes = static_cast<qint64>(object.value(QStringLiteral("ramHeadroomBytes")).toDouble(0));
    memory.valid = memory.nEmbd > 0;
    return memory;
}

ModelProfiles::TranslateRole readTranslateRole(const QJsonObject &roleObject, const QString &profileId, QString &error)
{
    ModelProfiles::TranslateRole role;
    role.alias = roleObject.value(QStringLiteral("alias")).toString();
    role.isDefault = roleObject.value(QStringLiteral("default")).toBool(false);
    role.defaultRank = roleObject.value(QStringLiteral("defaultRank")).toInt(0);
    role.wireProtocol = roleObject.value(QStringLiteral("wireProtocol")).toString(QStringLiteral("chat"));
    if (role.wireProtocol != QLatin1String("chat") && role.wireProtocol != QLatin1String("completion")) {
        error = trProfile("Model profile %1 has an unsupported wireProtocol: %2").arg(profileId, role.wireProtocol);
        return role;
    }
    role.endpoint = roleObject.value(QStringLiteral("endpoint")).toString();
    if (!role.endpoint.isEmpty() && !role.endpoint.startsWith(QLatin1Char('/'))) {
        error = trProfile("Model profile %1 has an endpoint without leading '/': %2").arg(profileId, role.endpoint);
        return role;
    }
    const bool defaultTrimLeading = (role.wireProtocol == QLatin1String("completion"));
    role.trimsLeadingWhitespace = roleObject.value(QStringLiteral("trimsLeadingWhitespace")).toBool(defaultTrimLeading);
    role.maxOutput = roleObject.value(QStringLiteral("maxOutput")).toInt(0);
    role.maxContextTokens = roleObject.value(QStringLiteral("maxContextTokens")).toInt(0);
    if (role.maxOutput < 0 || role.maxContextTokens < 0) {
        error = trProfile("Model profile %1 has negative token limits").arg(profileId);
        return role;
    }
    role.visionSupported = roleObject.value(QStringLiteral("vision")).toObject().value(QStringLiteral("supported")).toBool(false);

    const QJsonObject languages = roleObject.value(QStringLiteral("languages")).toObject();
    if (!languages.isEmpty()) {
        role.autoDetectSource = languages.value(QStringLiteral("autoDetectSource")).toBool(false);
        role.languageMode = languages.value(QStringLiteral("mode")).toString(QStringLiteral("list"));
        if (role.languageMode != QLatin1String("list") && role.languageMode != QLatin1String("pairs")) {
            error = trProfile("Model profile %1 has an unsupported language mode: %2").arg(profileId, role.languageMode);
            return role;
        }
        if (role.languageMode == QLatin1String("pairs")) {
            const QJsonArray pairsArray = languages.value(QStringLiteral("pairs")).toArray();
            for (const QJsonValue &pairValue : pairsArray) {
                const QJsonArray pair = pairValue.toArray();
                if (pair.size() != 2 || !pair[0].isString() || !pair[1].isString()) {
                    error = trProfile("Model profile %1 has a malformed language pair").arg(profileId);
                    return role;
                }
                role.languagePairs.append({pair[0].toString(), pair[1].toString()});
            }
        } else {
            const QJsonArray codesArray = languages.value(QStringLiteral("codes")).toArray();
            for (const QJsonValue &codeValue : codesArray) {
                if (codeValue.isString())
                    role.languageCodes.append(codeValue.toString());
            }
        }
        const QJsonObject headers = languages.value(QStringLiteral("targetHeaders")).toObject();
        for (auto it = headers.constBegin(); it != headers.constEnd(); ++it)
            role.targetHeaders.insert(it.key(), it.value().toString());
    }

    const QJsonObject styles = roleObject.value(QStringLiteral("styles")).toObject();
    role.stylesSupported = styles.value(QStringLiteral("supported")).toBool(false);
    const QJsonArray presetsArray = styles.value(QStringLiteral("presets")).toArray();
    for (const QJsonValue &presetValue : presetsArray) {
        const QJsonObject presetObject = presetValue.toObject();
        ModelProfiles::StylePreset preset;
        preset.id = presetObject.value(QStringLiteral("id")).toString();
        preset.titleEn = presetObject.value(QStringLiteral("titleEn")).toString();
        preset.titleRu = presetObject.value(QStringLiteral("titleRu")).toString();
        preset.prompt = presetObject.value(QStringLiteral("prompt")).toString();
        const QJsonArray targetLangsArray = presetObject.value(QStringLiteral("targetLangs")).toArray();
        for (const QJsonValue &langVal : targetLangsArray) {
            if (langVal.isString() && !langVal.toString().isEmpty())
                preset.targetLangs.append(langVal.toString());
        }
        if (preset.id.isEmpty()) {
            error = trProfile("Model profile %1 has a style preset without an id").arg(profileId);
            return role;
        }
        role.styles.append(preset);
    }

    const QJsonObject glossary = roleObject.value(QStringLiteral("glossary")).toObject();
    role.glossarySupported = glossary.value(QStringLiteral("supported")).toBool(false);
    role.glossaryHeader = glossary.value(QStringLiteral("header")).toString();
    role.glossaryEntryTemplate = glossary.value(QStringLiteral("entryTemplate")).toString();
    role.glossarySeparator = glossary.value(QStringLiteral("separator")).toString();
    role.glossaryFooter = glossary.value(QStringLiteral("footer")).toString();

    const QJsonObject prompts = roleObject.value(QStringLiteral("prompts")).toObject();
    role.systemPrompt = prompts.value(QStringLiteral("system")).toString();
    role.userPrompt = prompts.value(QStringLiteral("user")).toString();
    role.userPromptWithSource = prompts.value(QStringLiteral("userWithSource")).toString();
    role.imageUserPrompt = prompts.value(QStringLiteral("imageUser")).toString();
    role.imageUserPromptWithSource = prompts.value(QStringLiteral("imageUserWithSource")).toString();
    role.completionPrompt = prompts.value(QStringLiteral("completion")).toString();
    role.completionPromptWithSource = prompts.value(QStringLiteral("completionWithSource")).toString();

    role.launch = LaunchProfile::parseParameters(roleObject.value(QStringLiteral("launch")).toArray(), error, trProfile("Model profile"));
    if (!error.isEmpty())
        return role;
    role.request = RequestProfile::parseParameters(roleObject.value(QStringLiteral("request")).toArray(), error, trProfile("Model profile request"));
    return role;
}

ModelProfiles::Profile readProfile(const QJsonObject &root, QString &error)
{
    ModelProfiles::Profile profile;
    profile.id = root.value(QStringLiteral("id")).toString();
    if (profile.id.isEmpty()) {
        error = trProfile("A model profile has an empty id");
        return profile;
    }
    profile.title = root.value(QStringLiteral("title")).toString();
    if (profile.title.isEmpty())
        profile.title = profile.id;
    profile.minBuild = root.value(QStringLiteral("minBuild")).toString();
    profile.license = root.value(QStringLiteral("license")).toString();
    profile.runtimeNote = root.value(QStringLiteral("runtimeNote")).toString();
    profile.isDefault = root.value(QStringLiteral("default")).toBool(false);
    profile.externalOnly = root.value(QStringLiteral("externalOnly")).toBool(false);
    profile.files = readFiles(root, profile.id, error);
    if (!error.isEmpty())
        return profile;

    const QJsonObject provenance = root.value(QStringLiteral("provenance")).toObject();
    const QJsonObject source = provenance.value(QStringLiteral("source")).toObject();
    const QJsonObject converter = provenance.value(QStringLiteral("converter")).toObject();
    const QJsonObject published = provenance.value(QStringLiteral("published")).toObject();
    profile.provenance.sourceRepo = source.value(QStringLiteral("repo")).toString();
    profile.provenance.sourceRevision = source.value(QStringLiteral("revision")).toString();
    profile.provenance.sourceLicense = source.value(QStringLiteral("license")).toString();
    profile.provenance.sourceWeightsSha256 = source.value(QStringLiteral("weightsSha256")).toString();
    profile.provenance.converterTool = converter.value(QStringLiteral("tool")).toString();
    profile.provenance.converterRef = converter.value(QStringLiteral("ref")).toString();
    profile.provenance.converterScript = converter.value(QStringLiteral("script")).toString();
    profile.provenance.publishedRepo = published.value(QStringLiteral("repo")).toString();
    profile.provenance.publishedRevision = published.value(QStringLiteral("revision")).toString();

    profile.memory = readMemory(root);

    const QJsonObject roles = root.value(QStringLiteral("roles")).toObject();
    for (auto it = roles.constBegin(); it != roles.constEnd(); ++it) {
        ModelProfiles::TranslateRole role = readTranslateRole(it.value().toObject(), profile.id, error);
        if (!error.isEmpty())
            return profile;
        profile.roles.insert(it.key(), role);
    }
    return profile;
}

bool readProfileFile(const QString &path, ModelProfiles::Profile &out, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = trProfile("Unable to read %1: %2").arg(path, file.errorString());
        return false;
    }
    QJsonParseError parseError = {};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        error = trProfile("%1 is malformed: %2").arg(path, parseError.errorString());
        return false;
    }
    QString profileError;
    out = readProfile(doc.object(), profileError);
    if (!profileError.isEmpty()) {
        error = trProfile("%1: %2").arg(path, profileError);
        return false;
    }
    return true;
}

struct ProfileRegistry {
    QList<ModelProfiles::Profile> profiles;
    QHash<QString, const ModelProfiles::Profile *> byId;
    bool loaded = false;
};

ProfileRegistry &rawRegistry()
{
    static ProfileRegistry registry;
    return registry;
}

void storeRegistryProfiles(ProfileRegistry &registry, QList<ModelProfiles::Profile> profiles)
{
    registry.profiles = std::move(profiles);
    registry.byId.clear();
    registry.byId.reserve(registry.profiles.size());
    for (const ModelProfiles::Profile &profile : registry.profiles)
        registry.byId.insert(profile.id, &profile);
    registry.loaded = true;
}

const ProfileRegistry &profileRegistry()
{
    ProfileRegistry &registry = rawRegistry();
    if (!registry.loaded) {
        QString error;
        QList<ModelProfiles::Profile> builtIn = ModelProfiles::loadBuiltIn(error);
        if (!error.isEmpty())
            qWarning("ModelProfiles: %s", qUtf8Printable(error));
        storeRegistryProfiles(registry, std::move(builtIn));
    }
    return registry;
}

}  // namespace

QList<ModelProfiles::Profile> ModelProfiles::loadFrom(const QString &directory, QString &error)
{
    QList<Profile> out;
    QDir dir(directory);
    if (!dir.exists()) {
        error = trProfile("Model profile directory not found: %1").arg(directory);
        return out;
    }

    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QString &name : files) {
        Profile profile;
        if (!readProfileFile(dir.filePath(name), profile, error)) {
            out.clear();
            return out;
        }
        if (find(out, profile.id)) {
            error = trProfile("Duplicate model profile id: %1").arg(profile.id);
            out.clear();
            return out;
        }
        out.append(profile);
    }
    return out;
}

QList<ModelProfiles::Profile> ModelProfiles::loadMerged(const QString &builtInDir, const QString &userDir, QStringList &warnings)
{
    QList<Profile> out;
    QHash<QString, qsizetype> indexById;

    auto loadDir = [&](const QString &dirPath, bool allowOverride, bool warnIfMissing) {
        if (dirPath.isEmpty())
            return;
        QDir dir(dirPath);
        if (!dir.exists()) {
            if (warnIfMissing)
                warnings.append(trProfile("Model profile directory not found: %1").arg(dirPath));
            return;
        }
        const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
        for (const QString &name : files) {
            Profile profile;
            QString error;
            if (!readProfileFile(dir.filePath(name), profile, error)) {
                warnings.append(error);
                continue;
            }
            const auto existing = indexById.constFind(profile.id);
            if (existing != indexById.constEnd()) {
                if (allowOverride)
                    out[existing.value()] = profile;
                else
                    warnings.append(trProfile("Duplicate model profile id: %1").arg(profile.id));
            } else {
                indexById.insert(profile.id, out.size());
                out.append(profile);
            }
        }
    };

    loadDir(builtInDir, false, true);
    loadDir(userDir, true, false);
    return out;
}

QList<ModelProfiles::Profile> ModelProfiles::loadBuiltIn(QString &error)
{
    return loadFrom(QString::fromUtf8(kResourceDir), error);
}

QList<ModelProfiles::Profile> ModelProfiles::loadInstance(const QString &userDir, QStringList *warnings)
{
    QStringList localWarnings;
    QList<Profile> merged = loadMerged(QString::fromUtf8(kResourceDir), userDir, localWarnings);
    for (const QString &warning : localWarnings)
        qWarning("ModelProfiles: %s", qUtf8Printable(warning));
    if (warnings)
        *warnings = localWarnings;
    ProfileRegistry &registry = rawRegistry();
    storeRegistryProfiles(registry, std::move(merged));
    return registry.profiles;
}

void ModelProfiles::resetInstance()
{
    rawRegistry() = ProfileRegistry{};
}

const QList<ModelProfiles::Profile> &ModelProfiles::instance()
{
    return profileRegistry().profiles;
}

const ModelProfiles::Profile *ModelProfiles::findBuiltIn(const QString &id)
{
    const ProfileRegistry &registry = profileRegistry();
    const auto it = registry.byId.constFind(id);
    return it == registry.byId.constEnd() ? nullptr : it.value();
}

const ModelProfiles::Profile *ModelProfiles::resolveForMode(const QList<Profile> &profiles, const QString &requestedId, bool managed)
{
    if (managed) {
        if (!requestedId.isEmpty()) {
            if (const Profile *found = find(profiles, requestedId); found && !found->externalOnly && translateRole(*found))
                return found;
        }
        const QString defaultId = defaultIdForRole(profiles);
        return defaultId.isEmpty() ? nullptr : find(profiles, defaultId);
    }

    if (!requestedId.isEmpty()) {
        if (const Profile *found = find(profiles, requestedId); found && found->externalOnly && translateRole(*found))
            return found;
    }
    const QString externalId = defaultExternalIdForRole(profiles);
    if (!externalId.isEmpty()) {
        if (const Profile *found = find(profiles, externalId); found && found->externalOnly && translateRole(*found))
            return found;
    }
    if (!requestedId.isEmpty()) {
        if (const Profile *found = find(profiles, requestedId); found && translateRole(*found))
            return found;
    }
    const QString fallbackId = defaultIdForRole(profiles);
    return fallbackId.isEmpty() ? nullptr : find(profiles, fallbackId);
}

const ModelProfiles::Profile *ModelProfiles::find(const QList<Profile> &profiles, const QString &id)
{
    for (const Profile &p : profiles) {
        if (p.id == id)
            return &p;
    }
    return nullptr;
}

const ModelProfiles::TranslateRole *ModelProfiles::translateRole(const Profile &profile)
{
    const auto it = profile.roles.constFind(QLatin1String(kTranslateRole));
    return it == profile.roles.constEnd() ? nullptr : &it.value();
}

const ModelProfiles::TranslateRole *ModelProfiles::translateRole(const QString &modelId)
{
    const Profile *profile = findBuiltIn(modelId);
    return profile ? translateRole(*profile) : nullptr;
}

QString ModelProfiles::idForRepo(const QList<Profile> &profiles, const QString &repo)
{
    if (repo.isEmpty())
        return QString();
    for (const Profile &profile : profiles) {
        if (profile.files.repo == repo)
            return profile.id;
    }
    return QString();
}

QString ModelProfiles::defaultIdForRole(const QList<Profile> &profiles)
{
    QString bestRankedId;
    int bestRank = 0;
    for (const Profile &profile : profiles) {
        const TranslateRole *role = translateRole(profile);
        if (!role || profile.externalOnly || role->defaultRank <= 0)
            continue;
        if (bestRank == 0 || role->defaultRank < bestRank) {
            bestRank = role->defaultRank;
            bestRankedId = profile.id;
        }
    }
    if (!bestRankedId.isEmpty())
        return bestRankedId;
    for (const Profile &profile : profiles) {
        const TranslateRole *role = translateRole(profile);
        if (role && role->isDefault && !profile.externalOnly)
            return profile.id;
    }
    for (const Profile &profile : profiles) {
        if (profile.isDefault && !profile.externalOnly && translateRole(profile))
            return profile.id;
    }
    for (const Profile &profile : profiles) {
        if (!profile.externalOnly && translateRole(profile))
            return profile.id;
    }
    return QString();
}

QString ModelProfiles::defaultExternalIdForRole(const QList<Profile> &profiles)
{
    for (const Profile &profile : profiles) {
        if (profile.externalOnly && translateRole(profile))
            return profile.id;
    }
    return defaultIdForRole(profiles);
}

QString ModelProfiles::provenanceLine(const Profile &profile)
{
    const Provenance &p = profile.provenance;
    if (p.isEmpty())
        return QString();

    QStringList parts;
    if (!p.sourceRepo.isEmpty())
        parts << (p.sourceLicense.isEmpty() ? p.sourceRepo : QStringLiteral("%1 (%2)").arg(p.sourceRepo, p.sourceLicense));
    if (!p.converterTool.isEmpty())
        parts << trProfile("converted by the project: %1 %2").arg(p.converterTool, p.converterRef);
    return parts.join(QStringLiteral(" · "));
}

QStringList ModelProfiles::sourceLanguagesFor(const TranslateRole &role)
{
    if (role.languageMode != QLatin1String("pairs"))
        return role.languageCodes;
    QStringList out;
    QSet<QString> seen;
    for (const auto &pair : role.languagePairs) {
        if (!seen.contains(pair.first)) {
            seen.insert(pair.first);
            out.append(pair.first);
        }
    }
    return out;
}

QStringList ModelProfiles::targetLanguagesFor(const TranslateRole &role, const QString &sourceCode)
{
    if (role.languageMode != QLatin1String("pairs"))
        return role.languageCodes;
    QStringList out;
    QSet<QString> seen;
    const bool anySource = sourceCode.isEmpty() || sourceCode == QLatin1String("auto");
    for (const auto &pair : role.languagePairs) {
        if ((anySource || pair.first == sourceCode) && !seen.contains(pair.second)) {
            seen.insert(pair.second);
            out.append(pair.second);
        }
    }
    return out;
}

bool ModelProfiles::canSwap(const TranslateRole &role, const QString &sourceCode, const QString &targetCode)
{
    if (sourceCode.isEmpty() || targetCode.isEmpty() || sourceCode == QLatin1String("auto"))
        return false;
    if (role.languageMode != QLatin1String("pairs"))
        return role.languageCodes.contains(sourceCode) && role.languageCodes.contains(targetCode);
    for (const auto &pair : role.languagePairs) {
        if (pair.first == targetCode && pair.second == sourceCode)
            return true;
    }
    return false;
}

bool ModelProfiles::styleAppliesToTarget(const StylePreset &preset, const QString &targetLang)
{
    if (preset.targetLangs.isEmpty())
        return true;
    for (const QString &allowed : preset.targetLangs) {
        if (allowed.compare(targetLang, Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

}  // namespace gladtranslate
