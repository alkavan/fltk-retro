// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Dialog.H>

#include <FLTKRetro/FLTKRetro_Default_Button.H>
#include <FLTKRetro/fltkr_theme.H>
#include <FLTKRetro/FLTKRetro_Form.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Spinner.H>
#include <FL/filename.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <system_error>

namespace FLTKRetro {
namespace m = metrics;

Dialog::Dialog(int w, int h, const char *title) : Fl_Double_Window(w, h, title)
{
    clear_border();
    color(fl(Role::DialogBg));
    set_modal();
    callback([](Fl_Widget *widget, void *) { dynamic_cast<Dialog *>(widget)->done(-1); });   // Esc
}

int Dialog::buttons_y() const { return h() - m::content_y() - 4 - m::button_h(); }

namespace {
void button_cb(Fl_Widget *b, void *data)
{
    auto *d = dynamic_cast<Dialog *>(b->window());
    d->done(static_cast<int>(reinterpret_cast<intptr_t>(data)));
}
} // namespace

Fl_Button *Dialog::add_buttons(const std::vector<std::string> &labels)
{
    labels_ = labels;
    if (labels_.empty()) {
        return nullptr;
    }

    // Right-aligned; made left to right so Tab follows the row and, among
    // the buttons, the default one gets the focus first.
    std::vector<int> widths;
    int x = w() - m::dialog_x() + m::gap();
    for (const std::string &l : labels_) {
        widths.push_back(std::max(button_width(l.c_str()), 10 * m::cell_w() + m::shadow()));
        x -= widths.back() + m::gap();
    }

    begin();
    Fl_Button *first = nullptr;
    for (std::size_t i = 0; i < labels_.size(); ++i) {
        const char *l = labels_[i].c_str();
        Fl_Button *b = i == 0 ? new Default_Button(x, buttons_y(), widths[i], m::button_h(), l)
                              : new Fl_Button(x, buttons_y(), widths[i], m::button_h(), l);
        b->callback(button_cb, reinterpret_cast<void *>(static_cast<intptr_t>(i)));
        if (!first) {
            first = b;
        }
        x += widths[i] + m::gap();
    }
    end();
    return first;
}

void Dialog::done(const int r)
{
    result_ = r;
    hide();
}

int Dialog::run()
{
    style(this);
    // Center on the newest other window that is not a menu or tooltip.
    const Fl_Window *parent = Fl::first_window();
    while (parent && (parent == this || parent->override() || !parent->visible())) {
        parent = Fl::next_window(parent);
    }

    if (parent) {
        position(parent->x() + (parent->w() - w()) / 2, parent->y() + (parent->h() - h()) / 3);
        force_position(1);   // no window manager decides for a borderless window
    }

    result_ = -1;
    show();

    while (shown()) {
        Fl::wait();
    }

    return result_;
}

Rect Dialog::close_box()
{
    return {.x = 2 * m::cell_w(), .y = 0, .w = 3 * m::cell_w(), .h = m::content_y()};
}

int Dialog::handle(const int event)
{
    switch (event) {
    case FL_PUSH:
        if (Fl::event_y() < m::content_y()) {
            if (close_box().contains(Fl::event_x(), Fl::event_y())) {
                done(-1);
                return 1;
            }

            dragging_ = true;   // the title line moves the dialog
            drag_x_ = Fl::event_x_root() - x();
            drag_y_ = Fl::event_y_root() - y();

            return 1;
        }
        break;
    case FL_DRAG:
        if (dragging_) {
            position(Fl::event_x_root() - drag_x_, Fl::event_y_root() - drag_y_);
            return 1;
        }
        break;
    case FL_RELEASE:
        if (dragging_) {
            dragging_ = false;
            return 1;
        }
        break;
    case FL_KEYBOARD:
        // Enter on a focused button presses that button. The default button
        // takes Enter as a shortcut only when no button has the focus, such
        // as from a text field.
        if ((Fl::event_key() == FL_Enter || Fl::event_key() == FL_KP_Enter) &&
            !(Fl::event_state() & (FL_SHIFT | FL_CTRL | FL_ALT | FL_META))) {
            auto *b = dynamic_cast<Fl_Button *>(Fl::focus());
            if (b && b->window() == this && b->active_r() && b->visible_r()) {
                b->do_callback(FL_REASON_RELEASED);
                return 1;
            }
        }
        break;
    default:
        break;
    }
    return Fl_Double_Window::handle(event);
}

void Dialog::draw()
{
    Fl_Double_Window::draw();   // background and children
    const Fl_Color bg = fl(Role::DialogBg), frame = fl(Role::DialogFrame);
    fl_color(frame);
    fl_rect(m::frame_side_outer(), m::frame_top_outer(), w() - 2 * m::frame_side_outer(), h() - 2 * m::frame_top_outer());
    fl_rect(m::frame_side_inner(), m::frame_top_inner(), w() - 2 * m::frame_side_inner(), h() - 2 * m::frame_top_inner());

    fl_font(font(), font_size());
    const int line = m::frame_top_single();
    const int base = line + (fl_height() + 1) / 2 - fl_descent();
    const int space = static_cast<int>(std::lround(fl_width(" ")));
    auto patch = [&](const int x, const int w) {
        fl_color(bg);
        fl_rectf(x, line - m::row_h() / 2 + 1, w, m::row_h() - 2);
    };
    if (label() && *label()) {
        const int tw = static_cast<int>(std::lround(fl_width(label())));
        const int tx = (w() - tw) / 2;
        patch(tx - space, tw + 2 * space);
        fl_color(fl(Role::DialogTitle));
        fl_draw(label(), tx, base);
    }
    const Rect c = close_box();
    patch(c.x - 2, c.w + 4);
    fl_color(frame);
    fl_draw("[", c.x, base);
    fl_draw("]", c.x + 2 * m::cell_w(), base);
    fl_color(fl(Role::DialogIcon));
    fl_rectf(c.x + m::cell_w() + 1, line - 3, m::cell_w() - 2, 7);
}

// ---- Ready-made dialogs ----------------------------------------------------

namespace {
int text_w() { return 44 * m::cell_w(); }   // message text wraps at about 44 columns

int text_height(const std::string &text, const int w)
{
    fl_font(font(), font_size());
    int tw = w, th = 0;
    fl_measure(text.c_str(), tw, th, 0);
    return th;
}

// FLTK draws a left-aligned label inside its box with 3 pixels free on each side.
constexpr int LABEL_INSET = 6;

// Width of the widest line of @p text, and how many lines it has.
void text_extent(const std::string &text, int &widest, int &lines)
{
    fl_font(font(), font_size());
    widest = 0;
    lines = 1;
    for (std::size_t start = 0;;) {
        const std::size_t end = text.find('\n', start);
        const std::string line = text.substr(start, end == std::string::npos ? end : end - start);
        widest = std::max(widest, static_cast<int>(std::lround(fl_width(line.c_str()))));
        if (end == std::string::npos) {
            return;
        }
        ++lines;
        start = end + 1;
    }
}

} // namespace

Message_Layout message_layout(const std::string &text, const std::vector<std::string> &buttons,
                              const bool preformatted)
{
    Message_Layout out;
    out.wrap = !preformatted;

    int bw = 0;
    for (const std::string &b : buttons) {
        bw += std::max(button_width(b.c_str()), 10 * m::cell_w() + m::shadow()) + m::gap();
    }

    int text_px = text_w();
    if (preformatted) {
        int lines = 0;
        text_extent(text, text_px, lines);
        text_px += LABEL_INSET;
        out.text_height = lines * fl_height();
        int sx = 0, sy = 0, sw = 0, sh = 0;
        Fl::screen_work_area(sx, sy, sw, sh);
        text_px = std::min(std::max(text_px, bw), sw - 2 * m::dialog_x());
    }
    out.width = std::max(text_px, bw) + 2 * m::dialog_x();
    if (!preformatted) {
        out.text_height = text_height(text, out.width - 2 * m::dialog_x());
    }
    return out;
}

namespace {
// A dialog with the text at the top and buttons below; returns the result.
// The text wraps at about 44 columns, or when preformatted keeps its lines
// and the dialog is as wide as the longest one (at most the screen).
int text_dialog(const char *title, const std::string &text, const std::vector<std::string> &buttons,
                const bool preformatted)
{
    const auto [width_, text_height_, wrap_] = message_layout(text, buttons, preformatted);
    const int h = m::dialog_y() + text_height_ + 2 * m::gap() + m::button_h() + m::content_y() + 4;
    Dialog d(width_, h, title);

    auto *t = new Fl_Box(Dialog::client_x(), Dialog::client_y(), d.client_w(), text_height_);
    t->copy_label(text.c_str());
    t->align(FL_ALIGN_INSIDE | FL_ALIGN_TOP_LEFT | (wrap_ ? FL_ALIGN_WRAP : FL_ALIGN_CLIP));
    t->labeltype(FL_NORMAL_LABEL);
    d.add_buttons(buttons);
    d.end();

    return d.run();
}

} // namespace

void message(const char *title, const std::string &text, const bool preformatted)
{
    text_dialog(title, text, {"&OK"}, preformatted);
}

int ask(const char *title, const std::string &text, const std::vector<std::string> &buttons,
        const bool preformatted)
{
    return text_dialog(title, text, buttons, preformatted);
}

bool input(const char *title, const char *prompt, std::string &value)
{
    const int w = text_w() + 2 * m::dialog_x();
    Dialog d(w, 0, title);
    Form f(Dialog::client_x(), Dialog::client_y(), d.client_w());
    auto *in = f.field<Fl_Input>(prompt);
    in->value(value.c_str());
    d.size(w, f.y() + m::gap() + m::button_h() + m::content_y() + 4);
    d.add_buttons({"&OK", "Cancel"});
    d.end();
    in->take_focus();
    if (d.run() != 0) {
        return false;
    }
    value = in->value();
    return true;
}

// ---- Font dialog ------------------------------------------------------------

namespace {
// The sample line of the font dialog, in the face and size being chosen.
class FontPreview : public Fl_Widget {
public:
    FontPreview(const int x, const int y, const int w, const int h) : Fl_Widget(x, y, w, h) {}
    Fl_Font face = FL_COURIER;
    int size = 16;

