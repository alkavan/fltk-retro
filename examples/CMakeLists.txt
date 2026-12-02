# SPDX-FileCopyrightText: 2026 Igal Alkon
# SPDX-License-Identifier: BSD-2-Clause

# hello: the README's example application.
add_executable(retro_hello hello.cpp)
target_link_libraries(retro_hello PRIVATE FLTKRetro::FLTKRetro)
retro_warnings(retro_hello)
