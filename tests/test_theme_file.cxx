// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Theme files: the built-in schemes survive a write and read, comments and
// color spellings, problems with their line numbers, the base theme for
// missing roles, the first-run copy into the themes folder (never over an
// edited file) and finding the themes.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Settings.H>
#include <FLTKRetro/fltkr_theme_file.H>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using FLTKRetro::Color;
using FLTKRetro::Role;

namespace {
namespace fs = std::filesystem;

bool same_roles(const FLTKRetro::Scheme &a, const FLTKRetro::Scheme &b)
{
    for (int i = 0; i < FLTKRetro::ROLE_COUNT; ++i) {
        if (a.roles[i] != b.roles[i]) {
            return false;
        }
    }
    return true;
}

Color at(const FLTKRetro::Scheme &s, Role r) { return s.roles[static_cast<int>(r)]; }

std::string slurp(const std::string &path)
{
    std::ifstream in(path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void spit(const std::string &path, const std::string &text, const bool append = false)
{
    std::ofstream out(path, append ? std::ios::app : std::ios::trunc);
    out << text;
}

bool has(const std::vector<std::string> &v, const std::string &text)
{
    for (const std::string &s : v) {
        if (s == text) {
            return true;
        }
    }
    std::fprintf(stderr, "no \"%s\" in:\n", text.c_str());
    for (const std::string &s : v) {
        std::fprintf(stderr, "  %s\n", s.c_str());
    }
    return false;
}
} // namespace

RETRO_TEST(theme_file, round_trip)
{
    // Round trip: every built-in scheme written and read back is the same.
    for (const FLTKRetro::Scheme *b : FLTKRetro::builtin_schemes()) {
        FLTKRetro::Scheme s{};
        std::vector<std::string> problems;
        CHECK(FLTKRetro::parse_theme(FLTKRetro::theme_text(*b), b->id, s, &problems) && problems.empty());
        CHECK(s.id == b->id && s.name == b->name && s.description == b->description && s.base == b->id);
        CHECK(same_roles(s, *b));
    }
    CHECK(FLTKRetro::theme_text(*FLTKRetro::builtin_scheme("classic")).find("menu_bg") != std::string::npos);
}

RETRO_TEST(theme_file, parse)
{
    // Comments, blank lines, names in any case and spelling, indices; the
    // base gives the rest.
    {
        FLTKRetro::Scheme s{};
        auto text = "# a comment\n"
                    "; another\n"
                    "\n"
                    "name = Night Shift\n"
                    "base = turbo\n"
                    "  win_bg   = blue   \n"
                    "WinText = 15\n"
                    "menu_sel_bg = light gray\n"
                    "MENU_HOTKEY = LIGHTRED\n";

        CHECK(FLTKRetro::parse_theme(text, "night", s));

        const FLTKRetro::Scheme &turbo = *FLTKRetro::builtin_scheme("turbo");
        CHECK(s.id == "night" && s.name == "Night Shift" && s.base == "turbo" && s.description.empty());
        CHECK(at(s, Role::WinBg) == Color::Blue && at(s, Role::WinText) == Color::White);
        CHECK(at(s, Role::MenuSelBg) == Color::LightGray && at(s, Role::MenuHotkey) == Color::LightRed);
        CHECK(at(s, Role::Desktop) == at(turbo, Role::Desktop));
        CHECK(at(s, Role::EditorKeyword) == at(turbo, Role::EditorKeyword));
        CHECK(FLTKRetro::scheme_complete(s));
    }

    // No base: classic. No name: the id.
    {
        FLTKRetro::Scheme s{};
        CHECK(FLTKRetro::parse_theme("desktop = Red\n", "plain", s));
        CHECK(s.name == "plain" && s.base == "classic" && at(s, Role::Desktop) == Color::Red);
        CHECK(at(s, Role::WinBg) == at(*FLTKRetro::builtin_scheme("classic"), Role::WinBg));
    }

    // Problems, with line numbers; what is good is still used.
    {
        FLTKRetro::Scheme s{};
        std::vector<std::string> p;
        auto text = "name = Broken\n"
                    "base = amber\n"
                    "menu_bar_color = Blue\n"
                    "win_bg = Pink\n"
                    "win_text = 16\n"
                    "just words\n"
                    "desktop = 4\n";
        CHECK(!FLTKRetro::parse_theme(text, "broken", s, &p));
        CHECK(p.size() == 5);
        CHECK(has(p, "line 2: unknown base 'amber' (classic, turbo, mono, synthwave84, phosphor-night or pink-kitty); using classic"));
        CHECK(has(p, "line 3: unknown role 'menu_bar_color' (ignored)"));
        CHECK(has(p, "line 4: 'Pink' is not a palette color (Black ... White or 0..15)"));
        CHECK(has(p, "line 5: '16' is not a palette color (Black ... White or 0..15)"));
        CHECK(has(p, "line 6: expected \"role = color\""));
        const FLTKRetro::Scheme &classic = *FLTKRetro::builtin_scheme("classic");
        CHECK(s.base == "classic" && at(s, Role::WinBg) == at(classic, Role::WinBg));
        CHECK(at(s, Role::Desktop) == Color::Red);
    }
}

RETRO_TEST(theme_file, palette)
{
    // Palette overrides: only the changed colors are written, and come back.
    {
        const FLTKRetro::Scheme &classic = *FLTKRetro::builtin_scheme("classic");
        CHECK(FLTKRetro::theme_text(classic).find("\npalette.") == std::string::npos);
        FLTKRetro::Scheme soft = classic;
        soft.palette[FLTKRetro::index(Color::Blue)] = 0x3050A0;
        soft.palette[FLTKRetro::index(Color::LightGray)] = 0xB8B8B8;
        const std::string text = FLTKRetro::theme_text(soft);
        CHECK(text.find("\npalette.Blue") != std::string::npos && text.find("#3050A0") != std::string::npos);
        CHECK(text.find("\npalette.LightGray") != std::string::npos);
        CHECK(text.find("\npalette.Red") == std::string::npos);
        FLTKRetro::Scheme back{};
        std::vector<std::string> problems;
        CHECK(FLTKRetro::parse_theme(text, "soft", back, &problems) && problems.empty());
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            CHECK(back.palette[i] == soft.palette[i]);
        }
        CHECK(FLTKRetro::palette_overridden(back, Color::Blue) && !FLTKRetro::palette_overridden(back, Color::Red));
        CHECK(same_roles(back, classic));

        // Any case, names or indices; lower-case hex.
        FLTKRetro::Scheme s{};
        CHECK(FLTKRetro::parse_theme("Palette.lightred = #ff8080\npalette.9 = #6070FF\n", "x", s));
        CHECK(s.palette[FLTKRetro::index(Color::LightRed)] == 0xFF8080);
        CHECK(s.palette[FLTKRetro::index(Color::LightBlue)] == 0x6070FF);
        CHECK(s.palette[FLTKRetro::index(Color::Blue)] == 0x0000AA);
    }

    // Bad palette lines, with line numbers; the standard color stays.
    {
        FLTKRetro::Scheme s{};
        std::vector<std::string> p;
        auto text = "name = Bad palette\n"
                    "palette.Blue = #12345\n"
                    "palette.Pink = #FFFFFF\n"
                    "palette.Green = 00FF00\n"
                    "palette.Cyan = #00GG00\n"
                    "palette.Red = #C00000\n";
        CHECK(!FLTKRetro::parse_theme(text, "bad", s, &p));
        CHECK(p.size() == 4);
        CHECK(has(p, "line 2: '#12345' is not an RGB value (#RRGGBB)"));
        CHECK(has(p, "line 3: unknown palette color 'Pink' (Black ... White or 0..15)"));
        CHECK(has(p, "line 4: '00FF00' is not an RGB value (#RRGGBB)"));
        CHECK(has(p, "line 5: '#00GG00' is not an RGB value (#RRGGBB)"));
        CHECK(s.palette[FLTKRetro::index(Color::Blue)] == 0x0000AA && s.palette[FLTKRetro::index(Color::Red)] == 0xC00000);
    }

    // synthwave84: all 16 colors written, and read back the same.
    {
        const FLTKRetro::Scheme &sw = *FLTKRetro::builtin_scheme("synthwave84");
        const std::string text = FLTKRetro::theme_text(sw);
        size_t lines = 0;
        for (size_t at = text.find("\npalette."); at != std::string::npos; at = text.find("\npalette.", at + 1)) {
            ++lines;
        }
        CHECK(lines == 16);
        CHECK(text.find("palette.Blue         = #262335") != std::string::npos);
        CHECK(text.find("palette.LightMagenta = #FF7EDB") != std::string::npos);
        CHECK(text.find("base                 = synthwave84") != std::string::npos);
        FLTKRetro::Scheme back{};
        std::vector<std::string> problems;
        CHECK(FLTKRetro::parse_theme(text, "synthwave84", back, &problems) && problems.empty());
        CHECK(same_roles(back, sw) && back.base == "synthwave84");
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            CHECK(back.palette[i] == sw.palette[i]);
        }

        // A theme on that base gets its palette; a color set back to the
        // standard value is written, so it stays.
        FLTKRetro::Scheme s{};
        CHECK(FLTKRetro::parse_theme("base = synthwave84\nwin_bg = Black\n", "dark", s));
        CHECK(s.palette[FLTKRetro::index(Color::Blue)] == 0x262335 && at(s, Role::WinBg) == Color::Black);
        s.palette[FLTKRetro::index(Color::Blue)] = 0x0000AA;
        const std::string t = FLTKRetro::theme_text(s);
        CHECK(t.find("palette.Blue         = #0000AA") != std::string::npos);
        FLTKRetro::Scheme again{};
        CHECK(FLTKRetro::parse_theme(t, "dark", again));
        CHECK(again.palette[FLTKRetro::index(Color::Blue)] == 0x0000AA);
        CHECK(again.palette[FLTKRetro::index(Color::Red)] == 0xFE4450);
    }

