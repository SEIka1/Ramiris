file(GLOB _ramiris_ptype_children CONFIGURE_DEPENDS
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/*"
)

foreach(_child IN LISTS _ramiris_ptype_children)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_child}"
        AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_child}/CMakeLists.txt")
        add_subdirectory("${_child}")
    endif()
endforeach()
