#include "config/SettingsStore.h"

#include "config/SecretStore.h"
#include "core/ModelProfiles.h"

#include <algorithm>
#include <QCoreApplication>
#include <QHash>
#include <QMetaProperty>
#include <QUrl>

using gladllm::ConnectionMode;

namespace gladtranslate {

namespace {

QString g_secretNamespace;

QString defaultTranslateProfileId()
{
    return ModelProfiles::defaultExternalIdForRole(ModelProfiles::instance());
}

}  // namespace

const QList<SettingsStore::SettingDefault> &SettingsStore::defaultTable()
{
    static const QList<SettingDefault> table = {
        {kLanguage, "language", QVariant(QString::fromUtf8(kDefaultLanguage))},
        {kThemeMode, "themeMode", QVariant(kDefaultThemeMode)},
        {kBaseUrl, "baseUrl", QVariant(QString::fromUtf8(kDefaultBaseUrl))},
        {kConnectionTimeoutKey, "connectionTimeoutMs", QVariant(kDefaultConnectionTimeoutMs)},
        {kResponseTimeoutKey, "responseTimeoutMs", QVariant(kDefaultResponseTimeoutMs)},
        {kModelName, "modelName", QVariant(QString())},
        {kModelId, "modelId", QVariant(defaultTranslateProfileId())},
        {kModelPath, "modelPath", QVariant(QString())},
        {kLaunchMmprojPath, "launchMmprojPath", QVariant(QString())},
        {kLaunchDraftPath, "launchDraftPath", QVariant(QString())},
        {kRequestProfileId, "requestProfileId", QVariant(defaultTranslateProfileId())},
        {kConnectionMode, "connectionMode", QVariant(QString::fromUtf8(kModeExternal))},
        {kLastExternalBaseUrl, "lastExternalBaseUrl", QVariant(QString())},
        {kSetupVersion, "setupVersion", QVariant(0)},
        {kSetupDismissed, "setupDismissed", QVariant(false)},
        {kServerPath, "serverPath", QVariant(QString())},
        {kRuntimeRootDir, "runtimeRootDir", QVariant(QString())},
        {kRuntimeModelsDir, "runtimeModelsDir", QVariant(QString())},
        {kRuntimeBackend, "runtimeBackend", QVariant(QString())},
        {kInstalledBuild, "installedBuild", QVariant(QString())},
        {kRuntimeChannel, "runtimeChannel", QVariant(QString::fromUtf8(kDefaultRuntimeChannel))},
        {kInstalledTag, "installedTag", QVariant(QString())},
        {kAutoStart, "autoStart", QVariant(false)},
        {kStartOnDemand, "startOnDemand", QVariant(true)},
        {kStopOnExit, "stopOnExit", QVariant(true)},
        {kAutoRestart, "autoRestart", QVariant(true)},
        {kStartupTimeoutMs, "startupTimeoutMs", QVariant(kDefaultStartupTimeoutMs)},
        {kAllowNonLoopback, "allowNonLoopback", QVariant(false)},
        {kLaunchProfileId, "launchProfileId", QVariant(QString())},
        {kLaunchHost, "launchHost", QVariant(QString::fromUtf8(kDefaultHost))},
        {kLaunchPort, "launchPort", QVariant(kDefaultPort)},
        {kSourceLang, "sourceLang", QVariant(QString::fromUtf8(kDefaultSourceLang))},
        {kTargetLang, "targetLang", QVariant(QString::fromUtf8(kDefaultTargetLang))},
        {kStyleId, "styleId", QVariant(QString())},
        {kGlossaryId, "glossaryId", QVariant(QString())},
    };
    return table;
}

SettingsStore::SettingsStore(QObject *parent) : QObject(parent)
{
    m_lastKeyPersisted = SecretStore::isAvailable();
    if (m_settings.value(kSettingsSchemaVersion).toInt() != kCurrentSettingsSchemaVersion)
        resetToDefaults();
}

void SettingsStore::setSecretNamespace(const QString &prefix)
{
    g_secretNamespace = prefix;
}

QString SettingsStore::secretNamespace()
{
    return g_secretNamespace;
}

QString SettingsStore::secretId(const QString &id) const
{
    return secretNamespace() + id;
}

QString SettingsStore::taskBaseUrlKey(const QString &role)
{
    return QStringLiteral("tasks/") + role + QStringLiteral("/baseUrl");
}

QString SettingsStore::taskRuntimeModeKey(const QString &role)
{
    return QStringLiteral("tasks/") + role + QStringLiteral("/runtimeMode");
}

bool SettingsStore::isRuntimeMode(const QString &mode)
{
    return mode == QLatin1String(kModeManaged) || mode == QLatin1String(kModeExternal);
}

QString SettingsStore::taskSecretId(const QString &role)
{
    return QStringLiteral("provider/apiKey/") + role;
}

QString SettingsStore::readSecret(const QString &id) const
{
    QString stored;
    SecretStore::read(secretId(id), &stored);
    return stored;
}

bool SettingsStore::persistSecret(const QString &id, const QString &value)
{
    m_lastKeyPersisted = SecretStore::write(secretId(id), value);
    return m_lastKeyPersisted;
}

void SettingsStore::dropSecret(const QString &id)
{
    SecretStore::remove(secretId(id));
}

QSettings SettingsStore::makeSettings()
{
    if (QCoreApplication::organizationName().isEmpty()) {
        QCoreApplication::setOrganizationName(QStringLiteral("gladtranslate"));
        QCoreApplication::setApplicationName(QStringLiteral("GladTranslate"));
    }
    return QSettings();
}

bool SettingsStore::contains(const QString &key) const
{
    return m_settings.contains(key);
}

void SettingsStore::forceSave()
{
    m_settings.sync();
}

void SettingsStore::resetToDefaults()
{
    // Preserve installed runtime paths, model files, window geometry, and wizard flags across reset.
    const QStringList preserved = {
        QLatin1String(kRuntimeRootDir),
        QLatin1String(kRuntimeModelsDir),
        QLatin1String(kServerPath),
        QLatin1String(kRuntimeBackend),
        QLatin1String(kInstalledBuild),
        QLatin1String(kRuntimeChannel),
        QLatin1String(kInstalledTag),
        QLatin1String(kModelPath),
        QLatin1String(kLaunchMmprojPath),
        QLatin1String(kLaunchDraftPath),
        QLatin1String(kSetupVersion),
        QLatin1String(kSetupDismissed),
        QLatin1String(kWindowX),
        QLatin1String(kWindowY),
        QLatin1String(kWindowWidth),
        QLatin1String(kWindowHeight),
        QLatin1String(kWindowState),
    };
    QHash<QString, QVariant> kept;
    for (const QString &key : preserved) {
        if (m_settings.contains(key))
            kept.insert(key, m_settings.value(key));
    }

    m_settings.clear();
    for (auto it = kept.constBegin(); it != kept.constEnd(); ++it)
        m_settings.setValue(it.key(), it.value());
    m_settings.setValue(kSettingsSchemaVersion, kCurrentSettingsSchemaVersion);
    m_settings.sync();

    const QMetaObject *mo = metaObject();
    for (const SettingDefault &entry : defaultTable()) {
        const QByteArray signal = QByteArray(entry.property) + "Changed";
        if (mo->indexOfSignal((signal + "()").constData()) < 0)
            continue;
        QMetaObject::invokeMethod(this, signal.constData(), Qt::DirectConnection);
    }
    emit taskRuntimeModesChanged();
}

void SettingsStore::resetGroup(const std::function<bool(const QString &)> &matches)
{
    const QMetaObject *mo = metaObject();
    for (const SettingDefault &entry : defaultTable()) {
        if (!matches(QString::fromUtf8(entry.key)))
            continue;
        const QMetaProperty prop = mo->property(mo->indexOfProperty(entry.property));
        if (!prop.isValid() || !prop.write(this, entry.defaultValue))
            qWarning("SettingsStore: resetGroup() cannot write property %s", entry.property);
    }
    forceSave();
}

void SettingsStore::clearTaskEndpoints()
{
    bool endpointsChanged = false;
    const QString key = taskBaseUrlKey(QString::fromLatin1(kTaskTranslate));
    if (m_settings.contains(key)) {
        m_settings.remove(key);
        endpointsChanged = true;
    }
    if (endpointsChanged)
        emit baseUrlChanged();
}

void SettingsStore::resetRuntimeDefaults()
{
    resetGroup([](const QString &key) {
        return key == QLatin1String(kConnectionMode) || key == QLatin1String(kBaseUrl) || key == QLatin1String(kConnectionTimeoutKey) || key == QLatin1String(kResponseTimeoutKey) ||
               key == QLatin1String(kModelName);
    });
    m_settings.remove(taskRuntimeModeKey(QString::fromLatin1(kTaskTranslate)));
    m_settings.remove(QString::fromLatin1(kApiKey));
    clearTaskEndpoints();
    emit secretsChanged();
    emit taskRuntimeModesChanged();
}

const SettingsStore::SettingDefault *SettingsStore::defaults()
{
    return defaultTable().constData();
}

int SettingsStore::defaultsCount()
{
    return int(defaultTable().size());
}

QString SettingsStore::baseUrl() const
{
    return m_settings.value(kBaseUrl, QString::fromUtf8(kDefaultBaseUrl)).toString();
}

void SettingsStore::setBaseUrl(const QString &url)
{
    if (baseUrl() == url)
        return;
    m_settings.setValue(kBaseUrl, url);
    emit baseUrlChanged();
}

QString SettingsStore::apiKey() const
{
    return readSecret(QString::fromLatin1(kApiKey));
}

void SettingsStore::setApiKey(const QString &key)
{
    if (key.isEmpty()) {
        clearApiKey();
        return;
    }
    persistSecret(QString::fromLatin1(kApiKey), key);
    m_settings.remove(QString::fromLatin1(kApiKey));
    emit secretsChanged();
}

void SettingsStore::clearApiKey()
{
    dropSecret(QString::fromLatin1(kApiKey));
    m_settings.remove(QString::fromLatin1(kApiKey));
    emit secretsChanged();
}

bool SettingsStore::apiKeySet() const
{
    return SecretStore::exists(secretId(QString::fromLatin1(kApiKey)));
}

void SettingsStore::refreshSecretState()
{
    apiKey();
    emit secretsChanged();
}

QString SettingsStore::baseUrlForRole(const QString &role) const
{
    return m_settings.value(taskBaseUrlKey(role)).toString();
}

void SettingsStore::setBaseUrlForRole(const QString &role, const QString &url)
{
    const QString key = taskBaseUrlKey(role);
    if (m_settings.value(key).toString() == url)
        return;
    m_settings.setValue(key, url);
    emit baseUrlChanged();
}

QString SettingsStore::effectiveBaseUrlForRole(const QString &role) const
{
    QString own = baseUrlForRole(role).trimmed();
    if (!own.isEmpty())
        return own;
    return baseUrl();
}

bool SettingsStore::isPlaintextKeyEndpoint(const QString &url)
{
    const QString trimmed = url.trimmed();
    if (!trimmed.contains(QLatin1String("://")))
        return false;
    const QUrl parsed(trimmed);
    if (parsed.scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) != 0)
        return false;
    const QString host = parsed.host();
    return host != QLatin1String("127.0.0.1") && host != QLatin1String("::1") && host.compare(QStringLiteral("localhost"), Qt::CaseInsensitive) != 0;
}

