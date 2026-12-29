if(WIN32)
    get_filename_component(_gladtranslate_zlib_lib_dir "${ZLIB_LIBRARY_RELEASE}" DIRECTORY)
    find_file(GLADTRANSLATE_ZLIB_RUNTIME_DLL
        NAMES z.dll zlib.dll zlib1.dll
        HINTS "${_gladtranslate_zlib_lib_dir}/../bin" "${_gladtranslate_zlib_lib_dir}"
    )
    set(_gladtranslate_zlib_dll "${GLADTRANSLATE_ZLIB_RUNTIME_DLL}")
    unset(GLADTRANSLATE_ZLIB_RUNTIME_DLL CACHE)
endif()

qt_add_executable(test_smoke test_smoke.cpp)
target_link_libraries(test_smoke PRIVATE Qt6::Test gladllm)
add_test(NAME test_smoke COMMAND test_smoke)

qt_add_executable(test_text_chunker test_text_chunker.cpp)
target_link_libraries(test_text_chunker PRIVATE Qt6::Test gladtranslate_core)
add_test(NAME test_text_chunker COMMAND test_text_chunker)

qt_add_executable(test_glossary test_glossary.cpp)
target_link_libraries(test_glossary PRIVATE Qt6::Test gladtranslate_core)
add_test(NAME test_glossary COMMAND test_glossary)

qt_add_executable(test_model_profiles test_model_profiles.cpp)
file(GLOB TEST_MODEL_PROFILE_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/resources/profiles/models/*.json")
qt_add_resources(test_model_profiles "test_model_profiles_res"
    PREFIX "/profiles/models"
    BASE "${CMAKE_SOURCE_DIR}/resources/profiles/models"
    FILES ${TEST_MODEL_PROFILE_FILES}
)
target_compile_definitions(test_model_profiles PRIVATE
    GLADTRANSLATE_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)
target_link_libraries(test_model_profiles PRIVATE Qt6::Test gladtranslate_core)
add_test(NAME test_model_profiles COMMAND test_model_profiles)

qt_add_executable(test_settings_store test_settings_store.cpp)
target_link_libraries(test_settings_store PRIVATE Qt6::Test gladtranslate_config)
target_compile_definitions(test_settings_store PRIVATE GLADTRANSLATE_TEST_ISOLATE_SECRETS)
add_test(NAME test_settings_store COMMAND test_settings_store)

qt_add_executable(test_glossary_store test_glossary_store.cpp)
target_link_libraries(test_glossary_store PRIVATE Qt6::Test gladtranslate_config)
add_test(NAME test_glossary_store COMMAND test_glossary_store)

qt_add_executable(test_translation_models test_translation_models.cpp)
qt_add_resources(test_translation_models "test_translation_models_res"
    PREFIX "/profiles/models"
    BASE "${CMAKE_SOURCE_DIR}/resources/profiles/models"
    FILES ${TEST_MODEL_PROFILE_FILES}
)
target_link_libraries(test_translation_models PRIVATE Qt6::Test gladtranslate_models)
add_test(NAME test_translation_models COMMAND test_translation_models)

qt_add_executable(test_runtime_host test_runtime_host.cpp)
target_link_libraries(test_runtime_host PRIVATE Qt6::Test gladtranslate_runtime)
target_compile_definitions(test_runtime_host PRIVATE
    GLADTRANSLATE_TEST_ISOLATE_SECRETS
    GLADTRANSLATE_MOCK_SERVER="$<TARGET_FILE:mock_llama_server>"
)
add_test(NAME test_runtime_host COMMAND test_runtime_host)

qt_add_executable(test_image_encoder test_image_encoder.cpp)
target_link_libraries(test_image_encoder PRIVATE Qt6::Test gladtranslate_app)
add_test(NAME test_image_encoder COMMAND test_image_encoder)

qt_add_executable(test_app_controller test_app_controller.cpp)
target_link_libraries(test_app_controller PRIVATE Qt6::Test gladtranslate_app)
target_compile_definitions(test_app_controller PRIVATE
    GLADTRANSLATE_TEST_ISOLATE_SECRETS
    GLADTRANSLATE_MOCK_SERVER="$<TARGET_FILE:mock_llama_server>"
)
add_test(NAME test_app_controller COMMAND test_app_controller)

if(WIN32 AND _gladtranslate_zlib_dll)
    foreach(_gladtranslate_test_target test_smoke test_text_chunker test_glossary test_model_profiles test_settings_store test_glossary_store test_translation_models test_runtime_host test_image_encoder test_app_controller)
        add_custom_command(TARGET ${_gladtranslate_test_target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${_gladtranslate_zlib_dll}" "$<TARGET_FILE_DIR:${_gladtranslate_test_target}>"
            VERBATIM
        )
    endforeach()
    unset(_gladtranslate_test_target)
endif()

# Enforce a default 300 s timeout and headless platform across all tests in
# this directory so hung event loops fail promptly without requiring a display.
get_property(_gladtranslate_all_tests DIRECTORY PROPERTY TESTS)
foreach(_gladtranslate_test IN LISTS _gladtranslate_all_tests)
    get_property(_gladtranslate_timeout TEST ${_gladtranslate_test} PROPERTY TIMEOUT)
    if(NOT _gladtranslate_timeout)
        set_tests_properties(${_gladtranslate_test} PROPERTIES TIMEOUT 300)
    endif()
    get_property(_gladtranslate_env TEST ${_gladtranslate_test} PROPERTY ENVIRONMENT)
    list(FIND _gladtranslate_env "QT_QPA_PLATFORM=offscreen" _gladtranslate_has_offscreen)
    if(_gladtranslate_has_offscreen EQUAL -1)
        list(APPEND _gladtranslate_env "QT_QPA_PLATFORM=offscreen")
        set_tests_properties(${_gladtranslate_test} PROPERTIES ENVIRONMENT "${_gladtranslate_env}")
    endif()
endforeach()
unset(_gladtranslate_all_tests)
unset(_gladtranslate_test)
unset(_gladtranslate_timeout)
unset(_gladtranslate_env)
unset(_gladtranslate_has_offscreen)
