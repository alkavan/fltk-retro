// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The role table: every scheme maps every role, names are unique, and the
// schemes can be found by id.

#include "retro_test.h"

#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <set>
#include <string>

RETRO_TEST(theme, roles)
{
    using FLTKRetro::Role;

    // Role names: all set, all different, and a few known ones.
    std::set<std::string> names;
    for (int i = 0; i < FLTKRetro::ROLE_COUNT; ++i) {
        const char *n = FLTKRetro::role_name(static_cast<Role>(i));
        CHECK(n && *n);
        CHECK(names.insert(n).second);
    }
    CHECK(std::string(FLTKRetro::role_name(Role::Desktop)) == "Desktop");
    CHECK(std::string(FLTKRetro::role_name(Role::MenuHotkey)) == "MenuHotkey");
    CHECK(std::string(FLTKRetro::role_name(Role::MsgNote)) == "MsgNote");

    // Six schemes, unique ids, all complete.
    CHECK(FLTKRetro::schemes().size() == 6);
    CHECK(FLTKRetro::find_scheme("mono") != nullptr && FLTKRetro::schemes()[3]->id == "synthwave84");
    CHECK(FLTKRetro::schemes()[4]->id == "phosphor-night");
    CHECK(FLTKRetro::schemes()[5]->id == "pink-kitty");
    CHECK(FLTKRetro::builtin_ids() == "classic, turbo, mono, synthwave84, phosphor-night or pink-kitty");
    std::set<std::string> ids;
    for (const FLTKRetro::Scheme *s : FLTKRetro::schemes()) {
        CHECK(!s->id.empty() && !s->name.empty() && !s->description.empty() && s->base == s->id);
        CHECK(ids.insert(s->id).second);
        std::string missing;
        CHECK(FLTKRetro::scheme_complete(*s, &missing));
        if (!missing.empty()) {
            std::fprintf(stderr, "scheme %s misses %s\n", s->id.c_str(), missing.c_str());
        }
        CHECK(FLTKRetro::find_scheme(s->id) == s);

        // Every hotkey has its own color: not the text's, not the background's.
        auto distinct = [s](Role key, const std::initializer_list<Role> others) {
            return std::ranges::all_of(others, [s, key](Role o) {
                if (s->roles[static_cast<int>(key)] == s->roles[static_cast<int>(o)]) {
                    std::fprintf(stderr, "scheme %s: %s = %s\n", s->id.c_str(), FLTKRetro::role_name(key),
                                 FLTKRetro::role_name(o));
                    return false;
                }
                return true;
            });
        };
        CHECK(distinct(Role::Hotkey, {Role::DialogText, Role::DialogBg, Role::ClusterText, Role::ClusterBg}));
        CHECK(distinct(Role::MenuHotkey, {Role::MenuText, Role::MenuBg, Role::MenuSelBg}));
        CHECK(distinct(Role::ButtonHotkey, {Role::ButtonText, Role::ButtonFace}));
        CHECK(distinct(Role::StatusHotkey, {Role::StatusText, Role::StatusBg}));
    }
    CHECK(FLTKRetro::find_scheme("nope") == nullptr);

    // Role keys and labels for theme files and the theme editor.
    CHECK(FLTKRetro::role_key(Role::MenuSelBg) == "menu_sel_bg");
    CHECK(FLTKRetro::role_label(Role::MenuSelBg) == "Menu selected background");
    CHECK(FLTKRetro::role_label(Role::EditorPreproc) == "Editor preprocessor");
    CHECK(std::string(FLTKRetro::role_group(Role::Desktop)) == "Desktop");
    CHECK(std::string(FLTKRetro::role_group(Role::StatusHotkey)) == "Menus and status line");
    CHECK(std::string(FLTKRetro::role_group(Role::MsgNote)) == "Messages");
    CHECK(std::string(FLTKRetro::role_group(Role::CodeText)) == "Inline code");
    CHECK(FLTKRetro::role_label(Role::CodeBg) == "Code background");
    std::set<std::string> keys;
    for (int i = 0; i < FLTKRetro::ROLE_COUNT; ++i) {
        auto r = Role::Count;
        CHECK(keys.insert(FLTKRetro::role_key(static_cast<Role>(i))).second);
        CHECK(FLTKRetro::role_from_key(FLTKRetro::role_key(static_cast<Role>(i)), &r) && r == static_cast<Role>(i));
        CHECK(FLTKRetro::role_from_key(FLTKRetro::role_name(static_cast<Role>(i)), &r) && r == static_cast<Role>(i));
    }
    auto r = Role::Count;
    CHECK(!FLTKRetro::role_from_key("menu_bar_color", &r));
}

