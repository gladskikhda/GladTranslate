#include "runtime/RuntimeHost.h"

#include <QCoreApplication>

#include "config/SettingsStore.h"
#include "gladllm/SecretStore.h"
#include "runtime/ModelDescriptors.h"

namespace gladtranslate {

namespace {

gladllm::TaskRegistry buildTaskRegistry()
{
    gladllm::TaskRegistry tasks;
    RuntimeHost::registerTasks(tasks);
    return tasks;
}

gladllm::KnownModels buildKnownModels(const QList<ModelProfiles::Profile> &profiles)
{
    gladllm::KnownModels models;
    models.set(modelDescriptorsFromProfiles(profiles));
    return models;
}

}  // namespace

RuntimeHost::RuntimeHost(SettingsStore &settings, const QList<ModelProfiles::Profile> &profiles, QObject *parent)
    : QObject(parent), m_profiles(profiles), m_runtimeSettings(settings), m_tasks(buildTaskRegistry()), m_knownModels(buildKnownModels(m_profiles)), m_installedState(m_runtimeSettings),
      m_launchProfiles(m_runtimeSettings, m_knownModels), m_runtime(m_runtimeSettings, m_launchProfiles, m_tasks, m_knownModels, &m_installedState),
      m_runtimeInstaller(m_runtimeSettings, m_installedState), m_modelInstaller(m_runtimeSettings, m_runtime, m_installedState, m_tasks, m_knownModels), m_connectionProbe(m_runtimeSettings),
      m_runtimeLog(m_runtimeSettings)
{
    const gladllm::SecretProvider provider = secretProvider();
    m_runtime.setSecretProvider(provider);
    m_runtime.setTaskMessageHandler(&RuntimeHost::taskMessage);
    m_modelInstaller.setSecretProvider(provider);
    m_connectionProbe.setSecretProvider(provider);

    m_runtimeLog.setServer(m_runtime.server());
    connect(&m_runtime, &gladllm::RuntimeController::serverChanged, this, [this]() { m_runtimeLog.setServer(m_runtime.server()); });
}

RuntimeHost::~RuntimeHost()
{
    shutdown();
}

gladllm::SecretProvider RuntimeHost::secretProvider()
{
    return gladllm::SecretStore::makeDefaultProvider(SettingsStore::secretNamespace());
}

void RuntimeHost::registerTasks(gladllm::TaskRegistry &tasks)
{
    const QString translateId = QString::fromLatin1(SettingsStore::kTaskTranslate);
    tasks.registerTask(translateId, QCoreApplication::translate("gladtranslate::RuntimeHost", "Translation"));
    tasks.setDefaultTask(translateId);
}

QString RuntimeHost::taskMessage(gladllm::TaskMessage kind, const QString &task, const QString &detail)
{
    if (task != QLatin1String(SettingsStore::kTaskTranslate))
        return {};

    const auto trHost = [](const char *text) { return QCoreApplication::translate("gladtranslate::RuntimeHost", text); };

    switch (kind) {
    case gladllm::TaskMessage::ModelNotSelected:
        return trHost("Translation model is not selected — pick a model in Settings → Models");
    case gladllm::TaskMessage::ModelFileNotFound:
        return trHost("Translation model file not found: %1 — re-select the model in Settings → Models").arg(detail);
    case gladllm::TaskMessage::SwitchingToModel:
        return trHost("Starting the translation model…");
    }
    return {};
}

void RuntimeHost::retranslate()
{
    m_runtime.retranslate();
    m_runtimeInstaller.retranslate();
    m_modelInstaller.retranslate();
}

void RuntimeHost::shutdown()
{
    if (m_shutDown)
        return;
    m_shutDown = true;
    m_runtimeLog.setServer(nullptr);
    m_modelInstaller.shutdown();
    m_runtimeInstaller.shutdown();
    m_runtime.shutdownSync();
}

}  // namespace gladtranslate
