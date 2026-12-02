// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/fltkr_theme_file.H>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <charconv>

namespace FLTKRetro {
namespace {

namespace fs = std::filesystem;

constexpr auto EXTENSION = ".theme";

std::string trimmed(const std::string &s)
{
    const size_t a = s.find_first_not_of(" \t\r");
    if (a == std::string::npos) {
        return "";
    }
    return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
}

// "LightGray", "light gray", "light_gray" or "7".
bool parse_color(const std::string &text, Color *out)
{
    if (!text.empty() && text.size() <= 2 && text.find_first_not_of("0123456789") == std::string::npos) {
        int i = 0;
        if (const auto [ptr_, ec_] = std::from_chars(text.data(), text.data() + text.size(), i);
            ec_ != std::errc{} || ptr_ != text.data() + text.size() || i >= PALETTE_SIZE) {
            return false;
        }
        *out = color_at(i);
        return true;
    }

    std::string name;
    for (const char c : text) {
        if (c != ' ' && c != '_') {
            name += c;
        }
    }

    return color_from_name(name.c_str(), out);
}

std::string lower(const std::string &s)
{
    std::string out;
    for (const char c : s) {
        out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

bool read_file(const std::string &path, std::string &text)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    text = ss.str();
    return true;
}

} // namespace

bool parse_theme(const std::string &text, const std::string &id, Scheme &out, std::vector<std::string> *problems)
{
    struct Line {
        int number;
        std::string key, value;
    };

    std::vector<Line> lines, palette_lines;
    std::string name, description, base = "classic";
    int base_line = 0;
    bool ok = true;
    auto problem = [&](const int line, const std::string &what) {
        ok = false;
        if (problems) {
            problems->push_back("line " + std::to_string(line) + ": " + what);
        }
    };

    std::istringstream in(text);
    std::string raw;
    for (int number = 1; std::getline(in, raw); ++number) {
        const std::string line = trimmed(raw);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }

        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            problem(number, "expected \"role = color\"");
            continue;
        }

        const std::string value = trimmed(line.substr(eq + 1));
        if (const std::string key = trimmed(line.substr(0, eq)); key == "name") {
            name = value;
        }
        else if (key == "description") {
            description = value;
        }
        else if (key == "base") {
            base = value;
            base_line = number;
        }
        else if (lower(key).rfind("palette.", 0) == 0) {
            palette_lines.push_back({.number = number, .key = key.substr(8), .value = value});
        }
        else {
            lines.push_back({.number = number, .key = key, .value = value});
        }
    }

    const Scheme *from = builtin_scheme(base);
    if (!from) {
        problem(base_line, "unknown base '" + base + "' (" + builtin_ids() + "); using classic");
        from = builtin_scheme("classic");
    }

    out = *from;
    out.id = id;
    out.name = name.empty() ? id : name;
    out.description = description;
    out.base = from->id;

    for (const auto &[number_, key_, value_] : palette_lines) {
        Color c;
        unsigned v;
        if (!parse_color(key_, &c)) {
            problem(number_, "unknown palette color '" + key_ + "' (Black ... White or 0..15)");
        }
        else if (!parse_rgb(value_, &v)) {
            problem(number_, "'" + value_ + "' is not an RGB value (#RRGGBB)");
        }
        else {
            out.palette[index(c)] = v;
        }
    }

    for (const auto &[number_, key_, value_] : lines) {
        Role r;
        Color c;
        if (!role_from_key(key_, &r)) {
            problem(number_, "unknown role '" + key_ + "' (ignored)");
        }
        else if (!parse_color(value_, &c)) {
            problem(number_, "'" + value_ + "' is not a palette color (Black ... White or 0..15)");
        }
        else {
            out.roles[static_cast<int>(r)] = c;
        }
    }
    return ok;
}

