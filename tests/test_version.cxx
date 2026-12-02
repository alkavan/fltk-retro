// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The version macros and the library's run-time version agree.

#include "retro_test.h"

#include <FLTKRetro/fltkr_version.H>

#include <string>

RETRO_TEST(version, macros_match_library)
{
    CHECK_EQ(std::string(FLTKRetro::version()), std::string(FLTKRETRO_VERSION_STRING));
    CHECK_EQ(FLTKRetro::version_number(), FLTKRETRO_VERSION_NUMBER);
    CHECK_EQ(FLTKRETRO_VERSION_NUMBER,
             FLTKRETRO_VERSION_MAJOR * 10000 + FLTKRETRO_VERSION_MINOR * 100 + FLTKRETRO_VERSION_PATCH);

    const std::string parts = std::to_string(FLTKRETRO_VERSION_MAJOR) + "." +
                              std::to_string(FLTKRETRO_VERSION_MINOR) + "." +
                              std::to_string(FLTKRETRO_VERSION_PATCH);
    CHECK_EQ(parts, std::string(FLTKRETRO_VERSION_STRING));
}
