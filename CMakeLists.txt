CMAKE_MINIMUM_REQUIRED(VERSION 3.10)

PROJECT(WBAES)

include_directories(include)
include_directories(${PROJECT_SOURCE_DIR}/include)

aux_source_directory(src/WBMatrix WBAES_SRC)
aux_source_directory(src/ WBAES_SRC)

add_library(WBAES_LIB ${WBAES_SRC})

add_executable(WBAES test/main.c)

target_link_libraries(WBAES WBAES_LIB)

SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=c99 -O2")

# Enable tests
enable_testing()

# Coverage option
option(ENABLE_COVERAGE "Enable coverage flags" ON)
if(ENABLE_COVERAGE)
    if(NOT MSVC)
        # disable optimizations and add coverage flags for GCC/Clang
        string(REPLACE "-O2" "-O0" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g --coverage")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} --coverage")
    else()
        message(STATUS "Coverage is enabled but MSVC detected; skipping GCC/Clang coverage flags.")
    endif()
endif()

# Unit tests
add_executable(wbaes_tests
    test/test_wbaes.c
)
target_link_libraries(wbaes_tests WBAES_LIB)
add_test(NAME wbaes_tests COMMAND wbaes_tests)

# Coverage report target (gcovr)
if(NOT MSVC)
    find_program(GCOVR_EXECUTABLE NAMES gcovr)
    if(GCOVR_EXECUTABLE)
    add_custom_target(coverage
        COMMAND ${CMAKE_COMMAND} -E env GCOV_PREFIX=. GCOV_PREFIX_STRIP=0
        ${GCOVR_EXECUTABLE}
            -r ${PROJECT_SOURCE_DIR}
            --filter "${PROJECT_SOURCE_DIR}/src/aes.c"
            --filter "${PROJECT_SOURCE_DIR}/src/wbaes.c"
            --branches
            --xml-pretty -o ${PROJECT_BINARY_DIR}/coverage.xml
        COMMAND ${GCOVR_EXECUTABLE}
            -r ${PROJECT_SOURCE_DIR}
            --filter "${PROJECT_SOURCE_DIR}/src/aes.c"
            --filter "${PROJECT_SOURCE_DIR}/src/wbaes.c"
            --branches
            --html --html-details -o ${PROJECT_BINARY_DIR}/coverage.html
        DEPENDS wbaes_tests
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
        COMMENT "Generating coverage report for src/aes.c and src/wbaes.c"
    )
    endif()
endif()