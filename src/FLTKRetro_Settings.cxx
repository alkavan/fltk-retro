// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Settings.H>

#include <FLTKRetro/FLTKRetro_Application.H>
#include <FLTKRetro/FLTKRetro_Split_Tree.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/filename.H>

#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace FLTKRetro {
namespace fs = std::filesystem;
namespace {

constexpr int MAX_WINDOW = 16384;   // as --size

std::string get_string(Fl_Preferences &p, const char *key)
{
    char *v = nullptr;
    p.get(key, v, "");
    std::string s = v ? v : "";
    std::free(v);
    return s;
}

int get_int(Fl_Preferences &p, const char *key)
{
    int v = 0;
    p.get(key, v, 0);
    return v;
}

// Only the shape: a split tree whose leaves are names. The application checks
// the names when it applies the layout.
bool layout_ok(const std::string &spec)
{
    int next = 0;
    Split_Tree t;
    return t.parse(spec, [&](const std::string &) { return ++next; });
}

} // namespace

Settings::Settings(const std::string &vendor, const std::string &app)
    : vendor_(vendor), app_(app),
      prefs_(new Fl_Preferences(Fl_Preferences::USER_L, vendor.c_str(), app.c_str()))
{
}

Settings::Settings(const std::string &dir, const std::string &vendor, const std::string &app)
    : vendor_(vendor), app_(app),
      prefs_(new Fl_Preferences(dir.c_str(), vendor.c_str(), app.c_str(), Fl_Preferences::C_LOCALE))
{
}

void Settings::reset_values()
{
    scheme.clear();
    font.clear();
    font_size = 0;
    form_hotkeys = false;
    x = y = w = h = 0;
    layout.clear();
}

void Settings::load()
{
    reset_values();
    Fl_Preferences theme(*prefs_, "theme");

    if (const std::string id = get_string(theme, "scheme"); find_scheme(id)) {
        scheme = id;
    }

    if (const std::string id = get_string(theme, "font"); find_font(id)) {
        font = id;
    }

    const Font_Face &face = font.empty() ? font_faces().front() : *find_font(font);
    if (const int size = get_int(theme, "font_size");
        size >= FONT_SIZE_MIN
        && size <= FONT_SIZE_MAX
        && font_size_ok(face, size)) {
        font_size = size;
    }
    form_hotkeys = get_int(theme, "form_hotkeys") == 1;

    Fl_Preferences window(*prefs_, "window");
    const int ww = get_int(window, "w"), wh = get_int(window, "h");
    const int wy = get_int(window, "y");
    if (const int wx = get_int(window, "x");
        ww >= 1 && wh >= 1
        && ww <= MAX_WINDOW
        && wh <= MAX_WINDOW
        && std::abs(wx) <= MAX_WINDOW
        && std::abs(wy) <= MAX_WINDOW) {
        x = wx;
        y = wy;
        w = ww;
        h = wh;
    }
    if (const std::string spec = get_string(window, "layout"); layout_ok(spec)) {
        layout = spec;
    }
}

bool Settings::save() const
{
    Fl_Preferences theme(*prefs_, "theme");
    theme.set("scheme", scheme.c_str());
    theme.set("font", font.c_str());
    theme.set("font_size", font_size);
    theme.set("form_hotkeys", form_hotkeys ? 1 : 0);

    Fl_Preferences window(*prefs_, "window");
    window.set("x", x);
    window.set("y", y);
    window.set("w", w);
    window.set("h", h);
    window.set("layout", layout.c_str());

    return prefs_->flush() == 0;
}

void Settings::clear()
{
    reset_values();
    prefs_->clear();
}

void Settings::fill(Args &a) const
{
    if (!a.has("scheme") && !scheme.empty()) {
        a.scheme = scheme;
    }

    if (!a.has("font") && !font.empty()) {
        a.font = font;
    }

    if (!a.has("font-size") && font_size) {
        if (const Font_Face *face = a.font.empty() ? &font_faces().front() : find_font(a.font);
            face && font_size_ok(*face, font_size)) {
            a.font_size = font_size;
        }
    }

    if (!a.has("size") && w) {
        a.width = w;
        a.height = h;
    }

    if (!a.has("layout") && !layout.empty()) {
        a.layout = layout;
    }
}

std::string Settings::path() const
{
    char buf[FL_PATH_MAX] = "";
    prefs_->filename(buf, sizeof buf);
    return buf;
}

std::string Settings::data_path() const
{
    // The folder FLTK's get_userdata_path() names: the settings file without
    // its extension, ending in '/'. Unlike that call, this only names it.
    std::string path = this->path();
    if (path.empty()) {
        return {};
    }
    std::replace(path.begin(), path.end(), '\\', '/');

    const size_t slash = path.rfind('/');
    const size_t name = slash == std::string::npos ? 0 : slash + 1;
    const size_t dot = path.rfind('.');
    if (dot == std::string::npos || dot < name) {
        path += name == path.size() ? "data" : ".data";
    }
    else {
        path.erase(dot);
    }
    return path + '/';
}


