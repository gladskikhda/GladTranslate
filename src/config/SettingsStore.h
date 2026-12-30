#pragma once

#include <functional>

#include <QList>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>

#include "gladllm/ConnectionMode.h"

namespace gladtranslate {

class SettingsStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString baseUrl READ baseUrl WRITE setBaseUrl NOTIFY baseUrlChanged)
    Q_PROPERTY(QString externalUrl READ externalUrl WRITE setExternalUrl NOTIFY baseUrlChanged)
    Q_PROPERTY(bool apiKeySet READ apiKeySet NOTIFY secretsChanged)
    Q_PROPERTY(bool secretStoreAvailable READ secretStoreAvailable CONSTANT)
    Q_PROPERTY(QString secretStoreName READ secretStoreName CONSTANT)
    Q_PROPERTY(QString secretError READ secretError NOTIFY secretsChanged)
    Q_PROPERTY(QString secretStatus READ secretStatus NOTIFY secretsChanged)
    Q_PROPERTY(bool lastKeyPersisted READ lastKeyPersisted NOTIFY secretsChanged)
    Q_PROPERTY(int connectionTimeoutMs READ connectionTimeoutMs WRITE setConnectionTimeoutMs NOTIFY connectionTimeoutMsChanged)
    Q_PROPERTY(int responseTimeoutMs READ responseTimeoutMs WRITE setResponseTimeoutMs NOTIFY responseTimeoutMsChanged)

    Q_PROPERTY(QString modelName READ modelName WRITE setModelName NOTIFY modelNameChanged)
    Q_PROPERTY(QString externalModel READ externalModel WRITE setExternalModel NOTIFY modelNameChanged)
    Q_PROPERTY(QString modelId READ modelId WRITE setModelId NOTIFY modelIdChanged)
    Q_PROPERTY(QString modelPath READ modelPath WRITE setModelPath NOTIFY modelPathChanged)
    Q_PROPERTY(QString launchMmprojPath READ launchMmprojPath WRITE setLaunchMmprojPath NOTIFY launchMmprojPathChanged)
    Q_PROPERTY(QString launchDraftPath READ launchDraftPath WRITE setLaunchDraftPath NOTIFY launchDraftPathChanged)
    Q_PROPERTY(QString requestProfileId READ requestProfileId WRITE setRequestProfileId NOTIFY requestProfileIdChanged)

    Q_PROPERTY(QString connectionMode READ connectionMode WRITE setConnectionMode NOTIFY connectionModeChanged)
    Q_PROPERTY(QString runtimeMode READ runtimeMode WRITE setRuntimeMode NOTIFY connectionModeChanged)
    Q_PROPERTY(QString lastExternalBaseUrl READ lastExternalBaseUrl WRITE setLastExternalBaseUrl NOTIFY lastExternalBaseUrlChanged)

    Q_PROPERTY(int setupVersion READ setupVersion WRITE setSetupVersion NOTIFY setupVersionChanged)
    Q_PROPERTY(bool setupDismissed READ setupDismissed WRITE setSetupDismissed NOTIFY setupDismissedChanged)
    Q_PROPERTY(QString serverPath READ serverPath WRITE setServerPath NOTIFY serverPathChanged)
    Q_PROPERTY(QString runtimeRootDir READ runtimeRootDir WRITE setRuntimeRootDir NOTIFY runtimeRootDirChanged)
    Q_PROPERTY(QString runtimeModelsDir READ runtimeModelsDir WRITE setRuntimeModelsDir NOTIFY runtimeModelsDirChanged)
    Q_PROPERTY(QString runtimeBackend READ runtimeBackend WRITE setRuntimeBackend NOTIFY runtimeBackendChanged)
    Q_PROPERTY(QString installedBuild READ installedBuild WRITE setInstalledBuild NOTIFY installedBuildChanged)
    Q_PROPERTY(QString runtimeChannel READ runtimeChannel WRITE setRuntimeChannel NOTIFY runtimeChannelChanged)
    Q_PROPERTY(QString installedTag READ installedTag WRITE setInstalledTag NOTIFY installedTagChanged)
    Q_PROPERTY(bool autoStart READ autoStart WRITE setAutoStart NOTIFY autoStartChanged)
    Q_PROPERTY(bool startOnDemand READ startOnDemand WRITE setStartOnDemand NOTIFY startOnDemandChanged)
    Q_PROPERTY(bool stopOnExit READ stopOnExit WRITE setStopOnExit NOTIFY stopOnExitChanged)
    Q_PROPERTY(bool autoRestart READ autoRestart WRITE setAutoRestart NOTIFY autoRestartChanged)
    Q_PROPERTY(int startupTimeoutMs READ startupTimeoutMs WRITE setStartupTimeoutMs NOTIFY startupTimeoutMsChanged)
    Q_PROPERTY(bool allowNonLoopback READ allowNonLoopback WRITE setAllowNonLoopback NOTIFY allowNonLoopbackChanged)

    Q_PROPERTY(QString launchProfileId READ launchProfileId WRITE setLaunchProfileId NOTIFY launchProfileIdChanged)
    Q_PROPERTY(QString launchHost READ launchHost WRITE setLaunchHost NOTIFY launchHostChanged)
    Q_PROPERTY(int launchPort READ launchPort WRITE setLaunchPort NOTIFY launchPortChanged)

    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(int windowX READ windowX WRITE setWindowX NOTIFY windowXChanged)
    Q_PROPERTY(int windowY READ windowY WRITE setWindowY NOTIFY windowYChanged)
    Q_PROPERTY(int windowWidth READ windowWidth WRITE setWindowWidth NOTIFY windowWidthChanged)
    Q_PROPERTY(int windowHeight READ windowHeight WRITE setWindowHeight NOTIFY windowHeightChanged)
    Q_PROPERTY(int windowState READ windowState WRITE setWindowState NOTIFY windowStateChanged)

    Q_PROPERTY(QString sourceLang READ sourceLang WRITE setSourceLang NOTIFY sourceLangChanged)
    Q_PROPERTY(QString targetLang READ targetLang WRITE setTargetLang NOTIFY targetLangChanged)
    Q_PROPERTY(QString styleId READ styleId WRITE setStyleId NOTIFY styleIdChanged)
    Q_PROPERTY(QString glossaryId READ glossaryId WRITE setGlossaryId NOTIFY glossaryIdChanged)

    Q_PROPERTY(bool hfTokenSet READ hfTokenSet NOTIFY hfTokenChanged)
    Q_PROPERTY(QStringList taskRoles READ taskRoles CONSTANT)

