// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include "demo_app.h"

#include "gallery.h"
#include "sample.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Tree.H>

#include <algorithm>
#include <fstream>
#include <sstream>

namespace m = FLTKRetro::metrics;

namespace {
DemoApp *demo(void *data) { return static_cast<DemoApp *>(data); }

// Fl_Callback from a member function, for menus.
template <void (DemoApp::*Fn)()> void call(Fl_Widget *, void *data) { (demo(data)->*Fn)(); }

constexpr auto THEMES_MENU = "&Options/The&mes";

// Options > Themes: the items are the schemes in order.
void scheme_cb(Fl_Widget *w, void *data)
{
    const auto *mb = dynamic_cast<Fl_Menu_ *>(w);
    if (const int i = mb->value() - mb->find_index(THEMES_MENU) - 1;
        i >= 0 && i < static_cast<int>(FLTKRetro::schemes().size())) {
        demo(data)->set_scheme(FLTKRetro::schemes()[static_cast<size_t>(i)]->id);
    }
}

// The project window: a fixed tree of the framework's own files.
Fl_Tree *project_tree()
{
    auto *t = new Fl_Tree(0, 0, 10, 10);
    t->showroot(1);
    t->root_label("RETRO.PRJ");
    t->connectorstyle(FL_TREE_CONNECTOR_DOTTED);
    for (const char *f : {
        "include/FLTKRetro/FLTKRetro_Desktop.H",
        "include/FLTKRetro/FLTKRetro_Pane.H",
        "include/FLTKRetro/fltkr_theme.H",
        "src/FLTKRetro_Desktop.cxx",
        "src/FLTKRetro_Pane.cxx",
        "src/FLTKRetro_Split_Tree.cxx",
        "src/fltkr_theme.cxx",
        "demo/main.cxx",
        "demo/gallery.cxx",
        "README.md",
        "LICENSE"
    }) { t->add(f); }
    t->close("include");
    return t;
}

// A row of command buttons. It is a Themed group, so style() calls
// apply_theme(): the buttons are themed and laid out again on the current
// grid, and the bar takes its height from the button height. It can sit in
// any group; the demo puts it at the top of the gallery view.
class Toolbar : public Fl_Group, public FLTKRetro::Themed {
public:
    explicit Toolbar(DemoApp *app) : Fl_Group(0, 0, 1, 1), app_(app)
    {
        box(FL_FLAT_BOX);
        resizable(nullptr);   // the buttons keep their size when the bar is resized
        add_button("Open", [](Fl_Widget *, void *d) { demo(d)->open_file(); });
        add_button("Save", [](Fl_Widget *, void *d) { demo(d)->save_file(false); });
        add_button("Font", [](Fl_Widget *, void *d) { demo(d)->font_dialog(); });
        add_button("Theme", [](Fl_Widget *, void *d) { demo(d)->theme_editor(); });
        add_button("Help", [](Fl_Widget *, void *d) { demo(d)->keys_help(); });
        end();
        Toolbar::apply_theme();
    }

    void apply_theme() override
    {
        color(FLTKRetro::fl(FLTKRetro::Role::MenuBg));
        for (int i = 0; i < children(); ++i) {
            FLTKRetro::style(child(i));
        }
        lay_out();
        redraw();
    }

private:
    void add_button(const char *label, Fl_Callback *cb) const
    {
        auto *b = new Fl_Button(0, 0, 1, 1, label);
        b->callback(cb, app_);
    }

    // Buttons in a row from the left, with a gap around them; the height follows the font.
    void lay_out()
    {
        const int gap = m::gap();
        const int bh = m::button_h();
        int bx = x() + gap;
        for (int i = 0; i < children(); ++i) {
            Fl_Widget *b = child(i);
            const int bw = FLTKRetro::button_width(b->label());
            b->resize(bx, y() + gap / 2, bw, bh);
            bx += bw + gap;
        }
        size(w(), bh + gap);
    }

    DemoApp *app_;
};

// The gallery view: the toolbar above the scrolling gallery page. The pane
// resizes this group; place() keeps the toolbar at the top and gives the
// rest to the page, so only the gallery loses the toolbar's height.
class Gallery_View : public Fl_Group, public FLTKRetro::Themed {
public:
    explicit Gallery_View(DemoApp *app) : Fl_Group(0, 0, Gallery::page_w(), 600)
    {
        bar_ = new Toolbar(app);
        gallery_ = new Gallery(0, 0, Gallery::page_w(), 600);
        end();
        Gallery_View::apply_theme();
    }

