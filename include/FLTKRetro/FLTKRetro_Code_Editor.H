// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Code_Editor.H
 * A ready-made pane view: a code editor with simple C/C++ highlighting.
 *
 * Several editors can share one @ref FLTKRetro::Document, as in a split.
 */

#pragma once
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Text_Editor.H>

#include <memory>
#include <string>

namespace FLTKRetro {

/** Style character written by @ref FLTKRetro::highlight_cpp, one per byte of text. */
enum Style : char {
    STYLE_TEXT = 'A',  ///< Ordinary text (@ref Role::EditorText).
    STYLE_KEYWORD,     ///< A language keyword.
    STYLE_COMMENT,     ///< A comment.
    STYLE_STRING,      ///< A string literal.
    STYLE_NUMBER,      ///< A numeric literal.
    STYLE_PREPROC,     ///< A preprocessor directive.
};

/**
 * Assign a @ref Style character to each byte of @p text (simple C/C++ rules).
 * @param[in] text Source text.
 * @return A string of the same length as @p text.
 */
std::string highlight_cpp(const std::string &text);

/**
 * A text buffer and its style buffer; restyles itself on every change.
 *
 * Not copyable. Share one instance among several @ref Code_Editor objects
 * with @c std::shared_ptr.
 */
class Document {
public:
    /** Create empty text and style buffers (tab width 4). */
    Document();

    /** Remove the modify callback and destroy the buffers. */
    ~Document();
    Document(const Document &) = delete;            ///< Not copyable; share with @c std::shared_ptr.
    Document &operator=(const Document &) = delete;  ///< Not copyable; share with @c std::shared_ptr.

    /**
     * The text buffer (owned by this document).
     * @return The buffer pointer; never null.
     */
    Fl_Text_Buffer *text() { return &text_; }

    /**
     * The style buffer, one @ref Style character per text byte (owned by this document).
     * @return The buffer pointer; never null.
     */
    Fl_Text_Buffer *styles() { return &styles_; }

    /**
     * Replace the text, clear the modified flag, and restyle.
     * @param[in] text The new contents.
     */
    void set(const std::string &text);

    /**
     * The current text.
     * @return A copy of the buffer contents.
     */
    [[nodiscard]] std::string get() const;

    /**
     * Whether the text has changed since the last @ref set or @ref modified "modified(false)".
     * @return true if the document is modified.
     */
    [[nodiscard]] bool modified() const { return modified_; }

    /**
     * Set or clear the modified flag.
     * @param[in] m The new flag.
     */
    void modified(const bool m) { modified_ = m; }

    /** Display name, default `"NONAME00.CPP"`. */
    std::string name = "NONAME00.CPP";

private:
    static void changed_cb(int pos, int inserted, int deleted, int restyled, const char *text, void *data);
    void restyle();
    Fl_Text_Buffer text_, styles_;
    bool modified_ = false, loading_ = false;
};

/** An @c Fl_Text_Editor bound to a @ref Document, themed as a document-window view. */
class Code_Editor : public Fl_Text_Editor, public Themed {
public:
    /**
     * Create an editor at @p x, @p y, @p w, @p h.
     *
     * When @p doc is null, a new @ref Document is created and owned through
     * the shared pointer. Several editors may share the same document.
     * @param[in] x,y,w,h Position and size in pixels.
     * @param[in] doc The document to edit, or null to create one.
     */
    Code_Editor(int x, int y, int w, int h, std::shared_ptr<Document> doc = nullptr);

    /** Detach from the buffers before the shared @ref Document may be freed. */
    ~Code_Editor() override;

    /**
     * The document this editor is editing (never null after construction).
     * @return The shared document.
     */
    const std::shared_ptr<Document> &document() const { return doc_; }

    /** Apply editor-role colors, the theme font, and the style table. */
    void apply_theme() override;

    /**
     * Copy the cursor and scroll position from @p old when it is a @ref Code_Editor of the same document.
     *
     * Used by @ref Desktop::rebuild. If @p old is a different document or type,
     * this does nothing (the new editor already has its own document).
     * @param[in] old The view being replaced; may be null.
     */
    void take_over(Fl_Widget *old) override;

    /**
     * Handle events, then update the pane footer (`"line:column"`, with `*` when modified).
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

private:
    void update_footer();   // "line:column" on the pane frame, "*" when modified
    std::shared_ptr<Document> doc_;
    Style_Table_Entry table_[6];
};

} // namespace FLTKRetro
