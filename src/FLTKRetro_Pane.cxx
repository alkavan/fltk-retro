// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Pane.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_metrics.H>

#include <FL/Fl.H>
#include <FL/fl_draw.H>
#include <cmath>

namespace FLTKRetro {
namespace {
namespace m = metrics;

// Text on a horizontal frame line (centered at cx, or starting at left when cx
// is negative), on a patch of background one space wider on each side.
// Returns the patch's x range.
Rect label_on_line(const std::string &text, const int cx, const int left, const int line_y,
                   const Fl_Color bg, const Fl_Color fg)
{
    if (text.empty()) {
        return {};
    }
    const int tw = static_cast<int>(std::lround(fl_width(text.c_str())));
    const int pad = static_cast<int>(std::lround(fl_width(" ")));
    const int tx = cx >= 0 ? cx - tw / 2 : left;
    const int top = line_y - m::row_h() / 2 + 1;
    fl_color(bg);
    fl_rectf(tx - pad, top, tw + 2 * pad, m::row_h() - 2);
    fl_color(fg);
    fl_draw(text.c_str(), tx, line_y + (fl_height() + 1) / 2 - fl_descent());
    return {.x = tx - pad, .y = top, .w = tw + 2 * pad, .h = m::row_h() - 2};
}

Role frame_role(const Surface s, const bool active)
{
    if (s == Surface::Window) {
        return active ? Role::WinFrameActive : Role::WinFrame;
    }
    if (s == Surface::Tool) {
        return active ? Role::ToolFrameActive : Role::ToolFrame;
    }
    return active ? Role::DialogFrame : Role::DialogText;
}

Role title_role(const Surface s)
{
    return s == Surface::Window ? Role::WinTitle : s == Surface::Tool ? Role::ToolTitle : Role::DialogTitle;
}

Role icon_role(const Surface s)
{
    return s == Surface::Window ? Role::WinIcon : s == Surface::Tool ? Role::ToolIcon : Role::DialogIcon;
}

// Icon positions: "[■]" two cells from the left, "[↑]" two cells from the right.
int icon_w() { return 3 * m::cell_w(); }

} // namespace

Pane::Pane(const int x, const int y, const int w, const int h, const char *title, const Surface surface)
    : Fl_Group(x, y, w, h), title_(title ? title : ""), surface_(surface)
{
    end();
    box(FL_FLAT_BOX);
    clip_children(1);
}

Pane *Pane::of(Fl_Widget *w)
{
    for (; w; w = w->parent()) {
        if (auto *p = dynamic_cast<Pane *>(w)) {
            return p;
        }
    }
    return nullptr;
}

void Pane::content(Fl_Widget *w)
{
    if (content_) {
        remove(content_);
        Fl::delete_widget(content_);
    }
    content_ = w;

    if (w) {
        add(w);
        resizable(w);
        resize(x(), y(), this->w(), h());
    }
}

Size Pane::min_size() const
{
    return {
        .w = std::max(m::pane_min_w(), content_min_.w + 2 * m::content_x()),
        .h = std::max(m::pane_min_h(), content_min_.h + 2 * m::content_y())
    };
}

void Pane::resize(const int nx, const int ny, const int nw, const int nh)
{
    Fl_Group::resize(nx, ny, nw, nh);
    if (content_) {
        content_->resize(nx + m::content_x(), ny + m::content_y(), std::max(0, nw - 2 * m::content_x()),
                         std::max(0, nh - 2 * m::content_y()));
    }
    init_sizes();
}

void Pane::title(const std::string &t)
{
    title_ = t;
    damage(FL_DAMAGE_ALL);
}

void Pane::footer(const std::string &f)
{
    if (f == footer_) {
        return;
    }
    footer_ = f;
    redraw();   // the footer is on the frame, drawn by draw()
}

void Pane::number(const int n)
{
    number_ = n;
    redraw();
}

void Pane::selected(const bool a)
{
    if (a == selected_) {
        return;
    }
    selected_ = a;
    redraw();
}

void Pane::closable(const bool c)
{
    if (c == closable_) {
        return;
    }
    closable_ = c;
    redraw();
}

void Pane::zoomed(const bool z)
{
    zoomed_ = z;
    redraw();
}

Fl_Color Pane::frame_color() const { return fl(frame_role(surface_, selected_)); }

Rect Pane::close_box() const {
    return {.x = x() + 2 * m::cell_w(), .y = y(), .w = icon_w(), .h = m::content_y()};
}

Rect Pane::zoom_box() const {
    return {.x = x() + w() - 2 * m::cell_w() - icon_w(), .y = y(), .w = icon_w(), .h = m::content_y()};
}

int Pane::handle(const int event)
{
    if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE && selected_) {
        const int ex = Fl::event_x(), ey = Fl::event_y();
        if (on_close && closable_ && close_box().contains(ex, ey)) {
            on_close(this);   // may delete this pane: return at once
            return 1;
        }
        if (on_zoom && zoom_box().contains(ex, ey)) {
            on_zoom(this);
            return 1;
        }
    }
    return Fl_Group::handle(event);
}

