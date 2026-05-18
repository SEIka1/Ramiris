file(GLOB_RECURSE RAMIRIS_GEAR_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cxx"
)

foreach(_source IN LISTS RAMIRIS_GEAR_CORE_SOURCES)
    if(_source MATCHES "/core/ptype/")
        list(REMOVE_ITEM RAMIRIS_GEAR_CORE_SOURCES "${_source}")
    endif()
endforeach()

if(RAMIRIS_GEAR_CORE_SOURCES)
    add_library(ramiris_gear_core STATIC ${RAMIRIS_GEAR_CORE_SOURCES})
    ramiris_configure_cxx26(ramiris_gear_core PRIVATE)
else()
    add_library(ramiris_gear_core INTERFACE)
endif()

ramiris_target_usage_visibility(ramiris_gear_core _ramiris_gear_core_usage)

target_include_directories(ramiris_gear_core ${_ramiris_gear_core_usage}
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core/interface>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

if(UNIX AND NOT APPLE)
    target_link_libraries(ramiris_gear_core ${_ramiris_gear_core_usage} ${CMAKE_DL_LIBS})
endif()

set(_ramiris_gear_needs_tomlplusplus OFF)
foreach(_source IN LISTS RAMIRIS_GEAR_CORE_SOURCES)
    if(_source MATCHES "/config-manager/" OR _source MATCHES "/convergence/")
        set(_ramiris_gear_needs_tomlplusplus ON)
    endif()
endforeach()

if(_ramiris_gear_needs_tomlplusplus)
    ramiris_find_or_fetch_tomlplusplus()
    target_link_libraries(ramiris_gear_core ${_ramiris_gear_core_usage} tomlplusplus::tomlplusplus)
endif()

add_subdirectory(core)
