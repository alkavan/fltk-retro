// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

// The custom box and label types. Every color comes from the theme roles.

#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/FLTKRetro_Rect.H>
#include <FLTKRetro/fltkr_theme.H>
#include "common.h"

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Image.H>
#include <FL/Fl_Light_Button.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <map>
#include <ranges>
#include <string>
#include <vector>

namespace FLTKRetro {
namespace {

Fl_Boxtype g_first_box = FL_FREE_BOXTYPE;
Fl_Labeltype g_first_label = FL_FREE_LABELTYPE;

// Box types are allocated in up/down pairs: fl_down(b) is b | 1.
Fl_Boxtype box_at(const int n) { return static_cast<Fl_Boxtype>(g_first_box + n); }

// The public helpers are defined below; draw_button needs them here.
} // namespace

Rect button_face(const Rect &box, const bool down)
{
    const int S = metrics::shadow();
    if (box.w <= S || box.h <= S) {
        return {};
    }
    if (down) {
        return {.x = box.x + S, .y = box.y + S, .w = box.w - S, .h = box.h - S};
    }
    return {.x = box.x, .y = box.y, .w = box.w - S, .h = box.h - S};
}

Fl_Color button_behind(const Fl_Widget *w)
{
    for (const Fl_Widget *p = w ? w->parent() : nullptr; p; p = p->parent()) {
        if (p->box() != FL_NO_BOX) {
            return p->color();
        }
    }
    return fl(Role::DialogBg);
}

Rect button_focus_rect(const Rect &box, const bool down)
{
    const auto [x, y, w, h] = button_face(box, down);
    if (w < 4 || h < 4) {
        return {};
    }
    return {.x = x + 1, .y = y + 1, .w = w - 2, .h = h - 2};
}

namespace {

// Color to fill the hole a pressed face leaves. During a draw we only have
// the box rectangle: find the widget it belongs to, then button_behind().
Fl_Widget *widget_with_box(const Fl_Group *g, const int x, const int y, const int w, const int h)
{
    Fl_Widget *hit = nullptr;
    for (int i = 0; i < g->children(); ++i) {
        Fl_Widget *c = g->child(i);
        if (!c->visible()) {
            continue;
        }
        if (c->x() == x && c->y() == y && c->w() == w && c->h() == h) {
            hit = c;
        }
        if (const Fl_Group *cg = c->as_group()) {
            if (Fl_Widget *inner = widget_with_box(cg, x, y, w, h)) {
                hit = inner;
            }
        }
    }
    return hit;
}

// True when @p w is @p g or lies below it. Only pointers are compared.
bool is_or_contains(const Fl_Group *g, const Fl_Widget *w)
{
    if (g == w) {
        return true;
    }
    for (int i = 0; i < g->children(); ++i) {
        const Fl_Widget *c = g->child(i);
        if (c == w) {
            return true;
        }
        if (const Fl_Group *cg = c->as_group()) {
            if (is_or_contains(cg, w)) {
                return true;
            }
        }
    }
    return false;
}

// The window being drawn, or null. FLTK never resets Fl_Window::current()
// when its window is destroyed, so the pointer may dangle: it is used only
// while that window is still one of the shown windows (or below one).
const Fl_Window *drawing_window()
{
    const Fl_Window *cur = Fl_Window::current();
    if (!cur) {
        return nullptr;
    }
    for (const Fl_Window *top = Fl::first_window(); top; top = Fl::next_window(top)) {
        if (is_or_contains(top, cur)) {
            return cur;
        }
    }
    return nullptr;
}

Fl_Color behind_box(const int x, const int y, const int w, const int h)
{
    if (const Fl_Window *win = drawing_window()) {
        if (const Fl_Widget *self = widget_with_box(win, x, y, w, h)) {
            return button_behind(self);
        }
        if (win->box() != FL_NO_BOX) {
            return win->color();
        }
    }
    return fl(Role::DialogBg);
}

void fill_behind(const int x, const int y, const int w, const int h)
{
    fl_color(behind_box(x, y, w, h));
    fl_rectf(x, y, w, h);
}

// The face is down when Fl_Button would draw the down box: value() is set
// (a held push button, or a toggle that is on). A light button keeps a
// raised face except while the mouse is held, when it draws fl_down(box()).
// Fl::pushed() alone is not enough for a toggle: clicking it off already
// sets value to 0 and draws the raised box, while the button is still the
// pushed widget until release, and release does not redraw.
bool button_face_down(const Fl_Widget *w)
{
    if (!w) {
        return false;
    }
    if (dynamic_cast<const Fl_Light_Button *>(w)) {
        return Fl::pushed() == w;
    }
    if (const auto *b = dynamic_cast<const Fl_Button *>(w)) {
        return b->value() != 0;
    }
    return Fl::pushed() == w;
}

const Fl_Widget *widget_for_box(const int x, const int y, const int w, const int h)
{
    if (const Fl_Window *win = drawing_window()) {
        if (const Fl_Widget *self = widget_with_box(win, x, y, w, h)) {
            return self;
        }
    }
    if (const Fl_Widget *p = Fl::pushed(); p && p->x() == x && p->y() == y && p->w() == w && p->h() == h) {
        return p;
    }
    if (const Fl_Widget *f = Fl::focus(); f && f->x() == x && f->y() == y && f->w() == w && f->h() == h) {
        return f;
    }
    return nullptr;
}

// ---- Box types -------------------------------------------------------------

bool is_palette(const Fl_Color c) { return c >= PALETTE_SLOT && c < PALETTE_SLOT + PALETTE_SIZE; }

// The face of a button: buttons left at FLTK's default gray (fl_choice(), file
// chooser) get the button face color. An inactive button keeps its face (no
// Fl::box_color() dimming): its gray label shows that it is off, as in Turbo
// Vision.
Fl_Color face(const Fl_Color c) { return c == FL_BACKGROUND_COLOR ? fl(Role::ButtonFace) : c; }

// The face of the button drawn last, raised or pressed, and the lamp drawn on
// it (Fl_Light_Button); the button label type uses and clears them.
Rect g_face, g_lamp;

// Turbo Vision button: flat face, shadow below and to the right. The two
// corner notches (top-right, bottom-left) show the parent; they are filled
// first because FLTK often redraws only the button, not the parent.
void draw_button(const int x, const int y, const int w, const int h, Fl_Color c)
{
    c = face(c);
    fill_behind(x, y, w, h);
    const int S = metrics::shadow();
    fl_color(fl(Role::ButtonShadow));
    fl_rectf(x + S, y + h - S, w - S, S);
    fl_rectf(x + w - S, y + S, S, h - 2 * S);
    fl_color(c);
    const Rect r = button_face({.x = x, .y = y, .w = w, .h = h}, false);
    fl_rectf(r.x, r.y, r.w, r.h);
    g_face = r;
}

// Pressed (or a toggle button that is on): the face moves onto its shadow.
// FLTK then draws the label where the face was; the button label type moves
// it along (see draw_button_label), so it stays centered on the face.
// The vacated top and left strip is filled with the parent color, because
// FLTK often redraws only the button and would otherwise leave the hole
// unpainted.
Rect g_pressed_face;

void draw_button_down(const int x, const int y, const int w, const int h, Fl_Color c)
{
    c = face(c);
    fill_behind(x, y, w, h);
    fl_color(c);
    const Rect r = button_face({.x = x, .y = y, .w = w, .h = h}, true);
    fl_rectf(r.x, r.y, r.w, r.h);
    g_pressed_face = g_face = r;
}

// Focus ring inset in the face, computed from this widget's box and whether
// the face is down. Fl_Button::draw_focus() always passes box() (the raised
// box) and the widget's x, y, w, h; fl_draw_box_focus() hands those to this
// callback before applying box_dx/dy.
void draw_button_focus(Fl_Boxtype, const int x, const int y, const int w, const int h,
                       const Fl_Color fg, const Fl_Color bg)
{
    const Rect box{.x = x, .y = y, .w = w, .h = h};
    const auto [x_, y_, w_, h_] = button_focus_rect(box, button_face_down(widget_for_box(x, y, w, h)));
    if (w_ < 2 || h_ < 2) {
        return;
    }
    const Fl_Color saved = fl_color();
    fl_color(fl_contrast(fg, bg));
    fl_focus_rect(x_, y_, w_ - 1, h_ - 1);
    fl_color(saved);
}

// Pull-down menu: a single line frame in the text color one cell inside, and a
// 2 px shadow (a menu is its own window, so the shadow cannot be see-through).
void draw_menu(const int x, const int y, const int w, const int h, const Fl_Color c)
{
    fl_color(Fl::box_color(c));
    fl_rectf(x, y, w - 2, h - 2);
    fl_color(fl(Role::ButtonShadow));
    fl_rectf(x, y + h - 2, w, 2);
    fl_rectf(x + w - 2, y, 2, h - 2);
    fl_color(fl(Role::MenuText));
    fl_rect(x + 4, y + 3, w - 10, h - 8);
}

// "[ ]" and "(o)" in the square FLTK gives (about one character high), with
// 1 px strokes at every font size, like the frame lines. Fl_Light_Button
// passes the widget color when off and selection_color() (the mark) when on.
bool is_on(const Fl_Color c) { return c != fl(Role::ClusterBg); }

void draw_check(const int x, const int y, const int w, const int h, const Fl_Color c)
{
    const int k = 1, r = x + w, b = y + h;
    fl_color(fl(Role::ClusterText));
    fl_rectf(x + k, y, k, h);              // [
    fl_rectf(x + k, y, 3 * k, k);
    fl_rectf(x + k, b - k, 3 * k, k);
    fl_rectf(r - 2 * k, y, k, h);          // ]
    fl_rectf(r - 4 * k, y, 3 * k, k);
    fl_rectf(r - 4 * k, b - k, 3 * k, k);
    if (is_on(c)) {                        // X, 2k px strokes
        fl_color(c);
        for (int d = 0; d < 2 * k; ++d) {
            fl_line(x + 4 * k + d, y + 3 * k, r - 6 * k + d, b - 1 - 3 * k);
            fl_line(r - 6 * k + d, y + 3 * k, x + 4 * k + d, b - 1 - 3 * k);
        }
    }
}

void draw_radio(const int x, const int y, const int w, const int h, const Fl_Color c)
{
    const int k = 1, r = x + w, b = y + h;
    fl_color(fl(Role::ClusterText));
    // "(": a vertical stroke with two steps out to the top and bottom corners.
    fl_rectf(x + k, y + 3 * k, k, h - 6 * k);
    fl_rectf(x + 2 * k, y + k, k, 2 * k);
    fl_rectf(x + 3 * k, y, k, k);
    fl_rectf(x + 2 * k, b - 3 * k, k, 2 * k);
    fl_rectf(x + 3 * k, b - k, k, k);
    // ")" mirrored.
    fl_rectf(r - 2 * k, y + 3 * k, k, h - 6 * k);
    fl_rectf(r - 3 * k, y + k, k, 2 * k);
    fl_rectf(r - 4 * k, y, k, k);
    fl_rectf(r - 3 * k, b - 3 * k, k, 2 * k);
    fl_rectf(r - 4 * k, b - k, k, k);
    if (is_on(c)) {                        // a 4k x 4k dot with clipped corners
        fl_color(c);
        const int cx = x + w / 2 - 2 * k, cy = y + h / 2 - 2 * k;
        fl_rectf(cx + k, cy, 2 * k, 4 * k);
        fl_rectf(cx, cy + k, 4 * k, 2 * k);
    }
}

// The text-mode light shade "░": dots of a second color on c, aligned to the
// window so neighboring boxes continue the same pattern.
void draw_shade(const int x, const int y, const int w, const int h, const Fl_Color c)
{
    fl_color(Fl::box_color(c));
    fl_rectf(x, y, w, h);
    fl_color(c == fl(Role::Desktop) ? fl(Role::DesktopDots) : fl(Role::ScrollKnob));
    for (int py = y + (y & 1); py < y + h; py += 2) {
        const int phase = (py / 2) % 2 ? 2 : 0;
        for (int px = x + ((phase - x) % 4 + 4) % 4; px < x + w; px += 4) {
            fl_point(px, py);
        }
    }
}

// Scroll bar knob and arrow squares: the text-mode "■", a block of c inside a
// border of the track color, so it stays visible on a pane of the same color.
void draw_knob(const int x, const int y, const int w, const int h, const Fl_Color c)
{
    fl_color(Fl::box_color(fl(Role::ScrollTrack)));
    fl_rect(x, y, w, h);
    fl_color(Fl::box_color(c));
    fl_rectf(x + 1, y + 1, w - 2, h - 2);
}

void draw_flat(const int x, const int y, const int w, const int h, const Fl_Color c)
{
    fl_color(Fl::box_color(c));
    fl_rectf(x, y, w, h);
}

// FL_ROUND_DOWN_BOX: drawn by menus behind radio items. Nothing, so a radio
// item shows only its dot when chosen, like the Borland check mark.
void draw_nothing(int, int, int, int, Fl_Color) {}

// FL_THIN_DOWN_BOX (Fl_Light_Button lamp, nice slider grooves): fill + 1 px line.
// The lamp of a light button is a square on the face; see lamp_rect().
void draw_lamp(int x, int y, int w, int h, const Fl_Color c)
{
    if (const Rect asked{.x = x, .y = y, .w = w, .h = h}; is_lamp_box(g_face, asked)) {
        const Rect lamp = lamp_rect(g_face);
        x = lamp.x, y = lamp.y, w = lamp.w, h = lamp.h;
        g_lamp = lamp;
    }
    fl_color(Fl::box_color(c));
    fl_rectf(x + 1, y + 1, w - 2, h - 2);
    fl_color(fl(Role::ButtonShadow));
    fl_rect(x, y, w, h);
}

// ---- Label types -----------------------------------------------------------

struct Hotkey {
    std::string plain;          // the text without '&'
    int at = -1;                // byte offset of the hotkey character, or -1
    int len = 0;                // its length in bytes (UTF-8)
};

Hotkey split_hotkey(const char *text)
{
    Hotkey h;
    for (const char *p = text; *p; ++p) {
        if (*p == '&' && p[1]) {
            ++p;
            if (*p != '&' && h.at < 0) {
                h.at = static_cast<int>(h.plain.size());
                h.len = fl_utf8len1(*p);
                if (h.len < 1) {
                    h.len = 1;
                }
            }
        }
        h.plain += *p;
    }
    return h;
}

// Draw one line of text with its hotkey in another color, aligned like fl_draw().
void draw_hotkey_line(const Hotkey &hk, const int x, const int y, const int w, const int h,
                      const Fl_Align align, const Fl_Color text, const Fl_Color key)
{
    const int tw = static_cast<int>(fl_width(hk.plain.c_str()));
    int tx = x + (w - tw) / 2;
    if (align & FL_ALIGN_LEFT) {
        tx = x;
    }
    else if (align & FL_ALIGN_RIGHT) {
        tx = x + w - tw;
    }

    int base = y + (h - fl_height()) / 2 + fl_height() - fl_descent();
    if (align & FL_ALIGN_TOP) {
        base = y + fl_height() - fl_descent();
    }
    else if (align & FL_ALIGN_BOTTOM) {
        base = y + h - fl_descent();
    }

    const std::string before = hk.plain.substr(0, hk.at);
    const std::string key_text = hk.plain.substr(hk.at, hk.len);
    const std::string after = hk.plain.substr(hk.at + hk.len);
    fl_color(text);
    fl_draw(before.c_str(), tx, base);
    tx += static_cast<int>(fl_width(before.c_str()));
    fl_color(key);
    fl_draw(key_text.c_str(), tx, base);
    tx += static_cast<int>(fl_width(key_text.c_str()));
    fl_color(text);
    fl_draw(after.c_str(), tx, base);
}

// Shared by the label types: hotkey color key, or 0 to draw a plain label.
void draw_label(const Fl_Label *l, const int x, const int y, const int w, const int h,
                const Fl_Align align, const Fl_Color text, const Fl_Color key)
{
    fl_font(l->font, l->size);
    const Hotkey hk = fl_draw_shortcut && l->value ? split_hotkey(l->value) : Hotkey();
    if (hk.at < 0 || !key || l->image
        || hk.plain.find('\n') != std::string::npos
        || (align & FL_ALIGN_WRAP)) {
        fl_color(text);
        fl_draw(l->value, x, y, w, h, align, l->image);
        return;
    }
    draw_hotkey_line(hk, x, y, w, h, align, text, key);
}

// Form labels (buttons, check boxes, field labels, tabs): the hotkey is shown
// only when form_hotkeys() is on; otherwise the '&' is just left out.
void draw_form_label(const Fl_Label *l, const int x, const int y, const int w, const int h,
                     const Fl_Align align, const Fl_Color text, const Fl_Color key)
{
    if (form_hotkeys() || !l->value) {
        draw_label(l, x, y, w, h, align, text, key);
        return;
    }
    fl_font(l->font, l->size);
    fl_color(text);
    fl_draw(split_hotkey(l->value).plain.c_str(), x, y, w, h, align, l->image);
}

void measure_label(const Fl_Label *l, int &w, int &h)
{
    fl_font(l->font, l->size);
    fl_measure(l->value, w, h);
    if (l->image) {
        w = std::max(w, l->image->w());
        h += l->image->h();
    }
}

// Menu items: FLTK passes the text color, the contrast color when the item is
// selected (always FL_FOREGROUND_COLOR, FL_BLACK or FL_WHITE: the palette lives
// in slots 16..31), or an RGB blend when it is disabled.
std::map<const Fl_Menu_ *, std::vector<detail::Check_Item>> g_checks;

// Is text the label of a check / radio item? *checked says if it is on.
bool check_item(const char *text, bool *checked)
{
    for (const auto &val: g_checks | std::views::values) {
        for (const auto &[text_, checked_] : val) {
            if (text_ == text) {
                *checked = checked_;
                return true;
            }
        }
    }
    return false;
}

// Check and radio items: Turbo Vision shows a "√" in a column left of the
// text. FLTK has drawn its own box (and dot or tick) there; paint over it.
// The column is where Fl_Menu_Item::draw() puts it: W wide, ending 4 px
// before the label.
void draw_check_mark(const Fl_Label *l, const int x, const int y, const int h,
                     const Fl_Color bg, const Fl_Color fg)
{
    bool checked = false;
    if (!check_item(l->value, &checked)) {
        return;
    }
    const int d = (h - FL_NORMAL_SIZE + 1) / 2, W = h - 2 * d;
    const int left = x - W - 5;
    fl_color(bg);
    fl_rectf(left, y, W + 4, h);
    if (checked) {
        fl_font(l->font, l->size);
        fl_color(fg);
        constexpr auto mark = "\xE2\x88\x9A";   // U+221A SQUARE ROOT, CP437 0xFB
        const int mw = static_cast<int>(fl_width(mark));
        fl_draw(mark, left + (W + 4 - mw) / 2, y + (h - fl_height()) / 2 + fl_height() - fl_descent());
    }
}

void draw_menu_label(const Fl_Label *l, const int x, const int y, const int w, const int h,
                     const Fl_Align align)
{
    if (const Fl_Color c = l->color;
        c == FL_FOREGROUND_COLOR || c == FL_BLACK || c == FL_WHITE) {
        draw_check_mark(l, x, y, h, fl(Role::MenuSelBg), fl(Role::MenuSelText));
        draw_label(l, x, y, w, h, align, fl(Role::MenuSelText), fl(Role::MenuHotkey));
    }
    else if (is_palette(c)) {
        draw_check_mark(l, x, y, h, fl(Role::MenuBg), c);
        draw_label(l, x, y, w, h, align, c, fl(Role::MenuHotkey));
    }
    else {
        draw_check_mark(l, x, y, h, fl(Role::MenuBg), fl(Role::MenuDisabled));
        draw_label(l, x, y, w, h, align, fl(Role::MenuDisabled), 0);
    }
}

// Widgets: palette color = active (hotkey shown), anything else = inactive.
void draw_button_label(const Fl_Label *l, int x, int y, int w, int h, const Fl_Align align)
{
    // The label of the button whose face was just drawn pressed: move it with
    // the face (FLTK lays the label out for the raised face).
    const int S = metrics::shadow();
    if (const auto &[x_, y_, w_, h_] = g_pressed_face;
        w_ > 0 && x == x_ - S && y == y_ - S && w == w_ && h == h_) {
        x += S;
        y += S;
    }
    if (g_lamp.w > 0) {
        // A light button: the label on the face, half a cell after the lamp.
        x = g_lamp.x + g_lamp.w + g_lamp.y - g_face.y;
        y = g_face.y;
        w = g_face.x + g_face.w - x;
        h = g_face.h;
    }
    g_pressed_face = g_face = g_lamp = {};
    const bool active = is_palette(l->color);
    draw_form_label(l, x, y, w, h, align, active ? l->color : fl(Role::ButtonDisabledText),
                    active ? fl(Role::ButtonHotkey) : 0);
}

void draw_hotkey_label(const Fl_Label *l, const int x, const int y,
                       const int w, const int h, const Fl_Align align)
{
    const bool active = is_palette(l->color);
    draw_form_label(l, x, y, w, h, align, active ? l->color : fl(Role::Disabled),
               active ? fl(Role::Hotkey) : 0);
}

// Field labels of widgets that draw their arrows in the label color
// (Fl_Counter, Fl_Choice, Fl_Spinner): labelcolor() is the arrow color, the
// label itself is in the surface's text color.
template <Surface S> void draw_field_label(const Fl_Label *l, const int x, const int y,
                                           const int w, const int h, const Fl_Align align)
{
    const bool active = is_palette(l->color);
    draw_form_label(l, x, y, w, h, align, active ? surface_text(S) : fl(Role::Disabled),
               active ? fl(Role::Hotkey) : 0);
}

} // namespace

Rect lamp_rect(const Rect &face)
{
    const int m = std::max(2, metrics::cell_w() / 2);
    const int side = face.h - 2 * m;
    if (side < 1) {
        return {};
    }
    return {.x = face.x + m, .y = face.y + m, .w = side, .h = side};
}

bool is_lamp_box(const Rect &face, const Rect &asked)
{
    // Fl_Light_Button always places the lamp from the raised box (dx = 2),
    // even when the face has moved onto its shadow, so allow a slop of one
    // shadow on every side.
    const int S = metrics::shadow();
    return face.w > 0 && face.h > 0 && asked.w > 0 && asked.h > 0 &&
           asked.x >= face.x - S && asked.y >= face.y - S &&
           asked.x + asked.w <= face.x + face.w + S &&
           asked.y + asked.h <= face.y + face.h + S;
}

Fl_Boxtype BUTTON_BOX() { return box_at(0); }
Fl_Boxtype BUTTON_DOWN_BOX() { return box_at(1); }
Fl_Boxtype MENU_BOX() { return box_at(2); }
Fl_Boxtype CHECK_BOX() { return box_at(4); }
Fl_Boxtype RADIO_BOX() { return box_at(6); }
Fl_Boxtype SHADE_BOX() { return box_at(8); }
Fl_Boxtype KNOB_BOX() { return box_at(10); }

Fl_Labeltype MENU_LABEL() { return g_first_label; }
Fl_Labeltype BUTTON_LABEL() { return static_cast<Fl_Labeltype>(g_first_label + 1); }
Fl_Labeltype HOTKEY_LABEL() { return static_cast<Fl_Labeltype>(g_first_label + 2); }
Fl_Labeltype FIELD_LABEL(Surface s) { return static_cast<Fl_Labeltype>(g_first_label + 3 + static_cast<int>(s)); }

namespace detail {

void register_boxtypes()
{
    const int S = metrics::shadow();   // registered again when the font changes
    // The first free box type may be odd; start the pairs on an even one.
    g_first_box = static_cast<Fl_Boxtype>((FL_FREE_BOXTYPE + 1) & ~1);
    Fl::set_boxtype(BUTTON_BOX(), draw_button, 0, 0, S, S, draw_button_focus);
    Fl::set_boxtype(BUTTON_DOWN_BOX(), draw_button_down, S, S, S, S, draw_button_focus);
    Fl::set_boxtype(MENU_BOX(), draw_menu, 6, 5, 14, 12);
    Fl::set_boxtype(box_at(3), draw_menu, 6, 5, 14, 12);
    Fl::set_boxtype(CHECK_BOX(), draw_check, 0, 0, 0, 0);
    Fl::set_boxtype(box_at(5), draw_check, 0, 0, 0, 0);
    Fl::set_boxtype(RADIO_BOX(), draw_radio, 0, 0, 0, 0);
    Fl::set_boxtype(box_at(7), draw_radio, 0, 0, 0, 0);
    Fl::set_boxtype(SHADE_BOX(), draw_shade, 0, 0, 0, 0);
    Fl::set_boxtype(box_at(9), draw_shade, 0, 0, 0, 0);
    Fl::set_boxtype(KNOB_BOX(), draw_knob, 1, 1, 2, 2);
    Fl::set_boxtype(box_at(11), draw_knob, 1, 1, 2, 2);

    // FLTK's built-in widgets draw these directly (Fl_Choice, fl_choice()
    // buttons, the file chooser): give them the same look.
    Fl::set_boxtype(FL_UP_BOX, draw_button, 0, 0, S, S, draw_button_focus);
    Fl::set_boxtype(FL_DOWN_BOX, draw_flat, 0, 0, 0, 0);
    Fl::set_boxtype(FL_THIN_UP_BOX, draw_flat, 0, 0, 0, 0);
    Fl::set_boxtype(FL_THIN_DOWN_BOX, draw_lamp, 1, 1, 2, 2);
    Fl::set_boxtype(FL_ROUND_DOWN_BOX, draw_nothing, 3, 3, 6, 6);
}

void set_check_items(const Fl_Menu_ *menu, const std::vector<Check_Item> &items)
{
    if (items.empty()) {
        g_checks.erase(menu);
    }
    else {
        g_checks[menu] = items;
    }
}

void register_labeltypes()
{
    Fl::set_labeltype(MENU_LABEL(), draw_menu_label, measure_label);
    Fl::set_labeltype(BUTTON_LABEL(), draw_button_label, measure_label);
    Fl::set_labeltype(HOTKEY_LABEL(), draw_hotkey_label, measure_label);
    Fl::set_labeltype(FIELD_LABEL(Surface::Window), draw_field_label<Surface::Window>, measure_label);
    Fl::set_labeltype(FIELD_LABEL(Surface::Tool), draw_field_label<Surface::Tool>, measure_label);
    Fl::set_labeltype(FIELD_LABEL(Surface::Dialog), draw_field_label<Surface::Dialog>, measure_label);
}

} // namespace detail
} // namespace FLTKRetro