    void apply_theme() override
    {
        bar_->apply_theme();
        FLTKRetro::style(gallery_, FLTKRetro::Surface::Dialog);
        place();
        redraw();
    }

    void resize(const int nx, const int ny, const int nw, const int nh) override
    {
        Fl_Group::resize(nx, ny, nw, nh);
        place();
    }

private:
    void place() const
    {
        const int bh = bar_->h();
        bar_->resize(x(), y(), w(), bh);
        gallery_->resize(x(), y() + bh, w(), std::max(0, h() - bh));
    }

    Toolbar *bar_ = nullptr;
    Gallery *gallery_ = nullptr;
};

} // namespace

DemoApp::DemoApp(FLTKRetro::Application &app, const int w, const int h) : app_(app)
{
    doc_ = std::make_shared<FLTKRetro::Document>();
    doc_->name = "DEMO.CPP";
    doc_->set(SAMPLE_CPP);

    win_ = new FLTKRetro::Main_Window(w, h, app.info().title.c_str());
    FLTKRetro::Desktop *d = win_->desktop();
    d->add_kind("editor", "Editor", [this](const std::string &k) { return make_view(k); });
    d->add_kind("gallery", "Widget Gallery", [this](const std::string &k) { return make_view(k); });
    d->add_kind("project", "Project", [this](const std::string &k) { return make_view(k); });
    d->add_kind("output", "Messages", [this](const std::string &k) { return make_view(k); });
    d->on_change = [this]() { update_status(); };

    build_menu();
    build_status();
    app_.track(win_);   // the saved window position; saved with the settings

    // Closing the window exits (the main window ignores Esc).
    win_->callback([](Fl_Widget *, void *data) { demo(data)->exit_app(); }, this);
}

FLTKRetro::View DemoApp::make_view(const std::string &kind)
{
    if (kind == "editor") {
        auto *e = new FLTKRetro::Code_Editor(0, 0, 10, 10, doc_);
        return {e, doc_->name, FLTKRetro::Surface::Window};
    }
    if (kind == "gallery") {
        // The whole page width stays visible: only vertical scrolling.
        return {
            new Gallery_View(this),
            "Widget Gallery",
            FLTKRetro::Surface::Dialog,
            {.w = Gallery::page_w() + m::scrollbar(), .h = 0}
        };
    }

    if (kind == "project") {
        return {project_tree(), "Project: RETRO", FLTKRetro::Surface::Tool};
    }

    if (kind == "output") {
        auto *log = new FLTKRetro::Log_View(0, 0, 10, 10);
        log->append(FLTKRetro::Msg_Kind::Note, "FLTKRetro " + app_.info().version + " - messages");
        log->append(FLTKRetro::Msg_Kind::Text, "Compiling DEMO.CPP:");
        log->append(FLTKRetro::Msg_Kind::Warning, "Warning DEMO.CPP 14: 'argc' is never used");
        log->append(FLTKRetro::Msg_Kind::Error, "Error DEMO.CPP 22: Undefined symbol 'turbo'");
        log->append(FLTKRetro::Msg_Kind::Text, "Linking RETRO.EXE: 2 warnings, 1 error");
        return {log, "Message", FLTKRetro::Surface::Window};
    }

    return {};
}

bool DemoApp::layout(const std::string &spec, std::string *error) const
{
    return win_->desktop()->layout(spec, error);
}

void DemoApp::show()
{
    // Plain show(): show(argc, argv) would load the desktop's system colors
    // over the scheme.
    win_->show();
    update_status();
}

// ---- Menus and status line --------------------------------------------------

