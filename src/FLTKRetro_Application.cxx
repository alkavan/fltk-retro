// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Application.H>

#include <FLTKRetro/fltkr_args.H>
#include <FLTKRetro/FLTKRetro_Main_Window.H>
#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/fltkr_theme_file.H>
#include <FLTKRetro/fltkr_fonts.H>
#include "common.h"

#include <FL/Fl.H>

#include <cstdio>
#include <cstdlib>

namespace FLTKRetro {
    bool parse_size(const std::string &text, int *w, int *h) {
        const size_t x = text.find_first_of("xX");
        if (x == std::string::npos || x == 0 || x + 1 >= text.size()) {
            return false;
        }
        for (size_t i = 0; i < text.size(); ++i) {
            if (i != x && (text[i] < '0' || text[i] > '9')) {
                return false;
            }
        }
        const long pw = std::strtol(text.substr(0, x).c_str(), nullptr, 10);
        const long ph = std::strtol(text.substr(x + 1).c_str(), nullptr, 10);
        if (pw < 1 || ph < 1 || pw > 16384 || ph > 16384) {
            return false;
        }
        *w = static_cast<int>(pw);
        *h = static_cast<int>(ph);
        return true;
    }

    bool parse_font_size(const std::string &text, int *size) {
        if (text.empty() || text.size() > 3 || text.find_first_not_of("0123456789") != std::string::npos) {
            return false;
        }
        const long v = std::strtol(text.c_str(), nullptr, 10);
        if (v < FONT_SIZE_MIN || v > FONT_SIZE_MAX) {
            return false;
        }
        *size = static_cast<int>(v);
        return true;
    }

    Args::Args(App_Info info, const bool standard_options) : info_(std::move(info)) {
        if (!standard_options) {
            return;
        }
        // Any theme in the themes folder: checked by Application::start().
        std::string schemes_help = "Color scheme:";
        const auto &built = builtin_schemes();
        for (size_t i = 0; i < built.size(); ++i) {
            schemes_help += (i ? ", " : " ") + built[i]->id;
        }
        schemes_help += " or a theme of your own";
        option("scheme", 's', "scheme", "NAME", schemes_help);
        option("size", 0, "size", "WxH", "Window size in pixels, e.g. 1280x800");
        option("layout", 'l', "layout", "SPEC", layout_option_help("cols(a, b, 0.25)"));
        std::vector<std::string> faces;
        for (const Font_Face &f: font_faces()) {
            faces.emplace_back(f.id);
        }
        option("font", 'f', "font", "NAME", "Interface font", faces);
        option("font-size", 0, "font-size", "N",
               "Font size in pixels (default: the font's pixel-exact size); the IBM fonts take only "
               "multiples of it, e.g. 16, 32, 48, 64 for vga8x16");
        flag("no-settings", 0, "no-settings", "Do not read or save the settings");
        flag("reset-settings", 0, "reset-settings", "Forget the saved settings, start with the defaults");
        flag("reset-themes", 0, "reset-themes",
             "Rewrite the default theme files (a changed one is kept as .bak)");
    }

    void Args::layout_example(const std::string &example) {
        for (Spec &s : specs_) {
            if (s.id == "layout") {
                s.help = layout_option_help(example);
            }
        }
    }

    void Args::flag(const std::string &id, const char short_name, const std::string &long_name,
                    const std::string &help) {
        specs_.push_back({
            .id = id, .long_name = long_name, .value_name = "", .help = help, .short_name = short_name,
            .flag = true, .positional = false, .choices = {}
        });
    }

    void Args::option(const std::string &id, const char short_name, const std::string &long_name,
                      const std::string &value_name, const std::string &help,
                      const std::vector<std::string> &choices) {
        specs_.push_back({
            .id = id, .long_name = long_name, .value_name = value_name, .help = help,
            .short_name = short_name,
            .flag = false, .positional = false, .choices = choices
        });
    }

    void Args::repeatable_option(const std::string &id, const char short_name, const std::string &long_name,
                                 const std::string &value_name, const std::string &help,
                                 const std::vector<std::string> &choices) {
        option(id, short_name, long_name, value_name, help, choices);
        specs_.back().repeatable = true;
    }

    void Args::positional(const std::string &id, const std::string &value_name, const std::string &help) {
        specs_.push_back({
            .id = id, .long_name = "", .value_name = value_name, .help = help, .short_name = 0, .flag = false,
            .positional = true, .choices = {}
        });
    }

