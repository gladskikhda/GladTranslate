#include "QmlSingletons.h"

namespace gladtranslate {

SettingsStore *SettingsSingleton::s_instance = nullptr;
I18n *I18nSingleton::s_instance = nullptr;
GlossaryStore *GlossariesSingleton::s_instance = nullptr;
RequestProfileStore *RequestProfilesSingleton::s_instance = nullptr;
gladllm::RuntimeController *RuntimeSingleton::s_instance = nullptr;
gladllm::RuntimeInstaller *RuntimeInstallerSingleton::s_instance = nullptr;
gladllm::ModelInstaller *ModelInstallerSingleton::s_instance = nullptr;
gladllm::ConnectionProbe *ConnectionProbeSingleton::s_instance = nullptr;
gladllm::LaunchProfileStore *LaunchProfilesSingleton::s_instance = nullptr;
RuntimeLog *RuntimeLogSingleton::s_instance = nullptr;
gladllm::HardwareInfo *HardwareInfoSingleton::s_instance = nullptr;
SelfTestController *SelfTestSingleton::s_instance = nullptr;
UiController *UiControllerSingleton::s_instance = nullptr;
gladui::WindowPlacement *WindowPlacementSingleton::s_instance = nullptr;
AppController *ControllerSingleton::s_instance = nullptr;

QmlSingletonsScope::QmlSingletonsScope(const QmlSingletonInstances &instances)
{
    SettingsSingleton::s_instance = instances.settings;
    I18nSingleton::s_instance = instances.i18n;
    GlossariesSingleton::s_instance = instances.glossaries;
    RequestProfilesSingleton::s_instance = instances.requestProfiles;
    RuntimeSingleton::s_instance = instances.runtime;
    RuntimeInstallerSingleton::s_instance = instances.runtimeInstaller;
    ModelInstallerSingleton::s_instance = instances.modelInstaller;
    ConnectionProbeSingleton::s_instance = instances.connectionProbe;
    LaunchProfilesSingleton::s_instance = instances.launchProfiles;
    RuntimeLogSingleton::s_instance = instances.runtimeLog;
    HardwareInfoSingleton::s_instance = instances.hardwareInfo;
    SelfTestSingleton::s_instance = instances.selfTest;
    UiControllerSingleton::s_instance = instances.uiController;
    WindowPlacementSingleton::s_instance = instances.windowPlacement;
    ControllerSingleton::s_instance = instances.controller;
}

QmlSingletonsScope::~QmlSingletonsScope()
{
    SettingsSingleton::s_instance = nullptr;
    I18nSingleton::s_instance = nullptr;
    GlossariesSingleton::s_instance = nullptr;
    RequestProfilesSingleton::s_instance = nullptr;
    RuntimeSingleton::s_instance = nullptr;
    RuntimeInstallerSingleton::s_instance = nullptr;
    ModelInstallerSingleton::s_instance = nullptr;
    ConnectionProbeSingleton::s_instance = nullptr;
    LaunchProfilesSingleton::s_instance = nullptr;
    RuntimeLogSingleton::s_instance = nullptr;
    HardwareInfoSingleton::s_instance = nullptr;
    SelfTestSingleton::s_instance = nullptr;
    UiControllerSingleton::s_instance = nullptr;
    WindowPlacementSingleton::s_instance = nullptr;
    ControllerSingleton::s_instance = nullptr;
}

}  // namespace gladtranslate