bool SettingsStore::apiKeySetForRole(const QString &role) const
{
    return SecretStore::exists(secretId(taskSecretId(role)));
}

void SettingsStore::setApiKeyForRole(const QString &role, const QString &key)
{
    if (key.isEmpty()) {
        clearApiKeyForRole(role);
        return;
    }
    persistSecret(taskSecretId(role), key);
    emit secretsChanged();
}

void SettingsStore::clearApiKeyForRole(const QString &role)
{
    dropSecret(taskSecretId(role));
    emit secretsChanged();
}

QString SettingsStore::apiKeyForRole(const QString &role) const
{
    QString value;
    SecretStore::readFirst(secretIdsForRole(role), &value);
    return value;
}

QStringList SettingsStore::secretIdsForRole(const QString &role) const
{
    return {secretId(taskSecretId(role)), secretId(QString::fromLatin1(kApiKey))};
}

bool SettingsStore::secretStoreAvailable() const
{
    return SecretStore::isAvailable();
}

QString SettingsStore::secretStoreName() const
{
    return SecretStore::backendName();
}

QString SettingsStore::secretError() const
{
    return SecretStore::lastError();
}

QString SettingsStore::secretStatus() const
{
    switch (SecretStore::lastStatus()) {
    case SecretStore::Status::Ok:
        return QStringLiteral("ok");
    case SecretStore::Status::NotFound:
        return QStringLiteral("notFound");
    case SecretStore::Status::Refused:
        return QStringLiteral("refused");
    case SecretStore::Status::Unavailable:
        return QStringLiteral("unavailable");
    case SecretStore::Status::Failed:
        return QStringLiteral("failed");
    }
    return QStringLiteral("ok");
}

