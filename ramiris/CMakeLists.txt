file(GLOB RAMIRIS_CLI_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/CLI/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/CLI/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CLI/*.cxx"
)

set(RAMIRIS_CLI_SOURCES ${RAMIRIS_CLI_SOURCES} PARENT_SCOPE)

add_subdirectory(gear)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/plugin_generator/CMakeLists.txt")
    add_subdirectory(plugin_generator)
endif()