    void draw() override
    {
        fl_push_clip(x(), y(), w(), h());
        fl_color(fl(Role::InputBg));
        fl_rectf(x(), y(), w(), h());
        fl_color(fl(Role::InputText));
        fl_font(face, size);
        const int base = y() + (h() - fl_height()) / 2 + fl_height() - fl_descent();
        fl_draw("Turbo Vision 1990 \xE2\x95\x94\xE2\x95\x90\xE2\x95\x97 \xE2\x88\x9A \xE2\x96\xA0 \xE2\x96\x91",
                x() + m::cell_w(), base);
        fl_pop_clip();
    }
};

struct FontDialog {
    Fl_Hold_Browser *faces;
    Fl_Spinner *size;
    Fl_Box *hint;
    FontPreview *preview;
    std::string hint_text;

    [[nodiscard]] const Font_Face &face() const
    {
        const int i = std::max(1, faces->value());
        return font_faces()[static_cast<size_t>(i - 1)];
    }

    // The spinner offers only the face's sizes: the IBM fonts step by their
    // own size (16, 32, 48, 64), others by one.
    void set_range()
    {
        const Font_Face &f = face();
        const std::vector<int> sizes = font_sizes(f);
        size->range(sizes.front(), sizes.back());
        size->step(sharp_sizes_only(f) ? f.size : 1);
        hint_text = (sharp_sizes_only(f) ? "Sharp sizes: " : "Sizes: ") + font_sizes_text(f);
        hint->label(hint_text.c_str());
        hint->redraw();
    }

