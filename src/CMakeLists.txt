add_library(impaws STATIC
    cpp/impaws.cpp
)

target_sources(impaws
    PUBLIC FILE_SET project_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_LIST_DIR}/modules"
        FILES
            modules/impaws.cppm
)

target_link_libraries(impaws PUBLIC libauxid)
set_target_properties(impaws PROPERTIES CXX_SCAN_FOR_MODULES ON)
