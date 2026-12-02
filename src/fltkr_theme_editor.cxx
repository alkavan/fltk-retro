// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/fltkr_theme_editor.H>

#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/FLTKRetro_Menu_Bar.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/fltkr_theme_file.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Tree.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>

namespace FLTKRetro {
namespace {

namespace m = metrics;

// The 16 colors as a 4 x 4 grid of named swatches. Click or use the arrow
// keys; the chosen one has a frame in the contrasting color (two when the
// picker has the focus). A color the theme changed has a * after its name.
class Palette_Picker : public Fl_Widget, public Themed {
public:
    static constexpr int COLS = 4;

    Palette_Picker(const int x, const int y, const int w, const int h) : Fl_Widget(x, y, w, h) {}

    static int cell_w() { return 10 * m::cell_w(); }
    static int cell_h() { return 2 * m::char_h() + 8; }

    [[nodiscard]] Color value() const { return value_; }
    void value(const Color c)
    {
        value_ = c;
        redraw();
    }

    void apply_theme() override { redraw(); }

    int handle(const int event) override
    {
        switch (event) {
        case FL_PUSH: {
            const int col = (Fl::event_x() - x()) / cell_w(), row = (Fl::event_y() - y()) / cell_h();
            if (col < 0 || col >= COLS || row < 0 || row >= COLS) {
                return 1;
            }
            take_focus();
            pick(row * COLS + col);
            return 1;
        }
        case FL_FOCUS:
        case FL_UNFOCUS:
            redraw();
            return 1;
        case FL_KEYBOARD: {
            const int i = index(value_);
            switch (Fl::event_key()) {
            case FL_Left: pick(i % COLS ? i - 1 : i); return 1;
            case FL_Right: pick(i % COLS != COLS - 1 ? i + 1 : i); return 1;
            case FL_Up: pick(i >= COLS ? i - COLS : i); return 1;
            case FL_Down: pick(i + COLS < PALETTE_SIZE ? i + COLS : i); return 1;
            default: return 0;
            }
        }
        default:
            return Fl_Widget::handle(event);
        }
    }

    void draw() override
    {
        fl_font(font(), font_size());
        for (int i = 0; i < PALETTE_SIZE; ++i) {
            const Color c = color_at(i);
            const int cx = x() + (i % COLS) * cell_w(), cy = y() + (i / COLS) * cell_h();
            fl_rectf(cx, cy, cell_w() - 1, cell_h() - 1, fl_rgb(c));
            fl_color(contrast_ink(rgb(c)));

            // "LightMagenta" in two lines: "Light" / "Magenta".
            std::string first = name(c), second;
            for (size_t k = 1; k < first.size(); ++k) {
                if (std::isupper(static_cast<unsigned char>(first[k]))) {
                    second = first.substr(k);
                    first.resize(k);
                    break;
                }
            }

            if (palette_overridden(scheme(), c)) {   // the theme being edited is the current one
                (second.empty() ? first : second) += " *";
            }

            const int line = m::char_h();
            const int top = cy + (cell_h() - 1 - (second.empty() ? 1 : 2) * line) / 2;
            fl_draw(first.c_str(), cx, top, cell_w() - 1, line, FL_ALIGN_CENTER);

            if (!second.empty()) {
                fl_draw(second.c_str(), cx, top + line, cell_w() - 1, line, FL_ALIGN_CENTER);
            }

            if (c == value_) {
                fl_rect(cx + 2, cy + 2, cell_w() - 5, cell_h() - 5);
                if (Fl::focus() == this) {
                    fl_rect(cx + 4, cy + 4, cell_w() - 9, cell_h() - 9);
                }
            }
        }
    }

private:
    void pick(const int i)
    {
        if (color_at(i) == value_) {
            return;
        }
        value(color_at(i));
        do_callback();
    }

