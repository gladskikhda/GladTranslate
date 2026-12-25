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

if(WIN32 AND _gladtranslate_zlib_dll)
    add_custom_command(TARGET test_smoke POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${_gladtranslate_zlib_dll}" "$<TARGET_FILE_DIR:test_smoke>"
        VERBATIM
    )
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