RETRO_TEST(theme, schemes)
{
    using FLTKRetro::Role;

    // Themes replace the built-in scheme of their id, or come after them by name.
    FLTKRetro::Scheme mine = *FLTKRetro::builtin_scheme("turbo");
    mine.id = "mine";
    mine.name = "A theme of mine";
    FLTKRetro::Scheme classic = *FLTKRetro::builtin_scheme("classic");
    classic.name = "Classic, edited";
    FLTKRetro::set_schemes({mine, classic});
    CHECK(FLTKRetro::schemes().size() == 7);
    CHECK(FLTKRetro::schemes()[0]->name == "Classic, edited" && FLTKRetro::schemes()[6]->id == "mine");
    CHECK(FLTKRetro::find_scheme("turbo") == FLTKRetro::builtin_scheme("turbo"));
    CHECK(FLTKRetro::set_scheme("mine") && FLTKRetro::scheme().name == "A theme of mine");
    // A theme's palette is applied with it, and the standard one comes back
    // with a theme that has no overrides.
    FLTKRetro::Scheme soft = *FLTKRetro::builtin_scheme("classic");
    soft.id = "soft";
    soft.palette[FLTKRetro::index(FLTKRetro::Color::Blue)] = 0x3050A0;
    FLTKRetro::set_schemes({soft});
    auto slot_rgb = [](const FLTKRetro::Color c) { return Fl::get_color(FLTKRetro::fl(c)) >> 8; };
    CHECK(FLTKRetro::set_scheme("soft"));
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::Blue) == 0x3050A0 && slot_rgb(FLTKRetro::Color::Blue) == 0x3050A0);
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::Red) == 0xAA0000);
    CHECK(FLTKRetro::set_scheme("turbo"));
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::Blue) == 0x0000AA && slot_rgb(FLTKRetro::Color::Blue) == 0x0000AA);
    CHECK(FLTKRetro::set_scheme("soft") && FLTKRetro::set_scheme("classic"));
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::Blue) == 0x0000AA);

    // synthwave84 and phosphor-night remap all 16 colors; switching away
    // puts the standard palette back.
    const FLTKRetro::Scheme &sw = *FLTKRetro::builtin_scheme("synthwave84");
    const FLTKRetro::Scheme &pn = *FLTKRetro::builtin_scheme("phosphor-night");
    for (const FLTKRetro::Scheme *t : {&sw, &pn}) {
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            const FLTKRetro::Color k = FLTKRetro::color_at(i);
            CHECK(t->palette[i] != FLTKRetro::standard_rgb(k));
            CHECK(!FLTKRetro::palette_overridden(*t, k) && FLTKRetro::base_rgb(*t, k) == t->palette[i]);
        }
        CHECK(FLTKRetro::set_scheme(t->id));
        CHECK(FLTKRetro::rgb(FLTKRetro::Color::Blue) == t->palette[FLTKRetro::index(FLTKRetro::Color::Blue)]);
        CHECK(slot_rgb(FLTKRetro::Color::Blue) == t->palette[FLTKRetro::index(FLTKRetro::Color::Blue)]);
        CHECK(FLTKRetro::set_scheme("mono"));
        for (int i = 0; i < FLTKRetro::PALETTE_SIZE; ++i) {
            const FLTKRetro::Color k = FLTKRetro::color_at(i);
            CHECK(FLTKRetro::rgb(k) == FLTKRetro::standard_rgb(k) && slot_rgb(k) == FLTKRetro::standard_rgb(k));
        }
    }
    CHECK(FLTKRetro::set_scheme("synthwave84"));
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::LightMagenta) == 0xFF7EDB);
    CHECK(FLTKRetro::set_scheme("phosphor-night"));
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::Black) == 0x0D1116
          && FLTKRetro::rgb(FLTKRetro::Color::LightGreen) == 0x6CD198);
    CHECK(FLTKRetro::set_scheme("classic"));
    CHECK(FLTKRetro::rgb(FLTKRetro::Color::Black) == 0x000000
          && FLTKRetro::rgb(FLTKRetro::Color::LightGreen) == 0x55FF55);

    // A theme made from synthwave84 keeps its palette; changing one color is an override.
    FLTKRetro::Scheme neon = sw;
    neon.id = "neon";
    neon.palette[FLTKRetro::index(FLTKRetro::Color::Blue)] = 0x0000AA;
    CHECK(FLTKRetro::palette_overridden(neon, FLTKRetro::Color::Blue)
          && !FLTKRetro::palette_overridden(neon, FLTKRetro::Color::Red));
    CHECK(FLTKRetro::base_rgb(neon, FLTKRetro::Color::Blue) == 0x262335);

    FLTKRetro::set_schemes({mine, classic});
    CHECK(FLTKRetro::set_scheme("mine"));
    FLTKRetro::set_schemes({});
    CHECK(FLTKRetro::schemes().size() == 6 && FLTKRetro::scheme().id == "mine");   // the current one is a copy
}