public:
    explicit SettingsStore(QObject *parent = nullptr);

    static void setSecretNamespace(const QString &prefix);
    static QString secretNamespace();

    Q_INVOKABLE void forceSave();
    Q_INVOKABLE void resetToDefaults();
    Q_INVOKABLE void resetRuntimeDefaults();
    Q_INVOKABLE bool contains(const QString &key) const;

    struct SettingDefault {
        const char *key;
        const char *property;
        QVariant defaultValue;
    };
    static const SettingDefault *defaults();
    static int defaultsCount();

    QString baseUrl() const;
    void setBaseUrl(const QString &url);
    QString externalUrl() const { return baseUrl(); }
    void setExternalUrl(const QString &url) { setBaseUrl(url); }

    QString apiKey() const;
    Q_INVOKABLE void setApiKey(const QString &key);
    Q_INVOKABLE void clearApiKey();
    bool apiKeySet() const;
    Q_INVOKABLE void refreshSecretState();

    Q_INVOKABLE static bool isPlaintextKeyEndpoint(const QString &url);

    Q_INVOKABLE QString baseUrlForRole(const QString &role) const;
    Q_INVOKABLE void setBaseUrlForRole(const QString &role, const QString &url);
    Q_INVOKABLE QString effectiveBaseUrlForRole(const QString &role) const;
    Q_INVOKABLE bool apiKeySetForRole(const QString &role) const;
    Q_INVOKABLE void setApiKeyForRole(const QString &role, const QString &key);
    Q_INVOKABLE void clearApiKeyForRole(const QString &role);
    QString apiKeyForRole(const QString &role) const;
    QStringList secretIdsForRole(const QString &role) const;

    bool secretStoreAvailable() const;
    QString secretStoreName() const;
    QString secretError() const;
    QString secretStatus() const;
    bool lastKeyPersisted() const;

    int connectionTimeoutMs() const;
    void setConnectionTimeoutMs(int ms);
    int responseTimeoutMs() const;
    void setResponseTimeoutMs(int ms);

    QString modelName() const;
    void setModelName(const QString &modelName);
    QString externalModel() const { return modelName(); }
    void setExternalModel(const QString &modelName) { setModelName(modelName); }

    QString modelId() const;
    void setModelId(const QString &id);

    QString modelPath() const;
    void setModelPath(const QString &path);
    QString launchMmprojPath() const;
    void setLaunchMmprojPath(const QString &path);
    QString launchDraftPath() const;
    void setLaunchDraftPath(const QString &path);
    QString requestProfileId() const;
    void setRequestProfileId(const QString &id);

    void selectModelProfileById(const QString &profileId);
    void selectModelProfile(const QString &repo);

    QString connectionMode() const;
    void setConnectionMode(const QString &mode);
    QString runtimeMode() const { return connectionMode(); }
    void setRuntimeMode(const QString &mode) { setConnectionMode(mode); }
    gladllm::ConnectionMode mode() const;
    void setMode(gladllm::ConnectionMode mode);
    QString lastExternalBaseUrl() const;
    void setLastExternalBaseUrl(const QString &url);

    int setupVersion() const;
    void setSetupVersion(int version);
    bool setupDismissed() const;
    void setSetupDismissed(bool dismissed);
    QString serverPath() const;
    void setServerPath(const QString &path);
    QString runtimeRootDir() const;
    void setRuntimeRootDir(const QString &dir);
    QString runtimeModelsDir() const;
    void setRuntimeModelsDir(const QString &dir);
    QString runtimeBackend() const;
    void setRuntimeBackend(const QString &backend);
    QString installedBuild() const;
    void setInstalledBuild(const QString &build);
    QString runtimeChannel() const;
    void setRuntimeChannel(const QString &channel);
    QString installedTag() const;
    void setInstalledTag(const QString &tag);
    bool autoStart() const;
    void setAutoStart(bool on);
    bool startOnDemand() const;
    void setStartOnDemand(bool on);
    bool stopOnExit() const;
    void setStopOnExit(bool on);
    bool autoRestart() const;
    void setAutoRestart(bool on);
    int startupTimeoutMs() const;
    void setStartupTimeoutMs(int ms);
    bool allowNonLoopback() const;
    void setAllowNonLoopback(bool on);

    QString launchProfileId() const;
    void setLaunchProfileId(const QString &id);
    QString launchHost() const;
    void setLaunchHost(const QString &host);
    int launchPort() const;
    void setLaunchPort(int port);

    int themeMode() const;
    void setThemeMode(int mode);
    QString language() const;
    void setLanguage(const QString &language);
    int windowX() const;
    void setWindowX(int winX);
    int windowY() const;
    void setWindowY(int winY);
    int windowWidth() const;
    void setWindowWidth(int winWidth);
    int windowHeight() const;
    void setWindowHeight(int winHeight);
    int windowState() const;
    void setWindowState(int winState);

    QString sourceLang() const;
    void setSourceLang(const QString &lang);
    QString targetLang() const;
    void setTargetLang(const QString &lang);
    QString styleId() const;
    void setStyleId(const QString &id);
    QString glossaryId() const;
    void setGlossaryId(const QString &id);

    Q_INVOKABLE QString launchModelPathForRole(const QString &role) const;
    void setLaunchModelPathForRole(const QString &role, const QString &path);
    QString launchMmprojPathForRole(const QString &role) const;
    void setLaunchMmprojPathForRole(const QString &role, const QString &path);
    QString launchDraftPathForRole(const QString &role) const;
    void setLaunchDraftPathForRole(const QString &role, const QString &path);
    QString requestProfileIdForRole(const QString &role) const;
    Q_INVOKABLE QString modelNameForRole(const QString &role) const;
    Q_INVOKABLE void setModelNameForRole(const QString &role, const QString &name);

    Q_INVOKABLE QString runtimeModeForRole(const QString &role) const;
    Q_INVOKABLE void setRuntimeModeForRole(const QString &role, const QString &mode);
    Q_INVOKABLE void setRuntimeModeForAllRoles(const QString &mode);
    Q_INVOKABLE QStringList managedRoles() const;
    Q_INVOKABLE QStringList externalRoles() const;
    Q_INVOKABLE bool isManagedRole(const QString &role) const;
    QStringList taskRoles() const;

    bool hfTokenSet() const;
    QString hfToken() const;
    Q_INVOKABLE void setHfToken(const QString &token);
    Q_INVOKABLE void clearHfToken();

    QString selectedQuant(const QString &profileId) const;
    void setSelectedQuant(const QString &profileId, const QString &quantId);

