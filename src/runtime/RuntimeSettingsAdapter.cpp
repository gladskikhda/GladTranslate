#include "runtime/RuntimeSettingsAdapter.h"

#include "config/SettingsStore.h"
#include "core/ModelProfiles.h"

namespace gladtranslate {

namespace {

QString effectiveManagedProfileId(const QString &id)
{
    if (const ModelProfiles::Profile *found = ModelProfiles::find(ModelProfiles::instance(), id); found && found->externalOnly) {
        QString fallback = ModelProfiles::defaultIdForRole(ModelProfiles::instance());
        if (!fallback.isEmpty())
            return fallback;
    }
    return id;
}

}  // namespace

RuntimeSettingsAdapter::RuntimeSettingsAdapter(SettingsStore &settings, QObject *parent) : gladllm::RuntimeSettings(parent), m_settings(settings)
{
    // Forward only runtime-relevant settings so UI/window/language changes do not flush caches or models.
    const auto relay = [this](auto signal) { QObject::connect(&m_settings, signal, this, &gladllm::RuntimeSettings::changed); };
    relay(&SettingsStore::baseUrlChanged);
    relay(&SettingsStore::secretsChanged);
    relay(&SettingsStore::connectionTimeoutMsChanged);
    relay(&SettingsStore::responseTimeoutMsChanged);
    relay(&SettingsStore::modelNameChanged);
    relay(&SettingsStore::modelIdChanged);
    relay(&SettingsStore::modelPathChanged);
    relay(&SettingsStore::launchMmprojPathChanged);
    relay(&SettingsStore::launchDraftPathChanged);
    relay(&SettingsStore::requestProfileIdChanged);
    relay(&SettingsStore::connectionModeChanged);
    relay(&SettingsStore::taskRuntimeModesChanged);
    relay(&SettingsStore::lastExternalBaseUrlChanged);
    relay(&SettingsStore::serverPathChanged);
    relay(&SettingsStore::runtimeRootDirChanged);
    relay(&SettingsStore::runtimeModelsDirChanged);
    relay(&SettingsStore::runtimeBackendChanged);
    relay(&SettingsStore::installedBuildChanged);
    relay(&SettingsStore::runtimeChannelChanged);
    relay(&SettingsStore::installedTagChanged);
    relay(&SettingsStore::autoStartChanged);
    relay(&SettingsStore::startOnDemandChanged);
    relay(&SettingsStore::stopOnExitChanged);
    relay(&SettingsStore::autoRestartChanged);
    relay(&SettingsStore::startupTimeoutMsChanged);
    relay(&SettingsStore::allowNonLoopbackChanged);
    relay(&SettingsStore::launchProfileIdChanged);
    relay(&SettingsStore::launchHostChanged);
    relay(&SettingsStore::launchPortChanged);
}

QString RuntimeSettingsAdapter::runtimeRootDir() const
{
    return m_settings.runtimeRootDir();
}

QString RuntimeSettingsAdapter::runtimeModelsDir() const
{
    return m_settings.runtimeModelsDir();
}

QString RuntimeSettingsAdapter::serverPath() const
{
    return m_settings.serverPath();
}

void RuntimeSettingsAdapter::setServerPath(const QString &path)
{
    m_settings.setServerPath(path);
}

QString RuntimeSettingsAdapter::runtimeBackend() const
{
    return m_settings.runtimeBackend();
}

void RuntimeSettingsAdapter::setRuntimeBackend(const QString &backend)
{
    m_settings.setRuntimeBackend(backend);
}

QString RuntimeSettingsAdapter::installedBuild() const
{
    return m_settings.installedBuild();
}

void RuntimeSettingsAdapter::setInstalledBuild(const QString &build)
{
    m_settings.setInstalledBuild(build);
}

QString RuntimeSettingsAdapter::runtimeChannel() const
{
    return m_settings.runtimeChannel();
}

void RuntimeSettingsAdapter::setRuntimeChannel(const QString &channel)
{
    m_settings.setRuntimeChannel(channel);
}

QString RuntimeSettingsAdapter::installedTag() const
{
    return m_settings.installedTag();
}

void RuntimeSettingsAdapter::setInstalledTag(const QString &tag)
{
    m_settings.setInstalledTag(tag);
}

QString RuntimeSettingsAdapter::launchProfileId() const
{
    return m_settings.launchProfileId();
}

void RuntimeSettingsAdapter::setLaunchProfileId(const QString &id)
{
    m_settings.setLaunchProfileId(id);
}

QString RuntimeSettingsAdapter::launchHost() const
{
    return m_settings.launchHost();
}

int RuntimeSettingsAdapter::launchPort() const
{
    return m_settings.launchPort();
}

int RuntimeSettingsAdapter::startupTimeoutMs() const
{
    return m_settings.startupTimeoutMs();
}

bool RuntimeSettingsAdapter::autoStart() const
{
    return m_settings.autoStart();
}

bool RuntimeSettingsAdapter::startOnDemand() const
{
    return m_settings.startOnDemand();
}

bool RuntimeSettingsAdapter::stopOnExit() const
{
    return m_settings.stopOnExit();
}

bool RuntimeSettingsAdapter::autoRestart() const
{
    return m_settings.autoRestart();
}

bool RuntimeSettingsAdapter::allowNonLoopback() const
{
    return m_settings.allowNonLoopback();
}

int RuntimeSettingsAdapter::connectionTimeoutMs() const
{
    return m_settings.connectionTimeoutMs();
}

int RuntimeSettingsAdapter::responseTimeoutMs() const
{
    return m_settings.responseTimeoutMs();
}

QStringList RuntimeSettingsAdapter::managedTasks() const
{
    return m_settings.managedRoles();
}

bool RuntimeSettingsAdapter::isManagedTask(const QString &task) const
{
    return m_settings.isManagedRole(task);
}

QString RuntimeSettingsAdapter::modelRecipeId() const
{
    QString id = m_settings.modelId();
    if (m_settings.isManagedRole(QString::fromLatin1(SettingsStore::kTaskTranslate)))
        return effectiveManagedProfileId(id);
    return id;
}

QString RuntimeSettingsAdapter::modelIdForTask(const QString &task) const
{
    QString id = m_settings.requestProfileIdForRole(task);
    if (m_settings.isManagedRole(task))
        return effectiveManagedProfileId(id);
    return id;
}

QString RuntimeSettingsAdapter::modelNameForTask(const QString &task) const
{
    return m_settings.modelNameForRole(task);
}

QString RuntimeSettingsAdapter::baseUrlForTask(const QString &task) const
{
    return m_settings.effectiveBaseUrlForRole(task);
}

QString RuntimeSettingsAdapter::modelPathForTask(const QString &task) const
{
    return m_settings.launchModelPathForRole(task);
}

void RuntimeSettingsAdapter::setModelPathForTask(const QString &task, const QString &path)
{
    m_settings.setLaunchModelPathForRole(task, path);
}

QString RuntimeSettingsAdapter::projectorPathForTask(const QString &task) const
{
    return m_settings.launchMmprojPathForRole(task);
}

void RuntimeSettingsAdapter::setProjectorPathForTask(const QString &task, const QString &path)
{
    m_settings.setLaunchMmprojPathForRole(task, path);
}

QString RuntimeSettingsAdapter::draftPathForTask(const QString &task) const
{
    return m_settings.launchDraftPathForRole(task);
}

void RuntimeSettingsAdapter::setDraftPathForTask(const QString &task, const QString &path)
{
    m_settings.setLaunchDraftPathForRole(task, path);
}

QString RuntimeSettingsAdapter::selectedQuant(const QString &modelId) const
{
    return m_settings.selectedQuant(modelId);
}

void RuntimeSettingsAdapter::setSelectedQuant(const QString &modelId, const QString &quantId)
{
    m_settings.setSelectedQuant(modelId, quantId);
}

void RuntimeSettingsAdapter::activateRepository(const QString &repo, const QString & /*task*/)
{
    m_settings.selectModelProfile(repo);
}

void RuntimeSettingsAdapter::save()
{
    m_settings.forceSave();
}

}  // namespace gladtranslate