bool SettingsStore::lastKeyPersisted() const
{
    return m_lastKeyPersisted;
}

int SettingsStore::connectionTimeoutMs() const
{
    return std::clamp(m_settings.value(kConnectionTimeoutKey, kDefaultConnectionTimeoutMs).toInt(), kMinTimeoutMs, kMaxConnectionTimeoutMs);
}

void SettingsStore::setConnectionTimeoutMs(int ms)
{
    ms = std::clamp(ms, kMinTimeoutMs, kMaxConnectionTimeoutMs);
    if (connectionTimeoutMs() == ms)
        return;
    m_settings.setValue(kConnectionTimeoutKey, ms);
    emit connectionTimeoutMsChanged();
}

int SettingsStore::responseTimeoutMs() const
{
    return std::clamp(m_settings.value(kResponseTimeoutKey, kDefaultResponseTimeoutMs).toInt(), kMinTimeoutMs, kMaxResponseTimeoutMs);
}

void SettingsStore::setResponseTimeoutMs(int ms)
{
    ms = std::clamp(ms, kMinTimeoutMs, kMaxResponseTimeoutMs);
    if (responseTimeoutMs() == ms)
        return;
    m_settings.setValue(kResponseTimeoutKey, ms);
    emit responseTimeoutMsChanged();
}