void DemoApp::build_menu()
{
    FLTKRetro::Menu_Bar *mb = win_->menu_bar();

    // "≡" is the system menu, as in Turbo Vision.
    mb->add("\xE2\x89\xA1/&About...", 0, call<&DemoApp::about>, this);
    mb->add("\xE2\x89\xA1/&Keyboard...", 0, call<&DemoApp::keys_help>, this);
    mb->add("&File/&New", 0, call<&DemoApp::new_file>, this);
    mb->add("&File/&Open...", FL_F + 3, call<&DemoApp::open_file>, this);
    mb->add("&File/&Save", FL_F + 2, [](Fl_Widget *, void *d) { demo(d)->save_file(false); }, this);
    mb->add("&File/Save &as...", 0, [](Fl_Widget *, void *d) { demo(d)->save_file(true); }, this,
            FL_MENU_DIVIDER);
    mb->add("&File/&Print", 0, nullptr, nullptr, FL_MENU_INACTIVE | FL_MENU_DIVIDER);
    mb->add("&File/E&xit", FL_ALT + 'x', call<&DemoApp::exit_app>, this);

    auto edit = [&](const char *label, const int key, const Fl_Text_Editor::Key_Func fn, const int flags = 0) {
        // The item's user data is the editor key function to run.
        mb->add((std::string("&Edit/") + label).c_str(), key, [](Fl_Widget *, void *data) {
            const auto fn_ = reinterpret_cast<Fl_Text_Editor::Key_Func>(data);
            if (auto *e = dynamic_cast<FLTKRetro::Code_Editor *>(Fl::focus())) {
                fn_(0, e);
            }
        }, reinterpret_cast<void *>(fn), flags);
    };

    edit("&Undo", FL_ALT + FL_BackSpace, Fl_Text_Editor::kf_undo, FL_MENU_DIVIDER);
    edit("Cu&t", FL_SHIFT + FL_Delete, Fl_Text_Editor::kf_cut);
    edit("&Copy", FL_CTRL + FL_Insert, Fl_Text_Editor::kf_copy);
    edit("&Paste", FL_SHIFT + FL_Insert, Fl_Text_Editor::kf_paste);

    mb->add("&Search/&Find...", FL_CTRL + 'f', call<&DemoApp::find>, this);
    mb->add("&Run/&Compile", FL_ALT + FL_F + 9, call<&DemoApp::compile>, this);

    win_->add_window_menu();

    mb->add(THEMES_MENU, 0, nullptr, nullptr, FL_SUBMENU);
    mb->add("&Options/&Theme editor...", 0, call<&DemoApp::theme_editor>, this);
    mb->add("&Options/&Font...", 0, call<&DemoApp::font_dialog>, this);
    mb->add("&Options/&Layout...", 0, call<&DemoApp::layout_dialog>, this, FL_MENU_DIVIDER);

    themes_menu();

    // Check items (shown with "√"); the demo only remembers them.
    mb->add("&Options/&Auto save", 0, nullptr, nullptr, FL_MENU_TOGGLE | FL_MENU_VALUE);
    mb->add("&Options/Create &backups", 0, nullptr, nullptr, FL_MENU_TOGGLE);
    mb->add("&Options/&Syntax highlight", 0, nullptr, nullptr, FL_MENU_TOGGLE | FL_MENU_VALUE | FL_MENU_DIVIDER);

    // Hotkeys in forms are off by default (menus and the status line keep theirs).
    mb->add("&Options/Form &hotkeys", 0, [](Fl_Widget *w, void *data) {
        const Fl_Menu_Item *item = dynamic_cast<Fl_Menu_ *>(w)->mvalue();
        FLTKRetro::form_hotkeys(item && item->value());
        FLTKRetro::restyle_all();
        demo(data)->app_.save_settings();
    }, this, FL_MENU_TOGGLE | (FLTKRetro::form_hotkeys() ? FL_MENU_VALUE : 0));

    mb->add("&Help/&Keyboard...", FL_F + 1, call<&DemoApp::keys_help>, this);
    mb->add("&Help/&About...", 0, call<&DemoApp::about>, this);

    FLTKRetro::style(mb);
}

void DemoApp::build_status()
{
    FLTKRetro::Status_Line *s = win_->status_line();

    // App commands first; window keys come from Window_Keys so a changed
    // or disabled shortcut is shown correctly. The keys themselves are menu
    // shortcuts; these are click targets.
    s->add("~F1~ Help", 0, [this] { keys_help(); });
    s->add("~F2~ Save", 0, [this] { save_file(false); });
    s->add("~F3~ Open", 0, [this] { open_file(); });
    win_->add_window_hints();
    s->add("~F10~ Menu", 0, [this] { win_->menu_bar()->open(); });
}

void DemoApp::update_status()
{
    const FLTKRetro::Desktop *d = win_->desktop();
    if (const FLTKRetro::Pane *p = d->active_pane()) {
        if (const auto *e = dynamic_cast<FLTKRetro::Code_Editor *>(p->content())) {
            // ^^^ splitting an editor shows the same file
            doc_ = e->document();
        }
    }

    const int n = d->count();
    win_->status_line()->info(
        std::to_string(n) + (n == 1 ? " window" : " windows") + (d->zoomed() ? " (zoomed)" : ""));
}