    // The allowed size nearest to s (a typed size may be any number).
    [[nodiscard]] int snap(const int s) const
    {
        int best = font_sizes(face()).front();
        for (const int a : font_sizes(face())) {
            if (std::abs(a - s) < std::abs(best - s)) {
                best = a;
            }
        }
        return best;
    }

    void update() const
    {
        const Font_Face &f = face();
        const int s = snap(static_cast<int>(size->value()));
        if (s != static_cast<int>(size->value())) {
            size->value(s);
        }

        preview->face = load_font(f.id);
        if (preview->face < 0) {
            preview->face = FL_COURIER;
        }
        preview->size = s;
        preview->redraw();
    }

    static void face_cb(Fl_Widget *, void *data)
    {
        auto *d = static_cast<FontDialog *>(data);
        d->set_range();
        d->size->value(d->face().size);   // a new face starts at its own size
        d->update();
    }
    static void size_cb(Fl_Widget *, void *data)
    {
        static_cast<FontDialog *>(data)->update();
    }
};
} // namespace

bool choose_font(std::string &id, int &size)
{
    const int w = 58 * m::cell_w() + 2 * m::dialog_x();
    Dialog d(w, 0, "Font");
    Form f(Dialog::client_x(), Dialog::client_y(), d.client_w());
    FontDialog fd{};
    const int n = static_cast<int>(font_faces().size());
    fd.faces = f.field<Fl_Hold_Browser>("&Font", std::min(n, 10) * (m::char_h() + 2) + 4);   // scrolls past 10
    for (const Font_Face &face : font_faces()) {
        fd.faces->add(face.name);
    }

    fd.faces->callback(FontDialog::face_cb, &fd);
    fd.faces->when(FL_WHEN_CHANGED);
    fd.size = f.field<Fl_Spinner>("&Size (pixels)");
    fd.size->size(12 * m::cell_w(), fd.size->h());
    fd.size->callback(FontDialog::size_cb, &fd);
    fd.size->when(FL_WHEN_CHANGED);
    fd.hint = new Fl_Box(fd.size->x() + fd.size->w() + m::gap(), fd.size->y(),
                         d.client_w() - fd.size->w() - m::gap(), fd.size->h());
    fd.hint->align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT | FL_ALIGN_CLIP);
    f.heading("Sample");

