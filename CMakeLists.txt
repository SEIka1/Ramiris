cmake_minimum_required(VERSION 3.20)

project(Ramiris
    VERSION 0.1.0
    DESCRIPTION "Project generator with a C++ plugin system"
    LANGUAGES CXX
)

include(GNUInstallDirs)
include(FetchContent)
include(CTest)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(RAMIRIS_FETCH_DEPS "Fetch third-party dependencies when find_package cannot locate them" ON)

function(ramiris_configure_cxx26 target visibility)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "Target ${target} does not exist")
    endif()

    get_target_property(_target_type "${target}" TYPE)
    if(NOT _target_type STREQUAL "INTERFACE_LIBRARY")
        set_target_properties("${target}" PROPERTIES
            CXX_STANDARD 26
            CXX_STANDARD_REQUIRED YES
            CXX_EXTENSIONS NO
        )
    endif()

    target_compile_options("${target}" ${visibility}
        $<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-std=c++26>
    )

endfunction()

function(ramiris_target_usage_visibility target output_variable)
    get_target_property(_target_type "${target}" TYPE)
    if(_target_type STREQUAL "INTERFACE_LIBRARY")
        set("${output_variable}" INTERFACE PARENT_SCOPE)
    else()
        set("${output_variable}" PUBLIC PARENT_SCOPE)
    endif()
endfunction()

