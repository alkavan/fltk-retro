// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// font_dirs() looks in $RETRO_FONT_DIR, then next to the program, then in
// share/<vendor>/fonts for the application's vendor.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

using FLTKRetro::font_dirs;

namespace {

bool ends_with(const std::string &s, const std::string &tail)
{
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

bool has_suffix(const std::vector<std::string> &dirs, const std::string &tail)
{
    for (const std::string &d : dirs) {
        if (ends_with(d, tail)) {
            return true;
        }
    }
    return false;
}

} // namespace

RETRO_TEST(fonts, measure_before_start)
{
    // No Application::start() yet: measuring must not crash (a run of one case
    // with --exact is what exercises this; other cases may have loaded a font).
    CHECK(FLTKRetro::text_width("Hello") > 0);
    CHECK(FLTKRetro::button_width("OK") > FLTKRetro::text_width("OK"));
    CHECK_EQ(FLTKRetro::text_width("&OK"), FLTKRetro::text_width("OK"));
}

RETRO_TEST(fonts, vendor_dir)
{
    const std::string config = retro_test::make_temp_dir("FLTKRetro-fonts");
    setenv("XDG_CONFIG_HOME", config.c_str(), 1);
    {
        FLTKRetro::Application app({"tool", "Tool", "1.0", "test", "Acme"});
        CHECK(has_suffix(font_dirs(), "/share/Acme/fonts"));
        CHECK(!has_suffix(font_dirs(), "/share/fltk-retro/fonts"));
    }
    std::filesystem::remove_all(config);
}

#if !defined(_WIN32)
RETRO_TEST(fonts, env_dir_first)
{
    setenv("RETRO_FONT_DIR", "/nonexistent/retro-fonts", 1);
    const std::vector<std::string> dirs = font_dirs();
    CHECK(!dirs.empty());
    CHECK(dirs.front() == "/nonexistent/retro-fonts");
}
#endif
