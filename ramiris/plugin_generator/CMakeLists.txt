file(GLOB_RECURSE RAMIRIS_PLUGIN_GENERATOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
)

if(RAMIRIS_PLUGIN_GENERATOR_SOURCES)
    add_library(ramiris_plugin_generator STATIC ${RAMIRIS_PLUGIN_GENERATOR_SOURCES})
    ramiris_configure_cxx26(ramiris_plugin_generator PUBLIC)
    target_include_directories(ramiris_plugin_generator PUBLIC "${PROJECT_SOURCE_DIR}")
    target_link_libraries(ramiris_plugin_generator PRIVATE ramiris_gear_core)
else()
    message(STATUS "No plugin generator sources found; skipping ramiris_plugin_generator target")
endif()