function(ramiris_find_or_fetch_cli11)
    if(TARGET CLI11::CLI11)
        return()
    endif()

    find_package(CLI11 2.4.2 QUIET CONFIG)
    if(TARGET CLI11::CLI11)
        return()
    endif()

    if(NOT RAMIRIS_FETCH_DEPS)
        message(FATAL_ERROR "CLI11 2.4.2 was not found. Enable RAMIRIS_FETCH_DEPS or install CLI11.")
    endif()

    FetchContent_Declare(CLI11
        GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
        GIT_TAG v2.4.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(CLI11)
endfunction()

function(ramiris_find_or_fetch_tomlplusplus)
    if(TARGET tomlplusplus::tomlplusplus)
        return()
    endif()

    find_package(tomlplusplus 3.4.0 QUIET CONFIG)
    if(TARGET tomlplusplus::tomlplusplus)
        return()
    endif()

    if(NOT RAMIRIS_FETCH_DEPS)
        message(FATAL_ERROR "tomlplusplus 3.4.0 was not found. Enable RAMIRIS_FETCH_DEPS or install tomlplusplus.")
    endif()

    FetchContent_Declare(tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.4.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(tomlplusplus)
endfunction()

function(ramiris_find_or_fetch_gtest)
    if(TARGET GTest::gtest_main)
        return()
    endif()

    find_package(GTest 1.17.0 QUIET CONFIG)
    if(TARGET GTest::gtest_main)
        return()
    endif()

    if(NOT RAMIRIS_FETCH_DEPS)
        message(FATAL_ERROR "GoogleTest 1.17.0 was not found. Enable RAMIRIS_FETCH_DEPS or install gtest.")
    endif()

    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)
endfunction()

function(ramiris_add_plugin target)
    set(_options)
    set(_one_value_args CATEGORY OUTPUT_NAME CXX_STANDARD MANIFEST)
    set(_multi_value_args SOURCES)
    cmake_parse_arguments(RAMIRIS_PLUGIN "${_options}" "${_one_value_args}" "${_multi_value_args}" ${ARGN})

    if(NOT RAMIRIS_PLUGIN_SOURCES)
        message(FATAL_ERROR "ramiris_add_plugin(${target}) requires SOURCES")
    endif()

    if(NOT RAMIRIS_PLUGIN_CATEGORY)
        get_filename_component(RAMIRIS_PLUGIN_CATEGORY "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
    endif()

    add_library("${target}" MODULE ${RAMIRIS_PLUGIN_SOURCES})

    set(_plugin_cxx_standard 26)
    if(RAMIRIS_PLUGIN_CXX_STANDARD)
        set(_plugin_cxx_standard "${RAMIRIS_PLUGIN_CXX_STANDARD}")
    endif()

    if(_plugin_cxx_standard LESS 17 OR _plugin_cxx_standard GREATER 26)
        message(FATAL_ERROR "Plugin ${target} requested C++${_plugin_cxx_standard}; supported plugin standards are C++17 through C++26")
    endif()

    set_target_properties("${target}" PROPERTIES
        CXX_STANDARD "${_plugin_cxx_standard}"
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )

    if(_plugin_cxx_standard EQUAL 26)
        ramiris_configure_cxx26("${target}" PRIVATE)
    endif()

    target_link_libraries("${target}" PRIVATE ramiris_gear_core)
    target_include_directories("${target}" PRIVATE
        "${PROJECT_SOURCE_DIR}"
        "${PROJECT_SOURCE_DIR}/ramiris/gear/core/interface"
    )

    set(_plugin_output_name "${target}")
    if(RAMIRIS_PLUGIN_OUTPUT_NAME)
        set(_plugin_output_name "${RAMIRIS_PLUGIN_OUTPUT_NAME}")
    endif()

    set_target_properties("${target}" PROPERTIES
        PREFIX ""
        OUTPUT_NAME "${_plugin_output_name}"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/${RAMIRIS_PLUGIN_CATEGORY}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/${RAMIRIS_PLUGIN_CATEGORY}"
    )

    if(RAMIRIS_PLUGIN_MANIFEST)
        if(NOT IS_ABSOLUTE "${RAMIRIS_PLUGIN_MANIFEST}")
            set(RAMIRIS_PLUGIN_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/${RAMIRIS_PLUGIN_MANIFEST}")
        endif()
        if(NOT EXISTS "${RAMIRIS_PLUGIN_MANIFEST}")
            message(FATAL_ERROR "Plugin ${target} manifest does not exist: ${RAMIRIS_PLUGIN_MANIFEST}")
        endif()

        add_custom_command(TARGET "${target}" POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${RAMIRIS_PLUGIN_MANIFEST}"
                "$<TARGET_FILE_DIR:${target}>/${_plugin_output_name}.ramiris-plugin.toml"
        )
        install(FILES "${RAMIRIS_PLUGIN_MANIFEST}"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/ramiris/plugins/${RAMIRIS_PLUGIN_CATEGORY}"
            RENAME "${_plugin_output_name}.ramiris-plugin.toml"
        )
    endif()

    install(TARGETS "${target}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/ramiris/plugins/${RAMIRIS_PLUGIN_CATEGORY}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_LIBDIR}/ramiris/plugins/${RAMIRIS_PLUGIN_CATEGORY}"
    )
endfunction()

set(RAMIRIS_CLI_SOURCES)

add_subdirectory(ramiris)

find_package(Threads REQUIRED)

add_executable(ramiris main.cpp ${RAMIRIS_CLI_SOURCES})
ramiris_configure_cxx26(ramiris PRIVATE)
target_include_directories(ramiris PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(ramiris PRIVATE ramiris_gear_core Threads::Threads)
target_compile_definitions(ramiris PRIVATE
    RAMIRIS_BUILTIN_PLUGIN_ROOT="${CMAKE_BINARY_DIR}/plugins"
    RAMIRIS_INSTALL_PLUGIN_ROOT="${CMAKE_INSTALL_FULL_LIBDIR}/ramiris/plugins"
)

if(TARGET ramiris_plugin_generator)
    target_link_libraries(ramiris PRIVATE ramiris_plugin_generator)
endif()

if(RAMIRIS_CLI_SOURCES)
    ramiris_find_or_fetch_cli11()
    target_link_libraries(ramiris PRIVATE CLI11::CLI11)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(ramiris PRIVATE ${CMAKE_DL_LIBS})
elseif(WIN32)
    target_link_libraries(ramiris PRIVATE DelayImp.lib)
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/plugins/CMakeLists.txt")
    add_subdirectory(plugins)
endif()

if(BUILD_TESTING AND EXISTS "${PROJECT_SOURCE_DIR}/tests/CMakeLists.txt")
    add_subdirectory(tests)
endif()

install(TARGETS ramiris
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(DIRECTORY "${PROJECT_SOURCE_DIR}/ramiris/gear/core/interface/"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/ramiris/gear/core/interface"
    FILES_MATCHING
        PATTERN "*.h"
        PATTERN "*.hpp"
        PATTERN "*.hxx"
)

if(EXISTS "${PROJECT_SOURCE_DIR}/plugins")
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/plugins/"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/ramiris/plugins"
        FILES_MATCHING
            PATTERN "*.so"
            PATTERN "*.dylib"
            PATTERN "*.dll"
            PATTERN "*.ramiris-plugin.toml"
    )
endif()

if(EXISTS "${PROJECT_SOURCE_DIR}/templates")
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/templates/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/ramiris/templates"
    )
endif()
