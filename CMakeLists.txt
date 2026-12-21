# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

cmake_minimum_required(VERSION 3.16)
project(FLTKRetro VERSION 1.1.2 LANGUAGES C CXX)

# When this file is add_subdirectory'd, CMAKE_SOURCE_DIR is the consumer.
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(RETRO_IS_TOP_LEVEL ON)
else()
    set(RETRO_IS_TOP_LEVEL OFF)
endif()

if(RETRO_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    endif()
    set(_retro_default ON)
else()
    set(_retro_default OFF)
endif()

include(cmake/OpenGL.cmake)       # RETRO_WITH_GL_DEFAULT: ON when OpenGL is found
option(RETRO_WITH_GL      "Build OpenGL rendering support"              ${RETRO_WITH_GL_DEFAULT})
option(RETRO_BUILD_DEMO   "Build the retro_demo application"            ${_retro_default})
option(RETRO_BUILD_TESTS  "Build the CTest test suite"                  ${_retro_default})
option(RETRO_INSTALL_DEMO "Install the retro_demo application"          ${_retro_default})
option(RETRO_INSTALL      "Install the library, headers, CMake package and bundled FLTK" ${_retro_default})

include(GNUInstallDirs)

# Our sources only (FLTK keep its own flags).
function(retro_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

include(cmake/FLTK.cmake)        # fltk::fltk, fltk::gl (deps/fltk, static)
include(cmake/FLTKRetroInstall.cmake)  # retro_install(<target> VENDOR <name>)

add_subdirectory(src)            # the FLTKRetro library
if(RETRO_BUILD_DEMO)
    add_subdirectory(demo)       # retro_demo
    add_subdirectory(examples)   # hello (the README example)
endif()
if(RETRO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Optional API documentation (not part of the default build). Only when
# this project is top-level, so a consumer's own `doc` target is left alone.
if(RETRO_IS_TOP_LEVEL)
    find_package(Doxygen QUIET)
    if(DOXYGEN_FOUND)
        add_custom_target(doc
            COMMAND ${CMAKE_COMMAND} -E env FLTKRETRO_VERSION=${FLTKRetro_VERSION}
                ${DOXYGEN_EXECUTABLE} "${PROJECT_SOURCE_DIR}/doc/Doxyfile"
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            COMMENT "API docs: doc/html/index.html"
            VERBATIM)
    endif()
endif()