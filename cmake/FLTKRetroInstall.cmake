# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

# retro_install(<target> VENDOR <name>)
#
# Installs the program to bin and the bundled fonts (and later, other
# assets) to share/<name>/fonts, which is where the program looks for them
# (<exe>/../share/<name>/fonts) when its App_Info::vendor is <name>. The
# paths are fixed so that lookup works; RETRO_INSTALL does not affect it.
#
# Available after find_package(FLTKRetro) or add_subdirectory of this tree.

# In the source tree the fonts are next to cmake/; FLTKRetroConfig.cmake
# sets the installed location.
get_filename_component(_retro_fonts "${CMAKE_CURRENT_LIST_DIR}/../fonts" ABSOLUTE)
if(EXISTS "${_retro_fonts}/PxPlus_IBM_VGA_8x16.ttf")
    set_property(GLOBAL PROPERTY RETRO_FONTS_DIR "${_retro_fonts}")
endif()
unset(_retro_fonts)

function(retro_install target)
    cmake_parse_arguments(ARG "" "VENDOR" "" ${ARGN})
    if(NOT target OR ARG_UNPARSED_ARGUMENTS OR NOT ARG_VENDOR)
        message(FATAL_ERROR "usage: retro_install(<target> VENDOR <name>)")
    endif()
    if(ARG_VENDOR MATCHES "[/\\\\]" OR ARG_VENDOR STREQUAL "." OR ARG_VENDOR STREQUAL "..")
        message(FATAL_ERROR "retro_install: VENDOR must be a single folder name")
    endif()
    get_property(_fonts GLOBAL PROPERTY RETRO_FONTS_DIR)
    if(NOT EXISTS "${_fonts}/PxPlus_IBM_VGA_8x16.ttf")
        message(FATAL_ERROR "retro_install: bundled fonts not found in ${_fonts}")
    endif()
    install(TARGETS ${target} RUNTIME DESTINATION bin)
    install(DIRECTORY "${_fonts}/"
        DESTINATION "share/${ARG_VENDOR}/fonts"
        FILES_MATCHING
            PATTERN "*.ttf"
            PATTERN "LICENSE*"
            PATTERN "README*")
endfunction()