    const int preview_h = std::max(2 * m::row_h(), 72);
    fd.preview = new FontPreview(f.x(), f.y(), f.w(), preview_h);
    f.skip(preview_h + m::gap());
    d.size(w, f.y() + m::gap() + m::button_h() + m::content_y() + 4);
    d.add_buttons({"&OK", "Cancel"});
    d.end();

    int current = 1;
    for (int i = 0; i < n; ++i) {
        if (id == font_faces()[static_cast<size_t>(i)].id) {
            current = i + 1;
        }
    }

    fd.faces->value(current);
    fd.set_range();
    fd.size->value(size > 0 ? size : fd.face().size);
    fd.update();
    fd.faces->take_focus();

    if (d.run() != 0) {
        return false;
    }

    id = fd.face().id;
    size = static_cast<int>(fd.size->value());

    return true;
}

// ---- File dialog -----------------------------------------------------------

namespace {
namespace fs = std::filesystem;

struct FileDialog {
    Dialog *dialog;
    Fl_Input *name;
    Fl_Hold_Browser *files;
    Fl_Box *where;
    std::string pattern, dir, where_text;
    bool save;
    bool confirm_overwrite;
    bool folder = false;   // choose_folder(): list folders only, pick one

    void list(const std::string &d)
    {
        std::error_code ec;
        const fs::path p = fs::weakly_canonical(fs::absolute(d, ec), ec);
        if (!fs::is_directory(p, ec)) {
            return;
        }
        dir = p.string();
        files->clear();
        std::vector<std::string> dirs, plain;
        for (const fs::directory_entry &e : fs::directory_iterator(p, ec)) {
            const std::string n = e.path().filename().string();
            if (n.empty() || n[0] == '.') {
                continue;
            }

            if (e.is_directory(ec)) {
                dirs.push_back(n + "/");
            }
            else if (!folder && fl_filename_match(n.c_str(), pattern.c_str())) {
                plain.push_back(n);
            }
        }

        std::ranges::sort(dirs);
        std::ranges::sort(plain);

        if (p.has_parent_path() && p != p.root_path()) {
            files->add("../");
        }

        for (const std::string &n : plain) {
            files->add(n.c_str());
        }

        for (const std::string &n : dirs) {
            files->add(n.c_str());
        }

        where_text = folder ? dir : dir + "/" + pattern;
        if (folder) {
            name->value(dir.c_str());
        }
        where->label(where_text.c_str());
        dialog->redraw();
    }

    // Enter a directory, or accept a file (a folder with choose_folder()).
    // Returns true when done.
    bool pick(const std::string &entry, bool enter = false)
    {
        if (entry.empty()) {
            return false;
        }

        const fs::path p = fs::path(entry).is_absolute() ? fs::path(entry) : fs::path(dir) / entry;
        std::error_code ec;
        if (folder && !enter) {
            if (!fs::is_directory(p, ec)) {
                return false;
            }
            name->value(fs::weakly_canonical(p, ec).string().c_str());
            return true;
        }
        if (fs::is_directory(p, ec)) {
            list(p.string());
            if (!folder) {
                name->value("");
            }
            return false;
        }

        const bool exists = fs::exists(p, ec);
        if (!save && !exists) {
            return false;
        }

        // The default button is "No", so Enter never replaces a file.
        if (needs_overwrite_confirm(save, confirm_overwrite, exists)
            && ask("Save", p.filename().string() + " already exists. Replace it?", {"&No", "&Yes"}) != 1) {
            return false;
        }

        name->value(p.lexically_normal().string().c_str());
        return true;
    }

