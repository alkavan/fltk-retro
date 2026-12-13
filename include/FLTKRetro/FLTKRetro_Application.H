// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Application.H
 * Program start-up: command-line options, saved settings, and the theme.
 *
 * @code
 * FLTKRetro::Application app({"FLTKRetro-demo", "FLTKRetro Demo", "1.0.0", "An IDE-like demo."});
 * app.args().flag("tour", 0, "tour", "Open every view");
 * if (int rc = app.start(argc, argv); rc >= 0)
 *     return rc;                 // --help, --version or a usage error
 * // ... build the window (app.args().width, .height, .layout) ...
 * app.track(&win);               // its saved position; saved again at exit
 * return app.run();              // saves the settings when the loop ends
 * @endcode
 *
 * Standard options: `--scheme NAME`, `--font NAME`, `--font-size N`,
 * `--size WxH`, `--layout SPEC`, `--no-settings`, `--reset-settings`,
 * `--reset-themes`, `--help`, `--version`.
 *
 * @par Settings
 * @ref FLTKRetro::Application::start loads them and fills the standard options the
 * command line left unset (a command-line value is for that run only: it is
 * not saved unless it is changed in the application). @ref FLTKRetro::Application::save_settings
 * stores the scheme, font, size, form hotkeys, and the tracked window's place
 * and layout. `--no-settings` neither reads nor saves; `--reset-settings`
 * forgets them first.
 *
 * @par Themes
 * @ref FLTKRetro::Application::start writes the built-in schemes to @ref FLTKRetro::Application::themes_dir
 * the first time (`classic`, `turbo`, `mono`, `synthwave84`,
 * `phosphor-night`, and `pink-kitty` `.theme` files; an existing file is never touched) and
 * loads every `*.theme` there (@ref fltkr_theme_file.H); `--scheme` takes
 * any of them. `--reset-themes` rewrites the six default files.
 */

#pragma once
#include <FLTKRetro/FLTKRetro_Settings.H>

#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace FLTKRetro {

/** Identity of an application: name, version, and where settings are stored. */
struct App_Info {
    std::string name;      ///< Program name, e.g. `"FLTKRetro-demo"`.
    std::string title;     ///< Window title, e.g. `"FLTKRetro Demo"`.
    std::string version;   ///< Version string for `--version`.
    std::string about;     ///< One line for `--help`.
    std::string vendor = "FLTKRetro";   ///< Settings folder: `~/.config/<vendor>/<name>.prefs`.
};

/**
 * Parse `"1280x800"` into width and height. Both must be at least 1 and at most 16384.
 * @param[in] text Size of the form `WIDTHxHEIGHT` (`x` or `X`).
 * @param[out] w Width in pixels; must not be null on success.
 * @param[out] h Height in pixels; must not be null on success.
 * @return true if @p text is a valid size.
 */
bool parse_size(const std::string &text, int *w, int *h);

/**
 * Parse a decimal font size within @ref FONT_SIZE_MIN .. @ref FONT_SIZE_MAX.
 * @param[in] text A number of at most three digits.
 * @param[out] size Size in pixels; must not be null on success.
 * @return true if @p text is an accepted size.
 */
bool parse_font_size(const std::string &text, int *size);

/**
 * Help text of `--layout` for a sample @p example.
 *
 * The default example is `cols(a, b, 0.25)`.
 * @param[in] example A layout shown after "e.g.".
 * @return The help string, including the quoted example.
 */
inline std::string layout_option_help(const std::string &example)
{
    return "Pane layout of the application's views, e.g. \"" + example + "\"";
}

/** Command-line options for an @ref Application, including the standard flags. */
class Args {
public:
    /**
     * Build a parser for @p info.
     *
     * When @p standard_options is true (the default), the standard
     * `--scheme`, `--font`, `--font-size`, `--size`, `--layout`,
     * `--no-settings`, `--reset-settings`, and `--reset-themes` options are
     * registered, along with `--help` and `--version`.
     * @param[in] info Program name, version, and about text.
     * @param[in] standard_options Whether to add the standard options.
     */
    explicit Args(App_Info info, bool standard_options = true);

