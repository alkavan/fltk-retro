// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Status_Line.H>
#include <FLTKRetro/fltkr_fonts.H>
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl.H>
#include <FL/fl_draw.H>

#include <cmath>

namespace FLTKRetro {

Status_Line::Status_Line(const int x, const int y, const int w, const int h) : Fl_Widget(x, y, w, h)
{
    box(FL_FLAT_BOX);
}

Status_Line::~Status_Line() { Fl::remove_timeout(clear_cb, this); }

void Status_Line::add(const std::string &hint, const int shortcut, std::function<void()> action)
{
    items_.push_back({.hint = hint, .shortcut = shortcut, .action = std::move(action), .hit = {}});
    redraw();
}

void Status_Line::clear()
{
    items_.clear();
    redraw();
}

void Status_Line::message(const std::string &text, const double seconds)
{
    message_ = text;
    Fl::remove_timeout(clear_cb, this);
    if (seconds > 0) {
        Fl::add_timeout(seconds, clear_cb, this);
    }
    redraw();
}

void Status_Line::info(const std::string &text)
{
    info_ = text;
    redraw();
}

void Status_Line::clear_cb(void *data)
{
    auto *s = static_cast<Status_Line *>(data);
    s->message_.clear();
    s->redraw();
}

int Status_Line::handle(const int event)
{
    if (event == FL_PUSH) {
        for (Item &it : items_) {
            if (it.action && it.hit.contains(Fl::event_x(), Fl::event_y())) {
                return 1;   // act on release, like a button
            }
        }
        return 0;
    }

    if (event == FL_RELEASE) {
        for (Item &it : items_) {
            if (it.action && it.hit.contains(Fl::event_x(), Fl::event_y())) {
                it.action();
                return 1;
            }
        }
        return 0;
    }

    if (event == FL_SHORTCUT) {
        for (const Item &it : items_) {
            if (it.action && it.shortcut && Fl::test_shortcut(it.shortcut)) {
                it.action();
                return 1;
            }
        }
    }

    return Fl_Widget::handle(event);
}

void Status_Line::draw()
{
    fl_color(fl(Role::StatusBg));
    fl_rectf(x(), y(), w(), h());
    fl_font(font(), font_size());
    const int base = y() + (h() + fl_height()) / 2 - fl_descent();
    const int space = static_cast<int>(std::lround(fl_width(" ")));

    // The info text on the right; the hints and the message get the rest.
    int right = x() + w() - metrics::bar_pad();
    if (!info_.empty()) {
        const int iw = static_cast<int>(std::lround(fl_width(info_.c_str())));
        right -= iw;
        fl_color(fl(Role::StatusText));
        fl_draw(info_.c_str(), right, base);
        right -= 2 * space;
    }

    // Hints: toggle between the text and hotkey color at every '~'. A hint
    // that does not fit before the info text is left out, with the rest.
    int cx = x() + metrics::bar_pad();
    for (Item &it : items_) {
        std::string plain;
        for (const char c : it.hint) {
            if (c != '~') {
                plain += c;
            }
        }

        const int start = cx;
        if (const int end = cx + static_cast<int>(std::lround(fl_width(plain.c_str()))); end > right) {
            it.hit = {};
            cx = right;   // later hints are left out too
            continue;
        }

        bool hot = false;
        std::string run;
        auto flush = [&] {
            fl_color(fl(hot ? Role::StatusHotkey : Role::StatusText));
            fl_draw(run.c_str(), cx, base);
            cx += static_cast<int>(std::lround(fl_width(run.c_str())));
            run.clear();
        };
        for (const char c : it.hint) {
            if (c == '~') {
                flush();
                hot = !hot;
            }
            else {
                run += c;
            }
        }
        flush();
        it.hit = {.x = start - space, .y = y(), .w = cx - start + 2 * space, .h = h()};
        cx += 2 * space;
    }

    if (!message_.empty()) {
        // "│ message", clipped between the hints and the info text.
        const std::string m = "\xE2\x94\x82 " + message_;
        fl_push_clip(cx, y(), std::max(0, right - cx), h());
        fl_color(fl(Role::StatusText));
        fl_draw(m.c_str(), cx, base);
        fl_pop_clip();
    }
}

} // namespace FLTKRetro