RETRO_TEST(theme, contrast)
{
    using FLTKRetro::Role;

    // Text contrast: 4.5:1 WCAG AA on every built-in theme, unless a pair is
    // a documented CGA exception (the authentic hotkey and selection colors
    // of classic, turbo and mono cannot reach 4.5:1 on the 16-color palette).
    auto contrast = [](const FLTKRetro::Scheme &s, Role text, Role bg) {
        auto luminance = [&s](const FLTKRetro::Color k) {
            const unsigned v = s.palette[FLTKRetro::index(k)];
            double l = 0;
            for (int ch = 0; ch < 3; ++ch) {
                constexpr double weight[3] = {0.2126, 0.7152, 0.0722};
                const double c = ((v >> (16 - 8 * ch)) & 255) / 255.0;
                l += weight[ch] * (c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4));
            }
            return l;
        };

        const double a = luminance(s.roles[static_cast<int>(text)]),
                     b = luminance(s.roles[static_cast<int>(bg)]);

        return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
    };

    const Role pairs[][2] = {
        {Role::MenuText, Role::MenuBg}, {Role::MenuHotkey, Role::MenuBg}, {Role::MenuSelText, Role::MenuSelBg},
        {Role::MenuHotkey, Role::MenuSelBg},
        {Role::StatusText, Role::StatusBg}, {Role::StatusHotkey, Role::StatusBg},
        {Role::WinText, Role::WinBg}, {Role::WinTitle, Role::WinBg}, {Role::WinSelText, Role::WinSelBg},
        {Role::ToolText, Role::ToolBg}, {Role::ToolTitle, Role::ToolBg}, {Role::ToolSelText, Role::ToolSelBg},
        {Role::DialogText, Role::DialogBg}, {Role::Hotkey, Role::DialogBg},
        {Role::ButtonText, Role::ButtonFace}, {Role::ButtonHotkey, Role::ButtonFace},
        {Role::ButtonDefaultText, Role::ButtonDefaultFace},
        {Role::ButtonText, Role::ButtonDown}, {Role::ButtonDefaultText, Role::ButtonDown},
        {Role::InputText, Role::InputBg}, {Role::InputSelText, Role::InputSelBg},
        {Role::ListText, Role::ListBg}, {Role::ListSelText, Role::ListSelBg},
        {Role::ClusterText, Role::ClusterBg}, {Role::TooltipText, Role::TooltipBg},
        {Role::EditorText, Role::WinBg}, {Role::EditorKeyword, Role::WinBg}, {Role::EditorComment, Role::WinBg},
        {Role::EditorString, Role::WinBg}, {Role::EditorNumber, Role::WinBg}, {Role::EditorPreproc, Role::WinBg},
        {Role::EditorText, Role::EditorSelBg},
        {Role::MsgText, Role::WinBg}, {Role::MsgError, Role::WinBg}, {Role::MsgWarning, Role::WinBg},
        {Role::MsgNote, Role::WinBg},
        {Role::CodeText, Role::CodeBg},   // an inline code badge
    };

    // scheme, text, background, and why the CGA pair is kept below 4.5:1.
    struct Exception {
        const char *id;
        Role text, bg;
        const char *reason;
    };

    const Exception allowed[] = {
        // classic: Borland / Turbo Vision on the CGA palette
        {.id = "classic", .text = Role::MenuHotkey, .bg = Role::MenuBg, .reason = "CGA Red on LightGray: Borland menu hotkeys"},
        {.id = "classic", .text = Role::MenuHotkey, .bg = Role::MenuSelBg, .reason = "CGA Red on Green: the same hotkey on the green bar"},
        {.id = "classic", .text = Role::StatusHotkey, .bg = Role::StatusBg, .reason = "CGA Red on LightGray: the status line matches the menu"},
        {.id = "classic", .text = Role::ToolTitle, .bg = Role::ToolBg, .reason = "White on CGA Cyan: TV tool-window titles"},
        {.id = "classic", .text = Role::ToolSelText, .bg = Role::ToolSelBg, .reason = "White on CGA Green: TV list selection"},
        {.id = "classic", .text = Role::Hotkey, .bg = Role::DialogBg, .reason = "CGA Yellow on LightGray: TV form hotkeys"},
        {.id = "classic", .text = Role::ButtonHotkey, .bg = Role::ButtonFace, .reason = "CGA Yellow on Green: TV button hotkeys"},
        {.id = "classic", .text = Role::ButtonDefaultText, .bg = Role::ButtonDefaultFace, .reason = "CGA LightCyan on Green: the TV default-button mark"},
        {.id = "classic", .text = Role::ButtonDefaultText, .bg = Role::ButtonDown, .reason = "CGA LightCyan on Green: pressed face equals the raised face"},
        {.id = "classic", .text = Role::InputSelText, .bg = Role::InputSelBg, .reason = "White on CGA Green: TV input selection"},
        {.id = "classic", .text = Role::ListSelText, .bg = Role::ListSelBg, .reason = "White on CGA Green: TV list selection"},
        {.id = "classic", .text = Role::EditorText, .bg = Role::EditorSelBg, .reason = "CGA Yellow on Cyan: selected text in the blue editor"},
        {.id = "classic", .text = Role::MsgError, .bg = Role::WinBg, .reason = "CGA LightRed on Blue (4.23:1), the palette's error red"},
        // turbo: early Turbo Pascal
        {.id = "turbo", .text = Role::MenuHotkey, .bg = Role::MenuBg, .reason = "White on CGA Cyan: early TP menu hotkeys"},
        {.id = "turbo", .text = Role::StatusHotkey, .bg = Role::StatusBg, .reason = "White on CGA Cyan: the status line matches the menu"},
        {.id = "turbo", .text = Role::ButtonHotkey, .bg = Role::ButtonFace, .reason = "CGA Red on LightGray: the same red-on-gray as classic menus"},
        // mono: black, two grays and red hotkeys only
        {.id = "mono", .text = Role::MenuHotkey, .bg = Role::MenuBg, .reason = "CGA Red on LightGray: red is the only color, used for hotkeys"},
        {.id = "mono", .text = Role::MenuHotkey, .bg = Role::MenuSelBg, .reason = "CGA Red on Black: the same hotkey on the inverted bar"},
        {.id = "mono", .text = Role::StatusHotkey, .bg = Role::StatusBg, .reason = "CGA Red on LightGray: the status line matches the menu"},
        {.id = "mono", .text = Role::Hotkey, .bg = Role::DialogBg, .reason = "CGA Red on LightGray: form hotkeys, the only color"},
        {.id = "mono", .text = Role::EditorComment, .bg = Role::WinBg, .reason = "CGA DarkGray on Black (2.82:1): dim comments, only two grays"},
        {.id = "mono", .text = Role::EditorText, .bg = Role::EditorSelBg, .reason = "CGA LightGray on DarkGray (3.21:1): the two grays; no third for a stronger selection"},
    };

    auto exception = [&](const std::string &id, const Role text, const Role bg) -> const Exception * {
        for (const Exception &e : allowed) {
            if (id == e.id && text == e.text && bg == e.bg) {
                return &e;
            }
        }
        return nullptr;
    };

    for (const FLTKRetro::Scheme *t : FLTKRetro::builtin_schemes()) {
        for (const auto &p : pairs) {
            const double ratio = contrast(*t, p[0], p[1]);
            if (const Exception *e = exception(t->id, p[0], p[1])) {
                if (ratio >= 4.5) {
                    std::fprintf(stderr, "%s: %s on %s is now %.2f:1; drop the exception (%s)\n",
                                 t->id.c_str(), FLTKRetro::role_name(p[0]), FLTKRetro::role_name(p[1]), ratio, e->reason);
                    CHECK(ratio < 4.5);
                }
                continue;
            }
            if (ratio < 4.5) {
                std::fprintf(stderr, "%s: %s on %s is %.2f:1\n", t->id.c_str(), FLTKRetro::role_name(p[0]),
                             FLTKRetro::role_name(p[1]), ratio);
            }
            CHECK(ratio >= 4.5);
        }
        // The badge stands out from the tool window it is drawn on.
        const double badge = contrast(*t, Role::CodeBg, Role::ToolBg);
        if (badge < 1.35) {
            std::fprintf(stderr, "%s: CodeBg on ToolBg is %.2f:1\n", t->id.c_str(), badge);
        }
        CHECK(badge >= 1.35);
    }
    // Every documented exception is still a pair we check (no stale entries).
    for (const Exception &e : allowed) {
        bool used = false;
        for (const auto &p : pairs) {
            if (p[0] == e.text && p[1] == e.bg) {
                used = true;
            }
        }
        if (!used) {
            std::fprintf(stderr, "stale contrast exception: %s %s on %s\n", e.id, FLTKRetro::role_name(e.text),
                         FLTKRetro::role_name(e.bg));
        }
        CHECK(used && FLTKRetro::builtin_scheme(e.id));
    }
}

