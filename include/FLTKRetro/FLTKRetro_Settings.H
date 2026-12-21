// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Settings.H
 * Settings that last between runs, and a store for the application's own data.
 *
 * Framework settings (scheme, font, window place, layout) are kept by FLTK's
 * @c Fl_Preferences for the user. On Linux the file is
 * `$XDG_CONFIG_HOME/<vendor>/<app>.prefs` (`~/.config/...` when that is not
 * set); on Windows, `%APPDATA%\<vendor>\<app>.prefs`; on macOS,
 * `~/Library/Preferences/<vendor>/<app>.prefs`. The vendor and
 * application name come from @ref FLTKRetro::App_Info (`vendor` defaults to
 * `"FLTKRetro"`; set your own so applications do not share a folder).
 * @ref FLTKRetro::Application loads them at @ref FLTKRetro::Application::start
 * and saves them after @ref FLTKRetro::Application::run.
 *
 * Application-owned data lives under @ref FLTKRetro::Settings::data_path, a folder next
 * to that file (`.../<vendor>/<app>/`): use @ref FLTKRetro::Settings::store for
 * key-value groups in `store.prefs`, and @ref FLTKRetro::Settings::write_data /
 * @ref FLTKRetro::Settings::read_data for files. That store is not cleared by
 * @ref FLTKRetro::Settings::clear or `--reset-settings`, and is still written when
 * `--no-settings` skips the framework file.
 *
 * @code
 * FLTKRetro::Settings s("FLTKRetro", "FLTKRetro-demo");
 * s.load();                       // bad values are left out
 * s.scheme = "turbo";
 * s.save();
 * auto notes = s.store("notes");
 * notes.set_int("current", 3);
 * notes.flush();
 * s.write_data("notes/readme.txt", "Hello\n");
 * @endcode
 */

#pragma once
#include <FL/Fl_Preferences.H>

#include <memory>
#include <string>
#include <vector>

namespace FLTKRetro {

class Args;
class Settings;

/**
 * A named key-value group in the application's data store.
 *
 * Each name is a group in `store.prefs` under @ref Settings::data_path, not
 * a group in the framework settings file. The object must not outlive the
 * @ref Settings that created it. Changes are written by @ref flush, by
 * @ref Settings::flush_store, or when that Settings is destroyed.
 *
 * @param name (for @ref Settings::store) Letters, digits, `-`, and `_`;
 * empty or other characters make an invalid store on which get returns the
 * fallback and set does nothing.
 */
class Store {
public:
    /**
     * The group name passed to @ref Settings::store, or empty if invalid.
     * @return The store name.
     */
    [[nodiscard]] const std::string &name() const { return name_; }

    /**
     * Whether this store can be used (the name was valid and the file opened).
     * @return true if gets and sets will reach the file.
     */
    [[nodiscard]] bool valid() const { return static_cast<bool>(group_); }

    /**
     * Whether @p key is present.
     * @param[in] key Entry name.
     * @return true if the key is in this group.
     */
    [[nodiscard]] bool has(const std::string &key) const;

    /**
     * The string value of @p key, or @p fallback if it is absent or the store is invalid.
     * @param[in] key Entry name.
     * @param[in] fallback Returned when the key is missing.
     * @return The stored string or @p fallback.
     */
    [[nodiscard]] std::string get(const std::string &key, const std::string &fallback = "") const;

    /**
     * The integer value of @p key, or @p fallback if it is absent or the store is invalid.
     * @param[in] key Entry name.
     * @param[in] fallback Returned when the key is missing.
     * @return The stored integer or @p fallback.
     */
    [[nodiscard]] int get_int(const std::string &key, int fallback = 0) const;

    /**
     * The boolean value of @p key (`1` / `0`), or @p fallback if it is absent or the store is invalid.
     * @param[in] key Entry name.
     * @param[in] fallback Returned when the key is missing.
     * @return The stored flag or @p fallback.
     */
    [[nodiscard]] bool get_bool(const std::string &key, bool fallback = false) const;

    /**
     * Set a string value.
     * @param[in] key Entry name.
     * @param[in] value The new value.
     */
    void set(const std::string &key, const std::string &value);

    /**
     * Set an integer value.
     * @param[in] key Entry name.
     * @param[in] value The new value.
     */
    void set_int(const std::string &key, int value);

    /**
     * Set a boolean value (stored as `1` or `0`).
     * @param[in] key Entry name.
     * @param[in] value The new value.
     */
    void set_bool(const std::string &key, bool value);

    /**
     * Remove @p key if it is present.
     * @param[in] key Entry name.
     * @return true if a key was removed.
     */
    bool erase(const std::string &key);

    /** Remove every key in this group. */
    void clear();

    /**
     * The keys currently in this group, in file order.
     * @return The entry names.
     */
    [[nodiscard]] std::vector<std::string> keys() const;

    /**
     * Write this store's file to disk.
     * @return true if the file was flushed (or there was nothing to write).
     */
    bool flush();

private:
    friend class Settings;
    Store() = default;
    Store(Fl_Preferences &file, std::string name);
    std::string name_;
    std::unique_ptr<Fl_Preferences> group_;
};

/**
 * Persistent scheme, font, window geometry, and layout for one application,
 * plus access to the application's own data folder and @ref Store.
 */
class Settings {
public:
    /**
     * Open the user's settings for @p vendor / @p app.
     * @param[in] vendor Settings vendor (folder name).
     * @param[in] app Application name (file stem).
     */
    Settings(const std::string &vendor, const std::string &app);

    /**
     * Open a preferences file of one's own: `<dir>/<app>.prefs` (tests, portable installs).
     *
     * The data folder is then `<dir>/<app>/`.
     * @param[in] dir Folder for the `.prefs` file.
     * @param[in] vendor Settings vendor.
     * @param[in] app Application name (file stem).
     */
    Settings(const std::string &dir, const std::string &vendor, const std::string &app);