FLTKRetro::Code_Editor *DemoApp::active_editor() const
{
    const FLTKRetro::Pane *p = win_->desktop()->active_pane();
    return p ? dynamic_cast<FLTKRetro::Code_Editor *>(p->content()) : nullptr;
}

// ---- Commands ----------------------------------------------------------------

void DemoApp::new_file()
{
    static int counter = 0;
    doc_ = std::make_shared<FLTKRetro::Document>();
    char name[32];
    std::snprintf(name, sizeof name, "NONAME%02d.CPP", counter++);
    doc_->name = name;
    win_->desktop()->open("editor");
}

void DemoApp::open_file()
{
    std::string path;
    if (!FLTKRetro::choose_file("Open a File", "*.{cpp,h,c,txt,md}", path)) {
        return;
    }

    std::ifstream in(path, std::ios::binary);
    if (!in) {
        FLTKRetro::message("Error", "Cannot open " + path);
        return;
    }

    std::stringstream ss;
    ss << in.rdbuf();
    doc_ = std::make_shared<FLTKRetro::Document>();
    doc_->name = path;
    doc_->set(ss.str());
    win_->desktop()->open("editor");
}

void DemoApp::save_file(const bool ask_name) const
{
    const FLTKRetro::Code_Editor *e = active_editor();
    if (!e) {
        win_->status_line()->message("No editor is active");
        return;
    }

    const std::shared_ptr<FLTKRetro::Document> &d = e->document();
    std::string path = d->name;
    if (ask_name || path.find('/') == std::string::npos) {
        if (!FLTKRetro::choose_file("Save File As", "*", path, true)) {
            return;
        }
    }

    std::ofstream out(path, std::ios::binary);
    out << d->get();
    if (!out) {
        FLTKRetro::message("Error", "Cannot write " + path);
        return;
    }

    d->name = path;
    d->modified(false);
    win_->status_line()->message("Saved " + path);
}

void DemoApp::exit_app()
{
    if (doc_->modified()) {
        const int r = FLTKRetro::ask("Confirm", doc_->name + " has changed. Save it?");
        if (r == 0) {
            save_file(false);
        }
        if (r < 0 || r == 2) {
            return;
        }
    }
    win_->hide();
}

void DemoApp::find()
{
    FLTKRetro::Code_Editor *e = active_editor();
    static std::string what = "FLTKRetro";
    if (!e || !FLTKRetro::input("Find", "Text to find", what) || what.empty()) {
        return;
    }

    int pos = 0;
    if (e->buffer()->search_forward(e->insert_position(), what.c_str(), &pos) ||
        e->buffer()->search_forward(0, what.c_str(), &pos)) {
        e->buffer()->select(pos, pos + static_cast<int>(what.size()));
        e->insert_position(pos + static_cast<int>(what.size()));
        e->show_insert_position();
    }
    else {
        win_->status_line()->message("Search string not found");
    }
}

FLTKRetro::Log_View *DemoApp::find_log() const
{
    for (const FLTKRetro::Pane *p : win_->desktop()->panes()) {
        if (auto *log = dynamic_cast<FLTKRetro::Log_View *>(p->content())) {
            return log;
        }
    }
    return nullptr;
}

void DemoApp::compile()
{
    FLTKRetro::Log_View *log = find_log();
    if (!log && win_->desktop()->open("output", FLTKRetro::Split_Dir::Rows, 0.7)) {
        log = find_log();
    }

    if (!log) {
        return;
    }

    log->append(FLTKRetro::Msg_Kind::Text, "Compiling " + doc_->name + ":");
    const int lines = doc_->text()->count_lines(0, doc_->text()->length()) + 1;
    log->append(FLTKRetro::Msg_Kind::Note, std::to_string(lines) + " lines, 0 warnings, 0 errors");
    win_->status_line()->message("Compile: success");
}

void DemoApp::set_scheme(const std::string &id)
{
    if (!FLTKRetro::set_scheme(id)) {
        return;
    }

    FLTKRetro::restyle_all();
    themes_menu();
    win_->status_line()->message(std::string("Scheme: ") + FLTKRetro::scheme().name);
    app_.save_settings();
}

