// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// Font files are added to the system font library for this process only, then
// FLTK opens them by family name like any installed font.

#include <FLTKRetro/fltkr_fonts.H>

#include <FLTKRetro/fltkr_metrics.H>
#include "common.h"

#include <FL/Fl.H>
#include <FL/Fl_Tooltip.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <map>
#include <set>
#include <string_view>
#include <system_error>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#endif
#if !defined(_WIN32) && defined(RETRO_HAVE_FONTCONFIG)
#include <fontconfig/fontconfig.h>
#endif
#if !defined(_WIN32) && defined(RETRO_HAVE_FONTCONFIG) && defined(FLTK_USE_CAIRO) && FLTK_USE_CAIRO
#include <pango/pangocairo.h>
#include <pango/pangofc-fontmap.h>
#define RETRO_HAVE_PANGO 1
#endif

namespace FLTKRetro {

namespace {
namespace fs = std::filesystem;

std::string g_vendor;
std::vector<std::string> g_extra_dirs;   // add_font_dir()

// Directory of the running program, or empty if it cannot be found.
fs::path exe_dir()
{
#if defined(_WIN32)
    std::wstring buf(MAX_PATH, L'\0');
    for (;;) {
        const DWORD n = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
        if (n == 0) {
            return {};
        }
        if (n < buf.size()) {
            buf.resize(n);
            break;
        }
        buf.resize(buf.size() * 2);
    }
    return fs::path(buf).parent_path();
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string buf(size, '\0');
    if (size == 0 || _NSGetExecutablePath(buf.data(), &size) != 0) {
        return {};
    }
    buf.resize(std::char_traits<char>::length(buf.c_str()));
    std::error_code ec;
    const fs::path exe = fs::weakly_canonical(buf, ec);
    return ec ? fs::path() : exe.parent_path();
#elif defined(__linux__)
    std::error_code ec;
    const fs::path exe = fs::read_symlink("/proc/self/exe", ec);
    return ec ? fs::path() : exe.parent_path();
#else
    return {};
#endif
}

void add_dir(std::vector<std::string> &dirs, const fs::path &dir)
{
    if (const std::string s = dir.lexically_normal().string();
        !s.empty() && std::ranges::find(dirs, s) == dirs.end()) {
        dirs.push_back(s);
    }
}

// Font numbers: the current face is THEME_FONT, and THEME_FONT + FL_BOLD,
// + FL_ITALIC and + FL_BOLD_ITALIC (the interface face has no other styles,
// but widgets such as Fl_Help_View add them to a font number); every face also has its own
// number after it (for widgets and previews), in font_faces() order.
constexpr Fl_Font THEME_FONT = FL_FREE_FONT;

// The list never reallocates (references into it stay valid), so it holds at
// most this many faces.
constexpr std::size_t MAX_FACES = 32;

// The strings of the faces added with add_font(); a deque keeps them in place.
struct Owned_Face {
    std::string id, name, family, file;
};
std::deque<Owned_Face> g_owned;

const Font_Face *g_face = nullptr;
Fl_Fontsize g_size = 16;

#if !defined(_WIN32) && defined(RETRO_HAVE_FONTCONFIG)
std::string xml_escape(const std::string &text)
{
    std::string out;
    for (const char c : text) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        default: out += c;
        }
    }
    return out;
}
#endif

