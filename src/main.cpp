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
#include "gladllm/SecretStore.h"
#include "gladllm/SingleInstanceGuard.h"
#include "QmlSingletons.h"
#include "runtime/RuntimeHost.h"
#include "runtime/SelfTestController.h"
#include "SourceImageProvider.h"

namespace {

void setApplicationIdentity()
{
    QCoreApplication::setOrganizationName(QStringLiteral("gladtranslate"));
    QCoreApplication::setApplicationName(QStringLiteral("GladTranslate"));
    gladllm::setApplicationName(QStringLiteral("GladTranslate"));
    gladllm::setManagedAlias(QStringLiteral("gladtranslate-local"));
    gladllm::SecretStore::setServiceName(QStringLiteral("org.gladtranslate.app"));
    gladllm::SecretStore::setCredentialPrefix(QStringLiteral("GladTranslate"));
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
    gladtranslate::I18n i18n(settingsStore);
    gladtranslate::GlossaryStore glossaryStore;
    gladtranslate::RequestProfileStore requestProfiles(settingsStore);

    gladllm::RuntimePaths runtimePaths(settingsStore.runtimeRootDir(), settingsStore.runtimeModelsDir());
    prepareRuntimeDirectories(runtimePaths);

    gladllm::SingleInstanceGuard instanceGuard(runtimePaths.instanceLockPath());
    QString guardError;
    const bool soleInstance = instanceGuard.tryAcquire(guardError);
    if (!soleInstance)
        qWarning().noquote() << guardError;

    gladtranslate::RuntimeHost runtimeHost(settingsStore);
    runtimeHost.runtime().setSingleInstanceHeld(!soleInstance);
    runtimeHost.runtime().bindSingleInstanceGuard(&instanceGuard);
    gladllm::HardwareInfo hardwareInfo;
    gladtranslate::SelfTestController selfTestController(settingsStore, runtimeHost.runtime(), runtimeHost.profiles());
    gladtranslate::UiController uiController(settingsStore);
    gladtranslate::WindowPlacement windowPlacement;
    gladtranslate::AppController appController(settingsStore, runtimeHost, requestProfiles, glossaryStore, uiController);

    // Declared before QQmlApplicationEngine so the engine tears down before
    // the static singleton pointers are cleared.
    gladtranslate::QmlSingletonsScope qmlSingletons({
        .settings = &settingsStore,
        .i18n = &i18n,
        .glossaries = &glossaryStore,
        .requestProfiles = &requestProfiles,
        .runtime = &runtimeHost.runtime(),
        .runtimeInstaller = &runtimeHost.runtimeInstaller(),
        .modelInstaller = &runtimeHost.modelInstaller(),
        .connectionProbe = &runtimeHost.connectionProbe(),
        .launchProfiles = &runtimeHost.launchProfiles(),
        .runtimeLog = &runtimeHost.runtimeLog(),
        .hardwareInfo = &hardwareInfo,
        .selfTest = &selfTestController,
        .uiController = &uiController,
        .windowPlacement = &windowPlacement,
        .controller = &appController,
    });

    QObject::connect(&app, &QCoreApplication::aboutToQuit, &runtimeHost, [&runtimeHost, &instanceGuard]() {
        runtimeHost.shutdown();
        instanceGuard.release();
    });

    QQmlApplicationEngine engine;
    auto *sourceImageProvider = new gladtranslate::SourceImageProvider();
    engine.addImageProvider(QStringLiteral("source"), sourceImageProvider);
    // Scoped to engine lifetime so the provider is never touched after QML teardown.
    QObject::connect(&appController, &gladtranslate::AppController::sourceImageUpdated, &engine, [sourceImageProvider](const QImage &image) { sourceImageProvider->setImage(image); });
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
