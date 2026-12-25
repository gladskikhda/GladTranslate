#pragma once

#include <QList>
#include <QObject>
#include <QString>

#include "core/ModelProfiles.h"
#include "gladllm/ConnectionProbe.h"
#include "gladllm/InstalledState.h"
#include "gladllm/KnownModels.h"
#include "gladllm/LaunchProfileStore.h"
#include "gladllm/ModelInstaller.h"
#include "gladllm/RuntimeController.h"
#include "gladllm/RuntimeInstaller.h"
#include "gladllm/SecretProvider.h"
#include "gladllm/TaskRegistry.h"
#include "runtime/RuntimeLog.h"
#include "runtime/RuntimeSettingsAdapter.h"

namespace gladtranslate {

class SettingsStore;

class RuntimeHost : public QObject
{
    Q_OBJECT

public:
    explicit RuntimeHost(SettingsStore &settings, const QList<ModelProfiles::Profile> &profiles = ModelProfiles::instance(), QObject *parent = nullptr);
    ~RuntimeHost() override;

    static gladllm::SecretProvider secretProvider();
    static void registerTasks(gladllm::TaskRegistry &tasks);
    static QString taskMessage(gladllm::TaskMessage kind, const QString &task, const QString &detail);

    const QList<ModelProfiles::Profile> &profiles() const { return m_profiles; }
    RuntimeSettingsAdapter &runtimeSettings() { return m_runtimeSettings; }
    const RuntimeSettingsAdapter &runtimeSettings() const { return m_runtimeSettings; }
    gladllm::TaskRegistry &tasks() { return m_tasks; }
    const gladllm::TaskRegistry &tasks() const { return m_tasks; }
    gladllm::KnownModels &knownModels() { return m_knownModels; }
    const gladllm::KnownModels &knownModels() const { return m_knownModels; }
    gladllm::InstalledState &installedState() { return m_installedState; }
    gladllm::LaunchProfileStore &launchProfiles() { return m_launchProfiles; }
    gladllm::RuntimeController &runtime() { return m_runtime; }
    gladllm::RuntimeInstaller &runtimeInstaller() { return m_runtimeInstaller; }
    gladllm::ModelInstaller &modelInstaller() { return m_modelInstaller; }
    gladllm::ConnectionProbe &connectionProbe() { return m_connectionProbe; }
    RuntimeLog &runtimeLog() { return m_runtimeLog; }

    void retranslate();
    void shutdown();

private:
    QList<ModelProfiles::Profile> m_profiles;
    RuntimeSettingsAdapter m_runtimeSettings;
    gladllm::TaskRegistry m_tasks;
    gladllm::KnownModels m_knownModels;
    gladllm::InstalledState m_installedState;
    gladllm::LaunchProfileStore m_launchProfiles;
    gladllm::RuntimeController m_runtime;
    gladllm::RuntimeInstaller m_runtimeInstaller;
    gladllm::ModelInstaller m_modelInstaller;
    gladllm::ConnectionProbe m_connectionProbe;
    RuntimeLog m_runtimeLog;
    bool m_shutDown = false;
};

}  // namespace gladtranslate
