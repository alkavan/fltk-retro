// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Main_Window.H>

#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cmath>
#include <string>
#include <cctype>
#include <vector>

namespace FLTKRetro {

// ---- Main_Window ------------------------------------------------------------

namespace {
// FLTK offers a shortcut to the widget under the mouse first, so a field
// labeled "Pass&word" in a pane would take Alt+W from the Window menu. The
// IDE gives the menu bar the first chance instead.
int dispatch(const int event, Fl_Window *w)
{
    if (event == FL_SHORTCUT && !Fl::modal() && !Fl::grab()) {
        if (const auto *mw = dynamic_cast<Main_Window *>(w)) {
            if (mw->menu_bar()->handle(FL_SHORTCUT)) {
                return 1;
            }
            // FLTK compares '&W' with the typed 'w' as is, so try the other case
            // too, as Fl::handle_ does for the rest of the window.
            if (auto *c = reinterpret_cast<unsigned char *>(const_cast<char *>(Fl::event_text()));
                c && isalpha(*c)) {
                const unsigned char typed = *c;
                *c = static_cast<unsigned char>(isupper(typed) ? tolower(typed) : toupper(typed));
                const int used = mw->menu_bar()->handle(FL_SHORTCUT);
                *c = typed;
                if (used) {
                    return 1;
                }
            }
        }
    }
    return Fl::handle_(event, w);
}
} // namespace

Main_Window::Main_Window(int w, int h, const char *title) : Fl_Double_Window(w, h, title)
{
    const int bar = metrics::bar_h();
    menu_ = new Menu_Bar(0, 0, w, bar);
    desktop_ = new Desktop(0, bar, w, h - 2 * bar);
    status_ = new Status_Line(0, h - bar, w, bar);
    end();
    resizable(desktop_);
    desktop_->on_relayout = [this]() { fit_desktop(); };
    desktop_->on_message = [this](const std::string &m) { status_->message(m); };
    fit_desktop();
    Fl::event_dispatch(dispatch);
}

Main_Window::~Main_Window() { Fl::remove_timeout(grow_cb, this); }

Size Main_Window::min_window_size() const
{
    const auto [w, h] = desktop_->min_size();
    return {.w = w, .h = h + 2 * metrics::bar_h() + (toolbar_ ? toolbar_->h() : 0)};
}

// The bars and the desktop between them, on the current metrics.
void Main_Window::place() const
{
    const int bar = metrics::bar_h();
    const int top = bar + (toolbar_ ? toolbar_->h() : 0);
    menu_->resize(0, 0, w(), bar);
    if (toolbar_) {
        toolbar_->resize(0, bar, w(), toolbar_->h());
    }
    desktop_->resize(0, top, w(), h() - top - bar);
    status_->resize(0, h() - bar, w(), bar);
}

void Main_Window::set_toolbar(Fl_Widget *bar)
{
    if (!bar || toolbar_) {
        return;
    }
    toolbar_ = bar;
    add(bar);
    place();
    init_sizes();
    fit_desktop();
}

void Main_Window::fit_desktop()
{
    const auto [w_, h_] = min_window_size();
    size_range(w_, h_);
    if (w() < w_ || h() < h_) {
        size(std::max(w(), w_), std::max(h(), h_));
    }
}

void Main_Window::grow_cb(void *data)
{
    auto *win = static_cast<Main_Window *>(data);
    win->fit_desktop();
}

void Main_Window::resize(const int nx, const int ny, const int nw, const int nh)
{
    const auto [w_, h_] = min_window_size();

    if ((nw < w_ || nh < h_) && shown()) {
        // A window manager keeps to size_range(); without one, or when the
        // system forced it, the window is smaller than the layout needs: take
        // the size, then grow it back once this resize is handled.
        Fl_Double_Window::resize(nx, ny, nw, nh);
        Fl::add_timeout(0.0, grow_cb, this);
        return;
    }

    Fl_Double_Window::resize(nx, ny, std::max(nw, w_), std::max(nh, h_));
}

void Main_Window::refresh()
{
    place();
    init_sizes();
    desktop_->rebuild();
    restyle_all();   // a toolbar may change its height here
    place();
    init_sizes();
    fit_desktop();
    redraw();
}

namespace {
Desktop *desk(void *data) { return static_cast<Main_Window *>(data)->desktop(); }

// The label Fl_Menu_::add() stores for menu_escape(label): '&' stays doubled.
std::string item_label(const std::string &label)
{
    std::string out;
    for (const char c : label) {
        out += c == '&' ? std::string("&&") : std::string(1, c);
    }
    return out;
}

void change_view_cb(Fl_Widget *w, void *data)
{
    // The item's user data is the main window; its label is the kind's label.
    const Fl_Menu_Item *item = dynamic_cast<Fl_Menu_ *>(w)->mvalue();
    for (Desktop *d = desk(data); const std::string &k : d->kinds()) {
        if (item && item->label() && item_label(d->kind_label(k)) == item->label()) {
            d->change_kind(k);
        }
    }
}

} // namespace

void Main_Window::add_window_menu(const char *title, const Window_Keys &keys)
{
    keys_ = keys;
    const std::string t = std::string(title) + "/";
    auto add = [&](const char *label, const int key, Fl_Callback *cb, const int flags = 0) {
        menu_->add((t + label).c_str(), key, cb, this, flags);
    };
    add("Split &Vertically  (side by side)", keys.split_columns,
        [](Fl_Widget *, void *d) { desk(d)->split(Split_Dir::Columns); });
    add("Split &Horizontally (stacked)", keys.split_rows,
        [](Fl_Widget *, void *d) { desk(d)->split(Split_Dir::Rows); }, FL_MENU_DIVIDER);
    add("&Zoom", keys.zoom, [](Fl_Widget *, void *d) { desk(d)->zoom(); });
    add("&Next", keys.next, [](Fl_Widget *, void *d) { desk(d)->next(1); });
    add("&Previous", keys.previous, [](Fl_Widget *, void *d) { desk(d)->next(-1); });
    add("S&wap with Next", keys.swap, [](Fl_Widget *, void *d) { desk(d)->swap_next(); });
    add("Swap with Previou&s", keys.swap_previous,
        [](Fl_Widget *, void *d) { desk(d)->swap_previous(); });
    add("&Rotate Split", keys.rotate, [](Fl_Widget *, void *d) { desk(d)->rotate(); });
    add("&Equal Sizes", keys.equalize, [](Fl_Widget *, void *d) { desk(d)->equalize(); }, FL_MENU_DIVIDER);
    for (const std::string &k : desktop_->kinds()) {
        menu_->add((t + "Change Vie&w/" + menu_escape(desktop_->kind_label(k))).c_str(), 0, change_view_cb, this);
    }
    add("&Close", keys.close, [](Fl_Widget *, void *d) { desk(d)->close_active(); });
    add("Close &All", keys.close_all, [](Fl_Widget *, void *d) { desk(d)->close_all(); });
}


// ---- Shortcuts, status hints, and keyboard help -----------------------------

std::string shortcut_text(const int shortcut)
{
    if (shortcut == 0) {
        return {};
    }

    std::string out;
    if (shortcut & FL_CTRL) {
        out += "Ctrl+";
    }
    if (shortcut & FL_ALT) {
        out += "Alt+";
    }
    if (shortcut & FL_SHIFT) {
        out += "Shift+";
    }
    if (shortcut & FL_META) {
        out += "Meta+";
    }

    if (const int key = shortcut & FL_KEY_MASK;
        key >= FL_F && key <= FL_F_Last) {
        out += "F" + std::to_string(key - FL_F);
    }
    else if (key == FL_Escape) {
        out += "Esc";
    }
    else if (key == FL_BackSpace) {
        out += "Backspace";
    }
    else if (key == FL_Delete) {
        out += "Delete";
    }
    else if (key == FL_Insert) {
        out += "Insert";
    }
    else if (key == FL_Enter || key == FL_KP_Enter) {
        out += "Enter";
    }
    else if (key == FL_Tab) {
        out += "Tab";
    }
    else if (key == FL_Left) {
        out += "Left";
    }
    else if (key == FL_Right) {
        out += "Right";
    }
    else if (key == FL_Up) {
        out += "Up";
    }
    else if (key == FL_Down) {
        out += "Down";
    }
    else if (key == FL_Home) {
        out += "Home";
    }
    else if (key == FL_End) {
        out += "End";
    }
    else if (key == FL_Page_Up) {
        out += "Page Up";
    }
    else if (key == FL_Page_Down) {
        out += "Page Down";
    }
    else if (key >= 32 && key < 127) {
        out += static_cast<char>(key);
    }
    else {
        out += '?';
    }
    return out;
}

namespace {

struct Hint_Spec {
    int Window_Keys::* member;
    const char *label;
    void (*run)(Desktop *);
};

const Hint_Spec kStatus_hints[] = {
    {.member = &Window_Keys::zoom, .label = "Zoom", .run = [](Desktop *d) { d->zoom(); }},
    {.member = &Window_Keys::next, .label = "Next", .run = [](Desktop *d) { d->next(1); }},
    {.member = &Window_Keys::swap, .label = "Swap", .run = [](Desktop *d) { d->swap_next(); }},
    {.member = &Window_Keys::split_columns, .label = "VSplit", .run = [](Desktop *d) { d->split(Split_Dir::Columns); }},
    {.member = &Window_Keys::close, .label = "Close", .run = [](Desktop *d) { d->close_active(); }},
    {.member = &Window_Keys::rotate, .label = "Rotate", .run = [](Desktop *d) { d->rotate(); }},
    {.member = &Window_Keys::equalize, .label = "Equal", .run = [](Desktop *d) { d->equalize(); }},
    {.member = &Window_Keys::close_all, .label = "CloseAll", .run = [](Desktop *d) { d->close_all(); }},
};

} // namespace

std::vector<std::string> window_status_hints(const Window_Keys &keys)
{
    std::vector<std::string> out;
    for (const Hint_Spec &h : kStatus_hints) {
        if (const int key = keys.*(h.member); key != 0) {
            out.push_back("~" + shortcut_text(key) + "~ " + h.label);
        }
    }
    return out;
}

void Main_Window::add_window_hints() const
{
    for (const auto &[member_, label_, run_] : kStatus_hints) {
        if (const int key = keys_.*(member_); key != 0) {
            Desktop *d = desktop_;
            const auto run = run_;
            status_->add("~" + shortcut_text(key) + "~ " + label_, 0, [d, run] { run(d); });
        }
    }
}

std::vector<Key_Line> standard_key_help(const Window_Keys &keys)
{
    std::vector<Key_Line> out;
    auto heading = [&](const char *title) { out.push_back({.key = "", .action = title}); };
    auto row = [&](const std::string &key, const std::string &action) { out.push_back({.key = key, .action = action}); };
    auto keyed = [&](const int key, const char *action) {
        if (key != 0) {
            row(shortcut_text(key), action);
        }
    };

    heading("Panes");
    keyed(keys.split_columns, "Split vertically (side by side)");
    keyed(keys.split_rows, "Split horizontally (stacked)");
    keyed(keys.zoom, "Zoom the active pane");
    keyed(keys.next, "Next pane");
    keyed(keys.previous, "Previous pane");
    keyed(keys.swap, "Swap with the next pane");
    keyed(keys.swap_previous, "Swap with the previous pane");
    keyed(keys.rotate, "Rotate the split (columns or rows)");
    keyed(keys.equalize, "Make the panes equal sizes");
    keyed(keys.close, "Close the active pane");
    keyed(keys.close_all, "Close every pane");
    row("Alt+1..9", "Activate a pane by number");
    row("Mouse", "Drag a border to resize the panes");

    heading("Menu");
    row("F10", "Open the menu bar");
    row("Alt+letter", "Open a menu");

    heading("Dialogs");
    row("Enter", "The default button");
    row("Esc", "Close the dialog");

    heading("The main window");
    row("Esc", "Ignored; it does not close the window");

    heading("Editing");
    row("Alt+Backspace", "Undo");
    row("Shift+Delete", "Cut");
    row("Ctrl+Insert", "Copy");
    row("Shift+Insert", "Paste");

    heading("Navigation");
    row("Arrow keys", "Move the caret");
    row("Home, End", "Start or end of the line");
    row("Page Up, Page Down", "Previous or next page");
    row("Ctrl+Left, Ctrl+Right", "Previous or next word");

    return out;
}

namespace {

int column_height(const std::vector<Key_Line> &col, const int row, const int gap)
{
    int h = 0;
    bool first = true;
    for (const auto &[key_, action_] : col) {
        if (key_.empty() && !first) {
            h += gap;
        }
        h += row;
        first = false;
    }
    return h;
}

// Pack sections into two columns, left first, splitting where the line count
// of the left side reaches half the total so the two sides stay close in height.
void pack_columns(const std::vector<Key_Line> &lines, std::vector<Key_Line> &left,
                  std::vector<Key_Line> &right)
{
    struct Section {
        std::vector<Key_Line> lines;
    };
    std::vector<Section> sections;
    for (const Key_Line &ln : lines) {
        if (ln.key.empty() || sections.empty()) {
            sections.push_back({{ln}});
        }
        else {
            sections.back().lines.push_back(ln);
        }
    }

    int total = 0;
    for (const auto &[lines_] : sections) {
        total += static_cast<int>(lines_.size());
    }

    std::size_t split = sections.size();
    int acc = 0;
    for (std::size_t i = 0; i < sections.size(); ++i) {
        if (i > 0 && acc >= (total + 1) / 2) {
            split = i;
            break;
        }
        acc += static_cast<int>(sections[i].lines.size());
    }

    auto append = [](std::vector<Key_Line> &col, const std::vector<Section> &secs,
                     const std::size_t a, const std::size_t b) {
        for (std::size_t i = a; i < b; ++i) {
            col.insert(col.end(), secs[i].lines.begin(), secs[i].lines.end());
        }
    };
    append(left, sections, 0, split);
    append(right, sections, split, sections.size());
}

int column_width(const std::vector<Key_Line> &col, int &key_w)
{
    const int pad = 2 * metrics::cell_w();
    int action_w = 0, head_w = 0;
    key_w = 0;
    for (const auto &[key_, action_] : col) {
        if (key_.empty()) {
            head_w = std::max(head_w, static_cast<int>(std::lround(fl_width(action_.c_str()))));
        }
        else {
            key_w = std::max(key_w, static_cast<int>(std::lround(fl_width(key_.c_str()))));
            action_w = std::max(action_w, static_cast<int>(std::lround(fl_width(action_.c_str()))));
        }
    }
    return std::max(head_w, key_w + pad + action_w);
}

class Keys_Help_Box : public Fl_Widget {
public:
    std::vector<Key_Line> left, right;
    int left_key_w = 0;
    int left_col_w = 0;
    int right_key_w = 0;
    int col_gap = 0;

