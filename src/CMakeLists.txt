# Layer target graph (docs/03-architecture.md):
#   gladllm -> gladtranslate_core -> gladtranslate_config -> gladtranslate_models
#           -> gladtranslate_runtime -> gladtranslate_app -> gladtranslate

if(NOT GLADTRANSLATE_TOP_LEVEL_PROJECT)
    message(FATAL_ERROR
        "GladTranslate is configured from the repository root: point the IDE at "
        "${CMAKE_SOURCE_DIR}/.. (the top-level CMakeLists.txt), not at src/. "
        "The Qt modules, ZLIB and the layer targets are set up there.")
endif()