QString SettingsStore::modelName() const
{
    return m_settings.value(kModelName).toString();
}

void SettingsStore::setModelName(const QString &modelName)
{
    if (this->modelName() == modelName)
        return;
    m_settings.setValue(kModelName, modelName);
    emit modelNameChanged();
}

QString SettingsStore::modelId() const
{
    return m_settings.value(kModelId, defaultTranslateProfileId()).toString();
}

void SettingsStore::setModelId(const QString &id)
{
    if (modelId() == id)
        return;
    m_settings.setValue(kModelId, id);
    emit modelIdChanged();
}

QString SettingsStore::modelPath() const
{
    return m_settings.value(kModelPath).toString();
}

void SettingsStore::setModelPath(const QString &path)
{
    if (modelPath() == path)
        return;
    m_settings.setValue(kModelPath, path);
    emit modelPathChanged();
}

QString SettingsStore::launchMmprojPath() const
{
    return m_settings.value(kLaunchMmprojPath).toString();
}

void SettingsStore::setLaunchMmprojPath(const QString &path)
{
    if (launchMmprojPath() == path)
        return;
    m_settings.setValue(kLaunchMmprojPath, path);
    emit launchMmprojPathChanged();
}

QString SettingsStore::launchDraftPath() const
{
    return m_settings.value(kLaunchDraftPath).toString();
}

