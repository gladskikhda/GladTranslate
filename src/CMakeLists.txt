# Layer target graph (docs/03-architecture.md):
#   gladllm -> gladtranslate_core -> gladtranslate_config -> gladtranslate_models
#           -> gladtranslate_runtime -> gladtranslate_app -> gladtranslate

if(NOT GLADTRANSLATE_TOP_LEVEL_PROJECT)
    message(FATAL_ERROR
        "GladTranslate is configured from the repository root: point the IDE at "
        "${CMAKE_SOURCE_DIR}/.. (the top-level CMakeLists.txt), not at src/. "
        "The Qt modules, ZLIB and the layer targets are set up there.")
endif()

add_library(gladtranslate_core STATIC
    core/ValueParsing.h
    core/RequestProfile.h
    core/RequestProfile.cpp
    core/LanguageCatalog.h
    core/LanguageCatalog.cpp
    core/Glossary.h
    core/Glossary.cpp
    core/TextChunker.h
    core/TextChunker.cpp
    core/ModelProfiles.h
    core/ModelProfiles.cpp
    core/TranslationRequest.h
    core/TranslationResult.h
)
target_include_directories(gladtranslate_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gladtranslate_core PUBLIC gladllm Qt6::Core)

qt_add_library(gladtranslate_config STATIC
    config/SecretStore.h
    config/SecretStore.cpp
    config/SettingsStore.h
    config/SettingsStore.cpp
    config/RequestParametersModel.h
    config/RequestParametersModel.cpp
    config/RequestProfileListModel.h
    config/RequestProfileListModel.cpp
    config/RequestProfileStore.h
    config/RequestProfileStore.cpp
    config/GlossaryListModel.h
    config/GlossaryListModel.cpp
    config/GlossaryStore.h
    config/GlossaryStore.cpp
)
target_include_directories(gladtranslate_config PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gladtranslate_config PUBLIC gladtranslate_core Qt6::Core Qt6::Gui)