    Color value_ = Color::Black;
};

// The role list: the arrow keys choose the role too (Fl_Tree only moves its
// keyboard focus).
class Role_Tree : public Fl_Tree {
public:
    Role_Tree(int x, int y, int w, int h, const char *l) : Fl_Tree(x, y, w, h, l) {}
    int handle(const int event) override
    {
        const int r = Fl_Tree::handle(event);
        if (event == FL_KEYBOARD && Fl::focus() == this) {
            if (Fl_Tree_Item *f = get_item_focus(); f && !f->is_selected()) {
                select_only(f, 1);
            }
        }
        return r;
    }
};

struct Editor {
    std::string dir;
    Dialog *dialog = nullptr;
    Fl_Choice *themes = nullptr;
    Role_Tree *roles = nullptr;
    Palette_Picker *picker = nullptr;
    Fl_Box *title_box = nullptr, *key_box = nullptr, *info = nullptr;
    Fl_Button *remove = nullptr;
    Fl_Input *hex = nullptr;                                 // the color's #RRGGBB
    Fl_Spinner *channels[3] = {nullptr, nullptr, nullptr};   // its red, green, blue
    Fl_Button *reset_color = nullptr;                        // palette entries
    Fl_Button *edit_color = nullptr;                         // roles: go to the entry
    Fl_Box *color_box = nullptr;
    Fl_Tree_Item *palette_items[PALETTE_SIZE] = {};
    std::string title_text, key_text, info_text, info_path, color_text;
    Scheme work;                 // the theme being edited, shown live
    std::string saved;           // its file text when loaded or saved
    Role role = Role::Desktop;
    bool palette_mode = false;   // a palette color is selected, not a role
    bool changed = false;        // the theme list or the files changed

    [[nodiscard]] bool modified() const { return theme_text(work) != saved; }
    [[nodiscard]] bool is_default() const { return builtin_scheme(work.id) != nullptr; }

    void preview() const
    {
        use_scheme(work);
        restyle_all();
    }

    void fill_themes() const
    {
        themes->clear();
        int current = 0;
        for (size_t i = 0; i < schemes().size(); ++i) {
            themes->add(menu_escape(schemes()[i]->name).c_str());
            if (schemes()[i]->id == work.id) {
                current = static_cast<int>(i);
            }
        }
        themes->value(current);
    }

    // Tree items: roles carry their index, palette colors PALETTE_ITEM + index.
    static constexpr intptr_t PALETTE_ITEM = 1000;

    void fill_roles()
    {
        roles->clear_children(roles->root());
        Fl_Tree_Item *group = nullptr, *first = nullptr;
        const char *group_name = nullptr;
        for (int i = 0; i < ROLE_COUNT; ++i) {
            const auto r = static_cast<Role>(i);
            if (role_group(r) != group_name) {
                group_name = role_group(r);
                group = roles->add(roles->root(), group_name);
            }
            Fl_Tree_Item *item = roles->add(group, role_label(r).c_str());
            item->user_data(reinterpret_cast<void *>(static_cast<intptr_t>(i)));
            if (!first) {
                first = item;
            }
        }
        group = roles->add(roles->root(), "Palette");
        for (int i = 0; i < PALETTE_SIZE; ++i) {
            palette_items[i] = roles->add(group, name(color_at(i)));
            palette_items[i]->user_data(reinterpret_cast<void *>(PALETTE_ITEM + i));
        }
        roles->select(first, 0);
        roles->set_item_focus(first);
    }

    // The theme to edit: the one of that id as its file has it.
    void load(const std::string &id)
    {
        const Scheme *s = find_scheme(id);
        if (!s) {
            s = schemes().front();
        }
        work = *s;
        saved = theme_text(work);
        fill_themes();
        show_role();
        preview();
    }

    void show_role()
    {
        if (palette_mode) {
            const Color c = picker->value();
            title_text = std::string("Palette color ") + name(c);
            key_text = std::string("palette.") + name(c) + " = " + rgb_text(work.palette[index(c)]);
        }
        else {
            title_text = role_label(role);
            key_text = role_key(role) + " = " + name(work.roles[static_cast<int>(role)]);
            picker->value(work.roles[static_cast<int>(role)]);
        }
        
        title_box->label(title_text.c_str());
        key_box->label(key_text.c_str());
        show_color();
        remove->label(is_default() ? "Reset" : "Delete");
        info_text = work.description.empty() ? "" : work.description + "\n";
        info_text += "File: " + work.id + ".theme" + (modified() ? " (changed)" : "");
        info_path = dir.empty() ? std::string("(no themes folder)") : theme_path(dir, work.id);
        info->label(info_text.c_str());
        info->tooltip(info_path.c_str());
        dialog->redraw();
    }