    static void browser_cb(Fl_Widget *, void *data)
    {
        auto *fd = static_cast<FileDialog *>(data);
        const int line = fd->files->value();
        if (line <= 0) {
            return;
        }
        const std::string entry = fd->files->text(line);
        if (Fl::event_clicks()) {   // double click: open
            Fl::event_clicks(0);
            if (fd->pick(entry, fd->folder)) {   // a folder is entered, not chosen
                fd->dialog->done(0);
            }
        }
        else if (fd->folder) {
            fd->name->value((fs::path(fd->dir) / entry).lexically_normal().string().c_str());
        }
        else if (entry.back() != '/') {
            fd->name->value(entry.c_str());
        }
    }
};
} // namespace

namespace {

bool file_dialog(const char *title, const char *pattern, std::string &path, bool save, bool confirm_overwrite,
                 bool folder)
{
    const int W = 60 * m::cell_w(), H = 400;
    Dialog d(W, H, title);
    const int bx = W - m::dialog_x() - (12 * m::cell_w() + m::shadow());
    const int fw = bx - m::gap() - m::dialog_x();
    Form f(Dialog::client_x(), Dialog::client_y(), fw);

    FileDialog fd{
        .dialog = &d,
        .name = nullptr,
        .files = nullptr,
        .where = nullptr,
        .pattern = pattern && *pattern ? pattern : "*",
        .dir = "",
        .where_text = "",
        .save = save,
        .confirm_overwrite = confirm_overwrite,
        .folder = folder
    };

    fd.name = f.field<Fl_Input>(folder ? "&Folder" : "&Name");
    const int list_h = d.buttons_y() - f.y() - m::label_h() - m::label_h() - m::gap();
    fd.files = f.field<Fl_Hold_Browser>("&Files", list_h);
    fd.files->callback(FileDialog::browser_cb, &fd);
    fd.files->when(FL_WHEN_CHANGED);
    fd.where = new Fl_Box(m::dialog_x(), f.y() - m::gap(), W - 2 * m::dialog_x(), m::label_h());
    fd.where->align(FL_ALIGN_INSIDE | FL_ALIGN_LEFT | FL_ALIGN_CLIP);

    // Buttons on the right, top to bottom, like the Borland dialog.
    const int bw = 12 * m::cell_w() + m::shadow();
    auto *open = new Default_Button(bx, fd.name->y(), bw, m::button_h(),
                                    folder ? "&Select" : save ? "&Save" : "&Open");
    auto *cancel = new Fl_Button(bx, fd.name->y() + m::button_h() + m::gap(), bw, m::button_h(), "Cancel");
    open->callback([](Fl_Widget *, void *data) {
        if (auto *fd_ = static_cast<FileDialog *>(data); fd_->pick(fd_->name->value())) {
            fd_->dialog->done(0);
        }
    }, &fd);
    cancel->callback([](Fl_Widget *w, void *) { dynamic_cast<Dialog *>(w->window())->done(-1); });
    d.end();

    std::error_code ec;
    if (const fs::path start = path.empty() ? fs::current_path(ec) : fs::path(path);
        fs::is_directory(start, ec)) {
        fd.list(start.string());
    }
    else {
        fd.list(start.has_parent_path() ? start.parent_path().string() : ".");
        fd.name->value(start.filename().string().c_str());
    }

    fd.name->take_focus();

    if (d.run() != 0) {
        return false;
    }

    path = fd.name->value();
    return true;
}

} // namespace

bool choose_file(const char *title, const char *pattern, std::string &path, bool save, bool confirm_overwrite)
{
    return file_dialog(title, pattern, path, save, confirm_overwrite, false);
}

bool choose_folder(const char *title, std::string &path)
{
    return file_dialog(title, nullptr, path, false, false, true);
}

} // namespace FLTKRetro