std::string theme_text(const Scheme &s)
{
    size_t width = std::string("description").size();
    for (int i = 0; i < ROLE_COUNT; ++i) {
        width = std::max(width, role_key(static_cast<Role>(i)).size());
    }

    auto line = [width](const std::string &key, const std::string &value) {
        return key + std::string(width - key.size(), ' ') + " = " + value + "\n";
    };

    std::string t = "# FLTKRetro theme: one \"role = color\" line per role. A color is a\n"
                    "# palette name (Black Blue Green Cyan Red Magenta Brown LightGray DarkGray\n"
                    "# LightBlue LightGreen LightCyan LightRed LightMagenta Yellow White) or its\n"
                    "# index 0..15. Roles and palette colors left out come from the base\n"
                    "# theme (" + builtin_ids() + "). \"palette.Blue = #3050A0\"\n"
                    "# gives a palette color another RGB value. Lines starting with # or ;\n"
                    "# are comments.\n\n";
    t += line("name", s.name);
    t += line("description", s.description);
    t += line("base", s.base.empty() ? "classic" : s.base);
    bool header = false;

    for (int i = 0; i < PALETTE_SIZE; ++i) {
        const Color c = color_at(i);
        if (!palette_overridden(s, c) && s.palette[i] == standard_rgb(c)) {
            continue;
        }
        if (!header) {
            t += "\n# Palette: the colors that are not the standard ones (#RRGGBB)\n";
        }
        header = true;
        t += line(std::string("palette.") + name(c), rgb_text(s.palette[i]));
    }

    const char *group = nullptr;
    for (int i = 0; i < ROLE_COUNT; ++i) {
        const auto r = static_cast<Role>(i);
        if (role_group(r) != group) {
            group = role_group(r);
            t += std::string("\n# ") + group + "\n";
        }
        t += line(role_key(r), name(s.roles[i]));
    }

    return t;
}

bool read_theme_file(const std::string &path, Scheme &out, std::vector<std::string> *problems)
{
    const std::string file = fs::path(path).filename().string();
    std::string text;
    if (!read_file(path, text)) {
        if (problems) {
            std::string msg = file;
            msg += ": cannot read it";
            problems->push_back(std::move(msg));
        }
        return false;
    }

    std::vector<std::string> mine;
    const bool ok = parse_theme(text, fs::path(path).stem().string(), out, &mine);
    if (problems) {
        for (const std::string &p : mine) {
            std::string msg = file;
            msg += ": ";
            msg += p;
            problems->push_back(std::move(msg));
        }
    }

    return ok;
}

bool write_theme_file(const std::string &path, const Scheme &s, std::string *error)
{
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    f << theme_text(s);
    f.close();
    if (!f && error) {
        *error = "cannot write " + path;
    }
    return static_cast<bool>(f);
}

std::string theme_id(const std::string &name)
{
    std::string id;
    for (const char c : name) {
        if (const auto u = static_cast<unsigned char>(c); std::isalnum(u) || c == '_' || c == '-') {
            id += static_cast<char>(std::tolower(u));
        }
        else if (c == ' ' && !id.empty() && id.back() != '-') {
            id += '-';
        }
    }

    while (!id.empty() && id.back() == '-') {
        id.pop_back();
    }

    return id;
}

std::string theme_path(const std::string &dir, const std::string &id)
{
    return (fs::path(dir) / (id + EXTENSION)).string();
}

int install_default_themes(const std::string &dir, const bool replace)
{
    std::error_code ec;
    fs::create_directories(dir, ec);
    int written = 0;
    for (const Scheme *s : builtin_schemes()) {
        const std::string path = theme_path(dir, s->id);
        std::string old;
        const bool exists = read_file(path, old);

        if (exists && (!replace || old == theme_text(*s))) {
            continue;
        }

        if (exists) {
            fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, ec);
        }

        if (write_theme_file(path, *s)) {
            ++written;
        }
    }

    return written;
}

std::vector<Scheme> find_themes(const std::string &dir, std::vector<std::string> *problems)
{
    std::vector<Scheme> out;
    for (std::error_code ec; const fs::directory_entry &e : fs::directory_iterator(dir, ec)) {
        if (e.path().extension() != EXTENSION
            || e.path().stem().empty()
            || !e.is_regular_file(ec)) {
            continue;
        }

        Scheme s{};
        read_theme_file(e.path().string(), s, problems);   // problems or not, it is a theme
        if (!s.id.empty()) {   // (empty: it could not be read)
            out.push_back(s);
        }

    }

    std::ranges::sort(out, [](const Scheme &a, const Scheme &b) { return a.id < b.id; });
    return out;
}

int load_themes(const std::string &dir, std::vector<std::string> *problems)
{
    const std::vector<Scheme> themes = find_themes(dir, problems);
    set_schemes(themes);
    return static_cast<int>(themes.size());
}

} // namespace FLTKRetro