signals:
    void baseUrlChanged();
    void secretsChanged();
    void connectionTimeoutMsChanged();
    void responseTimeoutMsChanged();
    void modelNameChanged();
    void modelIdChanged();
    void modelPathChanged();
    void launchMmprojPathChanged();
    void launchDraftPathChanged();
    void requestProfileIdChanged();
    void connectionModeChanged();
    void taskRuntimeModesChanged();
    void lastExternalBaseUrlChanged();
    void setupVersionChanged();
    void setupDismissedChanged();
    void serverPathChanged();
    void runtimeRootDirChanged();
    void runtimeModelsDirChanged();
    void runtimeBackendChanged();
    void installedBuildChanged();
    void runtimeChannelChanged();
    void installedTagChanged();
    void autoStartChanged();
    void startOnDemandChanged();
    void stopOnExitChanged();
    void autoRestartChanged();
    void startupTimeoutMsChanged();
    void allowNonLoopbackChanged();
    void launchProfileIdChanged();
    void launchHostChanged();
    void launchPortChanged();
    void themeModeChanged();
    void languageChanged();
    void windowXChanged();
    void windowYChanged();
    void windowWidthChanged();
    void windowHeightChanged();
    void windowStateChanged();
    void sourceLangChanged();
    void targetLangChanged();
    void styleIdChanged();
    void glossaryIdChanged();
    void hfTokenChanged();