RETRO_TEST(theme, classic)
{
    using FLTKRetro::Role;

    // The classic scheme is the Borland IDE: blue desktop windows, gray menus,
    // red hotkeys, a green menu selection, yellow window text.
    const FLTKRetro::Scheme *c = FLTKRetro::find_scheme("classic");
    CHECK(c != nullptr);
    if (c) {
        CHECK(c->roles[static_cast<int>(Role::WinBg)] == FLTKRetro::Color::Blue);
        CHECK(c->roles[static_cast<int>(Role::WinText)] == FLTKRetro::Color::Yellow);
        CHECK(c->roles[static_cast<int>(Role::MenuBg)] == FLTKRetro::Color::LightGray);
        CHECK(c->roles[static_cast<int>(Role::MenuHotkey)] == FLTKRetro::Color::Red);
        CHECK(c->roles[static_cast<int>(Role::MenuSelBg)] == FLTKRetro::Color::Green);
        CHECK(c->roles[static_cast<int>(Role::ToolBg)] == FLTKRetro::Color::Cyan);
        CHECK(c->roles[static_cast<int>(Role::DialogBg)] == FLTKRetro::Color::LightGray);
    }

    // The second scheme differs from the first somewhere visible.
    const FLTKRetro::Scheme *t = FLTKRetro::find_scheme("turbo");
    CHECK(t != nullptr);
    if (c && t) {
        int differ = 0;
        for (int i = 0; i < FLTKRetro::ROLE_COUNT; ++i) {
            differ += c->roles[i] != t->roles[i];
        }
        CHECK(differ > 5);
    }
}

