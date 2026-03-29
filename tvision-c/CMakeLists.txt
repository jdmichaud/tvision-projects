cmake_minimum_required(VERSION 3.10)
project(tvision-c C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ---- Sanitizers (auto-enabled in Debug mode) ----
# In Debug: AddressSanitizer + UndefinedBehaviorSanitizer
# Covers: buffer overflows, use-after-free, use-after-return,
#         use-after-scope, stack/heap out-of-bounds, double-free,
#         memory leaks, undefined behavior
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

set(TV_SANITIZER_FLAGS "")
if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT WIN32)
    set(TV_SANITIZER_FLAGS
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -fno-sanitize-recover=all
    )
    message(STATUS "Debug build: AddressSanitizer + UBSan enabled")
    message(STATUS "  ASAN output: /tmp/tvision-asan.<pid>.log")
endif()

# ---- Library ----
file(GLOB_RECURSE LIB_SRC
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.c"
)

add_library(tvision-c ${LIB_SRC})
target_include_directories(tvision-c PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_options(tvision-c PRIVATE -Wall -Wextra ${TV_SANITIZER_FLAGS})
target_link_options(tvision-c PUBLIC ${TV_SANITIZER_FLAGS})

if(UNIX)
    target_compile_definitions(tvision-c PRIVATE _GNU_SOURCE)

    # ncurses
    find_library(NCURSESW ncursesw)
    if(NOT NCURSESW AND APPLE)
        find_library(NCURSESW ncurses)
    endif()
    if(NCURSESW)
        message(STATUS "Found 'ncursesw': ${NCURSESW}")
        find_path(NCURSESW_INCLUDE "ncursesw/ncurses.h")
        if(NCURSESW_INCLUDE)
            target_include_directories(tvision-c PRIVATE "${NCURSESW_INCLUDE}/ncursesw")
        else()
            find_path(NCURSESW_INCLUDE "ncurses.h")
            if(NCURSESW_INCLUDE)
                target_include_directories(tvision-c PRIVATE "${NCURSESW_INCLUDE}")
            endif()
        endif()
        target_compile_definitions(tvision-c PRIVATE HAVE_NCURSES)
        target_link_libraries(tvision-c PUBLIC ${NCURSESW})

        find_library(TINFOW tinfow)
        if(NOT TINFOW)
            find_library(TINFOW tinfo)
        endif()
        if(TINFOW)
            message(STATUS "Found 'tinfow': ${TINFOW}")
            target_link_libraries(tvision-c PUBLIC ${TINFOW})
        endif()
    else()
        message(WARNING "'ncursesw' not found - building without ncurses support")
    endif()
endif()

# ---- Tests ----
option(TV_BUILD_TESTS "Build tests" ON)
if(TV_BUILD_TESTS)
    file(GLOB_RECURSE TEST_SRC "${CMAKE_CURRENT_SOURCE_DIR}/test/*.c")

    add_executable(tvision-c-test ${TEST_SRC})
    target_include_directories(tvision-c-test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/test"
    )
    target_link_libraries(tvision-c-test PRIVATE tvision-c)
    target_compile_options(tvision-c-test PRIVATE -Wall -Wextra)
    if(UNIX)
        target_compile_definitions(tvision-c-test PRIVATE _GNU_SOURCE)
    endif()

    # Run tests as part of the build
    # ASAN output goes to /tmp/tvision-asan.<pid>.log so it's readable
    # even when ncurses has the terminal in raw mode
    add_custom_command(
        OUTPUT tvision-c-test-passed
        COMMAND ${CMAKE_COMMAND} -E env
            "ASAN_OPTIONS=detect_leaks=0:log_path=/tmp/tvision-asan"
            "UBSAN_OPTIONS=log_path=/tmp/tvision-ubsan"
            $<TARGET_FILE:tvision-c-test>
        COMMAND ${CMAKE_COMMAND} -E touch tvision-c-test-passed
        DEPENDS tvision-c-test
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    )
    add_custom_target(tvision-c-test-run ALL DEPENDS tvision-c-test-passed)
endif()

# ---- Examples ----
option(TV_BUILD_EXAMPLES "Build examples" ON)
if(TV_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
