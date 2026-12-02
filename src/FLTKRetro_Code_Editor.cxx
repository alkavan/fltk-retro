// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Code_Editor.H>

#include <FLTKRetro/FLTKRetro_Pane.H>
#include <FLTKRetro/fltkr_fonts.H>

#include <FL/Fl.H>
#include <FL/Fl_Scrollbar.H>

#include <cctype>
#include <set>

namespace FLTKRetro {

// ---- Highlighting ----------------------------------------------------------

namespace {
bool ident(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

const std::set<std::string> &keywords()
{
    static const std::set<std::string> k = {
        "auto", "bool", "break", "case", "catch", "char", "class", "const", "constexpr",
        "continue", "default", "delete", "do", "double", "else", "enum", "explicit", "extern",
        "false", "float", "for", "friend", "goto", "if", "inline", "int", "long", "namespace",
        "new", "nullptr", "operator", "override", "private", "protected", "public", "return",
        "short", "signed", "sizeof", "static", "struct", "switch", "template", "this", "throw",
        "true", "try", "typedef", "typename", "union", "unsigned", "using", "virtual", "void",
        "volatile", "while",
    };
    return k;
}
} // namespace

std::string highlight_cpp(const std::string &t)
{
    std::string s(t.size(), STYLE_TEXT);
    const size_t n = t.size();
    size_t i = 0;
    bool line_start = true;   // only spaces since the last newline
    while (i < n) {
        const char c = t[i];
        if (c == '\n') {
            line_start = true;
            ++i;
            continue;
        }
        if (c == '/' && i + 1 < n && t[i + 1] == '/') {             // // comment
            while (i < n && t[i] != '\n') {
                s[i++] = STYLE_COMMENT;
            }
            continue;
        }
        if (c == '/' && i + 1 < n && t[i + 1] == '*') {             // /* comment */
            const size_t end = t.find("*/", i + 2);
            const size_t stop = end == std::string::npos ? n : end + 2;
            for (; i < stop; ++i) {
                s[i] = STYLE_COMMENT;
            }
            line_start = false;
            continue;
        }
        if (c == '#' && line_start) {                               // #include ...
            while (i < n && t[i] != '\n') {
                if (t[i] == '/' && i + 1 < n && (t[i + 1] == '/' || t[i + 1] == '*')) {
                    break;   // a comment after the directive
                }
                s[i++] = STYLE_PREPROC;
            }
            continue;
        }
        if (c == ' ' || c == '\t') {
            ++i;
            continue;
        }
        line_start = false;
        if (c == '"' || c == '\'') {                                // "string", 'c'
            s[i++] = STYLE_STRING;
            while (i < n && t[i] != c && t[i] != '\n') {
                if (t[i] == '\\' && i + 1 < n) {
                    s[i++] = STYLE_STRING;
                }
                s[i++] = STYLE_STRING;
            }
            if (i < n && t[i] == c) {
                s[i++] = STYLE_STRING;
            }
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {          // 42, 0x2A, 1.5f
            while (i < n && (ident(t[i]) || t[i] == '.')) {
                s[i++] = STYLE_NUMBER;
            }
            continue;
        }
        if (ident(c)) {                                             // keyword or name
            const size_t start = i;
            while (i < n && ident(t[i])) {
                ++i;
            }
            if (keywords().count(t.substr(start, i - start))) {
                for (size_t k = start; k < i; ++k) {
                    s[k] = STYLE_KEYWORD;
                }
            }
            continue;
        }
        ++i;
    }
    return s;
}

// ---- Document --------------------------------------------------------------

Document::Document()
{
    text_.tab_distance(4);
    text_.add_modify_callback(changed_cb, this);
}

Document::~Document() { text_.remove_modify_callback(changed_cb, this); }

void Document::set(const std::string &t)
{
    loading_ = true;
    text_.text(t.c_str());
    loading_ = false;
    modified_ = false;
    restyle();
}

std::string Document::get() const
{
    char *t = const_cast<Fl_Text_Buffer &>(text_).text();
    std::string s(t);
    std::free(t);
    return s;
}

void Document::restyle()
{
    // The whole buffer each time: simple, and fast enough for source files.
    styles_.text(highlight_cpp(get()).c_str());
}

void Document::changed_cb(int, int inserted, int deleted, int, const char *, void *data)
{
    auto *d = static_cast<Document *>(data);
    if (inserted == 0 && deleted == 0) {
        return;   // selection change only
    }
    if (!d->loading_) {
        d->modified_ = true;
        d->restyle();
    }
}

// ---- Code_Editor ------------------------------------------------------------

Code_Editor::Code_Editor(int x, int y, int w, int h, std::shared_ptr<Document> doc)
    : Fl_Text_Editor(x, y, w, h), doc_(doc ? std::move(doc) : std::make_shared<Document>())
{
    buffer(doc_->text());
    cursor_style(BLOCK_CURSOR);
    apply_theme();
}

Code_Editor::~Code_Editor()
{
    // Detach before doc_ (maybe the last reference) frees the buffers.
    highlight_data(nullptr, nullptr, 0, 0, nullptr, nullptr);
    buffer(nullptr);
}

void Code_Editor::take_over(Fl_Widget *old)
{
    auto *o = dynamic_cast<Code_Editor *>(old);
    if (!o || o->doc_ != doc_) {
        return;
    }
    insert_position(o->insert_position());
    scroll(o->scroll_row(), 0);
}

void Code_Editor::apply_theme()
{
    const Role roles[6] = {Role::EditorText, Role::EditorKeyword, Role::EditorComment,
                           Role::EditorString, Role::EditorNumber, Role::EditorPreproc};
    for (int i = 0; i < 6; ++i) {
        table_[i] = {fl(roles[i]), font(), font_size(), 0, 0};
    }
    highlight_data(doc_->styles(), table_, 6, STYLE_TEXT, nullptr, nullptr);
    box(FL_FLAT_BOX);
    color(fl(Role::WinBg));
    textcolor(fl(Role::EditorText));
    textfont(font());
    textsize(font_size());
    selection_color(fl(Role::EditorSelBg));
    cursor_color(fl(Role::EditorText));
    linenumber_bgcolor(fl(Role::WinBg));
    linenumber_fgcolor(fl(Role::WinFrame));
    linenumber_font(font());
    linenumber_size(font_size());
    for (int i = 0; i < children(); ++i) {
        if (auto *sb = dynamic_cast<Fl_Scrollbar *>(child(i))) {
            style(sb);
        }
    }
    redraw();
}

int Code_Editor::handle(int event)
{
    const int r = Fl_Text_Editor::handle(event);
    if (event == FL_KEYBOARD || event == FL_PUSH || event == FL_DRAG || event == FL_RELEASE ||
        event == FL_FOCUS || event == FL_PASTE) {
        update_footer();
    }
    return r;
}

void Code_Editor::update_footer()
{
    Pane *p = Pane::of(this);
    if (!p) {
        return;
    }
    const int pos = insert_position();
    const int line = buffer()->count_lines(0, pos) + 1;
    const int col = pos - buffer()->line_start(pos) + 1;
    p->footer((doc_->modified() ? "*" : "") + std::string(" ") + std::to_string(line) + ":" +
              std::to_string(col) + " ");
}

} // namespace FLTKRetro