void SettingsStore::setLaunchDraftPath(const QString &path)
{
    if (launchDraftPath() == path)
        return;
    m_settings.setValue(kLaunchDraftPath, path);
    emit launchDraftPathChanged();
}

QString SettingsStore::requestProfileId() const
{
    return m_settings.value(kRequestProfileId, defaultTranslateProfileId()).toString();
}

void SettingsStore::setRequestProfileId(const QString &id)
{
    if (requestProfileId() == id)
        return;
    m_settings.setValue(kRequestProfileId, id);
    emit requestProfileIdChanged();
}

void SettingsStore::selectModelProfileById(const QString &profileId)
{
    if (profileId.isEmpty() || !ModelProfiles::find(ModelProfiles::instance(), profileId))
        return;
    setModelId(profileId);
    setRequestProfileId(profileId);
}

void SettingsStore::selectModelProfile(const QString &repo)
{
    selectModelProfileById(ModelProfiles::idForRepo(ModelProfiles::instance(), repo));
}

QString SettingsStore::connectionMode() const
{
    return m_settings.value(kConnectionMode, QString::fromUtf8(kModeExternal)).toString();
}

void SettingsStore::setConnectionMode(const QString &mode)
{
    const QString normalized = isRuntimeMode(mode) ? mode : QString::fromUtf8(kModeExternal);
    if (connectionMode() == normalized)
        return;
    m_settings.setValue(kConnectionMode, normalized);
    emit connectionModeChanged();
}

ConnectionMode SettingsStore::mode() const
{
    return connectionMode() == QLatin1String(kModeManaged) ? ConnectionMode::Managed : ConnectionMode::External;
}

void SettingsStore::setMode(ConnectionMode mode)
{
    setConnectionMode(mode == ConnectionMode::Managed ? QString::fromUtf8(kModeManaged) : QString::fromUtf8(kModeExternal));
}

QString SettingsStore::lastExternalBaseUrl() const
{
    return m_settings.value(kLastExternalBaseUrl).toString();
}

void SettingsStore::setLastExternalBaseUrl(const QString &url)
{
    if (lastExternalBaseUrl() == url)
        return;
    m_settings.setValue(kLastExternalBaseUrl, url);
    emit lastExternalBaseUrlChanged();
}

int SettingsStore::setupVersion() const
{
    return m_settings.value(kSetupVersion, 0).toInt();
}

void SettingsStore::setSetupVersion(int version)
{
    if (setupVersion() == version)
        return;
    m_settings.setValue(kSetupVersion, version);
    emit setupVersionChanged();
}

bool SettingsStore::setupDismissed() const
{
    return m_settings.value(kSetupDismissed, false).toBool();
}

void SettingsStore::setSetupDismissed(bool dismissed)
{
    if (setupDismissed() == dismissed)
        return;
    m_settings.setValue(kSetupDismissed, dismissed);
    emit setupDismissedChanged();
}

QString SettingsStore::serverPath() const
{
    return m_settings.value(kServerPath).toString();
}

void SettingsStore::setServerPath(const QString &path)
{
    if (serverPath() == path)
        return;
    m_settings.setValue(kServerPath, path);
    emit serverPathChanged();
}

QString SettingsStore::runtimeRootDir() const
{
    return m_settings.value(kRuntimeRootDir).toString();
}

void SettingsStore::setRuntimeRootDir(const QString &dir)
{
    if (runtimeRootDir() == dir)
        return;
    m_settings.setValue(kRuntimeRootDir, dir);
    emit runtimeRootDirChanged();
}

QString SettingsStore::runtimeModelsDir() const
{
    return m_settings.value(kRuntimeModelsDir).toString();
}

void SettingsStore::setRuntimeModelsDir(const QString &dir)
{
    if (runtimeModelsDir() == dir)
        return;
    m_settings.setValue(kRuntimeModelsDir, dir);
    emit runtimeModelsDirChanged();
}

