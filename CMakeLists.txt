cmake_minimum_required(VERSION 3.21)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# On Windows ZLIB comes from vcpkg (vcpkg.json). Including the toolchain before
# project() triggers manifest installation even when an IDE kit wraps the
# toolchain or reconfigures an existing build tree.
if(WIN32)
    set(_gladtranslate_vcpkg_roots "")
    if(DEFINED ENV{VCPKG_ROOT} AND NOT "$ENV{VCPKG_ROOT}" STREQUAL "")
        list(APPEND _gladtranslate_vcpkg_roots "$ENV{VCPKG_ROOT}")
    endif()
    list(APPEND _gladtranslate_vcpkg_roots "C:/vcpkg" "$ENV{LOCALAPPDATA}/GladTranslate/vcpkg")

    set(_gladtranslate_baseline "")
    if(EXISTS "${CMAKE_SOURCE_DIR}/vcpkg.json")
        file(READ "${CMAKE_SOURCE_DIR}/vcpkg.json" _gladtranslate_manifest)
        string(JSON _gladtranslate_baseline ERROR_VARIABLE _gladtranslate_json_error
               GET "${_gladtranslate_manifest}" "builtin-baseline")
        if(_gladtranslate_json_error)
            set(_gladtranslate_baseline "")
        endif()
    endif()
    find_program(_gladtranslate_git git)

    set(_gladtranslate_vcpkg_toolchain "")
    foreach(_gladtranslate_vcpkg_pass "baseline" "any")
        foreach(_gladtranslate_vcpkg_root IN LISTS _gladtranslate_vcpkg_roots)
            if(NOT EXISTS "${_gladtranslate_vcpkg_root}/scripts/buildsystems/vcpkg.cmake")
                continue()
            endif()
            if(_gladtranslate_vcpkg_pass STREQUAL "baseline")
                if(NOT _gladtranslate_baseline OR NOT _gladtranslate_git)
                    continue()
                endif()
                execute_process(
                    COMMAND "${_gladtranslate_git}" -C "${_gladtranslate_vcpkg_root}" cat-file -e
                            "${_gladtranslate_baseline}^{commit}"
                    RESULT_VARIABLE _gladtranslate_git_result OUTPUT_QUIET ERROR_QUIET)
                if(NOT _gladtranslate_git_result EQUAL 0)
                    continue()
                endif()
            endif()
            set(_gladtranslate_vcpkg_toolchain "${_gladtranslate_vcpkg_root}/scripts/buildsystems/vcpkg.cmake")
            break()
        endforeach()
        if(_gladtranslate_vcpkg_toolchain)
            break()
        endif()
    endforeach()
    unset(_gladtranslate_vcpkg_roots)
    unset(_gladtranslate_vcpkg_root)
    unset(_gladtranslate_vcpkg_pass)
    unset(_gladtranslate_manifest)
    unset(_gladtranslate_baseline)
    unset(_gladtranslate_json_error)
    unset(_gladtranslate_git)
    unset(_gladtranslate_git_result)

    if(_gladtranslate_vcpkg_toolchain)
        include("${_gladtranslate_vcpkg_toolchain}")
        message(STATUS "vcpkg toolchain: ${_gladtranslate_vcpkg_toolchain}")
    endif()
    unset(_gladtranslate_vcpkg_toolchain)
endif()

project(GladTranslate
    VERSION 0.1.0
    DESCRIPTION "Cross-platform desktop text translation powered by local LLMs"
    LANGUAGES CXX
)

set(GLADTRANSLATE_TOP_LEVEL_PROJECT TRUE)

if(MSVC)
    add_compile_options(/utf-8)
    # Silence four /W4 warnings triggered across Qt headers (unreferenced
    # parameters, constant expressions, unreachable template branches, POSIX names).
    add_compile_options(/W4 /wd4100 /wd4127 /wd4702 /wd4996)
else()
    add_compile_options(-Wall -Wextra)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_AUTORCC ON)

option(GLADTRANSLATE_BUILD_TESTS "Build unit tests" ON)
set(GLADLLM_BUILD_TESTS "${GLADTRANSLATE_BUILD_TESTS}")

