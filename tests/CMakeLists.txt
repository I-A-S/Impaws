set(SRC_FILES
    "cpp/main.cpp"
    "cpp/api_tests.cpp"
)

add_executable(TestSuite ${SRC_FILES})
target_link_libraries(TestSuite PRIVATE libauxid impaws impaws_c)
target_include_directories(TestSuite PRIVATE "${impaws_ROOT}/src/hpp")
set_target_properties(TestSuite PROPERTIES CXX_SCAN_FOR_MODULES ON)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND WIN32)
    target_link_libraries(TestSuite PRIVATE stdc++exp)
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(TestSuite PRIVATE "LINKER:--allow-multiple-definition")
endif()
add_test(NAME TestSuite COMMAND TestSuite)

# A plain C99 program: proves that impaws.h compiles as C and that the C API links and runs.
add_executable(CApiSmoke "c/c_api_smoke.c")
target_link_libraries(CApiSmoke PRIVATE impaws_c)
set_target_properties(CApiSmoke PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    LINKER_LANGUAGE CXX
)
if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
    target_compile_options(CApiSmoke PRIVATE -Wall -Wextra -pedantic -Werror)
elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    # libauxid passes -fno-rtti to every language, and GCC warns about it in C with no flag to
    # silence it, so -Werror is left out here.
    target_compile_options(CApiSmoke PRIVATE -Wall -Wextra -pedantic)
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(CApiSmoke PRIVATE "LINKER:--allow-multiple-definition")
endif()
add_test(NAME CApiSmoke COMMAND CApiSmoke)