QString SettingsStore::runtimeBackend() const
{
    return m_settings.value(kRuntimeBackend).toString();
}

void SettingsStore::setRuntimeBackend(const QString &backend)
{
    if (runtimeBackend() == backend)
        return;
    m_settings.setValue(kRuntimeBackend, backend);
    emit runtimeBackendChanged();
}

QString SettingsStore::installedBuild() const
{
    return m_settings.value(kInstalledBuild).toString();
}

void SettingsStore::setInstalledBuild(const QString &build)
{
    if (installedBuild() == build)
        return;
    m_settings.setValue(kInstalledBuild, build);
    emit installedBuildChanged();
}

QString SettingsStore::runtimeChannel() const
{
    return m_settings.value(kRuntimeChannel, QString::fromUtf8(kDefaultRuntimeChannel)).toString();
}

void SettingsStore::setRuntimeChannel(const QString &channel)
{
    if (runtimeChannel() == channel)
        return;
    m_settings.setValue(kRuntimeChannel, channel);
    emit runtimeChannelChanged();
}

QString SettingsStore::installedTag() const
{
    return m_settings.value(kInstalledTag).toString();
}

void SettingsStore::setInstalledTag(const QString &tag)
{
    if (installedTag() == tag)
        return;
    m_settings.setValue(kInstalledTag, tag);
    emit installedTagChanged();
}

bool SettingsStore::autoStart() const
{
    return m_settings.value(kAutoStart, false).toBool();
}

void SettingsStore::setAutoStart(bool on)
{
    if (autoStart() == on)
        return;
    m_settings.setValue(kAutoStart, on);
    emit autoStartChanged();
}

bool SettingsStore::startOnDemand() const
{
    return m_settings.value(kStartOnDemand, true).toBool();
}

void SettingsStore::setStartOnDemand(bool on)
{
    if (startOnDemand() == on)
        return;
    m_settings.setValue(kStartOnDemand, on);
    emit startOnDemandChanged();
}

bool SettingsStore::stopOnExit() const
{
    return m_settings.value(kStopOnExit, true).toBool();
}

void SettingsStore::setStopOnExit(bool on)
{
    if (stopOnExit() == on)
        return;
    m_settings.setValue(kStopOnExit, on);
    emit stopOnExitChanged();
}

bool SettingsStore::autoRestart() const
{
    return m_settings.value(kAutoRestart, true).toBool();
}

void SettingsStore::setAutoRestart(bool on)
{
    if (autoRestart() == on)
        return;
    m_settings.setValue(kAutoRestart, on);
    emit autoRestartChanged();
}

int SettingsStore::startupTimeoutMs() const
{
    return std::clamp(m_settings.value(kStartupTimeoutMs, kDefaultStartupTimeoutMs).toInt(), kMinTimeoutMs, kMaxStartupTimeoutMs);
}

void SettingsStore::setStartupTimeoutMs(int ms)
{
    ms = std::clamp(ms, kMinTimeoutMs, kMaxStartupTimeoutMs);
    if (startupTimeoutMs() == ms)
        return;
    m_settings.setValue(kStartupTimeoutMs, ms);
    emit startupTimeoutMsChanged();
}

bool SettingsStore::allowNonLoopback() const
{
    return m_settings.value(kAllowNonLoopback, false).toBool();
}

void SettingsStore::setAllowNonLoopback(bool on)
{
    if (allowNonLoopback() == on)
        return;
    m_settings.setValue(kAllowNonLoopback, on);
    emit allowNonLoopbackChanged();
}

QString SettingsStore::launchProfileId() const
{
    return m_settings.value(kLaunchProfileId).toString();
}

void SettingsStore::setLaunchProfileId(const QString &id)
{
    if (launchProfileId() == id)
        return;
    m_settings.setValue(kLaunchProfileId, id);
    emit launchProfileIdChanged();
}

QString SettingsStore::launchHost() const
{
    return m_settings.value(kLaunchHost, QString::fromUtf8(kDefaultHost)).toString();
}

