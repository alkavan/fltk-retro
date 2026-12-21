# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

# Default for RETRO_WITH_GL: OpenGL rendering support for applications and
# the framework (FLTK's fltk_gl library, Fl_Gl_Window).
#
# Sets RETRO_WITH_GL_DEFAULT to ON when OpenGL is available, as the bundled
# FLTK looks for it: find_package(OpenGL), the GL library (GL or MesaGL),
# and GLU, except with the macOS OpenGL framework. On Linux the Wayland
# backend, on by default, also needs wayland-egl, egl, and glu. Otherwise
# OFF; make_logo then draws the About box logo in software.
# -DRETRO_WITH_GL=ON or OFF overrides the default.

set(RETRO_WITH_GL_DEFAULT OFF)
find_package(OpenGL QUIET)
find_library(_retro_lib_gl GL)
find_library(_retro_lib_mesagl MesaGL)
if(OPENGL_FOUND AND (_retro_lib_gl OR _retro_lib_mesagl))
    set(RETRO_WITH_GL_DEFAULT ON)
    if(NOT (APPLE AND NOT FLTK_BACKEND_X11) AND NOT OPENGL_GLU_FOUND)
        set(RETRO_WITH_GL_DEFAULT OFF)
    endif()
    if(UNIX AND NOT APPLE AND (FLTK_BACKEND_WAYLAND OR NOT DEFINED FLTK_BACKEND_WAYLAND))
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(_retro_wld QUIET wayland-client>=1.18 wayland-cursor wayland-protocols>=1.15 xkbcommon)
            pkg_check_modules(_retro_wld_egl QUIET wayland-egl)
            pkg_check_modules(_retro_egl QUIET egl)
            pkg_check_modules(_retro_glu QUIET glu)
        endif()
        # FLTK turns its Wayland backend off when its own modules are missing.
        if(_retro_wld_FOUND AND NOT (_retro_wld_egl_FOUND AND _retro_egl_FOUND AND _retro_glu_FOUND))
            set(RETRO_WITH_GL_DEFAULT OFF)
        endif()
    endif()
endif()
mark_as_advanced(_retro_lib_gl _retro_lib_mesagl)
