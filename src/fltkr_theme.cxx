// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause
//
// Role names, the schemes, and theme start-up. Box and label drawing is in
// retro_boxtype.cxx, widget styling in retro_style.cxx.

#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl.H>
#include <FL/Fl_Tooltip.H>
#include <FL/fl_ask.H>

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <memory>

#include "common.h"

namespace FLTKRetro {
namespace {

const char *const ROLE_NAMES[] = {
    "Desktop", "DesktopDots",
    "MenuBg", "MenuText", "MenuHotkey", "MenuSelBg", "MenuSelText", "MenuDisabled",
    "StatusBg", "StatusText", "StatusHotkey",
    "WinBg", "WinText", "WinFrame", "WinFrameActive", "WinTitle", "WinIcon", "WinSelBg", "WinSelText",
    "ToolBg", "ToolText", "ToolFrame", "ToolFrameActive", "ToolTitle", "ToolIcon", "ToolSelBg",
    "ToolSelText",
    "DialogBg", "DialogText", "DialogFrame", "DialogTitle", "DialogIcon",
    "Hotkey",
    "ButtonFace", "ButtonDown", "ButtonText", "ButtonHotkey", "ButtonDefaultFace",
    "ButtonDefaultText", "ButtonDisabledText", "ButtonShadow", "LampOn",
    "InputBg", "InputText", "InputSelBg", "InputSelText",
    "ListBg", "ListText", "ListSelBg", "ListSelText",
    "ClusterBg", "ClusterText", "ClusterMark",
    "ScrollTrack", "ScrollKnob",
    "ProgressBg", "ProgressBar",
    "TooltipBg", "TooltipText",
    "Disabled",
    "EditorText", "EditorKeyword", "EditorComment", "EditorString", "EditorNumber", "EditorPreproc",
    "EditorSelBg",
    "MsgText", "MsgError", "MsgWarning", "MsgNote",
    "CodeBg", "CodeText",
};
static_assert(std::size(ROLE_NAMES) == ROLE_COUNT, "a role has no name");

constexpr auto UNSET = static_cast<Color>(0xFF);

struct Pair {
    Role role;
    Color color;
};

Scheme make_scheme(const char *id, const char *name, const char *description,
                   const std::initializer_list<Pair> pairs)
{
    Scheme s{.id = id, .name = name, .description = description, .base = id, .roles = {}, .palette = {}};

    for (Color &c : s.roles) {
        c = UNSET;
    }

    for (const auto &[role_, color_] : pairs) {
        s.roles[static_cast<int>(role_)] = color_;
    }

    for (int i = 0; i < PALETTE_SIZE; ++i) {
        s.palette[i] = standard_rgb(color_at(i));
    }

    return s;
}

// A scheme with its own RGB values for the 16 colors, in palette order.
Scheme with_palette(Scheme s, const std::initializer_list<unsigned> rgb)
{
    int i = 0;
    for (const unsigned v : rgb) {
        s.palette[i++] = v;
    }
    return s;
}

using R = Role;
using C = Color;

// Borland C++ 2.0 / Turbo Vision defaults: blue documents, cyan tools, gray
// dialogs, green buttons with black shadows.
const Scheme CLASSIC = make_scheme("classic", "Borland Classic (blue)",
                                   "Blue documents, cyan tools, gray dialogs, green buttons", {
    {R::Desktop, C::Blue}, {R::DesktopDots, C::LightGray},
    {R::MenuBg, C::LightGray}, {R::MenuText, C::Black}, {R::MenuHotkey, C::Red},
    {R::MenuSelBg, C::Green}, {R::MenuSelText, C::Black}, {R::MenuDisabled, C::DarkGray},
    {R::StatusBg, C::LightGray}, {R::StatusText, C::Black}, {R::StatusHotkey, C::Red},
    {R::WinBg, C::Blue}, {R::WinText, C::Yellow}, {R::WinFrame, C::LightGray},
    {R::WinFrameActive, C::White}, {R::WinTitle, C::White}, {R::WinIcon, C::LightGreen},
    {R::WinSelBg, C::LightGray}, {R::WinSelText, C::Blue},
    {R::ToolBg, C::Cyan}, {R::ToolText, C::Black}, {R::ToolFrame, C::Blue},
    {R::ToolFrameActive, C::White}, {R::ToolTitle, C::White}, {R::ToolIcon, C::LightGreen},
    {R::ToolSelBg, C::Green}, {R::ToolSelText, C::White},
    {R::DialogBg, C::LightGray}, {R::DialogText, C::Black}, {R::DialogFrame, C::White},
    {R::DialogTitle, C::White}, {R::DialogIcon, C::LightGreen},
    {R::Hotkey, C::Yellow},
    {R::ButtonFace, C::Green}, {R::ButtonDown, C::Green}, {R::ButtonText, C::Black},
    {R::ButtonHotkey, C::Yellow}, {R::ButtonDefaultFace, C::Green}, {R::ButtonDefaultText, C::LightCyan},
    {R::ButtonDisabledText, C::DarkGray}, {R::ButtonShadow, C::Black}, {R::LampOn, C::Yellow},
    {R::InputBg, C::Blue}, {R::InputText, C::White}, {R::InputSelBg, C::Green},
    {R::InputSelText, C::White},
    {R::ListBg, C::Cyan}, {R::ListText, C::Black}, {R::ListSelBg, C::Green}, {R::ListSelText, C::White},
    {R::ClusterBg, C::Cyan}, {R::ClusterText, C::Black}, {R::ClusterMark, C::White},
    {R::ScrollTrack, C::Cyan}, {R::ScrollKnob, C::Blue},
    {R::ProgressBg, C::Blue}, {R::ProgressBar, C::Cyan},
    {R::TooltipBg, C::Cyan}, {R::TooltipText, C::Black},
    {R::Disabled, C::DarkGray},
    {R::EditorText, C::Yellow}, {R::EditorKeyword, C::White}, {R::EditorComment, C::LightGray},
    {R::EditorString, C::LightCyan}, {R::EditorNumber, C::LightMagenta},
    {R::EditorPreproc, C::LightGreen}, {R::EditorSelBg, C::Cyan},
    {R::MsgText, C::LightGray}, {R::MsgError, C::LightRed}, {R::MsgWarning, C::Yellow},
    {R::MsgNote, C::LightCyan},
    {R::CodeBg, C::LightCyan}, {R::CodeText, C::Black},
});

// Early Turbo Pascal: yellow text on black, cyan frames and bars, blue dialogs.
const Scheme TURBO = make_scheme("turbo", "Turbo Pascal (black)",
                                 "Yellow text on black, cyan frames and bars, blue dialogs", {
    {R::Desktop, C::Black}, {R::DesktopDots, C::DarkGray},
    {R::MenuBg, C::Cyan}, {R::MenuText, C::Black}, {R::MenuHotkey, C::White},
    {R::MenuSelBg, C::Black}, {R::MenuSelText, C::Yellow}, {R::MenuDisabled, C::DarkGray},
    {R::StatusBg, C::Cyan}, {R::StatusText, C::Black}, {R::StatusHotkey, C::White},
    {R::WinBg, C::Black}, {R::WinText, C::Yellow}, {R::WinFrame, C::Cyan},
    {R::WinFrameActive, C::LightCyan}, {R::WinTitle, C::White}, {R::WinIcon, C::LightGreen},
    {R::WinSelBg, C::Cyan}, {R::WinSelText, C::Black},
    {R::ToolBg, C::Black}, {R::ToolText, C::LightGray}, {R::ToolFrame, C::Cyan},
    {R::ToolFrameActive, C::LightCyan}, {R::ToolTitle, C::White}, {R::ToolIcon, C::LightGreen},
    {R::ToolSelBg, C::Cyan}, {R::ToolSelText, C::Black},
    {R::DialogBg, C::Blue}, {R::DialogText, C::LightGray}, {R::DialogFrame, C::LightCyan},
    {R::DialogTitle, C::Yellow}, {R::DialogIcon, C::LightGreen},
    {R::Hotkey, C::Yellow},
    {R::ButtonFace, C::LightGray}, {R::ButtonDown, C::LightGray}, {R::ButtonText, C::Black},
    {R::ButtonHotkey, C::Red}, {R::ButtonDefaultFace, C::LightGray}, {R::ButtonDefaultText, C::Blue},
    {R::ButtonDisabledText, C::DarkGray}, {R::ButtonShadow, C::Black}, {R::LampOn, C::Red},
    {R::InputBg, C::Black}, {R::InputText, C::Yellow}, {R::InputSelBg, C::Cyan},
    {R::InputSelText, C::Black},
    {R::ListBg, C::Black}, {R::ListText, C::LightGray}, {R::ListSelBg, C::Cyan},
    {R::ListSelText, C::Black},
    {R::ClusterBg, C::Black}, {R::ClusterText, C::LightGray}, {R::ClusterMark, C::Yellow},
    {R::ScrollTrack, C::DarkGray}, {R::ScrollKnob, C::LightCyan},
    {R::ProgressBg, C::Black}, {R::ProgressBar, C::Cyan},
    {R::TooltipBg, C::Cyan}, {R::TooltipText, C::Black},
    {R::Disabled, C::DarkGray},
    {R::EditorText, C::Yellow}, {R::EditorKeyword, C::White}, {R::EditorComment, C::Cyan},
    {R::EditorString, C::LightGreen}, {R::EditorNumber, C::LightMagenta},
    {R::EditorPreproc, C::LightRed}, {R::EditorSelBg, C::Blue},
    {R::MsgText, C::LightGray}, {R::MsgError, C::LightRed}, {R::MsgWarning, C::Yellow},
    {R::MsgNote, C::LightCyan},
    {R::CodeBg, C::DarkGray}, {R::CodeText, C::White},
});

// Monochrome, as Turbo Vision on a monochrome adapter: black, two grays and
// white, with red hotkeys (the only color): Red on the gray menus, status
// line and dialogs and on the white check / radio rows, LightRed on the black
// buttons. Windows are black, dialogs gray; the selection stands out by
// inversion.
const Scheme MONO = make_scheme("mono", "Monochrome (black and white)",
                                "Black, two grays and white, with red hotkeys", {
    {R::Desktop, C::Black}, {R::DesktopDots, C::DarkGray},
    {R::MenuBg, C::LightGray}, {R::MenuText, C::Black}, {R::MenuHotkey, C::Red},
    {R::MenuSelBg, C::Black}, {R::MenuSelText, C::White}, {R::MenuDisabled, C::DarkGray},
    {R::StatusBg, C::LightGray}, {R::StatusText, C::Black}, {R::StatusHotkey, C::Red},
    {R::WinBg, C::Black}, {R::WinText, C::LightGray}, {R::WinFrame, C::LightGray},
    {R::WinFrameActive, C::White}, {R::WinTitle, C::White}, {R::WinIcon, C::White},
    {R::WinSelBg, C::LightGray}, {R::WinSelText, C::Black},
    {R::ToolBg, C::Black}, {R::ToolText, C::LightGray}, {R::ToolFrame, C::DarkGray},
    {R::ToolFrameActive, C::White}, {R::ToolTitle, C::White}, {R::ToolIcon, C::White},
    {R::ToolSelBg, C::LightGray}, {R::ToolSelText, C::Black},
    {R::DialogBg, C::LightGray}, {R::DialogText, C::Black}, {R::DialogFrame, C::White},
    {R::DialogTitle, C::White}, {R::DialogIcon, C::White},
    {R::Hotkey, C::Red},
    {R::ButtonFace, C::Black}, {R::ButtonDown, C::Black}, {R::ButtonText, C::LightGray},
    {R::ButtonHotkey, C::LightRed}, {R::ButtonDefaultFace, C::Black}, {R::ButtonDefaultText, C::White},
    {R::ButtonDisabledText, C::DarkGray}, {R::ButtonShadow, C::DarkGray}, {R::LampOn, C::White},
    {R::InputBg, C::Black}, {R::InputText, C::White}, {R::InputSelBg, C::LightGray},
    {R::InputSelText, C::Black},
    {R::ListBg, C::Black}, {R::ListText, C::LightGray}, {R::ListSelBg, C::LightGray},
    {R::ListSelText, C::Black},
    {R::ClusterBg, C::White}, {R::ClusterText, C::Black}, {R::ClusterMark, C::Black},
    {R::ScrollTrack, C::DarkGray}, {R::ScrollKnob, C::White},
    {R::ProgressBg, C::Black}, {R::ProgressBar, C::DarkGray},
    {R::TooltipBg, C::LightGray}, {R::TooltipText, C::Black},
    {R::Disabled, C::DarkGray},
    {R::EditorText, C::LightGray}, {R::EditorKeyword, C::White}, {R::EditorComment, C::DarkGray},
    {R::EditorString, C::White}, {R::EditorNumber, C::White}, {R::EditorPreproc, C::White},
    {R::EditorSelBg, C::DarkGray},
    {R::MsgText, C::LightGray}, {R::MsgError, C::White}, {R::MsgWarning, C::White},
    {R::MsgNote, C::LightGray},
    {R::CodeBg, C::DarkGray}, {R::CodeText, C::White},
});

// After SynthWave '84 by Robb Owen (MIT; github.com/robb0wen/synthwave-vscode):
// the 16 colors remapped to its indigo and plum backgrounds and neon pinks,
// cyan, mint, yellow and orange. The names stay; what they look like changes.
const Scheme SYNTHWAVE84 = with_palette(make_scheme("synthwave84", "SynthWave '84 (neon)",
                                                    "Neon pink, cyan and yellow on indigo and plum", {
    {R::Desktop, C::Black}, {R::DesktopDots, C::DarkGray},
    {R::MenuBg, C::Cyan}, {R::MenuText, C::White}, {R::MenuHotkey, C::Yellow},
    {R::MenuSelBg, C::Black}, {R::MenuSelText, C::LightMagenta}, {R::MenuDisabled, C::LightGray},
    {R::StatusBg, C::Green}, {R::StatusText, C::White}, {R::StatusHotkey, C::LightMagenta},
    {R::WinBg, C::Blue}, {R::WinText, C::White}, {R::WinFrame, C::LightGray},
    {R::WinFrameActive, C::LightCyan}, {R::WinTitle, C::LightMagenta}, {R::WinIcon, C::LightGreen},
    {R::WinSelBg, C::Magenta}, {R::WinSelText, C::White},
    {R::ToolBg, C::Green}, {R::ToolText, C::White}, {R::ToolFrame, C::LightGray},
    {R::ToolFrameActive, C::LightCyan}, {R::ToolTitle, C::LightMagenta}, {R::ToolIcon, C::LightGreen},
    {R::ToolSelBg, C::LightMagenta}, {R::ToolSelText, C::Black},
    {R::DialogBg, C::Cyan}, {R::DialogText, C::White}, {R::DialogFrame, C::LightCyan},
    {R::DialogTitle, C::LightMagenta}, {R::DialogIcon, C::LightGreen},
    {R::Hotkey, C::Yellow},
    {R::ButtonFace, C::Magenta}, {R::ButtonDown, C::Magenta}, {R::ButtonText, C::White},
    {R::ButtonHotkey, C::Yellow}, {R::ButtonDefaultFace, C::Magenta}, {R::ButtonDefaultText, C::LightCyan},
    {R::ButtonDisabledText, C::LightGray}, {R::ButtonShadow, C::Black}, {R::LampOn, C::Yellow},
    {R::InputBg, C::Blue}, {R::InputText, C::White}, {R::InputSelBg, C::LightMagenta},
    {R::InputSelText, C::Black},
    {R::ListBg, C::Blue}, {R::ListText, C::White}, {R::ListSelBg, C::LightMagenta},
    {R::ListSelText, C::Black},
    {R::ClusterBg, C::Blue}, {R::ClusterText, C::White}, {R::ClusterMark, C::LightCyan},
    {R::ScrollTrack, C::Black}, {R::ScrollKnob, C::LightBlue},
    {R::ProgressBg, C::Black}, {R::ProgressBar, C::LightMagenta},
    {R::TooltipBg, C::Black}, {R::TooltipText, C::LightCyan},
    {R::Disabled, C::LightGray},
    {R::EditorText, C::White}, {R::EditorKeyword, C::Yellow}, {R::EditorComment, C::LightGray},
    {R::EditorString, C::Brown}, {R::EditorNumber, C::LightRed},
    {R::EditorPreproc, C::LightGreen}, {R::EditorSelBg, C::DarkGray},
    {R::MsgText, C::White}, {R::MsgError, C::LightRed}, {R::MsgWarning, C::Yellow},
    {R::MsgNote, C::LightCyan},
    {R::CodeBg, C::Magenta}, {R::CodeText, C::White},
}), {
    0x171520,   // Black:        the darkest panel (desktop, shadows)
    0x262335,   // Blue:         the editor's indigo
    0x241B2F,   // Green:        the sidebar plum (tool windows, status line)
    0x463465,   // Cyan:         menu purple (menus, dialogs)
    0xFE4450,   // Red:          red
    0x614D85,   // Magenta:      button violet
    0xFF8B39,   // Brown:        orange (strings)
    0x848BBD,   // LightGray:    muted blue-gray (comments, frames)
    0x495495,   // DarkGray:     selection blue
    0xB893CE,   // LightBlue:    lavender
    0x72F1B8,   // LightGreen:   mint
    0x36F9F6,   // LightCyan:    neon cyan
    0xF97E72,   // LightRed:     coral (numbers, errors)
    0xFF7EDB,   // LightMagenta: neon pink
    0xFEDE5D,   // Yellow:       neon yellow
    0xF4EEE4,   // White:        warm white text
});

// Phosphor Night: near-black panels like a calm terminal, with green
// highlights, cyan-teal frames and yellow / orange accents. Distinct from
// synthwave84 (no purple or neon pink; darker backgrounds).
const Scheme PHOSPHOR_NIGHT = with_palette(make_scheme("phosphor-night", "Phosphor Night (green)",
                                                      "Near-black panels, green highlights, cyan-teal frames", {
    {R::Desktop, C::Black}, {R::DesktopDots, C::LightGray},
    {R::MenuBg, C::Green}, {R::MenuText, C::White}, {R::MenuHotkey, C::Yellow},
    {R::MenuSelBg, C::DarkGray}, {R::MenuSelText, C::LightGreen}, {R::MenuDisabled, C::LightGray},
    {R::StatusBg, C::Green}, {R::StatusText, C::White}, {R::StatusHotkey, C::Yellow},
    {R::WinBg, C::Black}, {R::WinText, C::White}, {R::WinFrame, C::Cyan},
    {R::WinFrameActive, C::LightCyan}, {R::WinTitle, C::LightCyan}, {R::WinIcon, C::LightGreen},
    {R::WinSelBg, C::DarkGray}, {R::WinSelText, C::White},
    {R::ToolBg, C::Blue}, {R::ToolText, C::White}, {R::ToolFrame, C::Cyan},
    {R::ToolFrameActive, C::LightCyan}, {R::ToolTitle, C::LightCyan}, {R::ToolIcon, C::LightGreen},
    {R::ToolSelBg, C::LightGreen}, {R::ToolSelText, C::Black},
    {R::DialogBg, C::Green}, {R::DialogText, C::White}, {R::DialogFrame, C::LightCyan},
    {R::DialogTitle, C::LightCyan}, {R::DialogIcon, C::LightGreen},
    {R::Hotkey, C::Yellow},
    {R::ButtonFace, C::LightGreen}, {R::ButtonDown, C::LightRed}, {R::ButtonText, C::Black},
    {R::ButtonHotkey, C::DarkGray}, {R::ButtonDefaultFace, C::LightCyan}, {R::ButtonDefaultText, C::Black},
    {R::ButtonDisabledText, C::DarkGray}, {R::ButtonShadow, C::LightRed}, {R::LampOn, C::Yellow},
    {R::InputBg, C::Black}, {R::InputText, C::White}, {R::InputSelBg, C::LightGreen},
    {R::InputSelText, C::Black},
    {R::ListBg, C::Blue}, {R::ListText, C::White}, {R::ListSelBg, C::LightGreen},
    {R::ListSelText, C::Black},
    {R::ClusterBg, C::Blue}, {R::ClusterText, C::White}, {R::ClusterMark, C::LightGreen},
    {R::ScrollTrack, C::Black}, {R::ScrollKnob, C::Cyan},
    {R::ProgressBg, C::Black}, {R::ProgressBar, C::LightGreen},
    {R::TooltipBg, C::Black}, {R::TooltipText, C::LightCyan},
    {R::Disabled, C::LightGray},
    {R::EditorText, C::White}, {R::EditorKeyword, C::LightBlue}, {R::EditorComment, C::LightGray},
    {R::EditorString, C::LightGreen}, {R::EditorNumber, C::Magenta},
    {R::EditorPreproc, C::Brown}, {R::EditorSelBg, C::DarkGray},
    {R::MsgText, C::White}, {R::MsgError, C::Red}, {R::MsgWarning, C::Yellow},
    {R::MsgNote, C::LightCyan},
    {R::CodeBg, C::DarkGray}, {R::CodeText, C::White},
}), {
    0x0D1116,   // Black:        the main near-black background (desktop, editor)
    0x0F1829,   // Blue:         a slightly lifted panel (tool windows, lists)
    0x111729,   // Green:        menus, dialogs, the status line
    0x5DC2BB,   // Cyan:         frames, scroll knobs
    0xE06C75,   // Red:          errors
    0xC792EA,   // Magenta:      lavender (numbers)
    0xF0A04B,   // Brown:        orange (preprocessor)
    0x868991,   // LightGray:    dim text (comments, disabled)
    0x003940,   // DarkGray:     deep teal (menu and editor selection)
    0x6AAECC,   // LightBlue:    soft blue (keywords)
    0x6CD198,   // LightGreen:   green highlights (buttons, list selection)
    0x37D3BE,   // LightCyan:    bright teal (active frames, titles)
    0x2F9A5C,   // LightRed:     a darker green (pressed buttons, shadows)
    0xBBBEC6,   // LightMagenta: secondary text
    0xF2D45C,   // Yellow:       warnings, hotkeys
    0xE1E4EC,   // White:        body text
});

// Pink Kitty: a light theme in pink, white and black. White editor and
// message windows, very light pink desktop, menus, tool windows and dialogs,
// black text, and pink accents: frames, selections, buttons, lamps and the
// progress bar. Deep pink hotkeys.
const Scheme PINK_KITTY = with_palette(make_scheme("pink-kitty", "Pink Kitty (light pink)",
                                                  "White windows, light pink panels, pink accents, black text", {
    {R::Desktop, C::LightCyan}, {R::DesktopDots, C::LightMagenta},
    {R::MenuBg, C::LightCyan}, {R::MenuText, C::Black}, {R::MenuHotkey, C::Red},
    {R::MenuSelBg, C::LightMagenta}, {R::MenuSelText, C::Black}, {R::MenuDisabled, C::DarkGray},
    {R::StatusBg, C::LightCyan}, {R::StatusText, C::Black}, {R::StatusHotkey, C::Red},
    {R::WinBg, C::White}, {R::WinText, C::Black}, {R::WinFrame, C::Red},
    {R::WinFrameActive, C::Magenta}, {R::WinTitle, C::Black}, {R::WinIcon, C::Red},
    {R::WinSelBg, C::LightMagenta}, {R::WinSelText, C::Black},
    {R::ToolBg, C::LightCyan}, {R::ToolText, C::Black}, {R::ToolFrame, C::Red},
    {R::ToolFrameActive, C::Magenta}, {R::ToolTitle, C::Black}, {R::ToolIcon, C::Red},
    {R::ToolSelBg, C::LightMagenta}, {R::ToolSelText, C::Black},
    {R::DialogBg, C::LightCyan}, {R::DialogText, C::Black}, {R::DialogFrame, C::Magenta},
    {R::DialogTitle, C::Black}, {R::DialogIcon, C::Red},
    {R::Hotkey, C::Red},
    {R::ButtonFace, C::LightMagenta}, {R::ButtonDown, C::LightRed}, {R::ButtonText, C::Black},
    {R::ButtonHotkey, C::Red}, {R::ButtonDefaultFace, C::LightMagenta}, {R::ButtonDefaultText, C::Red},
    {R::ButtonDisabledText, C::DarkGray}, {R::ButtonShadow, C::DarkGray}, {R::LampOn, C::Magenta},
    {R::InputBg, C::White}, {R::InputText, C::Black}, {R::InputSelBg, C::LightMagenta},
    {R::InputSelText, C::Black},
    {R::ListBg, C::White}, {R::ListText, C::Black}, {R::ListSelBg, C::LightMagenta},
    {R::ListSelText, C::Black},
    {R::ClusterBg, C::White}, {R::ClusterText, C::Black}, {R::ClusterMark, C::Red},
    {R::ScrollTrack, C::LightGray}, {R::ScrollKnob, C::Magenta},
    {R::ProgressBg, C::LightGray}, {R::ProgressBar, C::Magenta},
    {R::TooltipBg, C::LightRed}, {R::TooltipText, C::Black},
    {R::Disabled, C::DarkGray},
    {R::EditorText, C::Black}, {R::EditorKeyword, C::Red}, {R::EditorComment, C::DarkGray},
    {R::EditorString, C::Magenta}, {R::EditorNumber, C::Blue},
    {R::EditorPreproc, C::Brown}, {R::EditorSelBg, C::LightMagenta},
    {R::MsgText, C::Black}, {R::MsgError, C::Red}, {R::MsgWarning, C::Brown},
    {R::MsgNote, C::Blue},
    {R::CodeBg, C::LightMagenta}, {R::CodeText, C::Black},
}), {
    0x000000,   // Black:        text
    0x6A1B9A,   // Blue:         deep purple (numbers, notes)
    0xC75B8A,   // Green:        rose (unused)
    0xE48FB0,   // Cyan:         pink (unused)
    0x880E4F,   // Red:          deep pink (hotkeys, keywords, errors)
    0xD6336C,   // Magenta:      strong pink (active frames, knobs, progress, lamps)
    0x8A4B08,   // Brown:        brown (preprocessor, warnings)
    0xF6D3E1,   // LightGray:    light pink (scroll track, progress background)
    0x8A6B78,   // DarkGray:     muted mauve (comments, disabled text, shadows)
    0xB03A78,   // LightBlue:    raspberry (unused)
    0xEFB3CB,   // LightGreen:   pale rose (unused)
    0xFDEDF3,   // LightCyan:    very light pink (desktop, menus, tools, dialogs)
    0xF7A8C4,   // LightRed:     medium pink (pressed buttons, tooltips)
    0xF8BBD0,   // LightMagenta: soft pink (selections, button faces)
    0xFBD3E0,   // Yellow:       pale pink (unused)
    0xFFFFFF,   // White:        editor, inputs, lists
});

Scheme g_scheme = CLASSIC;                       // the current one
std::vector<std::unique_ptr<Scheme>> g_themes;   // from set_schemes()
std::vector<const Scheme *> g_list;              // schemes(): built-ins and themes

// The groups of the role list, by their first role (the enum's order).
struct Group {
    Role first;
    const char *name;
};
const Group GROUPS[] = {
    {.first = Role::Desktop, .name = "Desktop"},
    {.first = Role::MenuBg, .name = "Menus and status line"},
    {.first = Role::WinBg, .name = "Document windows"},
    {.first = Role::ToolBg, .name = "Tool windows"},
    {.first = Role::DialogBg, .name = "Dialogs"},
    {.first = Role::Hotkey, .name = "Controls"},
    {.first = Role::EditorText, .name = "Editor"},
    {.first = Role::MsgText, .name = "Messages"},
    {.first = Role::CodeBg, .name = "Inline code"},
};

// Words of a role name spelled out for people: "Sel" -> "selected".
const char *spelled(const std::string &word)
{
    static const char *const WORDS[][2] = {
        {"Bg", "background"}, {"Sel", "selected"}, {"Win", "window"}, {"Msg", "message"},
        {"Preproc", "preprocessor"},
    };
    for (const auto &w : WORDS) {
        if (word == w[0]) {
            return w[1];
        }
    }
    return nullptr;
}

std::vector<std::string> words(const char *camel)   // "MenuSelBg" -> Menu, Sel, Bg
{
    std::vector<std::string> out;
    for (const char *p = camel; *p; ++p) {
        if (std::isupper(static_cast<unsigned char>(*p)) || out.empty()) {
            out.emplace_back();
        }
        out.back() += *p;
    }
    return out;
}

std::string squashed(const std::string &key)   // lower case, no '_'
{
    std::string out;
    for (const char c : key) {
        if (c != '_') {
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return out;
}

} // namespace

const char *role_name(Role r)
{
    const int i = static_cast<int>(r);
    return i >= 0 && i < ROLE_COUNT ? ROLE_NAMES[i] : "?";
}

std::string role_key(const Role r)
{
    std::string key;
    for (const std::string &w : words(role_name(r))) {
        key += (key.empty() ? "" : "_") + squashed(w);
    }
    return key;
}

std::string role_label(const Role r)
{
    std::string label;
    for (const std::string &w : words(role_name(r))) {
        const char *s = spelled(w);
        std::string word = s ? s : squashed(w);
        label += (label.empty() ? "" : " ") + word;
    }
    if (!label.empty()) {
        label[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(label[0])));
    }
    return label;
}

const char *role_group(Role r)
{
    const char *name = GROUPS[0].name;
    for (const auto &[first_, name_] : GROUPS) {
        if (static_cast<int>(r) >= static_cast<int>(first_)) {
            name = name_;
        }
    }
    return name;
}

bool role_from_key(const std::string &key, Role *out)
{
    const std::string k = squashed(key);
    for (int i = 0; i < ROLE_COUNT; ++i) {
        if (k == squashed(ROLE_NAMES[i])) {
            *out = static_cast<Role>(i);
            return true;
        }
    }
    return false;
}

const std::vector<const Scheme *> &builtin_schemes()
{
    static const std::vector all = {&CLASSIC, &TURBO, &MONO, &SYNTHWAVE84, &PHOSPHOR_NIGHT, &PINK_KITTY};
    return all;
}

std::string builtin_ids()
{
    std::string out;
    const auto &all = builtin_schemes();
    for (size_t i = 0; i < all.size(); ++i) {
        out += (i == 0 ? "" : i + 1 == all.size() ? " or " : ", ") + all[i]->id;
    }
    return out;
}

const Scheme *builtin_scheme(const std::string &id)
{
    for (const Scheme *s : builtin_schemes()) {
        if (id == s->id) {
            return s;
        }
    }
    return nullptr;
}

const std::vector<const Scheme *> &schemes()
{
    if (g_list.empty()) {
        g_list = builtin_schemes();
    }
    return g_list;
}

void set_schemes(const std::vector<Scheme> &themes)
{
    g_themes.clear();

    for (const Scheme &t : themes) {
        g_themes.push_back(std::make_unique<Scheme>(t));
    }

    auto theme = [](const std::string &id) -> const Scheme * {
        for (const auto &t : g_themes) {
            if (t->id == id) {
                return t.get();
            }
        }
        return nullptr;
    };

    g_list.clear();
    for (const Scheme *b : builtin_schemes()) {
        const Scheme *t = theme(b->id);
        g_list.push_back(t ? t : b);
    }

    std::vector<const Scheme *> others;
    for (const auto &t : g_themes) {
        if (!builtin_scheme(t->id) && theme(t->id) == t.get()) {   // the first of an id
            others.push_back(t.get());
        }
    }

    std::ranges::sort(others, [](const Scheme *a, const Scheme *b) { return a->name < b->name; });
    g_list.insert(g_list.end(), others.begin(), others.end());
}

const Scheme *find_scheme(const std::string &id)
{
    for (const Scheme *s : schemes()) {
        if (id == s->id) {
            return s;
        }
    }
    return nullptr;
}

const Scheme &scheme() { return g_scheme; }

bool scheme_complete(const Scheme &s, std::string *missing)
{
    for (int i = 0; i < ROLE_COUNT; ++i) {
        if (s.roles[i] == UNSET) {
            if (missing) {
                *missing = ROLE_NAMES[i];
            }
            return false;
        }
    }
    return true;
}

Color role(Role r) { return g_scheme.roles[static_cast<int>(r)]; }
Fl_Color fl(const Role r) { return fl(role(r)); }

Fl_Color surface_bg(const Surface s)
{
    return fl(s == Surface::Window ? Role::WinBg : s == Surface::Tool ? Role::ToolBg : Role::DialogBg);
}

namespace {
bool g_form_hotkeys = false;
}

void form_hotkeys(const bool on) { g_form_hotkeys = on; }
bool form_hotkeys() { return g_form_hotkeys; }

Fl_Color surface_text(const Surface s)
{
    return fl(s == Surface::Window ? Role::WinText : s == Surface::Tool ? Role::ToolText : Role::DialogText);
}

bool set_scheme(const std::string &id)
{
    const Scheme *s = find_scheme(id);
    if (!s) {
        return false;
    }
    use_scheme(*s);
    return true;
}

namespace {

// FLTK's own defaults (FL_BACKGROUND_COLOR, tooltips, fl_message) follow the
// scheme, so dialogs we did not build (file chooser, fl_choice) fit in.
void apply_globals()
{
    auto set = [](const Fl_Color slot, const Role r) {
        const unsigned v = rgb(role(r));
        Fl::set_color(slot, static_cast<uchar>(v >> 16), static_cast<uchar>(v >> 8),
                      static_cast<uchar>(v));
    };
    const unsigned bg = rgb(role(Role::DialogBg));
    Fl::background(static_cast<uchar>(bg >> 16), static_cast<uchar>(bg >> 8), static_cast<uchar>(bg));
    set(FL_FOREGROUND_COLOR, Role::DialogText);
    set(FL_BACKGROUND2_COLOR, Role::InputBg);
    set(FL_SELECTION_COLOR, Role::ListSelBg);
    set(FL_INACTIVE_COLOR, Role::Disabled);
    Fl_Tooltip::color(fl(Role::TooltipBg));
    Fl_Tooltip::textcolor(fl(Role::TooltipText));
    Fl_Tooltip::margin_width(6);
    Fl_Tooltip::margin_height(3);
    fl_message_icon()->box(FL_FLAT_BOX);
    fl_message_icon()->color(fl(Role::InputBg));
    fl_message_icon()->labelcolor(fl(Role::Hotkey));
    fl_message_icon()->labelfont(font());
}

} // namespace

void use_scheme(const Scheme &s)
{
    g_scheme = s;
    for (int i = 0; i < PALETTE_SIZE; ++i) {
        set_rgb(color_at(i), s.palette[i]);
    }
    apply_globals();
}

unsigned base_rgb(const Scheme &s, const Color c)
{
    const Scheme *b = builtin_scheme(s.base);
    return b ? b->palette[index(c)] : standard_rgb(c);
}

bool palette_overridden(const Scheme &s, const Color c)
{
    return s.palette[index(c)] != base_rgb(s, c);
}

bool init_theme(const char *scheme_id, const char *font_id, const int size, std::string *error)
{
    install_palette();
    Fl::scheme("base");   // plain FLTK boxes; the look comes from our box types
    detail::register_labeltypes();

    bool ok = true;
    if (scheme_id && !find_scheme(scheme_id)) {
        ok = false;
        if (error) {
            *error = std::string("unknown scheme '") + scheme_id + "'";
        }
    }
    else if (scheme_id) {
        g_scheme = *find_scheme(scheme_id);
    }

    // The font sets the grid and registers the box types; the default face
    // (or courier) when the one asked for cannot be used.
    if (!set_font(font_id ? font_id : font_faces().front().id, size, ok ? error : nullptr)) {
        ok = false;
        if (!set_font(font_faces().front().id)) {
            set_font("courier");
        }
    }

    use_scheme(g_scheme);   // its palette and FLTK's own colors
    return ok;
}

} // namespace FLTKRetro