namespace {

bool store_name_ok(const std::string &name)
{
    if (name.empty()) {
        return false;
    }
    for (const unsigned char c : name) {
        if (!std::isalnum(c) && c != '_' && c != '-') {
            return false;
        }
    }
    return true;
}

bool relative_ok(const std::string &relative)
{
    if (relative.empty()) {
        return false;
    }
    const fs::path p(relative);
    if (p.is_absolute()) {
        return false;
    }
    for (const fs::path &part : p) {
        if (part == "..") {
            return false;
        }
    }
    return true;
}

void set_error(std::string *error, const std::string &text)
{
    if (error) {
        *error = text;
    }
}

} // namespace

Store::Store(Fl_Preferences &file, std::string name)
    : name_(std::move(name)), group_(new Fl_Preferences(file, name_.c_str()))
{
}

bool Store::has(const std::string &key) const
{
    if (!group_) {
        return false;
    }
    const int n = group_->entries();
    for (int i = 0; i < n; ++i) {
        const char *e = group_->entry(i);
        if (e && key == e) {
            return true;
        }
    }
    return false;
}

std::string Store::get(const std::string &key, const std::string &fallback) const
{
    if (!group_ || !has(key)) {
        return fallback;
    }
    char *v = nullptr;
    group_->get(key.c_str(), v, fallback.c_str());
    std::string s = v ? v : fallback;
    std::free(v);
    return s;
}

int Store::get_int(const std::string &key, const int fallback) const
{
    if (!group_ || !has(key)) {
        return fallback;
    }
    int v = fallback;
    group_->get(key.c_str(), v, fallback);
    return v;
}

bool Store::get_bool(const std::string &key, const bool fallback) const
{
    return get_int(key, fallback ? 1 : 0) != 0;
}

void Store::set(const std::string &key, const std::string &value)
{
    if (group_) {
        group_->set(key.c_str(), value.c_str());
    }
}

void Store::set_int(const std::string &key, const int value)
{
    if (group_) {
        group_->set(key.c_str(), value);
    }
}

void Store::set_bool(const std::string &key, const bool value)
{
    set_int(key, value ? 1 : 0);
}

bool Store::erase(const std::string &key)
{
    if (!group_ || !has(key)) {
        return false;
    }
    group_->delete_entry(key.c_str());
    return true;
}

void Store::clear()
{
    if (group_) {
        group_->delete_all_entries();
    }
}

std::vector<std::string> Store::keys() const
{
    std::vector<std::string> out;
    if (!group_) {
        return out;
    }
    const int n = group_->entries();
    out.reserve(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
        if (const char *e = group_->entry(i)) {
            out.emplace_back(e);
        }
    }
    return out;
}

bool Store::flush()
{
    if (!group_) {
        return false;
    }
    const int rc = group_->flush();
    return rc >= 0;
}

Fl_Preferences *Settings::ensure_store()
{
    if (store_file_) {
        return store_file_.get();
    }
    const std::string dir = data_path();
    if (dir.empty()) {
        return nullptr;
    }
    store_file_.reset(
        new Fl_Preferences(dir.c_str(), vendor_.c_str(), "store", Fl_Preferences::C_LOCALE));
    return store_file_.get();
}

Store Settings::store(const std::string &name)
{
    Fl_Preferences *file = ensure_store();
    if (!file || !store_name_ok(name)) {
        return {};
    }
    return Store(*file, name);
}

std::string Settings::store_path() const
{
    const std::string dir = data_path();
    return dir.empty() ? std::string() : dir + "store.prefs";
}

bool Settings::flush_store()
{
    if (!store_file_) {
        return true;
    }
    const int rc = store_file_->flush();
    return rc >= 0;
}

std::string Settings::data_file(const std::string &relative) const
{
    if (!relative_ok(relative)) {
        return {};
    }
    const std::string dir = data_path();
    if (dir.empty()) {
        return {};
    }
    return (fs::path(dir) / relative).lexically_normal().string();
}

bool Settings::write_data(const std::string &relative, const std::string &bytes, std::string *error)
{
    const std::string dest = data_file(relative);
    if (dest.empty()) {
        set_error(error, "invalid data path");
        return false;
    }
    std::error_code ec;
    fs::create_directories(fs::path(dest).parent_path(), ec);
    if (ec) {
        set_error(error, "cannot create the folder for " + dest);
        return false;
    }
    const fs::path tmp = dest + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << bytes;
        out.close();
        if (!out) {
            fs::remove(tmp, ec);
            set_error(error, "cannot write " + tmp.string());
            return false;
        }
    }
    fs::rename(tmp, dest, ec);
    if (ec) {
        fs::remove(tmp, ec);
        set_error(error, "cannot replace " + dest);
        return false;
    }
    return true;
}

bool Settings::read_data(const std::string &relative, std::string &out, std::string *error) const
{
    const std::string path = data_file(relative);
    if (path.empty()) {
        set_error(error, "invalid data path");
        return false;
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        set_error(error, "cannot read " + path);
        return false;
    }
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (!in && !in.eof()) {
        set_error(error, "cannot read " + path);
        return false;
    }
    out = std::move(text);
    return true;
}

bool Settings::remove_data(const std::string &relative, std::string *error)
{
    const std::string path = data_file(relative);
    if (path.empty()) {
        set_error(error, "invalid data path");
        return false;
    }
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        return true;
    }
    if (!fs::remove(path, ec) || ec) {
        set_error(error, "cannot remove " + path);
        return false;
    }
    return true;
}

} // namespace FLTKRetro