void Pane::draw()
{
    if (damage() & ~FL_DAMAGE_CHILD) {
        color(surface_bg(surface_));
        draw_box();
        const Fl_Color frame = frame_color(), bg = color();
        fl_color(frame);

        if (selected_) {   // "═": two lines
            fl_rect(x() + m::frame_side_outer(), y() + m::frame_top_outer(), w() - 2 * m::frame_side_outer(),
                    h() - 2 * m::frame_top_outer());
            fl_rect(x() + m::frame_side_inner(), y() + m::frame_top_inner(), w() - 2 * m::frame_side_inner(),
                    h() - 2 * m::frame_top_inner());
        }
        else {         // "─": one line between them
            fl_rect(x() + m::frame_side_single(), y() + m::frame_top_single(),
                    w() - 2 * m::frame_side_single(), h() - 2 * m::frame_top_single());
        }

        fl_font(font(), font_size());

        // Labels sit in the middle of the top and bottom frame (the single line).
        const int top = y() + m::frame_top_single();
        const int bottom = y() + h() - 1 - m::frame_top_single();
        const Fl_Color title_fg = selected_ ? fl(title_role(surface_)) : frame;
        const int left_end = selected_ ? close_box().x + icon_w() : x() + 2 * m::cell_w();
        const int right_start = zoom_box().x - (number_ > 0 ? 3 * m::cell_w() : 0);

        // Title centered, but never over the icons; shortened with "..." if needed.
        std::string t = title_;
        const int room = right_start - left_end - 4 * m::cell_w();
        while (!t.empty() && fl_width(t.c_str()) > room) {
            t = t.size() > 4 ? t.substr(0, t.size() - 4) + "..." : std::string();
        }

        if (!t.empty()) {
            label_on_line(t, x() + w() / 2, 0, top, bg, title_fg);
        }

        if (number_ > 0) {
            label_on_line(std::to_string(number_), -1, right_start + m::cell_w(), top, bg, frame);
        }

        if (!footer_.empty()) {
            label_on_line(footer_, -1, x() + 3 * m::cell_w(), bottom, bg, frame);
        }

        if (selected_) {
            // "[■]" and "[↑]": brackets in the frame color, the symbol in the icon color.
            const Fl_Color icon = fl(icon_role(surface_));
            const int base = top + (fl_height() + 1) / 2 - fl_descent();
            auto bracket = [&](const Rect &r) {
                fl_color(bg);
                fl_rectf(r.x - 2, top - m::row_h() / 2 + 1, r.w + 4, m::row_h() - 2);
                fl_color(frame);
                fl_draw("[", r.x, base);
                fl_draw("]", r.x + 2 * m::cell_w(), base);
            };
            if (closable_) {
                bracket(close_box());
            }
            bracket(zoom_box());
            fl_color(icon);
            if (closable_) {
                fl_draw("\xE2\x96\xA0", close_box().x + m::cell_w(), base);   // ■
            }
            fl_draw(zoomed_ ? "\xE2\x86\x95" : "\xE2\x86\x91",            // ↕ or ↑
                    zoom_box().x + m::cell_w(), base);
        }
    }
    draw_children();
}

} // namespace FLTKRetro
