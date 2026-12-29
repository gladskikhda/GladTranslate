#pragma once

#include <QJSEngine>
#include <QQmlEngine>
#include <qqmlregistration.h>

#include "app/AppController.h"
#include "app/I18n.h"
#include "app/UiController.h"
#include "app/WindowPlacement.h"
#include "config/GlossaryListModel.h"
#include "config/GlossaryStore.h"
#include "config/RequestParametersModel.h"
#include "config/RequestProfileListModel.h"
#include "config/RequestProfileStore.h"
#include "config/SettingsStore.h"
#include "gladllm/ConnectionProbe.h"
#include "gladllm/HardwareInfo.h"
#include "gladllm/LaunchProfileStore.h"
#include "gladllm/ModelInstaller.h"
#include "gladllm/ModelQuantModel.h"
#include "gladllm/RuntimeController.h"
#include "gladllm/RuntimeInstaller.h"
#include "runtime/RuntimeLog.h"
#include "runtime/SelfTestController.h"

namespace gladtranslate {

struct QmlSingletonInstances {
    SettingsStore *settings = nullptr;
    I18n *i18n = nullptr;
    GlossaryStore *glossaries = nullptr;
    RequestProfileStore *requestProfiles = nullptr;
    gladllm::RuntimeController *runtime = nullptr;
    gladllm::RuntimeInstaller *runtimeInstaller = nullptr;
    gladllm::ModelInstaller *modelInstaller = nullptr;
    gladllm::ConnectionProbe *connectionProbe = nullptr;
    gladllm::LaunchProfileStore *launchProfiles = nullptr;
    RuntimeLog *runtimeLog = nullptr;
    gladllm::HardwareInfo *hardwareInfo = nullptr;
    SelfTestController *selfTest = nullptr;
    UiController *uiController = nullptr;
    WindowPlacement *windowPlacement = nullptr;
    AppController *controller = nullptr;
};

class QmlSingletonsScope
{
public:
    explicit QmlSingletonsScope(const QmlSingletonInstances &instances);
    ~QmlSingletonsScope();

    QmlSingletonsScope(const QmlSingletonsScope &) = delete;
    QmlSingletonsScope &operator=(const QmlSingletonsScope &) = delete;
};

namespace detail {

template <typename T> T *exposeSingleton(T *instance, QJSEngine *jsEngine)
{
    Q_ASSERT(instance != nullptr);
    Q_ASSERT(jsEngine->thread() == instance->thread());
    QJSEngine::setObjectOwnership(instance, QJSEngine::CppOwnership);
    return instance;
}

}  // namespace detail

struct GlossaryListModelForeign {
    Q_GADGET
    QML_FOREIGN(gladtranslate::GlossaryListModel)
    QML_ANONYMOUS
};

struct RequestParametersModelForeign {
    Q_GADGET
    QML_FOREIGN(gladtranslate::RequestParametersModel)
    QML_ANONYMOUS
};

struct RequestProfileListModelForeign {
    Q_GADGET
    QML_FOREIGN(gladtranslate::RequestProfileListModel)
    QML_ANONYMOUS
};

struct ModelQuantModelForeign {
    Q_GADGET
    QML_FOREIGN(gladllm::ModelQuantModel)
    QML_NAMED_ELEMENT(ModelQuantModel)
    QML_UNCREATABLE("Provided by ModelInstaller")
};

struct SettingsSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::SettingsStore)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Settings)

public:
    static gladtranslate::SettingsStore *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::SettingsStore *s_instance;
};

struct I18nSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::I18n)
    QML_SINGLETON
    QML_NAMED_ELEMENT(I18n)

public:
    static gladtranslate::I18n *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::I18n *s_instance;
};

struct GlossariesSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::GlossaryStore)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Glossaries)

public:
    static gladtranslate::GlossaryStore *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::GlossaryStore *s_instance;
};

struct RequestProfilesSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::RequestProfileStore)
    QML_SINGLETON
    QML_NAMED_ELEMENT(RequestProfiles)

public:
    static gladtranslate::RequestProfileStore *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::RequestProfileStore *s_instance;
};

struct RuntimeSingleton {
    Q_GADGET
    QML_FOREIGN(gladllm::RuntimeController)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Runtime)

public:
    static gladllm::RuntimeController *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladllm::RuntimeController *s_instance;
};

struct RuntimeInstallerSingleton {
    Q_GADGET
    QML_FOREIGN(gladllm::RuntimeInstaller)
    QML_SINGLETON
    QML_NAMED_ELEMENT(RuntimeInstaller)

public:
    static gladllm::RuntimeInstaller *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladllm::RuntimeInstaller *s_instance;
};

struct ModelInstallerSingleton {
    Q_GADGET
    QML_FOREIGN(gladllm::ModelInstaller)
    QML_SINGLETON
    QML_NAMED_ELEMENT(ModelInstaller)

public:
    static gladllm::ModelInstaller *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladllm::ModelInstaller *s_instance;
};

struct ConnectionProbeSingleton {
    Q_GADGET
    QML_FOREIGN(gladllm::ConnectionProbe)
    QML_SINGLETON
    QML_NAMED_ELEMENT(ConnectionProbe)

public:
    static gladllm::ConnectionProbe *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladllm::ConnectionProbe *s_instance;
};

struct LaunchProfilesSingleton {
    Q_GADGET
    QML_FOREIGN(gladllm::LaunchProfileStore)
    QML_SINGLETON
    QML_NAMED_ELEMENT(LaunchProfiles)

public:
    static gladllm::LaunchProfileStore *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladllm::LaunchProfileStore *s_instance;
};

struct RuntimeLogSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::RuntimeLog)
    QML_SINGLETON
    QML_NAMED_ELEMENT(RuntimeLog)

public:
    static gladtranslate::RuntimeLog *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::RuntimeLog *s_instance;
};

struct HardwareInfoSingleton {
    Q_GADGET
    QML_FOREIGN(gladllm::HardwareInfo)
    QML_SINGLETON
    QML_NAMED_ELEMENT(HardwareInfo)

public:
    static gladllm::HardwareInfo *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladllm::HardwareInfo *s_instance;
};

struct SelfTestSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::SelfTestController)
    QML_SINGLETON
    QML_NAMED_ELEMENT(SelfTest)

public:
    static gladtranslate::SelfTestController *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::SelfTestController *s_instance;
};

struct UiControllerSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::UiController)
    QML_SINGLETON
    QML_NAMED_ELEMENT(UiController)

public:
    static gladtranslate::UiController *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::UiController *s_instance;
};

struct WindowPlacementSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::WindowPlacement)
    QML_SINGLETON
    QML_NAMED_ELEMENT(WindowPlacement)

public:
    static gladtranslate::WindowPlacement *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::WindowPlacement *s_instance;
};

struct ControllerSingleton {
    Q_GADGET
    QML_FOREIGN(gladtranslate::AppController)
    QML_SINGLETON
    QML_NAMED_ELEMENT(Controller)

public:
    static gladtranslate::AppController *create(QQmlEngine *, QJSEngine *jsEngine) { return detail::exposeSingleton(s_instance, jsEngine); }

    static gladtranslate::AppController *s_instance;
};

}  // namespace gladtranslate
