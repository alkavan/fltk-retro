// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_List_View.H>

#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl_Scrollbar.H>

namespace FLTKRetro {

namespace {

void list_colors(const Surface s, Fl_Color &bg, Fl_Color &fg, Fl_Color &sel)
{
    if (s == Surface::Dialog) {
        bg = fl(Role::ListBg);
        fg = fl(Role::ListText);
        sel = fl(Role::ListSelBg);
    }
    else if (s == Surface::Tool) {
        bg = fl(Role::ToolBg);
        fg = fl(Role::ToolText);
        sel = fl(Role::ToolSelBg);
    }
    else {
        bg = fl(Role::WinBg);
        fg = fl(Role::WinText);
        sel = fl(Role::WinSelBg);
    }
}

std::string formatted(const std::string &label, const bool dimmed)
{
    // @. stops further format parsing so a label may contain '@'.
    return (dimmed ? "@N@." : "@.") + label;
}

} // namespace

List_View::List_View(const int x, const int y, const int w, const int h, const Surface surface)
    : Fl_Hold_Browser(x, y, w, h)
    , surface_(surface)
{
    when(FL_WHEN_CHANGED);
    List_View::apply_theme();
}

void List_View::surface(const Surface s)
{
    if (surface_ == s) {
        return;
    }
    surface_ = s;
    apply_theme();
}

void List_View::clear_items()
{
    items_.clear();
    clear();
}

int List_View::add_item(const std::string &label, const bool dimmed, void *data)
{
    items_.push_back(Item{label, dimmed, data});
    const int index = static_cast<int>(items_.size());
    add(formatted(label, dimmed).c_str(), data);
    return index;
}

void List_View::remove_item(const int index)
{
    if (!item_ptr(index)) {
        return;
    }
    const int sel = selected();
    items_.erase(items_.begin() + (index - 1));
    remove(index);
    if (sel == index) {
        selected(0);
    }
    else if (sel > index) {
        selected(sel - 1);
    }
}

int List_View::item_count() const
{
    return static_cast<int>(items_.size());
}

const List_View::Item *List_View::item_ptr(const int index) const
{
    if (index < 1 || index > item_count()) {
        return nullptr;
    }
    return &items_[static_cast<std::size_t>(index - 1)];
}

List_View::Item *List_View::item_ptr(const int index)
{
    return const_cast<Item *>(static_cast<const List_View *>(this)->item_ptr(index));
}

const std::string &List_View::item_label(const int index) const
{
    static const std::string empty;
    const Item *it = item_ptr(index);
    return it ? it->label : empty;
}

void List_View::item_label(const int index, const std::string &label)
{
    if (Item *it = item_ptr(index)) {
        it->label = label;
        write_line(index);
    }
}

bool List_View::item_dimmed(const int index) const
{
    const Item *it = item_ptr(index);
    return it && it->dimmed;
}

void List_View::item_dimmed(const int index, const bool dimmed)
{
    if (Item *it = item_ptr(index)) {
        if (it->dimmed != dimmed) {
            it->dimmed = dimmed;
            write_line(index);
        }
    }
}

void *List_View::item_data(const int index) const
{
    const Item *it = item_ptr(index);
    return it ? it->data : nullptr;
}

void List_View::item_data(const int index, void *data)
{
    if (Item *it = item_ptr(index)) {
        it->data = data;
        this->data(index, data);
    }
}

int List_View::selected() const
{
    return value();
}

void List_View::selected(const int index)
{
    if (index < 1 || index > item_count()) {
        deselect();
        return;
    }
    value(index);
    show(index);
}

void List_View::write_line(const int index)
{
    const Item *it = item_ptr(index);
    if (!it) {
        return;
    }
    text(index, formatted(it->label, it->dimmed).c_str());
    data(index, it->data);
}

void List_View::relabel_all()
{
    const int sel = selected();
    const int top = topline();
    clear();
    for (const Item &it : items_) {
        add(formatted(it.label, it.dimmed).c_str(), it.data);
    }
    if (sel >= 1 && sel <= item_count()) {
        value(sel);
    }
    if (top >= 1 && top <= item_count()) {
        topline(top);
    }
}

void List_View::apply_theme()
{
    Fl_Color bg, fg, sel;
    list_colors(surface_, bg, fg, sel);
    box(FL_FLAT_BOX);
    color(bg);
    textcolor(fg);
    selection_color(sel);
    textfont(font());
    textsize(font_size());
    for (int i = 0; i < children(); ++i) {
        if (auto *sb = dynamic_cast<Fl_Scrollbar *>(child(i))) {
            style(sb, surface_);
        }
    }
    relabel_all();
    redraw();
}

void List_View::take_over(Fl_Widget *old)
{
    auto *o = dynamic_cast<List_View *>(old);
    if (!o) {
        return;
    }
    items_ = o->items_;
    surface_ = o->surface_;
    apply_theme();
    selected(o->selected());
}

} // namespace FLTKRetro