public:
    static constexpr const char *kTaskTranslate = "translate";
    static constexpr const char *kModeExternal = "external";
    static constexpr const char *kModeManaged = "managed";
    static constexpr int kCurrentSetupVersion = 1;
    static constexpr const char *kSettingsSchemaVersion = "settings/schemaVersion";
    static constexpr int kCurrentSettingsSchemaVersion = 1;
    static constexpr const char *kDefaultBaseUrl = "http://localhost:8080";
    static constexpr int kDefaultConnectionTimeoutMs = 5000;
    static constexpr int kDefaultResponseTimeoutMs = 300000;
    static constexpr int kDefaultThemeMode = 0;
    static constexpr const char *kDefaultLanguage = "system";
    static constexpr const char *kDefaultSourceLang = "auto";
    static constexpr const char *kDefaultTargetLang = "ru";
    static constexpr const char *kDefaultHost = "127.0.0.1";
    static constexpr int kDefaultPort = 0;
    static constexpr int kDefaultStartupTimeoutMs = 180000;
    static constexpr int kMinTimeoutMs = 1000;
    static constexpr int kMaxConnectionTimeoutMs = 600000;
    static constexpr int kMaxResponseTimeoutMs = 3600000;
    static constexpr int kMaxStartupTimeoutMs = 3600000;
    static constexpr int kMaxPort = 65535;

