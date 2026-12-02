// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Memo_View.H>

#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl_Scrollbar.H>

#include <algorithm>
#include <cstdlib>

namespace FLTKRetro {

Memo_View::Memo_View(const int x, const int y, const int w, const int h, const Surface surface)
    : Fl_Text_Editor(x, y, w, h)
    , surface_(surface)
{
    buffer(&buf_);
    Memo_View::apply_theme();
}

Memo_View::~Memo_View()
{
    buffer(nullptr);
}

void Memo_View::surface(const Surface s)
{
    if (surface_ == s) {
        return;
    }
    surface_ = s;
    apply_theme();
}

void Memo_View::text(const std::string &s)
{
    buf_.text(s.c_str());
    insert_position(0);
    show_insert_position();
}

std::string Memo_View::text() const
{
    char *t = const_cast<Fl_Text_Buffer &>(buf_).text();
    std::string s = t ? t : "";
    std::free(t);
    return s;
}

void Memo_View::apply_theme()
{
    box(FL_FLAT_BOX);
    const bool dialog = surface_ == Surface::Dialog;
    color(dialog ? fl(Role::InputBg) : surface_bg(surface_));
    textcolor(dialog ? fl(Role::InputText) : surface_text(surface_));
    selection_color(fl(dialog ? Role::InputSelBg : Role::EditorSelBg));
    cursor_color(textcolor());
    textfont(font());
    textsize(font_size());
    for (int i = 0; i < children(); ++i) {
        if (auto *sb = dynamic_cast<Fl_Scrollbar *>(child(i))) {
            style(sb, surface_);
        }
    }
    redraw();
}

void Memo_View::take_over(Fl_Widget *old)
{
    auto *o = dynamic_cast<Memo_View *>(old);
    if (!o) {
        return;
    }
    surface_ = o->surface_;
    const int pos = o->insert_position();
    const int row = o->scroll_row();
    const int col = o->scroll_col();
    buf_.text(o->text().c_str());
    apply_theme();
    insert_position(std::min(pos, buf_.length()));
    scroll(row, col);
    show_insert_position();
}

} // namespace FLTKRetro
