# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

# fltkr_version.H: generated from the project() version.
math(EXPR FLTKRETRO_VERSION_NUMBER
    "${FLTKRetro_VERSION_MAJOR} * 10000 + ${FLTKRetro_VERSION_MINOR} * 100 + ${FLTKRetro_VERSION_PATCH}")
configure_file(${PROJECT_SOURCE_DIR}/include/FLTKRetro/fltkr_version.H.in
    ${PROJECT_BINARY_DIR}/include/FLTKRetro/fltkr_version.H @ONLY)

# The framework: a static library, headers in include/FLTKRetro.
add_library(FLTKRetro STATIC
    fltkr_version.cxx
    fltkr_palette.cxx
    fltkr_metrics.cxx
    fltkr_fonts.cxx
    fltkr_theme.cxx
    fltkr_theme_file.cxx
    fltkr_boxtype.cxx
    fltkr_style.cxx
    fltkr_theme_editor.cxx
    fltkr_art.cxx
    fltkr_args.cxx
    FLTKRetro_Split_Tree.cxx
    FLTKRetro_Pane.cxx
    FLTKRetro_Desktop.cxx
    FLTKRetro_Status_Line.cxx
    FLTKRetro_Menu_Bar.cxx
    FLTKRetro_Main_Window.cxx
    FLTKRetro_Form.cxx
    FLTKRetro_Tabs.cxx
    FLTKRetro_Dialog.cxx
    FLTKRetro_Code_Editor.cxx
    FLTKRetro_Log_View.cxx
    FLTKRetro_Memo_View.cxx
    FLTKRetro_List_View.cxx
    FLTKRetro_Settings.cxx
    FLTKRetro_Application.cxx
)

# Same name in-tree and after install.
add_library(FLTKRetro::FLTKRetro ALIAS FLTKRetro)

# Build tree uses the source include/; installed consumers use <prefix>/include.
target_include_directories(FLTKRetro PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/include>
    $<INSTALL_INTERFACE:include>)

target_link_libraries(FLTKRetro PUBLIC fltk::fltk)

if(RETRO_WITH_GL)
    target_compile_definitions(FLTKRetro PRIVATE RETRO_WITH_GL=1)
    target_link_libraries(FLTKRetro PUBLIC fltk::gl)
endif()
target_compile_features(FLTKRetro PUBLIC cxx_std_20)
retro_warnings(FLTKRetro)

# Source-tree fonts/ so programs run from the build tree find them. Installed
# programs use share/<vendor>/fonts, via retro_install() (vendor FLTKRetro
# for this library and retro_demo).
target_compile_definitions(FLTKRetro PRIVATE
    RETRO_SOURCE_FONT_DIR="${PROJECT_SOURCE_DIR}/fonts")

# Font files are registered with fontconfig on X11/Wayland (FLTK already
# links it there); Windows uses GDI, macOS CoreText.
if(NOT WIN32 AND NOT APPLE)
    find_package(Fontconfig)
    if(Fontconfig_FOUND)
        target_compile_definitions(FLTKRetro PRIVATE RETRO_HAVE_FONTCONFIG=1)
        target_link_libraries(FLTKRetro PRIVATE Fontconfig::Fontconfig)
    else()
        message(WARNING "fontconfig not found: the IBM VGA fonts must be installed on the system")
    endif()
endif()

# macOS registers font files with CoreText, for this process only.
if(APPLE)
    target_link_libraries(FLTKRetro PRIVATE "-framework CoreText" "-framework CoreFoundation")
endif()

if(NOT RETRO_INSTALL)
    return()
endif()

# Install the library, its public headers, the framework's fonts, the
# license, and a CMake export so other projects can find_package(FLTKRetro)
# and link FLTKRetro::FLTKRetro.
set(RETRO_CMAKE_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/FLTKRetro)
set(RETRO_FONTS_INSTALL_DIR ${CMAKE_INSTALL_DATADIR}/FLTKRetro/fonts)
install(TARGETS FLTKRetro
    EXPORT FLTKRetroTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/FLTKRetro
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.H")
install(FILES ${PROJECT_BINARY_DIR}/include/FLTKRetro/fltkr_version.H
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/FLTKRetro)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/fonts/
    DESTINATION ${RETRO_FONTS_INSTALL_DIR}
    FILES_MATCHING
        PATTERN "*.ttf"
        PATTERN "LICENSE*"
        PATTERN "README*")
install(FILES ${PROJECT_SOURCE_DIR}/LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/FLTKRetro)
install(EXPORT FLTKRetroTargets
    FILE FLTKRetroTargets.cmake
    NAMESPACE FLTKRetro::
    DESTINATION ${RETRO_CMAKE_INSTALL_DIR})

# Package config so find_package(FLTKRetro) pulls in the exported target
# and finds FLTK 1.4 in CONFIG mode (bundled, from this prefix, or system).
include(CMakePackageConfigHelpers)
configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/cmake/FLTKRetroConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/FLTKRetroConfig.cmake
    INSTALL_DESTINATION ${RETRO_CMAKE_INSTALL_DIR}
    PATH_VARS RETRO_FONTS_INSTALL_DIR CMAKE_INSTALL_DATADIR CMAKE_INSTALL_LIBDIR
    NO_SET_AND_CHECK_MACRO
    NO_CHECK_REQUIRED_COMPONENTS_MACRO)
# Accepts find_package(FLTKRetro 1.x); a 2.0 request is rejected.
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/FLTKRetroConfigVersion.cmake
    VERSION ${FLTKRetro_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/FLTKRetroConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/FLTKRetroConfigVersion.cmake
    ${PROJECT_SOURCE_DIR}/cmake/FLTKRetroInstall.cmake
    DESTINATION ${RETRO_CMAKE_INSTALL_DIR})
