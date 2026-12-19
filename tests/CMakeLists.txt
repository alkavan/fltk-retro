# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

# Unit tests share one executable. CTest runs each case with --exact so a
# failure names the case. The demo's command line is still checked on its
# own binary.

set(RETRO_TEST_SOURCES
    retro_test.cxx
    retro_tests_main.cxx
    test_args.cxx
    test_button.cxx
    test_default_button.cxx
    test_dialog.cxx
    test_file_dialog.cxx
    test_fonts.cxx
    test_desktop.cxx
    test_highlight.cxx
    test_hotkeys.cxx
    test_light_button.cxx
    test_list_view.cxx
    test_logo.cxx
    test_log_view.cxx
    test_main_window.cxx
    test_memo_view.cxx
    test_menu_shortcuts.cxx
    test_message.cxx
    test_metrics.cxx
    test_palette.cxx
    test_settings.cxx
    test_status_line.cxx
    test_store.cxx
    test_split_tree.cxx
    test_theme.cxx
    test_theme_file.cxx
    test_version.cxx
)

add_executable(retro_tests ${RETRO_TEST_SOURCES})
target_link_libraries(retro_tests PRIVATE FLTKRetro::FLTKRetro)
target_include_directories(retro_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
retro_warnings(retro_tests)

# Register one CTest entry per RETRO_TEST(suite, name) in the sources.
set(RETRO_TEST_NAMES)
foreach(src ${RETRO_TEST_SOURCES})
    file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/${src}" _lines REGEX "^RETRO_TEST\\(")
    foreach(line ${_lines})
        if(line MATCHES "^RETRO_TEST\\(([A-Za-z0-9_]+)[ \t]*,[ \t]*([A-Za-z0-9_]+)\\)")
            list(APPEND RETRO_TEST_NAMES "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES RETRO_TEST_NAMES)
list(SORT RETRO_TEST_NAMES)
if(NOT RETRO_TEST_NAMES)
    message(FATAL_ERROR "No RETRO_TEST cases found under tests/")
endif()

foreach(name ${RETRO_TEST_NAMES})
    add_test(NAME ${name} COMMAND $<TARGET_FILE:retro_tests> --exact ${name})
endforeach()

if(RETRO_BUILD_DEMO)
    add_test(NAME demo_help COMMAND $<TARGET_FILE:retro_demo> --help)
    set_tests_properties(demo_help PROPERTIES PASS_REGULAR_EXPRESSION "--scheme")
    add_test(NAME demo_help_settings COMMAND $<TARGET_FILE:retro_demo> --help)
    set_tests_properties(demo_help_settings PROPERTIES PASS_REGULAR_EXPRESSION "--reset-settings")
    add_test(NAME demo_help_title COMMAND $<TARGET_FILE:retro_demo> --help)
    set_tests_properties(demo_help_title PROPERTIES PASS_REGULAR_EXPRESSION "^FLTK Retro")
    add_test(NAME demo_version COMMAND $<TARGET_FILE:retro_demo> --version)
    string(REPLACE "." "\\." _retro_version_re "${FLTKRetro_VERSION}")
    set_tests_properties(demo_version PROPERTIES PASS_REGULAR_EXPRESSION " ${_retro_version_re}")
    add_test(NAME demo_bad_scheme COMMAND $<TARGET_FILE:retro_demo> --scheme nope)
    set_tests_properties(demo_bad_scheme PROPERTIES PASS_REGULAR_EXPRESSION "nope")
    add_test(NAME demo_bad_layout COMMAND $<TARGET_FILE:retro_demo> --layout "cols(editor)")
    set_tests_properties(demo_bad_layout PROPERTIES PASS_REGULAR_EXPRESSION "--layout: expected .,.")
    add_test(NAME demo_bad_font_size COMMAND $<TARGET_FILE:retro_demo> --font-size 3)
    set_tests_properties(demo_bad_font_size PROPERTIES PASS_REGULAR_EXPRESSION "--font-size wants a number")
    add_test(NAME demo_blurry_font_size COMMAND $<TARGET_FILE:retro_demo> --font vga9x16 --font-size 20)
    set_tests_properties(demo_blurry_font_size PROPERTIES
        PASS_REGULAR_EXPRESSION "--font-size 20: IBM VGA 9x16 is sharp only at 16, 32, 48, 64")
    add_test(NAME demo_bad_font COMMAND $<TARGET_FILE:retro_demo> --font nope)
    set_tests_properties(demo_bad_font PROPERTIES PASS_REGULAR_EXPRESSION "nope")
    # Keep the demo away from the user's own settings.
    set_tests_properties(demo_help demo_help_settings demo_version demo_bad_scheme demo_bad_layout
        demo_bad_font_size demo_blurry_font_size demo_bad_font
        PROPERTIES ENVIRONMENT "XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config")
endif()