    /**
     * Set the example shown in the help of `--layout`.
     *
     * The default example uses made-up view names (`cols(a, b, 0.25)`); give
     * one that uses the names the application registered, for example
     * `"cols(project, editor, 0.25)"`. Call before @ref parse. Has no effect
     * without the standard options.
     * @param[in] example A layout the application accepts.
     */
    void layout_example(const std::string &example);

    /**
     * Add a boolean flag (`--long` / `-short`). Present means true; @ref get returns `""`.
     * @param[in] id Internal id used with @ref has / @ref get.
     * @param[in] short_name One-letter switch, or 0 for none.
     * @param[in] long_name Long name without the leading dashes.
     * @param[in] help Help text.
     */
    void flag(const std::string &id, char short_name, const std::string &long_name, const std::string &help);

    /**
     * Add a value option (`--long VALUE` / `-short VALUE`).
     *
     * When @p choices is not empty, the value must be one of those strings.
     * @param[in] id Internal id used with @ref has / @ref get.
     * @param[in] short_name One-letter switch, or 0 for none.
     * @param[in] long_name Long name without the leading dashes.
     * @param[in] value_name Placeholder in the help, e.g. `"NAME"`.
     * @param[in] help Help text.
     * @param[in] choices Allowed values, or empty for any string.
     */
    void option(const std::string &id, char short_name, const std::string &long_name,
                const std::string &value_name, const std::string &help,
                const std::vector<std::string> &choices = {});

    /**
     * Add a value option that may be given more than once (`-e A -e B`).
     *
     * Like @ref option, but every occurrence is kept: @ref get_all returns
     * all the values in order, and @ref get the last one.
     * @param[in] id Internal id used with @ref has / @ref get_all.
     * @param[in] short_name One-letter switch, or 0 for none.
     * @param[in] long_name Long name without the leading dashes.
     * @param[in] value_name Placeholder in the help, e.g. `"EXPR"`.
     * @param[in] help Help text.
     * @param[in] choices Allowed values, or empty for any string.
     */
    void repeatable_option(const std::string &id, char short_name, const std::string &long_name,
                           const std::string &value_name, const std::string &help,
                           const std::vector<std::string> &choices = {});

    /**
     * Add a positional argument.
     * @param[in] id Internal id used with @ref has / @ref get.
     * @param[in] value_name Placeholder in the help.
     * @param[in] help Help text.
     */
    void positional(const std::string &id, const std::string &value_name, const std::string &help);

    /**
     * A check run after parsing: a non-empty message is a usage error.
     *
     * Use this for values @ref parse cannot judge alone (a layout naming
     * unknown views).
     */
    using Check = std::function<std::string(const Args &)>;

    /**
     * Register a post-parse check.
     * @param[in] fn Called with this @ref Args after a successful parse.
     */
    void check(Check fn);

    /**
     * Parse @p argc / @p argv.
     *
     * `--help` and `--version` are written to @p out. Usage errors are
     * written to @p err, with a hint to try `--help`.
     * @param[in] argc Argument count.
     * @param[in] argv Argument vector; @p argv[0] is the program name.
     * @param[in] out Stream for help and version (default stdout).
     * @param[in] err Stream for usage errors (default stderr).
     * @return -1 to keep running; 0 if `--help` or `--version` was printed;
     *         1 if a usage error was printed to @p err.
     */
    int parse(int argc, char **argv, FILE *out = stdout, FILE *err = stderr);

    /**
     * Whether option @p id was present on the command line.
     * @param[in] id Option id.
     * @return true if the option was given.
     */
    [[nodiscard]] bool has(const std::string &id) const;

    /**
     * Value of option @p id, or @p fallback if it was not given.
     *
     * Flags that are present yield an empty string.
     * @param[in] id Option id.
     * @param[in] fallback Returned when @p id is absent.
     * @return The option value or @p fallback.
     */
    [[nodiscard]] std::string get(const std::string &id, const std::string &fallback = "") const;

