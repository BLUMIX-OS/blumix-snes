cmake_minimum_required(VERSION 3.16)
project(blumix_format NONE)

find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)
if(NOT CLANG_FORMAT_EXECUTABLE)
    message(FATAL_ERROR "clang-format was not found. Install clang-format to use these targets.")
endif()

file(GLOB_RECURSE FORMAT_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/kernel/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/kernel/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/*/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/*/src/*.h"
)

list(FILTER FORMAT_FILES EXCLUDE REGEX "/libs/terminal/include/")

if(NOT FORMAT_FILES)
    message(FATAL_ERROR "No C source or header files found in kernel/, libs/, or examples/")
endif()

add_custom_target(clang-format
    COMMAND "${CLANG_FORMAT_EXECUTABLE}" -i ${FORMAT_FILES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Formatting C sources"
    VERBATIM
)

add_custom_target(clang-format-check
    COMMAND "${CLANG_FORMAT_EXECUTABLE}" --dry-run --Werror ${FORMAT_FILES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Checking C source formatting"
    VERBATIM
)
