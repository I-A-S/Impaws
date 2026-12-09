add_library(impaws STATIC
    cpp/impaws.cpp
)

target_sources(impaws
    PUBLIC FILE_SET project_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_LIST_DIR}/modules"
        FILES
            modules/impaws-definitions.cppm
            modules/impaws.cppm
)

target_include_directories(impaws PUBLIC
    "$<BUILD_INTERFACE:${impaws_ROOT}/include>"
)

target_link_libraries(impaws PUBLIC libauxid glm::glm-header-only)
set_target_properties(impaws PROPERTIES CXX_SCAN_FOR_MODULES ON)

# The C API: a thin shim over the C++ API, with every symbol hidden except IMPAWS_API ones.
add_library(impaws_c STATIC
    cpp/impaws_c.cpp
)

target_compile_definitions(impaws_c PRIVATE IMPAWS_BUILDING_LIBRARY)
target_include_directories(impaws_c PRIVATE "${CMAKE_CURRENT_LIST_DIR}/hpp")
target_link_libraries(impaws_c PUBLIC impaws)
set_target_properties(impaws_c PROPERTIES
    C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    CXX_SCAN_FOR_MODULES ON
)
