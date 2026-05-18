ramiris_target_usage_visibility(ramiris_gear_core _ramiris_gear_core_usage)

target_include_directories(ramiris_gear_core ${_ramiris_gear_core_usage}
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/interface>"
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ptype/CMakeLists.txt")
    add_subdirectory(ptype)
endif()