void SettingsStore::setLaunchHost(const QString &host)
{
    if (launchHost() == host)
        return;
    m_settings.setValue(kLaunchHost, host);
    emit launchHostChanged();
}

int SettingsStore::launchPort() const
{
    return std::clamp(m_settings.value(kLaunchPort, kDefaultPort).toInt(), 0, kMaxPort);
}

void SettingsStore::setLaunchPort(int port)
{
    port = std::clamp(port, 0, kMaxPort);
    if (launchPort() == port)
        return;
    m_settings.setValue(kLaunchPort, port);
    emit launchPortChanged();
}

int SettingsStore::themeMode() const
{
    return m_settings.value(kThemeMode, kDefaultThemeMode).toInt();
}

void SettingsStore::setThemeMode(int mode)
{
    if (themeMode() == mode)
        return;
    m_settings.setValue(kThemeMode, mode);
    emit themeModeChanged();
}

QString SettingsStore::language() const
{
    return m_settings.value(kLanguage, QString::fromUtf8(kDefaultLanguage)).toString();
}

void SettingsStore::setLanguage(const QString &language)
{
    if (this->language() == language)
        return;
    m_settings.setValue(kLanguage, language);
    emit languageChanged();
}

int SettingsStore::windowX() const
{
    return m_settings.value(kWindowX, 0).toInt();
}

void SettingsStore::setWindowX(int winX)
{
    if (windowX() == winX)
        return;
    m_settings.setValue(kWindowX, winX);
    emit windowXChanged();
}

int SettingsStore::windowY() const
{
    return m_settings.value(kWindowY, 0).toInt();
}

void SettingsStore::setWindowY(int winY)
{
    if (windowY() == winY)
        return;
    m_settings.setValue(kWindowY, winY);
    emit windowYChanged();
}

int SettingsStore::windowWidth() const
{
    return m_settings.value(kWindowWidth, 0).toInt();
}

void SettingsStore::setWindowWidth(int winWidth)
{
    if (windowWidth() == winWidth)
        return;
    m_settings.setValue(kWindowWidth, winWidth);
    emit windowWidthChanged();
}

int SettingsStore::windowHeight() const
{
    return m_settings.value(kWindowHeight, 0).toInt();
}

void SettingsStore::setWindowHeight(int winHeight)
{
    if (windowHeight() == winHeight)
        return;
    m_settings.setValue(kWindowHeight, winHeight);
    emit windowHeightChanged();
}

int SettingsStore::windowState() const
{
    return m_settings.value(kWindowState, 1).toInt();
}

void SettingsStore::setWindowState(int winState)
{
    if (windowState() == winState)
        return;
    m_settings.setValue(kWindowState, winState);
    emit windowStateChanged();
}

QString SettingsStore::sourceLang() const
{
    return m_settings.value(kSourceLang, QString::fromUtf8(kDefaultSourceLang)).toString();
}

void SettingsStore::setSourceLang(const QString &lang)
{
    if (sourceLang() == lang)
        return;
    m_settings.setValue(kSourceLang, lang);
    emit sourceLangChanged();
}

QString SettingsStore::targetLang() const
{
    return m_settings.value(kTargetLang, QString::fromUtf8(kDefaultTargetLang)).toString();
}

void SettingsStore::setTargetLang(const QString &lang)
{
    if (targetLang() == lang)
        return;
    m_settings.setValue(kTargetLang, lang);
    emit targetLangChanged();
}

QString SettingsStore::styleId() const
{
    return m_settings.value(kStyleId).toString();
}

void SettingsStore::setStyleId(const QString &id)
{
    if (styleId() == id)
        return;
    m_settings.setValue(kStyleId, id);
    emit styleIdChanged();
}

QString SettingsStore::glossaryId() const
{
    return m_settings.value(kGlossaryId).toString();
}

void SettingsStore::setGlossaryId(const QString &id)
{
    if (glossaryId() == id)
        return;
    m_settings.setValue(kGlossaryId, id);
    emit glossaryIdChanged();
}

