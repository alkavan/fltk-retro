// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Tabs.H>

#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/fl_draw.H>

namespace FLTKRetro {

int Tabs::bar_h() { return metrics::row_h() + 2; }

Rect Tabs::tab_rect(const int i) const
{
    // Tabs from one cell in; each is its label plus a space and a line each side.
    int tx = x() + metrics::cell_w();
    for (int j = 0; j < children(); ++j) {
        const char *l = child(j)->label();
        const int tw = text_width(l ? l : "") + 2 * metrics::cell_w() + 2;
        if (j == i) {
            return {.x = tx, .y = y(), .w = tw, .h = bar_h()};
        }
        tx += tw;
    }
    return {};
}

Fl_Widget *Tabs::which(const int event_x, const int event_y)
{
    for (int i = 0; i < children(); ++i) {
        if (tab_rect(i).contains(event_x, event_y)) {
            return child(i);
        }
    }
    return nullptr;
}

int Tabs::handle(const int event)
{
    // Fl_Tabs matches a tab's '&' letter itself, whatever the label flags say.
    if (event == FL_SHORTCUT && !form_hotkeys()) {
        return Fl_Tabs::handle(event);
    }
    return Fl_Tabs::handle(event);
}

void Tabs::draw()
{
    Fl_Widget *page = value();
    if (damage() & ~FL_DAMAGE_CHILD) {
        fl_color(color());
        fl_rectf(x(), y(), w(), h());
        if (page) {
            draw_child(*page);
        }
    }
    else if (page) {
        update_child(*page);
    }

    // The tab row and the frame, over the page's outer pixels.
    const int line_y = y() + bar_h() - 1, r = x() + w() - 1, b = y() + h() - 1;
    fl_color(color());
    fl_rectf(x(), y(), w(), bar_h() - 1);
    const char saved = fl_draw_shortcut;
    fl_draw_shortcut = 1;
    Rect sel;
    for (int i = 0; i < children(); ++i) {
        Fl_Widget *c = child(i);
        const Rect t = tab_rect(i);
        const Fl_Color saved_color = c->labelcolor();
        if (c == page) {
            sel = t;
            c->labelcolor(selection_color());
        }
        c->draw_label(t.x, t.y + 1, t.w, t.h - 2, FL_ALIGN_CENTER);
        c->labelcolor(saved_color);
    }
    fl_draw_shortcut = saved;

    fl_color(labelcolor());
    if (sel.w > 0) {   // the page's top line, broken by the chosen tab
        fl_xyline(x(), line_y, sel.x);
        fl_xyline(sel.x + sel.w - 1, line_y, r);
    }
    else {
        fl_xyline(x(), line_y, r);
    }
    fl_yxline(x(), line_y, b);
    fl_yxline(r, line_y, b);
    fl_xyline(x(), b, r);
    if (sel.w > 0) {   // the chosen tab's box, in the highlight color
        fl_color(selection_color());
        fl_xyline(sel.x, y(), sel.x + sel.w - 1);
        fl_yxline(sel.x, y(), line_y);
        fl_yxline(sel.x + sel.w - 1, y(), line_y);
    }
}

} // namespace FLTKRetro