// Add a font file for this process. True when the system took it. A non-empty
// family replaces the file's own family name (fontconfig only).
bool register_file(const std::string &path, const std::string &family = "")
{
#if defined(_WIN32)
    (void)family;
    return AddFontResourceExA(path.c_str(), FR_PRIVATE, nullptr) > 0;
#elif defined(RETRO_HAVE_FONTCONFIG)
    FcConfig *config = FcConfigGetCurrent();
    if (!family.empty()) {
        // A scan rule, read before the file is scanned, renames its family.
        const std::string rule =
            "<?xml version=\"1.0\"?><!DOCTYPE fontconfig SYSTEM \"fonts.dtd\"><fontconfig>"
            "<match target=\"scan\"><test name=\"file\"><string>" + xml_escape(path) +
            "</string></test><edit name=\"family\" mode=\"assign_replace\"><string>" + xml_escape(family) +
            "</string></edit></match></fontconfig>";
        if (!FcConfigParseAndLoadFromMemory(config, reinterpret_cast<const FcChar8 *>(rule.c_str()), FcFalse)) {
            return false;
        }
    }
    if (FcConfigAppFontAddFile(config, reinterpret_cast<const FcChar8 *>(path.c_str())) != FcTrue) {
        return false;
    }
#if defined(RETRO_HAVE_PANGO)
    // FLTK draws with Pango there, which lists the fonts once: have it read the configuration again.
    pango_fc_font_map_config_changed(PANGO_FC_FONT_MAP(pango_cairo_font_map_get_default()));
#endif
    return true;
#elif defined(__APPLE__)
    (void)family;   // CoreText cannot rename a font: the file's own family name applies
    const CFURLRef url = CFURLCreateFromFileSystemRepresentation(
        kCFAllocatorDefault, reinterpret_cast<const UInt8 *>(path.c_str()), static_cast<CFIndex>(path.size()), false);
    if (!url) {
        return false;
    }
    CFErrorRef err = nullptr;
    bool ok = CTFontManagerRegisterFontsForURL(url, kCTFontManagerScopeProcess, &err);
    if (!ok && err && CFErrorGetCode(err) == kCTFontManagerErrorAlreadyRegistered) {
        ok = true;
    }
    if (err) {
        CFRelease(err);
    }
    CFRelease(url);
    return ok;
#else
    (void)path;
    (void)family;
    return false;   // no way to add a font file: use an installed copy, or courier
#endif
}

// Find and register a face's file once. True if the face can be used.
bool load(const Font_Face &f, std::string *error)
{
    static std::set<std::string> loaded;
    if (!*f.file || loaded.contains(f.id)) {
        return true;
    }
    std::error_code ec;
    bool found = false;
    for (const std::string &dir : font_dirs()) {
        if (const fs::path p = fs::path(dir) / f.file; fs::is_regular_file(p, ec)) {
            found = true;
            if (register_file(p.string())) {
                loaded.insert(f.id);
                return true;
            }
        }
    }
    if (error) {
        if (found) {
            *error = std::string("cannot register ") + f.file + " with the system font library";
        }
        else {
            *error = std::string("cannot find ") + f.file + " (set RETRO_FONT_DIR to the fonts directory)";
        }
    }
    return false;
}

// On Xft and GDI, FLTK font names start with a style letter; ' ' is regular.
// CoreText takes the font name itself. The string must live as long as FLTK
// uses it.
const char *fltk_name(const Font_Face &f)
{
    static std::map<std::string, std::string> names;
    std::string &n = names[f.id];
    if (n.empty()) {
#if defined(__APPLE__)
        n = f.family;
#else
        n = std::string(" ") + f.family;
#endif
    }
    return n.c_str();
}

} // namespace

namespace detail {

void set_asset_vendor(const std::string &vendor) { g_vendor = vendor; }

} // namespace detail

namespace {

std::vector<Font_Face> &faces()
{
    static std::vector<Font_Face> list = [] {
        std::vector<Font_Face> v = {
            {.id = "vga8x16", .name = "IBM VGA 8x16", .family = "PxPlus IBM VGA 8x16", .file = "PxPlus_IBM_VGA_8x16.ttf", .size = 16, .sharp_only = true},
            {.id = "vga9x16", .name = "IBM VGA 9x16", .family = "PxPlus IBM VGA 9x16", .file = "PxPlus_IBM_VGA_9x16.ttf", .size = 16, .sharp_only = true},
            {.id = "vga8x14", .name = "IBM VGA 8x14", .family = "PxPlus IBM VGA 8x14", .file = "PxPlus_IBM_VGA_8x14.ttf", .size = 16, .sharp_only = true},
            {.id = "vga9x14", .name = "IBM VGA 9x14", .family = "PxPlus IBM VGA 9x14", .file = "PxPlus_IBM_VGA_9x14.ttf", .size = 16, .sharp_only = true},
            {.id = "vga9x8", .name = "IBM VGA 9x8", .family = "PxPlus IBM VGA 9x8", .file = "PxPlus_IBM_VGA_9x8.ttf", .size = 8, .sharp_only = true},
            {.id = "courier", .name = "Courier (FLTK)", .family = "", .file = "", .size = 14},
        };
        v.reserve(MAX_FACES);
        return v;
    }();
    return list;
}

} // namespace