RETRO_TEST(theme, pink_kitty)
{
    using FLTKRetro::Color;
    using FLTKRetro::Role;

    // Pink Kitty: a light theme. White editor and message windows, very light
    // pink desktop, menus, tool windows and dialogs, black text, soft pink
    // selections and buttons, strong pink active frames, deep pink hotkeys.
    const FLTKRetro::Scheme *p = FLTKRetro::find_scheme("pink-kitty");
    CHECK(p != nullptr);
    if (!p) {
        return;
    }
    CHECK(p->name == "Pink Kitty (light pink)" && p->base == "pink-kitty");
    CHECK(FLTKRetro::schemes().back()->id == "pink-kitty");
    auto is = [p](Role r, Color c) { return p->roles[static_cast<int>(r)] == c; };
    CHECK(is(Role::Desktop, Color::LightCyan) && is(Role::DesktopDots, Color::LightMagenta));
    CHECK(is(Role::WinBg, Color::White) && is(Role::WinText, Color::Black));
    CHECK(is(Role::WinFrame, Color::Red) && is(Role::WinFrameActive, Color::Magenta));
    CHECK(is(Role::ToolBg, Color::LightCyan) && is(Role::ToolText, Color::Black));
    CHECK(is(Role::DialogBg, Color::LightCyan) && is(Role::DialogText, Color::Black));
    CHECK(is(Role::DialogFrame, Color::Magenta) && is(Role::DialogTitle, Color::Black));
    CHECK(is(Role::MenuBg, Color::LightCyan) && is(Role::MenuText, Color::Black));
    CHECK(is(Role::MenuSelBg, Color::LightMagenta) && is(Role::MenuSelText, Color::Black));
    CHECK(is(Role::MenuHotkey, Color::Red) && is(Role::Hotkey, Color::Red) && is(Role::ButtonHotkey, Color::Red));
    CHECK(is(Role::ButtonFace, Color::LightMagenta) && is(Role::ButtonText, Color::Black));
    CHECK(is(Role::InputBg, Color::White) && is(Role::InputText, Color::Black));
    CHECK(is(Role::EditorText, Color::Black) && is(Role::EditorKeyword, Color::Red));
    CHECK(is(Role::EditorString, Color::Magenta) && is(Role::EditorComment, Color::DarkGray));
    CHECK(is(Role::EditorSelBg, Color::LightMagenta));
    CHECK(is(Role::LampOn, Color::Magenta) && is(Role::ProgressBar, Color::Magenta));

    // The palette: black and white text, light pink surfaces, pink accents,
    // a deep pink, a muted mauve, and a purple and a brown for the editor.
    auto rgb_of = [p](Color c) { return p->palette[FLTKRetro::index(c)]; };
    CHECK(rgb_of(Color::Black) == 0x000000 && rgb_of(Color::White) == 0xFFFFFF);
    CHECK(rgb_of(Color::LightCyan) == 0xFDEDF3 && rgb_of(Color::LightGray) == 0xF6D3E1);
    CHECK(rgb_of(Color::LightMagenta) == 0xF8BBD0 && rgb_of(Color::LightRed) == 0xF7A8C4);
    CHECK(rgb_of(Color::Magenta) == 0xD6336C && rgb_of(Color::Red) == 0x880E4F);
    CHECK(rgb_of(Color::DarkGray) == 0x8A6B78);
    CHECK(rgb_of(Color::Blue) == 0x6A1B9A && rgb_of(Color::Brown) == 0x8A4B08);

    // Light surfaces: every background of a window, menu or dialog is light.
    CHECK(FLTKRetro::set_scheme("pink-kitty"));
    CHECK(FLTKRetro::rgb(Color::LightCyan) == 0xFDEDF3 && FLTKRetro::rgb(Color::Red) == 0x880E4F);
    CHECK(FLTKRetro::set_scheme("classic"));
    CHECK(FLTKRetro::rgb(Color::Red) == 0xAA0000 && FLTKRetro::rgb(Color::LightCyan) == 0x55FFFF);
}
