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
