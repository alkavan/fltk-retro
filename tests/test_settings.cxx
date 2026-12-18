// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// FLTKRetro::Settings in a temporary folder: values come back as saved, bad
// values are left out, the command line wins, and the user's file is where
// FLTK puts it.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Settings.H>

#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

#include <sys/stat.h>

namespace {
bool exists(const std::string &path)
{
    struct stat st{};
    return stat(path.c_str(), &st) == 0;
}

// Args parsed from a command line (argv[0] first).
FLTKRetro::Args parsed(const std::initializer_list<const char *> argv)
{
    FLTKRetro::Args a({.name = "test", .title = "Test", .version = "1", .about = "A test."});
    std::vector<char *> v;
    for (const char *s : argv) {
        v.push_back(const_cast<char *>(s));
    }
    CHECK(a.parse(static_cast<int>(v.size()), v.data()) == -1);
    return a;
}
} // namespace

RETRO_TEST(settings, values)
{
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-settings");

    // Saved values come back.
    {
        FLTKRetro::Settings s(dir, "FLTKRetro", "test");
        CHECK(s.path() == dir + "/test.prefs");
        s.scheme = "turbo";
        s.font = "vga9x16";
        s.font_size = 32;
        s.form_hotkeys = true;
        s.x = 10, s.y = 20, s.w = 900, s.h = 700;
        s.layout = "cols(project, editor, 0.25)";
        CHECK(s.save());
        CHECK(exists(dir + "/test.prefs"));
    }
    {
        FLTKRetro::Settings s(dir, "FLTKRetro", "test");
        s.load();
        CHECK(s.scheme == "turbo" && s.font == "vga9x16" && s.font_size == 32 && s.form_hotkeys);
        CHECK(s.x == 10 && s.y == 20 && s.w == 900 && s.h == 700);
        CHECK(s.layout == "cols(project, editor, 0.25)");

        // The command line wins; the rest comes from the settings.
        FLTKRetro::Args a = parsed({"test", "--scheme", "mono", "--size", "640x480"});
        s.fill(a);
        CHECK(a.scheme == "mono" && a.width == 640 && a.height == 480);
        CHECK(a.font == "vga9x16" && a.font_size == 32 && a.layout == s.layout);

        // A saved size that is not sharp for the command line's font is left out.
        s.font = "vga9x8";
        s.font_size = 24;
        FLTKRetro::Args b = parsed({"test", "--font", "vga8x16"});
        s.fill(b);
        CHECK(b.font == "vga8x16" && b.font_size == 0);
    }

    // Bad values fall back to the defaults (left out), good ones stay.
    {
        FLTKRetro::Settings s(dir, "FLTKRetro", "test");
        Fl_Preferences theme(s.prefs(), "theme"), window(s.prefs(), "window");
        theme.set("scheme", "nope");
        theme.set("font", "vga8x16");
        theme.set("font_size", 17);       // vga8x16 is sharp at 16, 32, ...
        theme.set("form_hotkeys", 7);
        window.set("w", -5);
        window.set("layout", "cols(editor)");
        CHECK(s.prefs().flush() == 0);
    }
    {
        FLTKRetro::Settings s(dir, "FLTKRetro", "test");
        s.load();
        CHECK(s.scheme.empty() && s.font == "vga8x16" && s.font_size == 0 && !s.form_hotkeys);
        CHECK(s.w == 0 && s.h == 0 && s.layout.empty());

        // clear() forgets everything.
        s.prefs().set("mine", 1);
        s.clear();
        CHECK(s.save());
        FLTKRetro::Settings r(dir, "FLTKRetro", "test");
        r.load();
        int mine = 0;
        r.prefs().get("mine", mine, 0);
        CHECK(r.font.empty() && r.w == 0 && mine == 0);
    }

    std::filesystem::remove_all(dir);
}

RETRO_TEST(settings, xdg)
{
    // The user's settings: $XDG_CONFIG_HOME/<vendor>/<app>.prefs on Linux,
    // $HOME/Library/Preferences/<vendor>/<app>.prefs on macOS; data beside.
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-settings");
    const std::string xdg = dir + "/config";
    setenv("XDG_CONFIG_HOME", xdg.c_str(), 1);
    setenv("HOME", dir.c_str(), 1);
#if defined(__APPLE__)
    const std::string base = dir + "/Library/Preferences/FLTKRetro";
#else
    const std::string base = xdg + "/FLTKRetro";
#endif
    FLTKRetro::Settings s("FLTKRetro", "test");
    CHECK(s.path() == base + "/test.prefs");
    s.scheme = "mono";
    CHECK(s.save());
    CHECK(exists(base + "/test.prefs"));
    CHECK(s.data_path() == base + "/test/");
    CHECK(exists(base + "/test"));
    std::filesystem::remove_all(dir);
}
