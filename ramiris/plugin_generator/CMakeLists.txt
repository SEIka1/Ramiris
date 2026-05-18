file(GLOB_RECURSE RAMIRIS_PLUGIN_GENERATOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
)

if(RAMIRIS_PLUGIN_GENERATOR_SOURCES)
    add_executable(ramiris_plugin_generator ${RAMIRIS_PLUGIN_GENERATOR_SOURCES})
    ramiris_configure_cxx26(ramiris_plugin_generator PRIVATE)
    target_include_directories(ramiris_plugin_generator PRIVATE "${PROJECT_SOURCE_DIR}")
    target_link_libraries(ramiris_plugin_generator PRIVATE ramiris_gear_core)

    install(TARGETS ramiris_plugin_generator
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
else()
    message(STATUS "No plugin generator sources found; skipping ramiris_plugin_generator target")
endif()
