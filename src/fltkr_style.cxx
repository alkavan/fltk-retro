// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// FLTKRetro::style(): the scheme applied to standard FLTK widgets. One function per
// widget family; style() picks one by type and walks into groups.

#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/FLTKRetro_Tabs.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/FLTKRetro_Dialog.H>
#include <FLTKRetro/FLTKRetro_Pane.H>
#include <FLTKRetro/FLTKRetro_Default_Button.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Browser_.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Counter.H>
#include <FL/Fl_Input_.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Light_Button.H>
#include <FL/Fl_Menu_.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Progress.H>
#include <FL/Fl_Round_Button.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Tree.H>
#include <FL/Fl_Value_Input.H>
#include <FL/Fl_Value_Output.H>
#include <FL/Fl_Value_Slider.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "common.h"

namespace FLTKRetro {
namespace {

template <class T> T *as(Fl_Widget *w) { return dynamic_cast<T *>(w); }

void font_of(Fl_Widget *w)
{
    w->labelfont(font());
    w->labelsize(font_size());
}

void plain_label(Fl_Widget *w, const Surface s)
{
    font_of(w);
    w->labelcolor(surface_text(s));
    // Static text (Fl_Box) keeps FLTK's label type, and so a literal '&'.
    if (w->labeltype() == FL_NORMAL_LABEL && !as<Fl_Box>(w)) {
        w->labeltype(HOTKEY_LABEL());
    }
}

// The Alt+letter jump of a form widget: FLTK takes it when the label has a
// '&' and the SHORTCUT_LABEL flag is set. Set only with form_hotkeys(), and
// then also on widgets FLTK does not flag (Fl_Counter, Fl_Spinner, ...).
void form_shortcut(Fl_Widget *w)
{
    const bool amp = w->label() && std::strchr(w->label(), '&') && !as<Fl_Box>(w);
    w->shortcut_label(form_hotkeys() && amp);
}

void menu(Fl_Menu_ *m)
{
    m->box(FL_FLAT_BOX);
    m->down_box(FL_FLAT_BOX);
    m->menu_box(MENU_BOX());
    m->color(fl(Role::MenuBg));
    m->selection_color(fl(Role::MenuSelBg));
    m->textfont(font());
    m->textsize(font_size());
    m->textcolor(fl(Role::MenuText));
    font_of(m);
    style_menu_items(m);
}

// Fl_Counter, Fl_Choice and Fl_Spinner draw their arrows in labelcolor():
// make that the button text color and draw the label with FIELD_LABEL.
void field_label(Fl_Widget *w, const Surface s)
{
    plain_label(w, s);
    w->labelcolor(fl(Role::ButtonText));
    w->labeltype(FIELD_LABEL(s));
}

void push_button(Fl_Button *b)
{
    b->box(BUTTON_BOX());
    b->down_box(BUTTON_DOWN_BOX());
    b->color(fl(as<Default_Button>(b) ? Role::ButtonDefaultFace : Role::ButtonFace));
    b->selection_color(fl(Role::ButtonDown));   // Fl_Button draws this while pressed
    b->labelcolor(fl(as<Default_Button>(b) ? Role::ButtonDefaultText : Role::ButtonText));
    b->labeltype(BUTTON_LABEL());
    font_of(b);
}

// Check and radio buttons: a cyan "cluster" row with "[X]" / "(o)".
void cluster_button(Fl_Light_Button *b, const Fl_Boxtype mark)
{
    b->box(FL_FLAT_BOX);
    b->down_box(mark);
    b->color(fl(Role::ClusterBg));
    b->selection_color(fl(Role::ClusterMark));
    b->labelcolor(fl(Role::ClusterText));
    b->labeltype(HOTKEY_LABEL());
    font_of(b);
}

void light_button(Fl_Light_Button *b)
{
    push_button(b);
    b->down_box(FL_NO_BOX);   // FLTK's lamp path; the face stays raised, the lamp shows the value
    b->selection_color(fl(Role::LampOn));
}

void input(Fl_Input_ *in, const Surface s)
{
    in->box(FL_FLAT_BOX);
    in->color(fl(Role::InputBg));
    in->textcolor(fl(Role::InputText));
    in->selection_color(fl(Role::InputSelBg));
    in->cursor_color(fl(Role::InputText));
    in->textfont(font());
    in->textsize(font_size());
    plain_label(in, s);
}

void scrollbar(Fl_Scrollbar *sb)
{
    sb->box(SHADE_BOX());
    sb->slider(KNOB_BOX());
    sb->color(fl(Role::ScrollTrack));
    sb->selection_color(fl(Role::ScrollKnob));
    sb->labelcolor(fl(Role::ScrollTrack));   // the arrows, on knob-colored squares
}

// Scrollbars that are direct children (browsers, trees, text views, Fl_Scroll).
void child_scrollbars(Fl_Widget *w)
{
    if (const auto *g = w->as_group()) {
        for (int i = 0; i < g->children(); ++i) {
            if (auto *sb = as<Fl_Scrollbar>(g->child(i))) {
                scrollbar(sb);
            }
        }
    }
}

void slider(Fl_Slider *sl, const Surface s)
{
    sl->box(SHADE_BOX());
    sl->slider(FL_FLAT_BOX);
    sl->color(fl(Role::ScrollTrack));
    sl->selection_color(fl(Role::ScrollKnob));
    plain_label(sl, s);
    if (auto *vs = as<Fl_Value_Slider>(sl)) {
        vs->textfont(font());
        vs->textsize(font_size());
        vs->textcolor(surface_text(s));
    }
}

void list_colors(const Surface s, Fl_Color &bg, Fl_Color &fg, Fl_Color &sel)
{
    if (s == Surface::Dialog) {
        bg = fl(Role::ListBg), fg = fl(Role::ListText), sel = fl(Role::ListSelBg);
    }
    else if (s == Surface::Tool) {
        bg = fl(Role::ToolBg), fg = fl(Role::ToolText), sel = fl(Role::ToolSelBg);
    }
    else {
        bg = fl(Role::WinBg), fg = fl(Role::WinText), sel = fl(Role::WinSelBg);
    }
}

void browser(Fl_Browser_ *b, const Surface s)
{
    Fl_Color bg, fg, sel;
    list_colors(s, bg, fg, sel);
    b->box(FL_FLAT_BOX);
    b->color(bg);
    b->textcolor(fg);
    b->selection_color(sel);
    b->textfont(font());
    b->textsize(font_size());
    plain_label(b, s);
    child_scrollbars(b);
}

// Fl_Tree's open / close icons: "[+]" and "[-]" in the list's text color
// (FLTK's default ones are drawn in the global input colors).
class TreeIcon : public Fl_Image {
public:
    TreeIcon(const bool plus, const Surface s) : Fl_Image(9, 9, 0), plus_(plus), surface_(s) {}
    [[nodiscard]] Fl_Image *copy(int, int) const override { return new TreeIcon(plus_, surface_); }
    void draw(const int x, const int y, int, int, int, int) override
    {
        Fl_Color bg, fg, sel;
        list_colors(surface_, bg, fg, sel);
        fl_color(fg);
        fl_rect(x, y, 9, 9);
        fl_xyline(x + 2, y + 4, x + 6);
        if (plus_) {
            fl_yxline(x + 4, y + 2, y + 6);
        }
    }

private:
    bool plus_;
    Surface surface_;
};

TreeIcon *tree_icon(const bool plus, Surface s)
{
    static TreeIcon icons[2][3] = {
        {{false, Surface::Window}, {false, Surface::Tool}, {false, Surface::Dialog}},
        {{true, Surface::Window}, {true, Surface::Tool}, {true, Surface::Dialog}},
    };
    return &icons[plus ? 1 : 0][static_cast<int>(s)];
}

void tree(Fl_Tree *t, const Surface s)
{
    t->openicon(tree_icon(true, s));
    t->closeicon(tree_icon(false, s));
    Fl_Color bg, fg, sel;
    list_colors(s, bg, fg, sel);
    t->box(FL_FLAT_BOX);
    t->color(bg);
    t->selection_color(sel);
    t->item_labelfont(font());
    t->item_labelsize(font_size());
    t->item_labelfgcolor(fg);
    t->item_labelbgcolor(bg);
    t->connectorcolor(fg);
    for (Fl_Tree_Item *i = t->first(); i; i = t->next(i)) {
        i->labelfgcolor(fg);
        i->labelbgcolor(bg);
        i->labelfont(font());
        i->labelsize(font_size());
    }
    plain_label(t, s);
    child_scrollbars(t);
}

void text_display(Fl_Text_Display *d, const Surface s)
{
    d->box(FL_FLAT_BOX);
    const bool dialog = s == Surface::Dialog;
    d->color(dialog ? fl(Role::InputBg) : surface_bg(s));
    d->textcolor(dialog ? fl(Role::InputText) : surface_text(s));
    d->selection_color(fl(dialog ? Role::InputSelBg : Role::EditorSelBg));
    d->cursor_color(d->textcolor());
    d->textfont(font());
    d->textsize(font_size());
    plain_label(d, s);
    child_scrollbars(d);
}

// FLTK's Fl_Tabs takes a tab's '&' letter whatever the label flags say. With
// form hotkeys off the '&' is taken out of a plain Fl_Tabs page label, and
// put back when they are turned on. FLTKRetro::Tabs ignores the letter instead.
struct Tab_Label {
    std::unique_ptr<Fl_Widget_Tracker> page;
    std::string original, plain;   // the label as given, and without its '&'
};
std::vector<Tab_Label> g_tab_labels;

// "&Lists" -> "Lists"; "a && b" stays (a literal '&').
std::string without_hotkey(const char *text)
{
    std::string out;
    for (const char *p = text; *p; ++p) {
        if (*p == '&' && p[1] == '&') {
            out += *p++;
        }
        else if (*p == '&') {
            continue;
             }
        out += *p;
    }
    return out;
}

void tab_hotkey(Fl_Widget *page)
{
    std::erase_if(g_tab_labels,
                  [](const Tab_Label &t) { return t.page->deleted(); });
    const auto it = std::ranges::find_if(g_tab_labels,
                                         [page](const Tab_Label &t) { return t.page->widget() == page; });
    const char *label = page->label();
    const bool ours = it != g_tab_labels.end() && label && it->plain == label;   // not relabeled since
    if (form_hotkeys()) {
        if (ours) {
            page->copy_label(it->original.c_str());
        }
        if (it != g_tab_labels.end()) {
            g_tab_labels.erase(it);
        }
        return;
    }

    if (ours || !label || !Fl_Widget::label_shortcut(label)) {
        return;
    }

    if (it != g_tab_labels.end()) {
        g_tab_labels.erase(it);
    }
    Tab_Label t{
        .page = std::make_unique<Fl_Widget_Tracker>(page),
        .original = label,
        .plain = without_hotkey(label)
    };
    page->copy_label(t.plain.c_str());
    g_tab_labels.push_back(std::move(t));
}

void tabs(Fl_Tabs *t, const Surface s)
{
    t->box(FL_FLAT_BOX);
    t->color(surface_bg(s));
    t->selection_color(fl(Role::ClusterBg));       // the selected tab
    t->labelcolor(fl(Role::ClusterText));
    font_of(t);
    for (int i = 0; i < t->children(); ++i) {
        Fl_Widget *page = t->child(i);
        page->color(surface_bg(s));
        page->selection_color(surface_bg(s));      // unselected tabs
        page->labelcolor(surface_text(s));
        page->labeltype(HOTKEY_LABEL());
        font_of(page);
        tab_hotkey(page);
    }
}

// FLTKRetro::Tabs: lines and labels in the text color, the chosen tab in the
// surface's title color (like an active window's frame).
void retro_tabs(Tabs *t, const Surface s)
{
    const Role title = s == Surface::Window ? Role::WinTitle
        : s == Surface::Tool ? Role::ToolTitle : Role::DialogTitle;

    t->box(FL_FLAT_BOX);
    t->color(surface_bg(s));
    t->labelcolor(surface_text(s));
    t->selection_color(fl(title));
    font_of(t);

    for (int i = 0; i < t->children(); ++i) {
        Fl_Widget *page = t->child(i);
        page->color(surface_bg(s));
        page->labelcolor(surface_text(s));
        page->labeltype(HOTKEY_LABEL());
        font_of(page);
    }
}

void walk_children(const Fl_Group *g, const Surface s)
{
    for (int i = 0; i < g->children(); ++i) {
        style(g->child(i), s);
    }
}

} // namespace

void style(Fl_Widget *w, const Surface s)
{
    if (!w) {
        return;
    }

    if (auto *t = as<Themed>(w)) {
        t->apply_theme();
        return;
    }

    if (auto *p = as<Pane>(w)) {
        p->redraw();
        walk_children(p, p->surface());
        return;
    }

    if (auto *d = as<Dialog>(w)) {
        d->color(fl(Role::DialogBg));
        walk_children(d, Surface::Dialog);
        return;
    }

    if (auto *b = as<Fl_Check_Button>(w)) {
        cluster_button(b, CHECK_BOX());
    }
    else if (auto *b = as<Fl_Round_Button>(w)) {
        cluster_button(b, RADIO_BOX());
    }
    else if (auto *b = as<Fl_Light_Button>(w)) {
        light_button(b);
    }
    else if (auto *b = as<Fl_Button>(w)) {
        push_button(b);
    }
    else if (auto *c = as<Fl_Input_Choice>(w)) {
        input(c->input(), s);
        menu(c->menubutton());
        c->menubutton()->box(BUTTON_BOX());
        c->menubutton()->color(fl(Role::ButtonFace));
        c->menubutton()->selection_color(fl(Role::ButtonDown));
        c->menubutton()->labelcolor(fl(Role::ButtonText));
        c->color(fl(Role::InputBg));
        plain_label(c, s);
    }
    else if (auto *sp = as<Fl_Spinner>(w)) {
        sp->color(fl(Role::InputBg));
        sp->textcolor(fl(Role::InputText));
        sp->textfont(font());
        sp->textsize(font_size());
        sp->selection_color(fl(Role::InputSelBg));
        for (int i = 0; i < sp->children(); ++i) {
            Fl_Widget *c = sp->child(i);
            if (auto *in = as<Fl_Input_>(c)) {
                input(in, s);
            }
            else {
                c->box(FL_FLAT_BOX);   // the small arrow buttons: no room for a shadow
                c->color(fl(Role::ButtonFace));
                c->labelcolor(fl(Role::ButtonText));
            }
        }
        field_label(sp, s);
    }
    else if (auto *in = as<Fl_Input_>(w)) {
        input(in, s);
    }
    else if (auto *vi = as<Fl_Value_Input>(w)) {
        // Fl_Value_Input copies its own colors to the inner input when drawn.
        input(&vi->input, s);
        vi->color(fl(Role::InputBg));
        vi->selection_color(fl(Role::InputSelBg));
        vi->textcolor(fl(Role::InputText));
        vi->textfont(font());
        vi->textsize(font_size());
        plain_label(vi, s);
    }
    else if (auto *vo = as<Fl_Value_Output>(w)) {
        vo->box(FL_FLAT_BOX);
        vo->color(fl(Role::InputBg));
        vo->textcolor(fl(Role::InputText));
        vo->textfont(font());
        vo->textsize(font_size());
        plain_label(vo, s);
    }
    else if (auto *sb = as<Fl_Scrollbar>(w)) {
        scrollbar(sb);
    }
    else if (auto *sl = as<Fl_Slider>(w)) {
        slider(sl, s);
    }
    else if (auto *c = as<Fl_Counter>(w)) {
        c->box(FL_FLAT_BOX);
        c->color(fl(Role::ButtonFace));
        c->textfont(font());
        c->textsize(font_size());
        c->textcolor(fl(Role::InputText));
        c->selection_color(fl(Role::InputBg));
        field_label(c, s);
    }
    else if (auto *p = as<Fl_Progress>(w)) {
        p->box(FL_FLAT_BOX);
        p->color(fl(Role::ProgressBg));
        p->selection_color(fl(Role::ProgressBar));
        p->labelcolor(fl(Role::InputText));
        font_of(p);
    }
    else if (auto *b = as<Fl_Browser_>(w)) {
        browser(b, s);
    }
    else if (auto *t = as<Fl_Tree>(w)) {
        tree(t, s);
    }
    else if (auto *d = as<Fl_Text_Display>(w)) {
        text_display(d, s);
    }
    else if (auto *c = as<Fl_Choice>(w)) {
        menu(c);
        c->box(FL_DOWN_BOX);
        c->color(fl(Role::ButtonFace));        // the arrow button; the field is FL_BACKGROUND2_COLOR
        c->textcolor(fl(Role::InputText));
        field_label(c, s);
    }
    else if (auto *mb = as<Fl_Menu_Button>(w)) {
        menu(mb);
        mb->box(BUTTON_BOX());
        mb->down_box(BUTTON_DOWN_BOX());
        mb->color(fl(Role::ButtonFace));
        mb->selection_color(fl(Role::ButtonDown));
        mb->labelcolor(fl(Role::ButtonText));
        mb->labeltype(BUTTON_LABEL());
    }
    else if (auto *m = as<Fl_Menu_>(w)) {
        menu(m);
    }
    else if (auto *t = as<Tabs>(w)) {
        retro_tabs(t, s);
        walk_children(t, s);
    }
    else if (auto *t = as<Fl_Tabs>(w)) {
        tabs(t, s);
        walk_children(t, s);
    }
    else if (auto *sc = as<Fl_Scroll>(w)) {
        if (sc->box() != FL_NO_BOX) {
            sc->color(surface_bg(s));
        }
        child_scrollbars(sc);
        for (int i = 0; i < sc->children(); ++i) {
            if (!as<Fl_Scrollbar>(sc->child(i))) {
                style(sc->child(i), s);
            }
        }
    }
    else if (auto *g = w->as_group()) {
        if (g->box() != FL_NO_BOX && !as<Fl_Window>(g)) {
            g->color(surface_bg(s));
        }
        plain_label(g, s);
        walk_children(g, s);
    }
    else {
        plain_label(w, s);
    }

    // Menus (bar, pull-downs) keep their hotkeys; a choice or menu button in a
    // form is a form widget.
    if (!as<Fl_Menu_>(w) || as<Fl_Choice>(w) || as<Fl_Menu_Button>(w)) {
        form_shortcut(w);
    }
    w->redraw();
}

// Menu items get the hotkey label type (items must be added, see theme.h),
// and check / radio items are noted for the "√" mark (see retro_boxtype.cxx).
void style_menu_items(const Fl_Menu_ *m)
{
    const int n = m->size();
    auto *items = const_cast<Fl_Menu_Item *>(m->menu());
    std::vector<detail::Check_Item> checks;
    for (int i = 0; items && i < n; ++i) {
        if (items[i].label() && items[i].labeltype() != MENU_LABEL()) {
            items[i].labeltype(MENU_LABEL());
        }
        if (items[i].label() && (items[i].flags & (FL_MENU_TOGGLE | FL_MENU_RADIO))) {
            checks.push_back({.text = items[i].label(), .checked = items[i].value() != 0});
        }
    }
    detail::set_check_items(m, checks);
}

void restyle_all()
{
    for (Fl_Window *win = Fl::first_window(); win; win = Fl::next_window(win)) {
        style(win);
        win->redraw();
    }
}

} // namespace FLTKRetro
