// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The 16 colors: values, names and lookups.

#include "retro_test.h"

#include <FLTKRetro/fltkr_palette.H>

#include <FL/Enumerations.H>

#include <string>

RETRO_TEST(palette, colors)
{
    struct Want {
        const char *name;
        unsigned rgb;
    };
    const Want want[16] = {
        {.name = "Black", .rgb = 0x000000},    {.name = "Blue", .rgb = 0x0000AA},         {.name = "Green", .rgb = 0x00AA00},      {.name = "Cyan", .rgb = 0x00AAAA},
        {.name = "Red", .rgb = 0xAA0000},      {.name = "Magenta", .rgb = 0xAA00AA},      {.name = "Brown", .rgb = 0xAA5500},      {.name = "LightGray", .rgb = 0xAAAAAA},
        {.name = "DarkGray", .rgb = 0x555555}, {.name = "LightBlue", .rgb = 0x5555FF},    {.name = "LightGreen", .rgb = 0x55FF55}, {.name = "LightCyan", .rgb = 0x55FFFF},
        {.name = "LightRed", .rgb = 0xFF5555}, {.name = "LightMagenta", .rgb = 0xFF55FF}, {.name = "Yellow", .rgb = 0xFFFF55},     {.name = "White", .rgb = 0xFFFFFF},
    };
    CHECK(FLTKRetro::PALETTE_SIZE == 16);
    for (int i = 0; i < 16; ++i) {
        const FLTKRetro::Color c = FLTKRetro::color_at(i);
        CHECK(FLTKRetro::index(c) == i);
        CHECK(FLTKRetro::rgb(c) == want[i].rgb);
        CHECK(std::string(FLTKRetro::name(c)) == want[i].name);
        CHECK(FLTKRetro::palette()[i].rgb == want[i].rgb);

        auto found = FLTKRetro::Color::Black;
        CHECK(FLTKRetro::color_from_name(want[i].name, &found) && found == c);

        // fl_rgb() packs the same value as a Fl_Color:
        // 0xRRGGBB00 (FLTK gives pure black as its own FL_BLACK).
        CHECK(static_cast<unsigned>(FLTKRetro::fl_rgb(c)) == (i == 0 ? FL_BLACK : want[i].rgb << 8));
        // fl() is the colormap slot: 16 consecutive free slots.
        CHECK(FLTKRetro::fl(c) == FLTKRetro::fl(FLTKRetro::Color::Black) + static_cast<unsigned>(i));
    }

    auto c = FLTKRetro::Color::Black;
    CHECK(FLTKRetro::color_from_name("lightcyan", &c) && c == FLTKRetro::Color::LightCyan);   // any case
    CHECK(!FLTKRetro::color_from_name("Orange", &c));
    CHECK(!FLTKRetro::color_from_name("", &c));
    CHECK(FLTKRetro::color_at(-3) == FLTKRetro::Color::Black);    // clamped
    CHECK(FLTKRetro::color_at(99) == FLTKRetro::Color::White);

    // contrast_ink: the color (black or white) with the higher WCAG contrast.
    CHECK(FLTKRetro::contrast_ink(0x000000) == FL_WHITE);
    CHECK(FLTKRetro::contrast_ink(0xFFFFFF) == FL_BLACK);
    CHECK(FLTKRetro::contrast_ink(0x0D1116) == FL_WHITE);   // Phosphor Night's near-black
    CHECK(FLTKRetro::contrast_ink(0x6CD198) == FL_BLACK);   // its button green
    CHECK(FLTKRetro::contrast_ink(0x0000AA) == FL_WHITE);   // CGA Blue
    CHECK(FLTKRetro::contrast_ink(0xFFFF55) == FL_BLACK);   // CGA Yellow
}