private:
    static QSettings makeSettings();
    QSettings m_settings = makeSettings();
    static const QList<SettingDefault> &defaultTable();

    void resetGroup(const std::function<bool(const QString &)> &matches);

    QString secretId(const QString &id) const;
    QString readSecret(const QString &id) const;
    bool persistSecret(const QString &id, const QString &value);
    void dropSecret(const QString &id);
    void clearTaskEndpoints();

    static QString taskBaseUrlKey(const QString &role);
    static QString taskSecretId(const QString &role);
    static QString taskRuntimeModeKey(const QString &role);
    static bool isRuntimeMode(const QString &mode);

    bool m_lastKeyPersisted = true;

    static constexpr const char *kBaseUrl = "provider/baseUrl";
    static constexpr const char *kApiKey = "provider/apiKey";
    static constexpr const char *kConnectionTimeoutKey = "provider/connectionTimeoutMs";
    static constexpr const char *kResponseTimeoutKey = "provider/responseTimeoutMs";
    static constexpr const char *kConnectionMode = "provider/mode";
    static constexpr const char *kLastExternalBaseUrl = "provider/lastExternalBaseUrl";

    static constexpr const char *kModelName = "tasks/translate/modelName";
    static constexpr const char *kModelId = "tasks/translate/modelId";
    static constexpr const char *kModelPath = "tasks/translate/modelPath";
    static constexpr const char *kLaunchMmprojPath = "tasks/translate/mmprojPath";
    static constexpr const char *kLaunchDraftPath = "tasks/translate/draftPath";
    static constexpr const char *kRequestProfileId = "tasks/translate/requestProfileId";

    static constexpr const char *kThemeMode = "ui/theme";
    static constexpr const char *kLanguage = "ui/language";
    static constexpr const char *kWindowX = "ui/windowX";
    static constexpr const char *kWindowY = "ui/windowY";
    static constexpr const char *kWindowWidth = "ui/windowWidth";
    static constexpr const char *kWindowHeight = "ui/windowHeight";
    static constexpr const char *kWindowState = "ui/windowState";

    static constexpr const char *kSourceLang = "translate/sourceLang";
    static constexpr const char *kTargetLang = "translate/targetLang";
    static constexpr const char *kStyleId = "translate/styleId";
    static constexpr const char *kGlossaryId = "translate/glossaryId";

    static constexpr const char *kSetupVersion = "runtime/setupVersion";
    static constexpr const char *kSetupDismissed = "runtime/setupDismissed";
    static constexpr const char *kServerPath = "runtime/serverPath";
    static constexpr const char *kRuntimeRootDir = "runtime/rootDir";
    static constexpr const char *kRuntimeModelsDir = "runtime/modelsDir";
    static constexpr const char *kRuntimeBackend = "runtime/backend";
    static constexpr const char *kInstalledBuild = "runtime/installedBuild";
    static constexpr const char *kRuntimeChannel = "runtime/channel";
    static constexpr const char *kDefaultRuntimeChannel = "stable";
    static constexpr const char *kInstalledTag = "runtime/installedTag";
    static constexpr const char *kAutoStart = "runtime/autoStart";
    static constexpr const char *kStartOnDemand = "runtime/startOnDemand";
    static constexpr const char *kStopOnExit = "runtime/stopOnExit";
    static constexpr const char *kAutoRestart = "runtime/autoRestart";
    static constexpr const char *kStartupTimeoutMs = "runtime/startupTimeoutMs";
    static constexpr const char *kAllowNonLoopback = "runtime/allowNonLoopback";

    static constexpr const char *kLaunchProfileId = "launch/profileId";
    static constexpr const char *kLaunchHost = "launch/host";
    static constexpr const char *kLaunchPort = "launch/port";

    static constexpr const char *kHfToken = "hf/token";

    static constexpr const char *kQuantSelectionGroup = "models/quant";
};

}  // namespace gladtranslate