    // phosphor-night: all 16 colors written, and read back the same.
    {
        const FLTKRetro::Scheme &pn = *FLTKRetro::builtin_scheme("phosphor-night");
        const std::string text = FLTKRetro::theme_text(pn);
        size_t lines = 0;
        for (size_t at = text.find("\npalette."); at != std::string::npos; at = text.find("\npalette.", at + 1)) {
            ++lines;
        }
        CHECK(lines == 16);
        CHECK(text.find("palette.Black        = #0D1116") != std::string::npos);
        CHECK(text.find("palette.LightGreen   = #6CD198") != std::string::npos);
        CHECK(text.find("base                 = phosphor-night") != std::string::npos);
        FLTKRetro::Scheme back{};
        std::vector<std::string> problems;
        CHECK(FLTKRetro::parse_theme(text, "phosphor-night", back, &problems) && problems.empty());
        CHECK(same_roles(back, pn) && back.base == "phosphor-night");
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            CHECK(back.palette[i] == pn.palette[i]);
        }
    }
    for (const char *id : {"classic", "turbo", "mono"}) {
        CHECK(FLTKRetro::theme_text(*FLTKRetro::builtin_scheme(id)).find("\npalette.") == std::string::npos);
    }

    // pink-kitty: only the colors that are not the standard ones (black and
    // white stay), and read back the same, palette included.
    {
        const FLTKRetro::Scheme &pk = *FLTKRetro::builtin_scheme("pink-kitty");
        const std::string text = FLTKRetro::theme_text(pk);
        size_t lines = 0;
        for (size_t at = text.find("\npalette."); at != std::string::npos; at = text.find("\npalette.", at + 1)) {
            ++lines;
        }
        int changed = 0;
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            changed += pk.palette[i] != FLTKRetro::standard_rgb(FLTKRetro::color_at(i));
        }
        CHECK(lines == static_cast<size_t>(changed) && changed == 14);
        CHECK(text.find("palette.Red          = #880E4F") != std::string::npos);
        CHECK(text.find("palette.LightCyan    = #FDEDF3") != std::string::npos);
        CHECK(text.find("base                 = pink-kitty") != std::string::npos);
        FLTKRetro::Scheme back{};
        std::vector<std::string> problems;
        CHECK(FLTKRetro::parse_theme(text, "pink-kitty", back, &problems) && problems.empty());
        CHECK(same_roles(back, pk) && back.base == "pink-kitty");
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            CHECK(back.palette[i] == pk.palette[i]);
        }

        // A theme on that base gets its palette.
        FLTKRetro::Scheme s{};
        CHECK(FLTKRetro::parse_theme("base = pink-kitty\nwin_bg = LightGray\n", "rose", s));
        CHECK(s.palette[FLTKRetro::index(Color::Magenta)] == 0xD6336C && at(s, Role::WinBg) == Color::LightGray);
        CHECK(at(s, Role::DialogBg) == at(pk, Role::DialogBg));
    }

    CHECK(FLTKRetro::theme_id("Night Shift!") == "night-shift");
    CHECK(FLTKRetro::theme_id("  My  theme 2 ") == "my-theme-2");
    CHECK(FLTKRetro::theme_id("???").empty());
}