if(WIN32)
    target_sources(gladtranslate_config PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/config/SecretStore_win.cpp")
    target_link_libraries(gladtranslate_config PRIVATE advapi32)
elseif(APPLE)
    target_sources(gladtranslate_config PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/config/SecretStore_mac.cpp")
    find_library(SECURITY_FRAMEWORK Security REQUIRED)
    target_link_libraries(gladtranslate_config PRIVATE ${SECURITY_FRAMEWORK})
else()
    target_sources(gladtranslate_config PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/config/SecretStore_linux.cpp")
    target_link_libraries(gladtranslate_config PRIVATE Qt6::DBus)
endif()

add_library(gladtranslate_models STATIC
    models/TranslationModel.h
    models/TranslationModel.cpp
    models/ChatTranslationModel.h
    models/ChatTranslationModel.cpp
    models/CompletionTranslationModel.h
    models/CompletionTranslationModel.cpp
)
target_include_directories(gladtranslate_models PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gladtranslate_models PUBLIC gladtranslate_config)

qt_add_library(gladtranslate_runtime STATIC
    runtime/RuntimeSettingsAdapter.h
    runtime/RuntimeSettingsAdapter.cpp
    runtime/ModelDescriptors.h
    runtime/ModelDescriptors.cpp
    runtime/RuntimeHost.h
    runtime/RuntimeHost.cpp
    runtime/SelfTestController.h
    runtime/SelfTestController.cpp
    runtime/RuntimeLog.h
    runtime/RuntimeLog.cpp
    runtime/LogDocumentSync.h
    runtime/LogDocumentSync.cpp
)
target_include_directories(gladtranslate_runtime PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gladtranslate_runtime PUBLIC gladtranslate_models gladtranslate_config gladllm Qt6::Core Qt6::Gui Qt6::Network Qt6::Concurrent PRIVATE Qt6::Quick)

qt_add_library(gladtranslate_app STATIC
    app/I18n.h
    app/I18n.cpp
    app/UiController.h
    app/UiController.cpp
    app/WindowPlacement.h
    app/WindowPlacement.cpp
    app/ImageEncoder.h
    app/ImageEncoder.cpp
    app/TranslationController.h
    app/TranslationController.cpp
    app/AppController.h
    app/AppController.cpp
)
target_include_directories(gladtranslate_app PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gladtranslate_app PUBLIC gladtranslate_runtime Qt6::Gui)

qt_add_executable(gladtranslate
    main.cpp
    SourceImageProvider.h
    SourceImageProvider.cpp
    "${CMAKE_SOURCE_DIR}/resources/resources.qrc"
)

target_link_libraries(gladtranslate PRIVATE
    gladtranslate_app
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

file(GLOB MODEL_PROFILE_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/resources/profiles/models/*.json")
qt_add_resources(gladtranslate "app_model_profiles"
    PREFIX "/profiles/models"
    BASE "${CMAKE_SOURCE_DIR}/resources/profiles/models"
    FILES ${MODEL_PROFILE_FILES}
)

file(GLOB REQUEST_PROFILE_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/resources/profiles/requests/*.json")
qt_add_resources(gladtranslate "app_request_profiles"
    PREFIX "/profiles/requests"
    BASE "${CMAKE_SOURCE_DIR}/resources/profiles/requests"
    FILES ${REQUEST_PROFILE_FILES}
)

if(APPLE)
    file(GLOB ICON_PNG_FILES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/resources/icons/macos/gladtranslate-[0-9]*.png")
else()
    file(GLOB ICON_PNG_FILES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/resources/icons/gladtranslate-[0-9]*.png")
endif()

qt_add_resources(gladtranslate "app_icons"
    PREFIX "/icons"
    BASE "${CMAKE_SOURCE_DIR}/resources/icons"
    FILES ${ICON_PNG_FILES}
        "${CMAKE_SOURCE_DIR}/resources/icons/app-icon.svg"
)

file(GLOB UI_ICON_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/resources/icons/ui/*.svg")
qt_add_resources(gladtranslate "ui_icons"
    PREFIX "/icons/ui"
    BASE "${CMAKE_SOURCE_DIR}/resources/icons/ui"
    FILES ${UI_ICON_FILES}
)

if(WIN32)
    target_sources(gladtranslate PRIVATE
        "${CMAKE_SOURCE_DIR}/resources/icons/gladtranslate.rc")
    get_filename_component(_zlib_lib_dir "${ZLIB_LIBRARY_RELEASE}" DIRECTORY)
    find_file(GLADTRANSLATE_ZLIB_RUNTIME_DLL
        NAMES z.dll zlib.dll zlib1.dll
        HINTS "${_zlib_lib_dir}/../bin" "${_zlib_lib_dir}"
    )
    if(GLADTRANSLATE_ZLIB_RUNTIME_DLL)
        add_custom_command(TARGET gladtranslate POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${GLADTRANSLATE_ZLIB_RUNTIME_DLL}" "$<TARGET_FILE_DIR:gladtranslate>"
            COMMENT "Copying the zlib runtime DLL beside gladtranslate.exe"
            VERBATIM
        )
    endif()
    unset(GLADTRANSLATE_ZLIB_RUNTIME_DLL CACHE)
endif()

option(GLADTRANSLATE_MACOS_APP_BUNDLE "Build gladtranslate as a macOS .app bundle" OFF)
if(APPLE)
    set(MACOSX_BUNDLE_ICON_FILE gladtranslate.icns)
    set(app_icon_macos "${CMAKE_SOURCE_DIR}/resources/icons/gladtranslate.icns")
    set_source_files_properties(${app_icon_macos} PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources")
    if(GLADTRANSLATE_MACOS_APP_BUNDLE)
        set_target_properties(gladtranslate PROPERTIES
            MACOSX_BUNDLE TRUE
            OUTPUT_NAME "GladTranslate"
            MACOSX_BUNDLE_BUNDLE_NAME "GladTranslate"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.gladtranslate.GladTranslate"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        )
        target_sources(gladtranslate PRIVATE ${app_icon_macos})

        install(TARGETS gladtranslate
            BUNDLE DESTINATION .
        )
        qt_generate_deploy_app_script(
            TARGET gladtranslate
            OUTPUT_SCRIPT deploy_gladtranslate_script
            NO_UNSUPPORTED_PLATFORM_ERROR
            DEPLOY_TOOL_OPTIONS -hardened-runtime
        )
        install(SCRIPT "${deploy_gladtranslate_script}")
    endif()
endif()

target_include_directories(gladtranslate PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

file(GLOB_RECURSE GLADTRANSLATE_QML_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/qml/*.qml")
foreach(_qml IN LISTS GLADTRANSLATE_QML_FILES)
    file(RELATIVE_PATH _alias "${CMAKE_CURRENT_SOURCE_DIR}/qml" "${_qml}")
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_alias}")
endforeach()

set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/qml/Theme.qml"
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(gladtranslate
    URI GladTranslate
    VERSION 1.0
    SOURCES
        QmlSingletons.h
        QmlSingletons.cpp
    QML_FILES ${GLADTRANSLATE_QML_FILES}
)

# Without QM_FILES_OUTPUT_VARIABLE, qt_add_translations embeds the compiled
# .qm catalogs at ":/i18n/gladtranslate_<lang>.qm", matching I18n::install().
qt_add_translations(gladtranslate
    TS_FILES
        "${CMAKE_SOURCE_DIR}/resources/i18n/gladtranslate_en.ts"
        "${CMAKE_SOURCE_DIR}/resources/i18n/gladtranslate_ru.ts"
    RESOURCE_PREFIX "/i18n"
)
