# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

add_executable(retro_demo WIN32
    main.cxx
    demo_app.cxx
    gallery.cxx
)

target_link_libraries(retro_demo PRIVATE FLTKRetro::FLTKRetro)

retro_warnings(retro_demo)

if(RETRO_INSTALL_DEMO)
    retro_install(retro_demo VENDOR FLTKRetro)
endif()
