// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// font_dirs() looks in $RETRO_FONT_DIR, then next to the program, then in
// share/<vendor>/fonts for the application's vendor. add_font() registers a
// face from one of those directories; a widget can use any face with
// load_font(). Most tests only look the faces up and measure or draw them
// offscreen; choose_font_cancel shows the font dialog and closes it by itself.

#include "retro_test.h"

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl_Box.H>
#include <FL/Fl_Help_View.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_draw.H>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <memory>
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
        FLTKRetro::Application app({
            .name = "tool",
            .title = "Tool",
            .version = "1.0",
            .about = "test",
            .vendor = "Acme"
        });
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

namespace {

// A copy of a bundled font file under another name, in a new directory that
// RETRO_FONT_DIR points at; empty if no font directory has the file.
std::string copy_bundled_font(const std::string &dir, const std::string &to)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    for (const std::string &d : font_dirs()) {
        if (const fs::path from = fs::path(d) / "PxPlus_IBM_VGA_8x16.ttf";
            fs::is_regular_file(from, ec)) {
            fs::copy_file(from, fs::path(dir) / to, ec);
            return ec ? "" : (fs::path(dir) / to).string();
        }
    }
    return "";
}

} // namespace

RETRO_TEST(fonts, add_font)
{
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-addfont");
    REQUIRE(!copy_bundled_font(dir, "Mine.ttf").empty());
    setenv("RETRO_FONT_DIR", dir.c_str(), 1);

    using FLTKRetro::Font_Face;
    const std::size_t before = FLTKRetro::font_faces().size();
    const Font_Face *first = &FLTKRetro::font_faces().front();
    FLTKRetro::Args args({.name = "tool", .title = "Tool", .version = "1.0", .about = "test"});   // made before the face is added

    // Refused: nothing is registered, and the reason is given.
    constexpr Font_Face good = {.id = "mine", .name = "Mine", .family = "PxPlus IBM VGA 8x16", .file = "Mine.ttf", .size = 14};
    auto refused = [&](const Font_Face &f) {
        std::string error;
        CHECK(!FLTKRetro::add_font(f, &error));
        CHECK(!error.empty());
        CHECK(FLTKRetro::font_faces().size() == before);
    };
    Font_Face f = good;
    f.id = "";
    refused(f);
    f.id = "has space";
    refused(f);
    f.id = "vga8x16";   // taken
    refused(f);
    f = good;
    f.family = "";
    refused(f);
    f.file = "../Mine.ttf";
    f.family = good.family;
    refused(f);
    f.file = "";
    refused(f);
    f = good;
    f.size = 5;
    refused(f);
    f.size = 65;
    refused(f);
    f = good;
    f.file = "Missing.ttf";   // no such file: false, not a crash
    refused(f);
    {
        // Not found anywhere: the reason points at RETRO_FONT_DIR.
        std::string error;
        CHECK(!FLTKRetro::add_font(f, &error));
        CHECK(error.find("cannot find Missing.ttf") != std::string::npos);
        CHECK(error.find("RETRO_FONT_DIR") != std::string::npos);
    }
    CHECK(FLTKRetro::find_font("mine") == nullptr);
    CHECK(FLTKRetro::add_font(good, nullptr) == true);   // an error pointer is optional
    CHECK(FLTKRetro::font_faces().size() == before + 1);
    {
        std::string error;
        CHECK(!FLTKRetro::add_font(good, &error));   // already registered
        CHECK(error.find("already") != std::string::npos);
    }

    // Registered: found by id, last in the list, references into it still valid.
    const Font_Face *mine = FLTKRetro::find_font("mine");
    REQUIRE(mine != nullptr);
    CHECK(mine == &FLTKRetro::font_faces().back());
    CHECK(first == &FLTKRetro::font_faces().front());
    CHECK_EQ(std::string(mine->name), std::string("Mine"));
    CHECK_EQ(mine->size, 14);

    // An outline face takes any size in range (the bundled bitmap ones only multiples).
    CHECK(!FLTKRetro::sharp_sizes_only(*mine));
    CHECK(FLTKRetro::font_size_ok(*mine, 14) && FLTKRetro::font_size_ok(*mine, 11) && FLTKRetro::font_size_ok(*mine, 6)
          && FLTKRetro::font_size_ok(*mine, 64));
    CHECK(!FLTKRetro::font_size_ok(*mine, 5) && !FLTKRetro::font_size_ok(*mine, 65));
    CHECK_EQ(FLTKRetro::font_sizes_text(*mine), std::string("6..64"));
    CHECK(FLTKRetro::sharp_sizes_only(*FLTKRetro::find_font("vga8x16")));

    // The name defaults to the id, and a face added after the Args can be named on the command line.
    Font_Face nameless = good;
    nameless.id = "nameless";
    nameless.name = "";
    CHECK(FLTKRetro::add_font(nameless));
    CHECK_EQ(std::string(FLTKRetro::find_font("nameless")->name), std::string("nameless"));
    char prog[] = "tool", opt[] = "--font", value[] = "mine";
    char *argv[] = {prog, opt, value, nullptr};
    CHECK_EQ(args.parse(3, argv), -1);
    CHECK_EQ(args.font, std::string("mine"));

    // It can be the interface font; its size is not restricted.
    std::string error;
    CHECK(FLTKRetro::set_font("mine", 11, &error));
    CHECK_EQ(std::string(FLTKRetro::font_face().id), std::string("mine"));
    CHECK_EQ(FLTKRetro::font_size(), 11);
    CHECK(!FLTKRetro::set_font("mine", 70, &error));
    CHECK_EQ(FLTKRetro::font_size(), 11);   // a refused size changes nothing
    CHECK(FLTKRetro::set_font("vga8x16"));

    unsetenv("RETRO_FONT_DIR");
    retro_test::remove_at_exit(dir);   // fontconfig keeps the face
}