    // The values; empty or 0 is "not saved": the application's default.
    std::string scheme;                ///< A scheme id; empty means not saved.
    std::string font;                  ///< A font face id; empty means not saved.
    int font_size = 0;                 ///< A sharp size of @ref font (or of the default face); 0 means not saved.
    bool form_hotkeys = false;         ///< Saved @ref FLTKRetro::form_hotkeys setting.
    int x = 0;                         ///< Saved main-window x, in pixels; used only when @ref w is not 0.
    int y = 0;                         ///< Saved main-window y, in pixels.
    int w = 0;                         ///< Saved main-window width, in pixels; 0 means the place was not saved.
    int h = 0;                         ///< Saved main-window height, in pixels.
    std::string layout;                ///< @ref Desktop::layout text; the view names are the application's to check.

    /** Read the file; a value that is not valid is left at its default. */
    void load();

    /**
     * Write every framework value and flush the settings file.
     *
     * Does not write the application @ref store; call @ref Store::flush or
     * @ref flush_store for that.
     * @return true if the settings file was flushed.
     */
    [[nodiscard]] bool save() const;

    /**
     * Forget every framework value, including groups the application wrote with @ref prefs.
     *
     * The @ref store file and files under @ref data_path are left alone.
     */
    void clear();

    /**
     * Fill standard options that @p a left unset, from the saved values.
     *
     * The command line wins. A saved size that is not sharp for @p a's font
     * is left out.
     * @param[in,out] a Parsed arguments to complete.
     */
    void fill(Args &a) const;

    /**
     * Path of the framework `.prefs` file.
     * @return The preferences file path.
     */
    [[nodiscard]] std::string path() const;

    /**
     * The vendor name given to the constructor (the settings folder name).
     * @return The vendor string.
     */
    [[nodiscard]] const std::string &vendor() const { return vendor_; }

    /**
     * The application name given to the constructor (the settings file stem).
     * @return The application name.
     */
    [[nodiscard]] const std::string &app() const { return app_; }

    /**
     * A folder for the application's own files.
     *
     * On Linux this is `$XDG_CONFIG_HOME/<vendor>/<app>/`, on macOS
     * `~/Library/Preferences/<vendor>/<app>/`. Theme files go in
     * a `themes/` subdirectory; @ref store uses `store.prefs` here; other
     * files can be written with @ref write_data.
     *
     * Only names the folder: nothing is created on disk. The folder appears
     * when something is written into it, such as the theme files that
     * @ref Application::start installs or a flushed @ref store.
     * @return The user-data path, or empty on failure.
     */
    [[nodiscard]] std::string data_path() const;

    /**
     * Join @p relative onto @ref data_path.
     *
     * @p relative must be a relative path with no `..` component. Nothing is
     * created on disk; @ref write_data creates the parent directories.
     * @param[in] relative A path relative to the data folder, e.g. `"notes/manifest.txt"`.
     * @return The full path, or empty if @p relative is not allowed or @ref data_path failed.
     */
    [[nodiscard]] std::string data_file(const std::string &relative) const;

    /**
     * Write @p bytes to @ref data_file "data_file(relative)", creating parent directories.
     *
     * The file is written to a temporary name and then renamed onto the
     * destination, so a crash mid-write does not leave a truncated file.
     * @param[in] relative A path relative to the data folder.
     * @param[in] bytes File contents.
     * @param[out] error Optional reason when the result is false.
     * @return true if the file was written.
     */
    bool write_data(const std::string &relative, const std::string &bytes, std::string *error = nullptr);

    /**
     * Read the file at @ref data_file "data_file(relative)".
     *
     * On failure @p out is left unchanged.
     * @param[in] relative A path relative to the data folder.
     * @param[out] out Receives the file contents on success.
     * @param[out] error Optional reason when the result is false.
     * @return true if the file was read.
     */
    bool read_data(const std::string &relative, std::string &out, std::string *error = nullptr) const;

    /**
     * Remove the file at @ref data_file "data_file(relative)".
     * @param[in] relative A path relative to the data folder.
     * @param[out] error Optional reason when the result is false.
     * @return true if the file was removed (or did not exist).
     */
    bool remove_data(const std::string &relative, std::string *error = nullptr);

    /**
     * A named key-value group in `store.prefs` under @ref data_path.
     *
     * @p name may contain letters, digits, `-`, and `_`. Other names yield
     * an invalid @ref Store.
     * @param[in] name Store (group) name, e.g. `"notes"`.
     * @return A store bound to these Settings.
     * @see flush_store, store_path
     */
    Store store(const std::string &name);

    /**
     * Path of the application store file (`<data_path>/store.prefs`).
     *
     * Only names the file: nothing is created on disk.
     * @return The path, or empty if @ref data_path failed.
     */
    [[nodiscard]] std::string store_path() const;

    /**
     * Write the application store file to disk (all groups).
     * @return true if the file was flushed or there was nothing to write (or no store is open).
     */
    bool flush_store();

    /**
     * The underlying framework preferences object.
     *
     * Prefer @ref store for application data: groups written here live in
     * the settings file and are cleared by @ref clear / `--reset-settings`.
     * @code
     * Fl_Preferences editor(settings.prefs(), "editor");
     * @endcode
     * @return A reference to the settings file.
     */
    [[nodiscard]] Fl_Preferences &prefs() const { return *prefs_; }

private:
    void reset_values();
    [[nodiscard]] Fl_Preferences *ensure_store();
    std::string vendor_, app_;
    std::unique_ptr<Fl_Preferences> prefs_;
    std::unique_ptr<Fl_Preferences> store_file_;
};

} // namespace FLTKRetro