    int Args::parse(const int argc, char **argv, FILE *out, FILE *err) {
        // Faces added with add_font() after the constructor are choices too.
        for (Spec &s : specs_) {
            if (s.id == "font" && !s.choices.empty()) {
                s.choices.clear();
                for (const Font_Face &f: font_faces()) {
                    s.choices.emplace_back(f.id);
                }
            }
        }
        std::vector<ProgramArg> args;
        std::deque<std::vector<const char *> > choices;
        std::deque<std::string> helps;
        for (const auto &[id_, long_name_, value_name_, help_, short_name_,
            flag_, positional_, choices_, repeatable_]: specs_) {
            std::string help = help_;
            if (!choices_.empty()) {
                help += ':';
                for (const std::string &c: choices_) {
                    help += " " + c;
                }
            }
            if (repeatable_) {
                help += " (can be repeated)";
            }
            helps.push_back(help);
            ProgramArg a = flag_
                               ? args_flag(id_.c_str(), short_name_, long_name_.c_str(), helps.back().c_str())
                               : positional_
                                     ? args_positional(id_.c_str(), value_name_.c_str(), helps.back().c_str(),
                                                       FLTKR_VALUE_STRING)
                                     : args_option(id_.c_str(), short_name_, long_name_.c_str(),
                                                   helps.back().c_str(), FLTKR_VALUE_STRING);
            if (!flag_ && !positional_) {
                a.value_name = value_name_.c_str();
            }
            if (repeatable_) {
                a.action = FLTKR_ARG_APPEND;
            }
            if (!choices_.empty()) {
                choices.emplace_back();
                for (const std::string &c: choices_) {
                    choices.back().push_back(c.c_str());
                }
                choices.back().push_back(nullptr);
                args_possible(&a, choices.back().data());
            }
            args.push_back(a);
        }

        ProgramCmd cmd = {};
        cmd.name = info_.name.c_str();
        cmd.title = info_.title.c_str();
        cmd.about = info_.about.c_str();
        cmd.version = info_.version.c_str();
        cmd.args = args.data();
        cmd.n_args = args.size();

        CmdMatches m;
        char msg[256] = "";
        const ArgsStatus status = args_command_parse(&cmd, argc, argv, &m, msg, sizeof msg);
        if (status == FLTKR_ARGS_HELP) {
            args_command_write_help(&cmd, out);
            return 0;
        }
        if (status == FLTKR_ARGS_VERSION) {
            std::fprintf(out, "%s %s\n", info_.name.c_str(), info_.version.c_str());
            return 0;
        }

        if (status != FLTKR_ARGS_OK) {
            std::fprintf(err, "%s: %s\nTry --help.\n", info_.name.c_str(),
                         msg[0] ? msg : "invalid arguments");
            return 1;
        }

        values_.clear();
        all_values_.clear();
        for (const Spec &s: specs_) {
            if (!args_matches_present(&m, s.id.c_str())) {
                continue;
            }
            const char *v = args_matches_get(&m, s.id.c_str());
            values_[s.id] = v ? v : "";
            size_t n = 0;
            const char *const *all = args_matches_values(&m, s.id.c_str(), &n);
            all_values_[s.id].assign(all, all + n);
        }
        args_matches_free(&m);

        scheme = get("scheme");
        layout = get("layout");
        if (has("size") && !parse_size(get("size"), &width, &height)) {
            std::fprintf(err, "%s: --size wants WIDTHxHEIGHT, e.g. 1280x800 (got \"%s\")\nTry --help.\n",
                         info_.name.c_str(), get("size").c_str());
            return 1;
        }

        font = get("font");
        font_size = 0;
        if (has("font-size") && !parse_font_size(get("font-size"), &font_size)) {
            std::fprintf(err, "%s: --font-size wants a number %d..%d (got \"%s\")\nTry --help.\n",
                         info_.name.c_str(), FONT_SIZE_MIN, FONT_SIZE_MAX, get("font-size").c_str());
            return 1;
        }

        if (const Font_Face *face = font.empty() ? &font_faces().front() : find_font(font);
            face && font_size && !font_size_ok(*face, font_size)) {
            std::fprintf(err, "%s: --font-size %d: %s is sharp only at %s\nTry --help.\n", info_.name.c_str(),
                         font_size, face->name, font_sizes_text(*face).c_str());
            return 1;
        }

        for (const Check &check: checks_) {
            if (const std::string msg_ = check(*this); !msg_.empty()) {
                std::fprintf(err, "%s: %s\nTry --help.\n", info_.name.c_str(), msg_.c_str());
                return 1;
            }
        }

        return -1;
    }