RETRO_TEST(fonts, other_face)
{
    // A widget can use a face from the list without making it the interface font.
    REQUIRE(FLTKRetro::set_font("vga8x16", 16));
    const std::string iface = FLTKRetro::font_face().id;
    const int iface_size = FLTKRetro::font_size();
    const Fl_Font iface_font = FLTKRetro::font();

    const FLTKRetro::Font_Face *face = FLTKRetro::find_font("vga9x8");
    REQUIRE(face != nullptr);
    CHECK_EQ(face->size, 8);
    CHECK(FLTKRetro::font_size_ok(*face, face->size));

    std::string error;
    CHECK_EQ(FLTKRetro::load_font("no-such-face", &error), static_cast<Fl_Font>(-1));
    CHECK(!error.empty());

    const Fl_Font n = FLTKRetro::load_font("vga9x8", &error);
    CHECK(n >= 0);
    CHECK(n != iface_font);

    // The interface font is unchanged.
    CHECK_EQ(std::string(FLTKRetro::font_face().id), iface);
    CHECK_EQ(FLTKRetro::font_size(), iface_size);
    CHECK_EQ(FLTKRetro::font(), iface_font);

    // An unshown widget takes the face and its size.
    Fl_Box box(0, 0, 80, 16, "v0");
    box.labelfont(n);
    box.labelsize(face->size);
    CHECK_EQ(box.labelfont(), n);
    CHECK_EQ(box.labelsize(), face->size);

    // Measuring uses the loaded face: vga9x8 at 8 is shorter than vga8x16 at 16.
    fl_font(n, face->size);
    const int small_h = fl_height();
    const int small_w = static_cast<int>(std::lround(fl_width("M")));
    fl_font(iface_font, iface_size);
    const int iface_h = fl_height();
    CHECK(small_h < iface_h);
    CHECK(small_w > 0 && small_h > 0);

    // Offscreen: the same label in the two faces is not the same picture.
    auto render = [](const Fl_Font font, const int size) {
        constexpr int W = 80, H = 20;
        Fl_Box b(0, 0, W, H, "v0");
        b.box(FL_FLAT_BOX);
        b.color(FL_BLACK);
        b.labelcolor(FL_WHITE);
        b.labelfont(font);
        b.labelsize(size);
        b.align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT);
        Fl_Image_Surface surface(W, H);
        surface.draw(&b);
        const std::unique_ptr<Fl_RGB_Image> img(surface.image());
        const int depth = img->d();
        return std::vector<unsigned char>(
            reinterpret_cast<const unsigned char *>(img->data()[0]),
            reinterpret_cast<const unsigned char *>(img->data()[0]) + W * H * depth);
    };
    CHECK(render(n, face->size) != render(iface_font, iface_size));
}

namespace {

// A label drawn offscreen in one font, as pixels.
std::vector<unsigned char> render_label(const Fl_Font font, const int size)
{
    constexpr int W = 80, H = 20;
    Fl_Box b(0, 0, W, H, "Ag0");
    b.box(FL_FLAT_BOX);
    b.color(FL_BLACK);
    b.labelcolor(FL_WHITE);
    b.labelfont(font);
    b.labelsize(size);
    b.align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT);
    Fl_Image_Surface surface(W, H);
    surface.draw(&b);
    const std::unique_ptr<Fl_RGB_Image> img(surface.image());
    const auto *data = reinterpret_cast<const unsigned char *>(img->data()[0]);
    return std::vector<unsigned char>(data, data + W * H * img->d());
}

} // namespace

