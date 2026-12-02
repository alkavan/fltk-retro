// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Main_Window.H>

#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>
#include "common.h"

#include <FL/Fl.H>

#include <algorithm>
#include <string>
#include <cctype>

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
    return {.w = w, .h = h + 2 * metrics::bar_h()};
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
    const int bar = metrics::bar_h();
    menu_->resize(0, 0, w(), bar);
    status_->resize(0, h() - bar, w(), bar);
    desktop_->resize(0, bar, w(), h() - 2 * bar);
    init_sizes();
    desktop_->rebuild();
    restyle_all();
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

void Main_Window::add_window_menu(const char *title)
{
    const std::string t = std::string(title) + "/";
    auto add = [&](const char *label, const int key, Fl_Callback *cb, const int flags = 0) {
        menu_->add((t + label).c_str(), key, cb, this, flags);
    };
    add("Split &Vertically  (side by side)", FL_CTRL + '\\',
        [](Fl_Widget *, void *d) { desk(d)->split(Split_Dir::Columns); });
    add("Split &Horizontally (stacked)", FL_CTRL + '-',
        [](Fl_Widget *, void *d) { desk(d)->split(Split_Dir::Rows); }, FL_MENU_DIVIDER);
    add("&Zoom", FL_F + 5, [](Fl_Widget *, void *d) { desk(d)->zoom(); });
    add("&Next", FL_F + 6, [](Fl_Widget *, void *d) { desk(d)->next(1); });
    add("&Previous", FL_SHIFT + FL_F + 6, [](Fl_Widget *, void *d) { desk(d)->next(-1); });
    add("S&wap with Next", FL_CTRL + FL_F + 6, [](Fl_Widget *, void *d) { desk(d)->swap_next(); });
    add("&Rotate Split", 0, [](Fl_Widget *, void *d) { desk(d)->rotate(); });
    add("&Equal Sizes", 0, [](Fl_Widget *, void *d) { desk(d)->equalize(); }, FL_MENU_DIVIDER);
    for (const std::string &k : desktop_->kinds()) {
        menu_->add((t + "Change Vie&w/" + menu_escape(desktop_->kind_label(k))).c_str(), 0, change_view_cb, this);
    }
    add("&Close", FL_ALT + FL_F + 3, [](Fl_Widget *, void *d) { desk(d)->close_active(); });
    add("Close &All", 0, [](Fl_Widget *, void *d) { desk(d)->close_all(); });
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
