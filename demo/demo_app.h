// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// FLTKRetro-demo: an IDE-like window built from the framework. Views: editor,
// widget gallery, project tree, messages.
#pragma once
#include <FLTKRetro/FLTKRetro.H>

#include <memory>
#include <string>

class DemoApp {
public:
    DemoApp(FLTKRetro::Application &app, int w, int h);

    bool layout(const std::string &spec, std::string *error = nullptr) const;
    void show();

    // Commands (menus, status line).
    void new_file();
    void open_file();
    void save_file(bool ask_name) const;
    void exit_app();
    void find();
    void compile();
    void theme_editor();
    void font_dialog();
    void set_font(const std::string &id, int size);
    void layout_dialog();
    void about();
    void keys_help();
    void set_scheme(const std::string &id);

private:
    [[nodiscard]] FLTKRetro::View make_view(const std::string &kind) const;
    void build_menu();
    void build_status();
    void themes_menu();
    void update_status();
    [[nodiscard]] FLTKRetro::Code_Editor *active_editor() const;
    [[nodiscard]] FLTKRetro::Log_View *find_log() const;        // the first messages view, if any

    FLTKRetro::Application &app_;
    FLTKRetro::Main_Window *win_;
    std::shared_ptr<FLTKRetro::Document> doc_;   // the document new editor views show
};