// Options > Themes: one radio item per scheme, the current one set.
void DemoApp::themes_menu()
{
    FLTKRetro::Menu_Bar *mb = win_->menu_bar();
    mb->clear_submenu(mb->find_index(THEMES_MENU));
    for (const FLTKRetro::Scheme *s : FLTKRetro::schemes()) {
        const int flags = FL_MENU_RADIO | (s->id == FLTKRetro::scheme().id ? FL_MENU_VALUE : 0);
        mb->add((std::string(THEMES_MENU) + "/" + FLTKRetro::menu_escape(s->name)).c_str(), 0, scheme_cb, this, flags);
    }
}

void DemoApp::theme_editor()
{
    if (!FLTKRetro::edit_themes(app_.themes_dir())) {
        return;
    }

    themes_menu();
    win_->status_line()->message(std::string("Theme: ") + FLTKRetro::scheme().name);
    app_.save_settings();
}

void DemoApp::font_dialog()
{
    std::string id = FLTKRetro::font_face().id;
    int size = FLTKRetro::font_size();
    if (!FLTKRetro::choose_font(id, size)) {
        return;
    }
    set_font(id, size);
}

void DemoApp::set_font(const std::string &id, const int size)
{
    std::string error;
    if (!FLTKRetro::set_font(id, size, &error)) {
        FLTKRetro::message("Font", "Cannot use that font:\n" + error);
        return;
    }

    win_->refresh();   // every view again, on the new character grid
    update_status();
    win_->status_line()->message(std::string("Font: ") + FLTKRetro::font_face().name + ", " +
                                 std::to_string(FLTKRetro::font_size()) + " px");
    app_.save_settings();
}

void DemoApp::layout_dialog()
{
    std::string spec = win_->desktop()->layout();
    if (!FLTKRetro::input("Layout", "Layout (cols(a, b, ratio), rows(...), view names)", spec)) {
        return;
    }

    std::string error;
    if (!layout(spec, &error)) {
        FLTKRetro::message("Layout", "Cannot use that layout:\n" + error);
    }
    else {
        app_.save_settings();
    }
}

void DemoApp::keys_help()
{
    std::vector<FLTKRetro::Key_Line> lines = {
        {.key = "", .action = "Commands"},
        {.key = "F1", .action = "This help"},
        {.key = "F2", .action = "Save"},
        {.key = "F3", .action = "Open"},
        {.key = "Ctrl+F", .action = "Find"},
        {.key = "Alt+F9", .action = "Compile"},
        {.key = "Alt+X", .action = "Exit"},
    };
    const auto rest = FLTKRetro::standard_key_help(win_->window_keys());
    lines.insert(lines.end(), rest.begin(), rest.end());
    FLTKRetro::keys_help(lines);
}

void DemoApp::about()
{
    constexpr int W = 560, ART_H = 200;
    FLTKRetro::Dialog d(W, 0, "About");
    const int x = FLTKRetro::Dialog::client_x(), y = FLTKRetro::Dialog::client_y(), w = d.client_w();
    FLTKRetro::make_logo(x, y, w, ART_H, "FLTK RETRO");
    const std::string text = app_.info().title + " " + app_.info().version +
                             "\nA framework for Turbo Vision style apps on FLTK " +
                             std::to_string(FL_MAJOR_VERSION) + "." + std::to_string(FL_MINOR_VERSION) + "." +
                             std::to_string(FL_PATCH_VERSION) + "." +
                             "\nCopyright (c) 2026 Igal Alkon. BSD 2-Clause." +
                             "\nGraphics: " + (FLTKRetro::gl_built() ? "OpenGL" : "software");

    auto *info = new Fl_Box(x, y + ART_H + m::gap(), w, 4 * m::label_h());
    info->copy_label(text.c_str());
    info->align(FL_ALIGN_INSIDE | FL_ALIGN_CENTER);
    d.size(W, info->y() + info->h() + m::gap() + m::button_h() + m::content_y() + 4);

    // Center the single OK button.
    auto *ok = new FLTKRetro::Default_Button(
        (W - 12 * m::cell_w()) / 2,
        d.buttons_y(),
        12 * m::cell_w(),
        m::button_h(),
        "OK");

    ok->callback([](Fl_Widget *b, void *) {
        dynamic_cast<FLTKRetro::Dialog *>(b->window())->done(0);
    });

    d.end();
    d.run();
}