QString SettingsStore::launchModelPathForRole(const QString &) const
{
    return modelPath();
}

void SettingsStore::setLaunchModelPathForRole(const QString &, const QString &path)
{
    setModelPath(path);
}

QString SettingsStore::launchMmprojPathForRole(const QString &) const
{
    return launchMmprojPath();
}

void SettingsStore::setLaunchMmprojPathForRole(const QString &, const QString &path)
{
    setLaunchMmprojPath(path);
}

QString SettingsStore::launchDraftPathForRole(const QString &) const
{
    return launchDraftPath();
}

void SettingsStore::setLaunchDraftPathForRole(const QString &, const QString &path)
{
    setLaunchDraftPath(path);
}

QString SettingsStore::requestProfileIdForRole(const QString &) const
{
    return requestProfileId();
}

QString SettingsStore::modelNameForRole(const QString &) const
{
    return modelName();
}

void SettingsStore::setModelNameForRole(const QString &, const QString &name)
{
    setModelName(name);
}

QString SettingsStore::runtimeModeForRole(const QString &role) const
{
    const QString stored = m_settings.value(taskRuntimeModeKey(role)).toString();
    return isRuntimeMode(stored) ? stored : connectionMode();
}

void SettingsStore::setRuntimeModeForRole(const QString &role, const QString &mode)
{
    if (!isRuntimeMode(mode))
        return;
    const QString key = taskRuntimeModeKey(role);
    if (m_settings.value(key).toString() == mode)
        return;
    m_settings.setValue(key, mode);
    emit taskRuntimeModesChanged();
}

void SettingsStore::setRuntimeModeForAllRoles(const QString &mode)
{
    if (!isRuntimeMode(mode))
        return;
    setConnectionMode(mode);
    setRuntimeModeForRole(QString::fromLatin1(kTaskTranslate), mode);
}

QStringList SettingsStore::managedRoles() const
{
    const QString role = QString::fromLatin1(kTaskTranslate);
    return isManagedRole(role) ? QStringList{role} : QStringList{};
}

QStringList SettingsStore::externalRoles() const
{
    const QString role = QString::fromLatin1(kTaskTranslate);
    return isManagedRole(role) ? QStringList{} : QStringList{role};
}

bool SettingsStore::isManagedRole(const QString &role) const
{
    return runtimeModeForRole(role) == QLatin1String(kModeManaged);
}

QStringList SettingsStore::taskRoles() const
{
    return {QString::fromLatin1(kTaskTranslate)};
}

bool SettingsStore::hfTokenSet() const
{
    return SecretStore::exists(secretId(QString::fromLatin1(kHfToken)));
}

QString SettingsStore::hfToken() const
{
    return readSecret(QString::fromLatin1(kHfToken));
}

void SettingsStore::setHfToken(const QString &token)
{
    if (token.isEmpty()) {
        clearHfToken();
        return;
    }
    persistSecret(QString::fromLatin1(kHfToken), token);
    m_settings.remove(QString::fromLatin1(kHfToken));
    emit hfTokenChanged();
    emit secretsChanged();
}

void SettingsStore::clearHfToken()
{
    dropSecret(QString::fromLatin1(kHfToken));
    m_settings.remove(QString::fromLatin1(kHfToken));
    emit hfTokenChanged();
    emit secretsChanged();
}

QString SettingsStore::selectedQuant(const QString &profileId) const
{
    if (profileId.isEmpty())
        return QString();
    return m_settings.value(QString::fromLatin1(kQuantSelectionGroup) + QLatin1Char('/') + profileId).toString();
}

void SettingsStore::setSelectedQuant(const QString &profileId, const QString &quantId)
{
    if (profileId.isEmpty())
        return;
    const QString key = QString::fromLatin1(kQuantSelectionGroup) + QLatin1Char('/') + profileId;
    if (quantId.isEmpty())
        m_settings.remove(key);
    else
        m_settings.setValue(key, quantId);
}

}  // namespace gladtranslate