    Keys_Help_Box(const int x, const int y, const int w, const int h)
    : Fl_Widget(x, y, w, h) { box(FL_NO_BOX); }

    void draw() override
    {
        fl_font(font(), font_size());
        const int row = metrics::row_h();
        const int gap = metrics::gap();
        const int pad = 2 * metrics::cell_w();
        const int base = y() + (row + fl_height()) / 2 - fl_descent();

        auto draw_col = [&](const std::vector<Key_Line> &col, const int x0, const int key_w) {
            int iy = 0;
            bool first = true;
            for (const auto &[key_, action_] : col) {
                if (key_.empty() && !first) {
                    iy += gap;
                }
                const int by = base + iy;
                if (key_.empty()) {
                    fl_color(fl(Role::DialogTitle));
                    fl_draw(action_.c_str(), x0, by);
                }
                else {
                    fl_color(fl(Role::Hotkey));
                    fl_draw(key_.c_str(), x0, by);
                    fl_color(fl(Role::DialogText));
                    fl_draw(action_.c_str(), x0 + key_w + pad, by);
                }
                iy += row;
                first = false;
            }
        };

        draw_col(left, x(), left_key_w);
        if (!right.empty()) {
            draw_col(right, x() + left_col_w + col_gap, right_key_w);
        }
    }
};

} // namespace

void keys_help(const std::vector<Key_Line> &lines, const char *title)
{
    fl_font(font(), font_size());
    const int row = metrics::row_h();
    const int gap = metrics::gap();
    const int col_gap = 4 * metrics::cell_w();

    std::vector<Key_Line> left, right;
    pack_columns(lines, left, right);

    int left_key_w = 0, right_key_w = 0;
    const int left_col_w = column_width(left, left_key_w);
    const int right_col_w = right.empty() ? 0 : column_width(right, right_key_w);
    const int content_h = std::max(column_height(left, row, gap), column_height(right, row, gap));
    const int content_w = right.empty() ? left_col_w : left_col_w + col_gap + right_col_w;
    const int dlg_w = content_w + 2 * Dialog::client_x();
    const int dlg_h = Dialog::client_y() + content_h + gap + metrics::button_h() + metrics::content_y() + 4;

    Dialog d(dlg_w, dlg_h, title ? title : "Keyboard");
    auto *box = new Keys_Help_Box(Dialog::client_x(), Dialog::client_y(), d.client_w(), content_h);
    box->left = std::move(left);
    box->right = std::move(right);
    box->left_key_w = left_key_w;
    box->left_col_w = left_col_w;
    box->right_key_w = right_key_w;
    box->col_gap = col_gap;
    d.add_buttons({"&OK"});
    d.end();
    d.run();
}

int Main_Window::handle(const int event)
{
    if (event == FL_SHORTCUT && Fl::event_state(FL_ALT) && !Fl::event_state(FL_CTRL | FL_SHIFT)) {
        if (const int k = Fl::event_key();
            k >= '1' && k <= '9' && desktop_->activate_number(k - '0')) {
            return 1;
        }
    }
    if (Fl_Double_Window::handle(event)) {
        return 1;
    }
    // An unused Esc would reach the window callback, which closes the window.
    return event == FL_SHORTCUT && Fl::event_key() == FL_Escape ? 1 : 0;
}

} // namespace FLTKRetro
