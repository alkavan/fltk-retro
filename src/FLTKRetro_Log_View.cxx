// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Log_View.H>
#include <FLTKRetro/fltkr_fonts.H>

namespace FLTKRetro {

Log_View::Log_View(const int x, const int y, const int w, const int h)
: Fl_Text_Display(x, y, w, h)
{
    buffer(&text_);
    Log_View::apply_theme();
}

Log_View::~Log_View()
{
    highlight_data(nullptr, nullptr, 0, 0, nullptr, nullptr);
    buffer(nullptr);
}

void Log_View::append(Msg_Kind kind, const std::string &line)
{
    const std::string l = line + "\n";
    text_.append(l.c_str());
    styles_.append(std::string(l.size(), static_cast<char>('A' + static_cast<int>(kind))).c_str());
    scroll(text_.count_lines(0, text_.length()), 0);
}

void Log_View::clear_log()
{
    text_.text("");
    styles_.text("");
    scroll(0, 0);
}

void Log_View::take_over(Fl_Widget *old)
{
    auto *o = dynamic_cast<Log_View *>(old);
    if (!o) {
        return;
    }
    char *t = o->text_.text(), *s = o->styles_.text();
    text_.text(t);
    styles_.text(s);
    std::free(t);
    std::free(s);
    scroll(o->scroll_row(), 0);
}

void Log_View::apply_theme()
{
    constexpr Role roles[4] = {Role::MsgText, Role::MsgError, Role::MsgWarning, Role::MsgNote};
    for (int i = 0; i < 4; ++i) {
        table_[i] = {.color = fl(roles[i]), .font = font(), .size = font_size(), .attr = 0, .bgcolor = 0};
    }

    highlight_data(&styles_, table_, 4, 'A', nullptr, nullptr);
    box(FL_FLAT_BOX);
    color(fl(Role::WinBg));
    textcolor(fl(Role::MsgText));
    textfont(font());
    textsize(font_size());
    selection_color(fl(Role::EditorSelBg));

    for (int i = 0; i < children(); ++i) {
        if (auto *sb = dynamic_cast<Fl_Scrollbar *>(child(i))) {
            style(sb);
        }
    }

    redraw();
}

} // namespace FLTKRetro
