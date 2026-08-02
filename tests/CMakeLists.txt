file(GLOB_RECURSE RAMIRIS_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
)

list(FILTER RAMIRIS_TEST_SOURCES EXCLUDE REGEX "/fixtures/")

if(NOT RAMIRIS_TEST_SOURCES)
    message(STATUS "No test sources found; skipping tests target")
    return()
endif()

include(GoogleTest)

ramiris_find_or_fetch_gtest()

add_executable(tests ${RAMIRIS_TEST_SOURCES})
add_executable(ramiris_tests ALIAS tests)
ramiris_configure_cxx26(tests PRIVATE)
target_include_directories(tests PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(tests PRIVATE ramiris_gear_core GTest::gtest_main)
if(TARGET ramiris_plugin_generator)
    target_link_libraries(tests PRIVATE ramiris_plugin_generator)
endif()
target_compile_definitions(tests PRIVATE
    RAMIRIS_TEST_PLUGIN_ROOT="${CMAKE_BINARY_DIR}/test-plugins"
    RAMIRIS_BUILTIN_PLUGIN_ROOT="${CMAKE_BINARY_DIR}/plugins"
)

add_library(ramiris_test_generator_plugin MODULE
    "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/test_generator_plugin.cpp"
)
ramiris_configure_cxx26(ramiris_test_generator_plugin PRIVATE)
target_include_directories(ramiris_test_generator_plugin PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(ramiris_test_generator_plugin PRIVATE ramiris_gear_core)
set_target_properties(ramiris_test_generator_plugin PROPERTIES
    PREFIX ""
    OUTPUT_NAME "test_generator"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test-plugins/generator"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test-plugins/generator"
)
add_custom_command(TARGET ramiris_test_generator_plugin POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/test_generator.ramiris-plugin.toml"
        "$<TARGET_FILE_DIR:ramiris_test_generator_plugin>/test_generator.ramiris-plugin.toml"
)

add_library(ramiris_test_language_plugin MODULE
    "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/test_language_plugin.cpp"
)
ramiris_configure_cxx26(ramiris_test_language_plugin PRIVATE)
target_include_directories(ramiris_test_language_plugin PRIVATE "${PROJECT_SOURCE_DIR}")
target_link_libraries(ramiris_test_language_plugin PRIVATE ramiris_gear_core)
set_target_properties(ramiris_test_language_plugin PROPERTIES
    PREFIX ""
    OUTPUT_NAME "test_language"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test-plugins/language"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test-plugins/language"
)
add_custom_command(TARGET ramiris_test_language_plugin POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/test_language.ramiris-plugin.toml"
        "$<TARGET_FILE_DIR:ramiris_test_language_plugin>/test_language.ramiris-plugin.toml"
)

add_dependencies(tests ramiris_test_generator_plugin ramiris_test_language_plugin)

foreach(_ramiris_builtin_plugin_target IN ITEMS
    ramiris_plugin_cpp_language
    ramiris_plugin_console_app
    ramiris_plugin_cmake_build_system
    ramiris_plugin_readme_generator
    ramiris_plugin_clang_format_quality
)
    if(TARGET "${_ramiris_builtin_plugin_target}")
        add_dependencies(tests "${_ramiris_builtin_plugin_target}")
    endif()
endforeach()

gtest_discover_tests(tests
    DISCOVERY_MODE PRE_TEST
)

add_custom_target(check
    COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure
    DEPENDS tests
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
)