    void Args::check(Check fn) { checks_.push_back(std::move(fn)); }

    bool Args::has(const std::string &id) const { return values_.contains(id); }

    std::string Args::get(const std::string &id, const std::string &fallback) const {
        const auto it = values_.find(id);
        return it == values_.end() ? fallback : it->second;
    }

    std::vector<std::string> Args::get_all(const std::string &id) const {
        const auto it = all_values_.find(id);
        return it == all_values_.end() ? std::vector<std::string>{} : it->second;
    }

    Application::Application(const App_Info& info) :
    info_(info), args_(info), settings_(info.vendor, info.name)
    {
        detail::set_asset_vendor(info.vendor);
    }

    int Application::start(const int argc, char **argv) {
        if (const int rc = args_.parse(argc, argv); rc >= 0) {
            return rc;
        }
        // The themes: the defaults written the first time, then every *.theme.
        if (const std::string data = settings_.data_path(); !data.empty()) {
            themes_dir_ = data + "themes";
            install_default_themes(themes_dir_, args_.has("reset-themes"));
            std::vector<std::string> problems;
            load_themes(themes_dir_, &problems);
            for (const std::string &p: problems) {
                std::fprintf(stderr, "%s: %s/%s\n", info_.name.c_str(), themes_dir_.c_str(), p.c_str());
            }
        }
        if (!args_.scheme.empty() && !find_scheme(args_.scheme)) {
            std::string ids;
            for (const Scheme *s: schemes()) {
                ids += " " + s->id;
            }
            std::fprintf(stderr, "%s: --scheme: no theme '%s' (themes:%s)\nTry --help.\n", info_.name.c_str(),
                         args_.scheme.c_str(), ids.c_str());
            return 1;
        }
        save_ = !args_.has("no-settings");
        if (args_.has("reset-settings")) {
            settings_.clear(); // also with --no-settings: the file is emptied
            if (!settings_.save()) {
                std::fprintf(stderr, "%s: cannot save the settings to %s\n", info_.name.c_str(),
                             settings_.path().c_str());
            }
        }
        else if (save_) {
            settings_.load();
            settings_.fill(args_);
            form_hotkeys(settings_.form_hotkeys);
        }
        std::string error;
        if (!init_theme(args_.scheme.empty() ? nullptr : args_.scheme.c_str(),
                        args_.font.empty() ? nullptr : args_.font.c_str(), args_.font_size, &error)) {
            std::fprintf(stderr, "%s: %s; using the default\n", info_.name.c_str(), error.c_str());
        }
        return -1;
    }

    int Application::run() {
        const int rc = Fl::run();
        save_settings();
        return rc;
    }

    void Application::track(Main_Window *win) {
        win_ = win;
        const Settings &s = settings_;
        if (!save_ || !s.w) {
            return;
        }
        // Only where the window's top left corner is on a screen (one may be gone).
        for (int i = 0; i < Fl::screen_count(); ++i) {
            int sx, sy, sw, sh;
            Fl::screen_work_area(sx, sy, sw, sh, i);
            if (s.x >= sx && s.y >= sy && s.x < sx + sw && s.y < sy + sh) {
                win->position(s.x, s.y);
                return;
            }
        }
    }

    void Application::save_settings() {
        if (!save_) {
            return;
        }
        Settings &s = settings_;
        // A command line value is not saved, unless it was changed in the program.
        if (!args_.has("scheme") || scheme().id != args_.get("scheme")) {
            s.scheme = scheme().id;
        }
        if (!args_.has("font") || font_face().id != args_.get("font")) {
            s.font = font_face().id;
        }
        if (!args_.has("font-size") || font_size() != static_cast<int>(std::strtol(args_.get("font-size").c_str(), nullptr, 10))) {
            s.font_size = font_size();
        }
        s.form_hotkeys = form_hotkeys();
        if (win_ && !args_.has("size")) {
            s.x = win_->x();
            s.y = win_->y();
            s.w = win_->w();
            s.h = win_->h();
        }
        if (win_ && !args_.has("layout")) {
            s.layout = win_->desktop()->layout();
        }
        if (!s.save()) {
            std::fprintf(stderr, "%s: cannot save the settings to %s\n", info_.name.c_str(),
                         s.path().c_str());
        }
    }
} // namespace FLTKRetro