    // The RGB row: the picked color's value in the theme being edited. It
    // can be changed when a palette entry is selected; for a role it is
    // shown, with a button to go to that entry.
    void show_color()
    {
        const Color c = picker->value();
        const unsigned v = work.palette[index(c)], base = base_rgb(work, c);

        if (Fl::focus() != hex) {   // not while the user types in it
            hex->value(rgb_text(v).c_str());
        }

        for (int k = 0; k < 3; ++k) {
            channels[k]->value((v >> (16 - 8 * k)) & 255);
        }

        for (Fl_Widget *row[] = {hex, channels[0], channels[1], channels[2]}; Fl_Widget *w : row) {
            if (palette_mode) {
                w->activate();
            }
            else {
                w->deactivate();
            }
        }

        const char *was = base == standard_rgb(c) ? "Standard" : "Base";
        if (!palette_mode) {
            color_text = std::string(name(c)) + " = " + rgb_text(v);
        }
        else if (v == base) {
            color_text = std::string(was) + " " + name(c);
        }
        else {
            color_text = std::string(was) + ": " + rgb_text(base);
        }

        color_box->label(color_text.c_str());
        if (palette_mode) {
            edit_color->hide();
            reset_color->show();
        }
        else {
            reset_color->hide();
            edit_color->show();
        }

        if (v == base) {
            reset_color->deactivate();
        }
        else {
            reset_color->activate();
        }

        for (int i = 0; i < PALETTE_SIZE; ++i) {
            const Color p = color_at(i);
            const bool overridden = palette_overridden(work, p);
            const std::string l = std::string(name(p)) + (overridden ? " *" : "");
            if (l != palette_items[i]->label()) {
                palette_items[i]->label(l.c_str());
            }
        }
        roles->redraw();
    }

    void set_color(const unsigned v)
    {
        unsigned &slot = work.palette[index(picker->value())];
        if (slot == v) {
            return;
        }
        slot = v;
        preview();
        show_role();
    }

    // Unsaved changes: save them? False when the user cancels.
    bool settle(const bool can_cancel)
    {
        if (!modified()) {
            return true;
        }

        const std::vector<std::string> buttons = can_cancel
            ? std::vector<std::string>{"Yes", "No", "Cancel"}
            : std::vector<std::string>{"Yes", "No"};

        const int r = ask("Theme Editor", "Save the changes to " + work.name + "?", buttons);
        if (r == 0) {
            return save_as(work.id, work.name);
        }
        
        return r == 1 || (!can_cancel && r < 0);
    }

    bool save_as(const std::string &id, const std::string &name)
    {
        if (dir.empty()) {
            message("Theme Editor", "There is no themes folder to save to.");
            return false;
        }

        Scheme s = work;
        s.id = id;
        s.name = name;

        std::string error;
        if (!write_theme_file(theme_path(dir, id), s, &error)) {
            message("Theme Editor", "Cannot save the theme:\n" + error);
            return false;
        }

        changed = true;
        load_themes(dir);
        work = s;
        load(id);

        return true;
    }

    static Editor *of(void *data) { return static_cast<Editor *>(data); }

    static void theme_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        const int i = e->themes->value();
        if (i < 0 || i >= static_cast<int>(schemes().size())) {
            return;
        }
        const std::string id = schemes()[static_cast<size_t>(i)]->id;
        if (id == e->work.id || !e->settle(true)) {
            e->fill_themes();   // back to the theme being edited
            return;
        }
        e->load(id);
    }

    static void role_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        const Fl_Tree_Item *item = e->roles->callback_item();
        if (!item || e->roles->callback_reason() != FL_TREE_REASON_SELECTED
            || item->has_children() || item->depth() < 2) {
            return;
        }