const std::vector<Font_Face> &font_faces() { return faces(); }

const Font_Face *find_font(const std::string &id)
{
    for (const Font_Face &f : font_faces()) {
        if (id == f.id) {
            return &f;
        }
    }
    return nullptr;
}

bool sharp_sizes_only(const Font_Face &f) { return f.sharp_only; }

bool font_size_ok(const Font_Face &f, const int size)
{
    if (size < FONT_SIZE_MIN || size > FONT_SIZE_MAX) {
        return false;
    }
    return !sharp_sizes_only(f) || size % f.size == 0;
}

std::vector<int> font_sizes(const Font_Face &f)
{
    std::vector<int> sizes;
    for (int s = FONT_SIZE_MIN; s <= FONT_SIZE_MAX; ++s) {
        if (font_size_ok(f, s)) {
            sizes.push_back(s);
        }
    }
    return sizes;
}

std::string font_sizes_text(const Font_Face &f)
{
    if (!sharp_sizes_only(f)) {
        return std::to_string(FONT_SIZE_MIN) + ".." + std::to_string(FONT_SIZE_MAX);
    }
    std::string text;
    for (const int s : font_sizes(f)) {
        text += (text.empty() ? "" : ", ") + std::to_string(s);
    }
    return text;
}

std::vector<std::string> font_dirs()
{
    std::vector<std::string> dirs;
    if (const char *env = std::getenv("RETRO_FONT_DIR"); env && *env) {
        add_dir(dirs, env);
    }
    if (const fs::path exe = exe_dir(); !exe.empty()) {
        add_dir(dirs, exe / "fonts");
        if (!g_vendor.empty() && g_vendor.find_first_of("/\\") == std::string::npos) {
            add_dir(dirs, exe / ".." / "share" / g_vendor / "fonts");
        }
    }
#ifdef RETRO_SOURCE_FONT_DIR
    add_dir(dirs, RETRO_SOURCE_FONT_DIR);
#endif
    for (const std::string &d : g_extra_dirs) {
        add_dir(dirs, d);
    }
    return dirs;
}

void add_font_dir(const std::string &dir)
{
    if (!dir.empty()) {
        g_extra_dirs.push_back(dir);
    }
}

bool add_font_file(const std::string &file, const std::string &family, std::string *error)
{
    std::error_code ec;
    std::string path;
    if (fs::path(file).is_absolute()) {
        path = file;
    }
    else if (!file.empty()) {
        for (const std::string &dir : font_dirs()) {
            if (const fs::path p = fs::path(dir) / file; fs::is_regular_file(p, ec)) {
                path = p.string();
                break;
            }
        }
    }
    if (path.empty() || !fs::is_regular_file(path, ec)) {
        if (error) {
            *error = "cannot find font file '" + file + "'";
        }
        return false;
    }
    if (!register_file(path, family)) {
        if (error) {
            *error = "cannot load " + path;
        }
        return false;
    }
    return true;
}


namespace {

bool fail(std::string *error, const std::string &reason)
{
    if (error) {
        *error = reason;
    }
    return false;
}

bool plain_name(const std::string &s)
{
    return !s.empty() && s.find_first_of("/\\") == std::string::npos && s != "." && s != "..";
}

} // namespace