    /**
     * Every value of option @p id, in command-line order.
     *
     * An option added with @ref option has at most one value.
     * @param[in] id Option id.
     * @return The values; empty if @p id was not given.
     */
    [[nodiscard]] std::vector<std::string> get_all(const std::string &id) const;

    // The standard options, after parse() (and after Settings::fill()).
    std::string scheme;    ///< `--scheme` value, or filled from settings; empty if unset.
    std::string layout;    ///< `--layout` value, or filled from settings; empty if unset.
    std::string font;      ///< `--font` value, or filled from settings; empty if unset.
    int width = 0;         ///< `--size` width in pixels; 0 if not given.
    int height = 0;        ///< `--size` height in pixels; 0 if not given.
    int font_size = 0;     ///< `--font-size` in pixels; 0 if not given.

private:
    struct Spec {
        std::string id, long_name, value_name, help;
        char short_name;
        bool flag, positional;
        std::vector<std::string> choices;
        bool repeatable = false;
    };
    App_Info info_;
    std::vector<Spec> specs_;
    std::map<std::string, std::string> values_;   // present options -> value ("" for flags)
    std::map<std::string, std::vector<std::string>> all_values_;   // present options -> every value
    std::vector<Check> checks_;
};

class Main_Window;

/** Owns command-line parsing, settings, and theme start-up for one program. */
class Application {
public:
    /**
     * Construct with @p info (name, vendor, version). Settings are opened but not loaded yet.
     * @param[in] info Program identity.
     */
    explicit Application(const App_Info& info);

    /**
     * The command-line parser (add extra flags before @ref start).
     * @return The mutable @ref Args.
     */
    Args &args() { return args_; }

    /**
     * The identity given to the constructor.
     * @return The @ref App_Info.
     */
    [[nodiscard]] const App_Info &info() const { return info_; }

    /**
     * Parse the command line, load settings, install themes, and start the theme.
     *
     * `--scheme` is applied after theme files are loaded. Unknown `--scheme`
     * prints an error and returns 1. A font or scheme that @ref init_theme
     * cannot use is reported, and the defaults are used instead, then this
     * still returns -1.
     * @param[in] argc Argument count.
     * @param[in] argv Argument vector.
     * @return -1 to keep running; otherwise exit with that code
     *         (0 for `--help` / `--version`, 1 for a usage error).
     */
    int start(int argc, char **argv);

    /**
     * Run the FLTK event loop, then @ref save_settings.
     * @return The result of @c Fl::run().
     */
    int run();

    /**
     * The settings object (loaded during @ref start unless `--no-settings`).
     * @return The mutable @ref Settings.
     */
    Settings &settings() { return settings_; }

    /**
     * A named key-value store under the application's data folder.
     *
     * This is independent of the framework settings file: `--no-settings`
     * and `--reset-settings` do not skip or clear it.
     * @param[in] name Store name (letters, digits, `-`, `_`).
     * @return A store bound to @ref settings.
     * @see Settings::store
     */
    Store store(const std::string &name) { return settings_.store(name); }

    /**
     * Folder of `*.theme` files: @ref Settings::data_path + `"themes"`.
     * @return The themes directory, or empty if @ref Settings::data_path failed.
     */
    [[nodiscard]] const std::string &themes_dir() const { return themes_dir_; }

    /**
     * Remember @p win as the main window.
     *
     * If settings were loaded and the saved top-left corner is on a screen,
     * the window is moved there. Its place and layout are saved with the
     * settings. Call before @c show(). The pointer is not owned.
     * @param[in] win The main window; may be null to stop tracking.
     */
    void track(Main_Window *win);

    /**
     * Write the current scheme, font, form hotkeys, and tracked window to the settings file.
     *
     * A no-op with `--no-settings`. A command-line value is not saved unless
     * it was later changed in the program. Called at the end of @ref run,
     * and may be called after a change.
     */
    void save_settings();

private:
    App_Info info_;
    Args args_;
    Settings settings_;
    bool save_ = true;            // false with --no-settings
    Main_Window *win_ = nullptr;
    std::string themes_dir_;
};

} // namespace FLTKRetro