        const auto i = reinterpret_cast<intptr_t>(item->user_data());
        e->palette_mode = i >= PALETTE_ITEM;
        if (e->palette_mode) {
            e->picker->value(color_at(static_cast<int>(i - PALETTE_ITEM)));
        }
        else {
            e->role = static_cast<Role>(i);
        }
        e->show_role();
    }

    // A swatch picked: the role's color, or the palette color to edit.
    static void color_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        if (e->palette_mode) {
            Fl_Tree_Item *item = e->palette_items[index(e->picker->value())];
            e->roles->select_only(item, 0);
            e->roles->set_item_focus(item);
            e->roles->show_item(item);
        }
        else {
            e->work.roles[static_cast<int>(e->role)] = e->picker->value();
            e->preview();
        }
        e->show_role();
    }

    static void hex_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        unsigned v = 0;
        if (parse_rgb(e->hex->value(), &v)) {
            e->set_color(v);
        }
        if (Fl::callback_reason() == FL_REASON_LOST_FOCUS) {   // tidy up what was typed
            e->hex->value(rgb_text(e->work.palette[index(e->picker->value())]).c_str());
        }

    }

    static void channel_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        unsigned v = 0;
        for (const Fl_Spinner *c : e->channels) {
            v = (v << 8) | static_cast<unsigned>(std::clamp(static_cast<int>(c->value()), 0, 255));
        }
        e->set_color(v);
    }

    static void reset_color_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        e->set_color(base_rgb(e->work, e->picker->value()));
    }

    // From a role to its color's palette entry, ready to type a value.
    static void edit_color_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        Fl_Tree_Item *item = e->palette_items[index(e->picker->value())];
        e->palette_mode = true;
        e->roles->select_only(item, 0);
        e->roles->set_item_focus(item);
        e->roles->show_item(item);
        e->show_role();
        e->hex->take_focus();
        e->hex->insert_position(0, e->hex->size());
    }

    static void save_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        e->save_as(e->work.id, e->work.name);
    }

    static void save_as_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        std::string name = e->work.name + " (mine)";
        if (!input("Save Theme As", "Name of the new theme", name)) {
            return;
        }

        const std::string id = theme_id(name);
        if (id.empty()) {
            message("Save Theme As", "The name needs a letter or digit.");
            return;
        }

        if (builtin_scheme(id)) {
            message("Save Theme As", id + " is a default theme; use Save for it.");
            return;
        }

        if (std::error_code ec; std::filesystem::exists(theme_path(e->dir, id), ec)
            && ask(
                "Save Theme As", "There is a theme " + id + " already. Replace it?",
                {"Replace", "Cancel"}) != 0) {
            return;
        }
        e->work.description = "Made from " + e->work.name;
        e->save_as(id, name);
    }

    static void revert_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        e->load(e->work.id);
    }

    static void remove_cb(Fl_Widget *, void *data)
    {
        Editor *e = of(data);
        const std::string path = theme_path(e->dir, e->work.id);

        if (const Scheme *b = builtin_scheme(e->work.id)) {
            if (ask("Reset Theme", "Give " + e->work.name + " its built-in colors again?\n("
                + e->work.id + ".theme)", {"Reset", "Cancel"}) != 0) {
                return;
            }
            e->work = *b;
            e->save_as(b->id, b->name);
            return;
        }

        if (ask("Delete Theme", "Delete the theme " + e->work.name + "?\n(" + e->work.id + ".theme)",
                {"Delete", "Cancel"}) != 0) {
            return;
        }

        if (std::error_code ec; !std::filesystem::remove(path, ec)) {
            message("Delete Theme", "Cannot delete " + path);
            return;
        }

        e->changed = true;
        load_themes(e->dir);
        e->load("classic");
    }
};

} // namespace

