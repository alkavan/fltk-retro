# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

# Default: the source tree in deps/fltk (see README: git clone --branch release-1.4.5 ...),
# or another FLTK source tree with -DRETRO_FLTK_DIR=<path>.
# Alternative: -DRETRO_SYSTEM_FLTK=ON uses an installed FLTK 1.4 (find_package CONFIG).

option(RETRO_SYSTEM_FLTK "Use an installed FLTK 1.4 instead of deps/fltk" OFF)
set(RETRO_FLTK_DIR ${PROJECT_SOURCE_DIR}/deps/fltk CACHE PATH "FLTK 1.4 source tree")

if(NOT RETRO_SYSTEM_FLTK)
    set(FLTK_DIR_SOURCE ${RETRO_FLTK_DIR})
    if(NOT EXISTS ${FLTK_DIR_SOURCE}/CMakeLists.txt)
        message(FATAL_ERROR
            "FLTK sources not found in ${FLTK_DIR_SOURCE}. Run:\n"
            "  git clone --branch release-1.4.5 --depth 1 https://github.com/fltk/fltk.git deps/fltk\n"
            "or configure with -DRETRO_FLTK_DIR=<FLTK source tree> or -DRETRO_SYSTEM_FLTK=ON.")
    endif()
    set(FLTK_BUILD_SHARED_LIBS   OFF CACHE BOOL "" FORCE)  # static only
    set(FLTK_BUILD_TEST          OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_EXAMPLES      OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_FLUID         OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_FLTK_OPTIONS  OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_FORMS         OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_GL ${RETRO_WITH_GL} CACHE BOOL "" FORCE)
    # With RETRO_INSTALL, cmake --install runs FLTK's install() rules so
    # fltk::fltk (headers, libraries, and the FLTK CONFIG package) lands
    # in the same prefix as FLTKRetro and FLTKRetroConfig.cmake finds it.
    # Without it, FLTK is EXCLUDE_FROM_ALL: built only as a dependency and
    # never installed. Tools and tests stay off via the options above.
    if(RETRO_INSTALL)
        add_subdirectory(${FLTK_DIR_SOURCE} ${PROJECT_BINARY_DIR}/fltk)
    else()
        add_subdirectory(${FLTK_DIR_SOURCE} ${PROJECT_BINARY_DIR}/fltk EXCLUDE_FROM_ALL)
    endif()
else()
    find_package(FLTK 1.4 CONFIG REQUIRED)
endif()

if(NOT TARGET fltk::fltk)
    message(FATAL_ERROR "FLTK target fltk::fltk is required")
endif()

# No OpenGL headers: build without it (the About box falls back to software drawing).
if(RETRO_WITH_GL AND NOT TARGET fltk::gl)
    message(WARNING "FLTK has no OpenGL (fltk::gl): building with RETRO_WITH_GL=OFF.")
    set(RETRO_WITH_GL OFF CACHE BOOL "OpenGL logo in the About box (Fl_Gl_Window)" FORCE)
endif()