RETRO_TEST(theme_file, folder)
{
    // The themes folder in a temporary settings folder.
    const std::string tmp = retro_test::make_temp_dir("FLTKRetro-themes");
    setenv("XDG_CONFIG_HOME", tmp.c_str(), 1);
    setenv("HOME", tmp.c_str(), 1);
#if defined(__APPLE__)
    const std::string base = tmp + "/Library/Preferences";
#else
    const std::string base = tmp;
#endif
    FLTKRetro::Settings settings("FLTKRetro", "test");
    const std::string dir = settings.data_path() + "themes";
    CHECK(dir == base + "/FLTKRetro/test/themes");

    // First run: the six defaults; again: nothing, an edit stays.
    CHECK(FLTKRetro::install_default_themes(dir) == 6);
    for (const char *id : {"classic", "turbo", "mono", "synthwave84", "phosphor-night", "pink-kitty"}) {
        CHECK(fs::exists(FLTKRetro::theme_path(dir, id)));
    }
    const std::string classic_file = FLTKRetro::theme_path(dir, "classic");
    spit(classic_file, "desktop = Red\n", true);
    const std::string edited = slurp(classic_file);
    CHECK(FLTKRetro::install_default_themes(dir) == 0);
    CHECK(slurp(classic_file) == edited);
    fs::remove(FLTKRetro::theme_path(dir, "mono"));
    CHECK(FLTKRetro::install_default_themes(dir) == 1);   // a missing default comes back

    // Discovery: every *.theme by its file name; other files are not themes.
    spit(FLTKRetro::theme_path(dir, "mine"), "name = A theme of mine\nbase = mono\nwin_bg = Blue\n");
    spit(dir + "/notes.txt", "desktop = Red\n");
    spit(FLTKRetro::theme_path(dir, "bad"), "name = Bad\nwin_bg = Pink\n");
    std::vector<std::string> problems;
    CHECK(FLTKRetro::load_themes(dir, &problems) == 8);
    CHECK(has(problems, "bad.theme: line 2: 'Pink' is not a palette color (Black ... White or 0..15)"));
    CHECK(FLTKRetro::schemes().size() == 8);
    CHECK(FLTKRetro::schemes()[0]->id == "classic" && FLTKRetro::schemes()[2]->id == "mono");
    CHECK(FLTKRetro::schemes()[3]->id == "synthwave84" && FLTKRetro::schemes()[4]->id == "phosphor-night");
    CHECK(FLTKRetro::schemes()[5]->id == "pink-kitty");
    CHECK(FLTKRetro::schemes()[6]->name == "A theme of mine" && FLTKRetro::schemes()[7]->name == "Bad");
    CHECK(slurp(FLTKRetro::theme_path(dir, "synthwave84")) == FLTKRetro::theme_text(*FLTKRetro::builtin_scheme("synthwave84")));
    CHECK(slurp(FLTKRetro::theme_path(dir, "phosphor-night")) == FLTKRetro::theme_text(*FLTKRetro::builtin_scheme("phosphor-night")));
    CHECK(slurp(FLTKRetro::theme_path(dir, "pink-kitty")) == FLTKRetro::theme_text(*FLTKRetro::builtin_scheme("pink-kitty")));
    CHECK(at(*FLTKRetro::find_scheme("classic"), Role::Desktop) == Color::Red);   // the edited file
    CHECK(at(*FLTKRetro::find_scheme("mine"), Role::WinBg) == Color::Blue);
    CHECK(FLTKRetro::find_scheme("notes") == nullptr);

    // Reset: the defaults again, the edited one kept as .bak, others untouched.
    CHECK(FLTKRetro::install_default_themes(dir, true) == 1);
    CHECK(slurp(classic_file + ".bak") == edited);
    CHECK(slurp(classic_file) == FLTKRetro::theme_text(*FLTKRetro::builtin_scheme("classic")));
    CHECK(fs::exists(FLTKRetro::theme_path(dir, "mine")));

    // A theme written and found again.
    FLTKRetro::Scheme mine = *FLTKRetro::find_scheme("mine");
    mine.roles[static_cast<int>(Role::Desktop)] = Color::Brown;
    CHECK(FLTKRetro::write_theme_file(FLTKRetro::theme_path(dir, "mine"), mine));
    FLTKRetro::load_themes(dir);
    CHECK(at(*FLTKRetro::find_scheme("mine"), Role::Desktop) == Color::Brown);
    CHECK(FLTKRetro::find_scheme("mine")->base == "mono");

    fs::remove_all(tmp);
}