bool edit_themes(const std::string &dir)
{
    const std::string before = scheme().id;
    const int cw = m::cell_w();
    const int left_w = 36 * cw, right_w = Palette_Picker::COLS * Palette_Picker::cell_w();
    const int w = left_w + 2 * cw + right_w + 2 * m::dialog_x();
    Dialog d(w, 0, "Theme Editor");
    Editor e;
    e.dir = dir;
    e.dialog = &d;

    Form left(Dialog::client_x(), Dialog::client_y(), left_w);
    e.themes = left.field<Fl_Choice>("Theme");
    e.themes->callback(Editor::theme_cb, &e);

    const int right_x = Dialog::client_x() + left_w + 2 * cw;
    Form right(right_x, left.y(), right_w);
    e.title_box = label(right.x(), right.y(), right_w, "");
    right.skip(m::label_h());
    e.key_box = label(right.x(), right.y(), right_w, "");
    right.skip(m::label_h() + m::gap());
    const int grid_h = Palette_Picker::COLS * Palette_Picker::cell_h();
    e.picker = new Palette_Picker(right.x(), right.y(), right_w, grid_h);
    e.picker->callback(Editor::color_cb, &e);
    right.skip(grid_h + m::gap());

    // The picked color's RGB value: #RRGGBB and red, green, blue.
    const int hex_w = 9 * cw, channel_w = (right_w - hex_w - 3 * cw) / 3;
    Form hex_column(right.x(), right.y(), hex_w);
    e.hex = hex_column.field<Fl_Input>("RGB");
    e.hex->maximum_size(7);
    e.hex->when(FL_WHEN_CHANGED | FL_WHEN_RELEASE_ALWAYS);
    e.hex->callback(Editor::hex_cb, &e);
    static constexpr const char *const channel_names[3] = {"Red", "Green", "Blue"};
    for (int k = 0; k < 3; ++k) {
        Form column(right.x() + hex_w + cw + k * (channel_w + cw), right.y(), channel_w);
        Fl_Spinner *c = e.channels[k] = column.field<Fl_Spinner>(channel_names[k]);
        c->type(FL_INT_INPUT);
        c->range(0, 255);
        c->step(1);
        c->callback(Editor::channel_cb, &e);
    }
    right.skip(hex_column.y() - right.y());
    const int color_bw = std::max(button_width("Reset color"), button_width("Edit palette color"));
    e.reset_color = button(right.x(), right.y(), "Reset color", Editor::reset_color_cb, &e, color_bw);
    e.edit_color = button(right.x(), right.y(), "Edit palette color", Editor::edit_color_cb, &e, color_bw);
    e.color_box = label(
        right.x() + color_bw + cw, right.y() + (m::button_h() - m::label_h()) / 2,
        right_w - color_bw - cw, "");
    right.skip(m::button_h() + m::gap());

    e.info = new Fl_Box(right.x(), right.y(), right_w, 3 * m::label_h());
    e.info->align(FL_ALIGN_INSIDE | FL_ALIGN_TOP_LEFT | FL_ALIGN_WRAP | FL_ALIGN_CLIP);
    right.skip(3 * m::label_h());

    e.roles = left.field<Role_Tree>("Roles", right.y() - left.y() - m::label_h());
    e.roles->showroot(0);
    e.roles->selectmode(FL_TREE_SELECT_SINGLE);
    e.roles->callback(Editor::role_cb, &e);

    d.size(w, left.y() + m::gap() + m::button_h() + m::content_y() + 4);
    int bx = Dialog::client_x();
    auto add = [&](const char *l, Fl_Callback *cb) {
        Fl_Button *b = button(bx, d.buttons_y(), l, cb, &e, std::max(button_width(l), button_width("Delete")));
        bx += b->w() + m::gap();
        return b;
    };
    d.begin();
    add("Save", Editor::save_cb);
    add("Save as...", Editor::save_as_cb);
    add("Revert", Editor::revert_cb);
    e.remove = add("Delete", Editor::remove_cb);
    d.end();
    d.add_buttons({"Close"});
    d.end();

    e.fill_roles();
    e.load(before);
    e.roles->take_focus();
    d.run();
    e.settle(false);

    // The theme picked, with its saved colors.
    if (!set_scheme(e.work.id)) {
        set_scheme("classic");
    }

    restyle_all();
    return e.changed || scheme().id != before;
}

} // namespace FLTKRetro
