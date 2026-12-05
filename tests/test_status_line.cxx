// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Status_Line: the info text gives way to a message that does not fit, and
// ellipsize() shortens text to a width. The line is drawn on an image surface
// and the images compared.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/FLTKRetro_Status_Line.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_draw.H>

#include <memory>
#include <string>
#include <vector>

namespace {
constexpr int W = 480, H = 16;

// The pixels of @p line, drawn at W x H.
std::vector<unsigned char> render(FLTKRetro::Status_Line &line)
{
    Fl_Image_Surface surface(W, H);
    surface.draw(&line);
    std::unique_ptr<Fl_RGB_Image> img(surface.image());
    const int depth = img->d();
    std::vector<unsigned char> pixels;
    for (int y = 0; y < H; ++y) {
        const unsigned char *row = reinterpret_cast<const unsigned char *>(img->data()[0]) + y * W * depth;
        pixels.insert(pixels.end(), row, row + W * depth);
    }
    return pixels;
}
} // namespace

RETRO_TEST(status_line, message_has_priority)
{
    FLTKRetro::init_theme();
    const std::string long_message(120, 'm');

    FLTKRetro::Status_Line with_info(0, 0, W, H), without_info(0, 0, W, H);
    for (FLTKRetro::Status_Line *s : {&with_info, &without_info}) {
        s->add("~F1~ Help");
        s->message(long_message, 0);
    }
    with_info.info("Turbo");

    // The message does not fit before the info text: the info text is left out.
    CHECK(render(with_info) == render(without_info));

    // A short message leaves room: the info text is drawn.
    with_info.message("saved", 0);
    without_info.message("saved", 0);
    CHECK(render(with_info) != render(without_info));

    // Without a message the info text is always drawn.
    with_info.message("", 0);
    without_info.message("", 0);
    CHECK(render(with_info) != render(without_info));
}

RETRO_TEST(status_line, ellipsize)
{
    FLTKRetro::init_theme();
    const int dots = FLTKRetro::text_width("...");
    auto width = [](const std::string &s) { return FLTKRetro::text_width(s.c_str()); };

    // Text that fits is not changed.
    CHECK_EQ(FLTKRetro::ellipsize("short", width("short")), std::string("short"));
    CHECK_EQ(FLTKRetro::ellipsize("", 0), std::string());

    // Longer text is cut to fit, ending in dots.
    const std::string text = "A long message that does not fit";
    const int room = width("A long mess") + dots;
    const std::string cut = FLTKRetro::ellipsize(text, room);
    CHECK(cut.size() > 3 && cut.substr(cut.size() - 3) == "...");
    CHECK(width(cut) <= room);
    CHECK(text.rfind(cut.substr(0, cut.size() - 3), 0) == 0);
    // One more character would not have fit.
    CHECK(width(text.substr(0, cut.size() - 2) + "...") > room);

    // Not even the dots fit: nothing; just the dots fit: only the dots.
    CHECK(FLTKRetro::ellipsize(text, dots - 1).empty());
    CHECK_EQ(FLTKRetro::ellipsize(text, dots), std::string("..."));

    // A multi-byte character (U+2502, three bytes) is kept whole or dropped.
    const std::string bar = "\xE2\x94\x82 \xE2\x94\x82 \xE2\x94\x82 tail";
    for (int w = 0; w <= width(bar); ++w) {
        const std::string s = FLTKRetro::ellipsize(bar, w);
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (const auto c = static_cast<unsigned char>(s[i]); c >= 0xC0) {   // a lead byte: both continuation bytes follow
                CHECK(i + 2 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80
                      && (static_cast<unsigned char>(s[i + 2]) & 0xC0) == 0x80);
            }
        }
    }

    // '&' is an ordinary character here: it takes room like any other.
    CHECK_EQ(FLTKRetro::ellipsize("a&b", width("aaa")), std::string("a&b"));
    CHECK(FLTKRetro::ellipsize("a&b", width("aa")).empty());
}
