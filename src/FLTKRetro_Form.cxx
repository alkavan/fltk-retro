// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <FL/fl_draw.H>

#include <string>
#include <cmath>

namespace FLTKRetro {

int text_width(const char *text)
{
    std::string plain;
    for (const char *p = text; p && *p; ++p) {
        if (*p == '&' && p[1]) {
            ++p;
        }
        plain += *p;
    }
    fl_font(font(), font_size());
    return static_cast<int>(std::lround(fl_width(plain.c_str())));
}

std::string ellipsize(const std::string &text, const int width)
{
    fl_font(font(), font_size());
    auto px = [](const std::string &s) { return static_cast<int>(std::lround(fl_width(s.c_str()))); };
    if (px(text) <= width) {
        return text;
    }

    // The longest start made of whole characters that still fits with the dots.
    const std::string dots = "...";
    std::size_t keep = 0;
    for (std::size_t next = 0; next < text.size();) {
        ++next;
        while (next < text.size() && (static_cast<unsigned char>(text[next]) & 0xC0) == 0x80) {
            ++next;
        }
        if (px(text.substr(0, next) + dots) > width) {
            break;
        }
        keep = next;
    }
    if (keep == 0 && px(dots) > width) {
        return "";
    }
    return text.substr(0, keep) + dots;
}

int button_width(const char *label)
{
    return text_width(label) + metrics::button_pad() + metrics::shadow();
}

Fl_Button *button(const int x, const int y, const char *label, Fl_Callback *cb, void *data, const int w)
{
    auto *b = new Fl_Button(x, y, w > 0 ? w : button_width(label), metrics::button_h(), label);
    if (cb) {
        b->callback(cb, data);
    }
    return b;
}

Fl_Box *label(const int x, const int y, const int w, const char *text)
{
    auto *b = new Fl_Box(x, y, w, metrics::label_h(), text);
    b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    return b;
}

Fl_Box *Form::heading(const char *text)
{
    Fl_Box *b = label(x_, y_, w_, text);
    y_ += metrics::label_h();
    return b;
}

} // namespace FLTKRetro