set(GLADTRANSLATE_QT6_COMPONENTS
    Core
    Gui
    Widgets
    Network
    Concurrent
    Quick
    QuickControls2
    QuickEffects
    Svg
    Qml
    Test
    LinguistTools
)

# Linux Secret Service talks over D-Bus; macOS and Windows ship no Qt DBus need here.
if(UNIX AND NOT APPLE)
    list(APPEND GLADTRANSLATE_QT6_COMPONENTS DBus)
endif()

find_package(Qt6 6.10 REQUIRED COMPONENTS ${GLADTRANSLATE_QT6_COMPONENTS})

# Reject mixed Qt installations (e.g. Homebrew qtbase + Qt online installer)
# at configure time rather than crashing on startup with mismatched QtPrivate symbols.
if(Qt6_FOUND)
    set(_qt6_required_prefixes "")
    foreach(_qt6_comp ${GLADTRANSLATE_QT6_COMPONENTS})
        if(DEFINED Qt6${_qt6_comp}_DIR)
            get_filename_component(_qt6_mod_prefix "${Qt6${_qt6_comp}_DIR}/../../.." ABSOLUTE)
            get_filename_component(_qt6_mod_prefix "${_qt6_mod_prefix}" REALPATH)
            if(NOT _qt6_required_prefixes)
                set(_qt6_required_prefixes "${_qt6_mod_prefix}")
            elseif(NOT "${_qt6_mod_prefix}" STREQUAL "${_qt6_required_prefixes}")
                message(FATAL_ERROR
                    "Qt6 modules resolved from different installations:\n"
                    "  reference: ${_qt6_required_prefixes}\n"
                    "  ${_qt6_comp}: ${_qt6_mod_prefix}\n"
                    "Set CMAKE_PREFIX_PATH to a single Qt 6.10 installation.")
            endif()
        endif()
    endforeach()
    unset(_qt6_required_prefixes)
    unset(_qt6_comp)
    unset(_qt6_mod_prefix)
endif()

find_package(ZLIB QUIET)
if(NOT ZLIB_FOUND)
    if(WIN32)
        message(FATAL_ERROR
            "ZLIB was not found. On Windows it comes from vcpkg (vcpkg.json). "
            "Point VCPKG_ROOT at a vcpkg checkout (or C:\\vcpkg / "
            "%LOCALAPPDATA%\\GladTranslate\\vcpkg) and configure again.")
    else()
        message(FATAL_ERROR
            "ZLIB was not found. Install zlib development headers "
            "(macOS: Xcode Command Line Tools / brew install zlib; "
            "Debian/Ubuntu: apt install zlib1g-dev) and configure again.")
    endif()
endif()

if(APPLE AND TARGET ZLIB::ZLIB)
    # Xcode 26+ requires <SDK>/usr/include/c++/v1 ahead of <SDK>/usr/include;
    # stripping /usr/include from ZLIB's interface dirs prevents -isystem from
    # reordering C headers ahead of libc++.
    get_target_property(ZLIB_INCLUDE_DIRS ZLIB::ZLIB INTERFACE_INCLUDE_DIRECTORIES)
    if(ZLIB_INCLUDE_DIRS)
        list(FILTER ZLIB_INCLUDE_DIRS EXCLUDE REGEX "/usr/include$")
        set_target_properties(ZLIB::ZLIB PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${ZLIB_INCLUDE_DIRS}")
    endif()
endif()

qt_standard_project_setup(REQUIRES 6.10)

# Needed by extern/gladllm/gladllm/HardwareInfo_mac.mm on macOS.
if(APPLE)
    enable_language(OBJCXX)
endif()

if(GLADTRANSLATE_BUILD_TESTS)
    enable_testing()
endif()

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern/gladllm/CMakeLists.txt")
    message(FATAL_ERROR
        "The gladllm submodule at extern/gladllm is not initialized.\n"
        "Run: git submodule update --init --recursive")
endif()

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern/gladui/CMakeLists.txt")
    message(FATAL_ERROR
        "The gladui submodule at extern/gladui is not initialized.\n"
        "Run: git submodule update --init --recursive")
endif()

add_subdirectory(extern/gladllm)

set(GLADUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLADUI_BUILD_GALLERY OFF CACHE BOOL "" FORCE)
set(GLADUI_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/gladui)

add_subdirectory(src)

if(GLADTRANSLATE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