bool add_font(const Font_Face &face, std::string *error)
{
    const std::string id = face.id ? face.id : "";
    const std::string family = face.family ? face.family : "";
    const std::string file = face.file ? face.file : "";
    const std::string name = face.name && *face.name ? face.name : id;

    if (id.empty() || id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") != std::string::npos) {
        return fail(error, "font id '" + id + "' must be letters, digits, '-' and '_'");
    }
    if (find_font(id)) {
        return fail(error, "font '" + id + "' is already registered");
    }
    if (family.empty()) {
        return fail(error, "font '" + id + "' has no family name");
    }
    if (!plain_name(file)) {
        return fail(error, "font '" + id + "': the file must be a file name in a font directory (got '" + file + "')");
    }
    if (face.size < FONT_SIZE_MIN || face.size > FONT_SIZE_MAX) {
        return fail(error, "font '" + id + "': size " + std::to_string(face.size) + " is out of range " +
                               std::to_string(FONT_SIZE_MIN) + ".." + std::to_string(FONT_SIZE_MAX));
    }
    if (faces().size() >= MAX_FACES) {
        return fail(error, "too many fonts (at most " + std::to_string(MAX_FACES) + ")");
    }

    g_owned.push_back({.id = id, .name = name, .family = family, .file = file});
    const auto &[id_, name_, family_, file_] = g_owned.back();
    const Font_Face added = {
        .id = id_.c_str(),
        .name = name_.c_str(),
        .family = family_.c_str(),
        .file = file_.c_str(),
        .size = face.size,
        .sharp_only = face.sharp_only
    };

    if (!load(added, error)) {
        g_owned.pop_back();
        return false;
    }

    faces().push_back(added);
    return true;
}

Fl_Font load_font(const std::string &id, std::string *error)
{
    const Font_Face *f = find_font(id);
    if (!f) {
        if (error) {
            *error = "unknown font '" + id + "'";
        }
        return -1;
    }
    if (!load(*f, error)) {
        return -1;
    }
    const Fl_Font n = THEME_FONT + 4 + static_cast<Fl_Font>(f - font_faces().data());
    if (*f->file) {
        Fl::set_font(n, fltk_name(*f));
    }
    else {
        Fl::set_font(n, FL_COURIER);
    }
    return n;
}

bool set_font(const std::string &id, int size, std::string *error)
{
    const Font_Face *f = find_font(id);
    if (!f) {
        if (error) {
            *error = "unknown font '" + id + "'";
        }
        return false;
    }
    if (size == 0) {
        size = f->size;
    }
    if (!font_size_ok(*f, size)) {
        if (error) {
            *error = std::string(f->name) + " sizes are " + font_sizes_text(*f) + " (got " +
                     std::to_string(size) + ")";
        }
        return false;
    }
    const Fl_Font n = load_font(id, error);
    if (n < 0) {
        return false;
    }
    // FLTK's default font (dialogs we did not build, tooltips) is the theme font too,
    // in all four styles.
    for (Fl_Font style = 0; style < 4; ++style) {
        Fl::set_font(THEME_FONT + style, n);
        Fl::set_font(FL_HELVETICA + style, n);
    }
    g_face = f;
    g_size = size;
    FL_NORMAL_SIZE = size;

    // The character cell sets the grid.
    fl_font(THEME_FONT, size);
    const int cell_w = static_cast<int>(std::lround(fl_width("M")));
    metrics::set_grid(metrics::make_grid(cell_w, fl_height()));

    Fl::scrollbar_size(metrics::scrollbar());
    Fl::menu_linespacing(metrics::row_h() - metrics::char_h() + 2);
    fl_message_font(THEME_FONT, size);
    Fl_Tooltip::font(THEME_FONT);
    Fl_Tooltip::size(size);
    detail::register_boxtypes();   // the button shadow follows the cell
    return true;
}

const Font_Face &font_face() { return g_face ? *g_face : font_faces().front(); }
Fl_Font font()
{
    // Until set_font() succeeds the theme slot is empty, and measuring text
    // with it would crash: borrow FLTK's Courier meanwhile.
    if (!g_face) {
        for (Fl_Font style = 0; style < 4; ++style) {
            Fl::set_font(THEME_FONT + style, FL_COURIER);
        }
    }
    return THEME_FONT;
}
Fl_Fontsize font_size() { return g_size; }

} // namespace FLTKRetro
