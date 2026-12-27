#include <QDir>
#include <QFont>
#include <QGuiApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include "app/AppController.h"
#include "app/I18n.h"
#include "app/UiController.h"
#include "app/WindowPlacement.h"
#include "config/GlossaryStore.h"
#include "config/RequestProfileStore.h"
#include "config/SettingsStore.h"
#include "core/ModelProfiles.h"
#include "gladllm/HardwareInfo.h"
#include "gladllm/HostInfo.h"
#include "gladllm/InstallTransaction.h"
#include "gladllm/ModuleResources.h"
#include "gladllm/RuntimePaths.h"
#include "runtime/RuntimeHost.h"
#include "runtime/SelfTestController.h"

namespace {

void setApplicationIdentity()
{
    QCoreApplication::setOrganizationName(QStringLiteral("gladtranslate"));
    QCoreApplication::setApplicationName(QStringLiteral("GladTranslate"));
    gladllm::setApplicationName(QStringLiteral("GladTranslate"));
    gladllm::setManagedAlias(QStringLiteral("gladtranslate-local"));
}

void applyUiFont(QGuiApplication &app)
{
#ifdef Q_OS_MACOS
    const QStringList families = {QStringLiteral("SF Pro Text"), QStringLiteral("SF Pro Display")};
#elif defined(Q_OS_WIN)
    const QStringList families = {QStringLiteral("Segoe UI")};
#else
    const QStringList families = {QStringLiteral("Ubuntu"), QStringLiteral("Cantarell"), QStringLiteral("Roboto")};
#endif
    QFont uiFont;
    uiFont.setFamilies(families);
    app.setFont(uiFont);
}

QIcon makeWindowIcon()
{
#ifdef Q_OS_MACOS
    // macOS HIG uses ~80.5% squircle inside 1024x1024; setWindowIcon overrides
    // the bundle .icns in the Dock, so full-bleed PNGs look oversized.
    const QString pattern = QStringLiteral(":/icons/macos/gladtranslate-%1.png");
    constexpr int sizes[] = {16, 24, 32, 48, 64, 128, 256, 512, 1024};
#else
    const QString pattern = QStringLiteral(":/icons/gladtranslate-%1.png");
    constexpr int sizes[] = {16, 24, 32, 48, 64, 128, 256, 512};
#endif
    QIcon windowIcon;
    for (const int size : sizes)
        windowIcon.addFile(pattern.arg(size), QSize(size, size));
    return windowIcon;
}

void applyVisualStyle(QGuiApplication &app)
{
    app.setWindowIcon(makeWindowIcon());
    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    applyUiFont(app);
}

void prepareRuntimeDirectories(const gladllm::RuntimePaths &paths)
{
    const QString dirError = paths.ensureDirectories();
    if (!dirError.isEmpty())
        qWarning().noquote() << dirError;

    QLockFile installLock(paths.installLockPath());
    installLock.setStaleLockTime(30 * 1000);
    if (installLock.tryLock(0)) {
        gladllm::InstallTransaction::cleanupStaging(paths, false);
        installLock.unlock();
    } else {
        gladllm::InstallTransaction::cleanupStaging(paths);
    }
}

}  // namespace

int main(int argc, char *argv[])
{
    qInfo() << "runtime Qt:" << qVersion() << QLibraryInfo::path(QLibraryInfo::LibrariesPath);

    QGuiApplication app(argc, argv);

    setApplicationIdentity();
    gladllmInitResources();
    applyVisualStyle(app);

    const QString userProfilesDir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("profiles/models"));
    gladtranslate::ModelProfiles::loadInstance(userProfilesDir);

    gladtranslate::SettingsStore settingsStore;
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "Settings", &settingsStore);

    gladtranslate::I18n i18n(settingsStore);
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "I18n", &i18n);

    gladtranslate::GlossaryStore glossaryStore;
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "Glossaries", &glossaryStore);

    gladtranslate::RequestProfileStore requestProfiles(settingsStore);
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "RequestProfiles", &requestProfiles);

    gladllm::RuntimePaths runtimePaths(settingsStore.runtimeRootDir(), settingsStore.runtimeModelsDir());
    prepareRuntimeDirectories(runtimePaths);

    gladtranslate::RuntimeHost runtimeHost(settingsStore);
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "Runtime", &runtimeHost.runtime());
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "RuntimeInstaller", &runtimeHost.runtimeInstaller());
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "ModelInstaller", &runtimeHost.modelInstaller());
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "ConnectionProbe", &runtimeHost.connectionProbe());
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "LaunchProfiles", &runtimeHost.launchProfiles());
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "RuntimeLog", &runtimeHost.runtimeLog());

    gladllm::HardwareInfo hardwareInfo;
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "HardwareInfo", &hardwareInfo);

    gladtranslate::SelfTestController selfTestController(settingsStore, runtimeHost.runtime(), runtimeHost.profiles());
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "SelfTest", &selfTestController);

    gladtranslate::UiController uiController(settingsStore);
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "UiController", &uiController);

    gladtranslate::WindowPlacement windowPlacement;
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "WindowPlacement", &windowPlacement);

    gladtranslate::AppController appController(settingsStore, runtimeHost, requestProfiles, glossaryStore, uiController);
    qmlRegisterSingletonInstance("GladTranslate", 1, 0, "Controller", &appController);

    QObject::connect(&app, &QCoreApplication::aboutToQuit, &runtimeHost, &gladtranslate::RuntimeHost::shutdown);

    QQmlApplicationEngine engine;
    QObject::connect(&i18n, &gladtranslate::I18n::languageApplied, &engine, [&engine]() { engine.retranslate(); });
    QObject::connect(&i18n, &gladtranslate::I18n::languageApplied, &runtimeHost, &gladtranslate::RuntimeHost::retranslate);
    QObject::connect(&i18n, &gladtranslate::I18n::languageApplied, &selfTestController, &gladtranslate::SelfTestController::retranslate);
    QObject::connect(&i18n, &gladtranslate::I18n::languageApplied, &appController, &gladtranslate::AppController::retranslate);

    i18n.applyInitial();

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/GladTranslate/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