RETRO_TEST(fonts, add_font_file)
{
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-fontfile");
    const std::string copy = copy_bundled_font(dir, "Other.ttf");
    REQUIRE(!copy.empty());
    const std::size_t faces = FLTKRetro::font_faces().size();

    // Not found: false and a reason, for a relative and an absolute name.
    std::string error;
    CHECK(!FLTKRetro::add_font_file("Other.ttf", "", &error));
    CHECK(!error.empty());
    CHECK(!FLTKRetro::add_font_file(dir + "/Missing.ttf", "", nullptr));

    // A directory added with add_font_dir() is searched last.
    FLTKRetro::add_font_dir(dir);
    CHECK(FLTKRetro::font_dirs().back() == std::filesystem::path(dir).lexically_normal().string());
    CHECK(FLTKRetro::add_font_file("Other.ttf", "Retro Test Private", &error));
    CHECK(FLTKRetro::add_font_file(copy));   // absolute, own family
    CHECK(FLTKRetro::font_faces().size() == faces);   // not an interface face

#if !defined(_WIN32)
    const Fl_Font vga = FLTKRetro::load_font("vga8x16");
    REQUIRE(vga >= 0);
    constexpr Fl_Font mine = FL_FREE_FONT + 200, other = FL_FREE_FONT + 201;
#if !defined(__APPLE__)
    // The private family opens the file (the same glyphs as vga8x16); an unknown
    // family gets a fallback font.
    Fl::set_font(mine, " Retro Test Private");
    Fl::set_font(other, " Retro Test No Such Family");
#else
    // CoreText keeps the file's own family, and FLTK takes it without a style letter.
    Fl::set_font(mine, "PxPlus IBM VGA 8x16");
    Fl::set_font(other, "Retro Test No Such Family");
#endif
    CHECK(render_label(mine, 16) == render_label(vga, 16));
    CHECK(render_label(other, 16) != render_label(vga, 16));
#endif
    retro_test::remove_at_exit(dir);   // fontconfig keeps the faces
}

RETRO_TEST(fonts, interface_styles)
{
    // The interface face has no bold or italic, but widgets add FL_BOLD / FL_ITALIC
    // to their font number: those numbers are the same face, not empty slots.
    REQUIRE(FLTKRetro::set_font("vga8x16", 16));
    const Fl_Font f = FLTKRetro::font();
    const std::vector<unsigned char> plain = render_label(f, 16);
    CHECK(render_label(f + FL_BOLD, 16) == plain);
    CHECK(render_label(f + FL_ITALIC, 16) == plain);
    CHECK(render_label(f + FL_BOLD_ITALIC, 16) == plain);
    CHECK(render_label(FL_HELVETICA_BOLD_ITALIC, 16) == plain);

    // Fl_Help_View draws <b> and <i> that way (it crashed on an empty slot).
    Fl_Help_View view(0, 0, 200, 100);
    view.textfont(f);
    view.textsize(16);
    view.value("<p>plain <b>bold</b> <i>italic</i> <b><i>both</i></b></p>");
    Fl_Image_Surface surface(200, 100);
    surface.draw(&view);
    CHECK(view.size() > 0);
}

RETRO_TEST(fonts, choose_font_cancel)
{
    // The font dialog is modal; a timer cancels it, and the choice is unchanged.
    const std::string dir = retro_test::make_temp_dir("FLTKRetro-font-shown");
    setenv("XDG_CONFIG_HOME", dir.c_str(), 1);
    {
        FLTKRetro::Application app({.name = "tool", .title = "Tool", .version = "1.0", .about = "test"});
        char name[] = "tool";
        char *argv[] = {name, nullptr};
        REQUIRE_EQ(app.start(1, argv), -1);

        std::string id = FLTKRetro::font_face().id;
        int size = FLTKRetro::font_size();
        const std::string id0 = id;
        const int size0 = size;
        retro_test::cancel_modal_soon();
        CHECK(!FLTKRetro::choose_font(id, size));
        CHECK_EQ(id, id0);
        CHECK_EQ(size, size0);
        CHECK(Fl::modal() == nullptr);
    }
    std::filesystem::remove_all(dir);
}
