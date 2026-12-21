// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Dialog.H
 * Turbo Vision dialogs: a gray box with a double frame, a centered title, and a close box.
 *
 * Drawn by the framework (no window-manager border); drag the title line to
 * move it. @ref FLTKRetro::Dialog::run shows it modal, centered on the active window.
 *
 * @code
 * FLTKRetro::Dialog d(360, 200, "Find");
 * auto *what = FLTKRetro::Form(d.client_x(), d.client_y(), 200).field<Fl_Input>("Text");
 * d.add_buttons({"OK", "Cancel"});
 * if (d.run() == 0) ...
 * @endcode
 */

#pragma once
#include <FLTKRetro/fltkr_metrics.H>
#include <FLTKRetro/FLTKRetro_Rect.H>

#include <FL/Fl_Double_Window.H>

#include <string>
#include <vector>

class Fl_Button;

namespace FLTKRetro {

/**
 * A borderless modal dialog with a Turbo Vision frame.
 *
 * The dialog owns the widgets added to it. Call @ref run from the FLTK main
 * thread; it styles the tree, shows the window modal, and waits until
 * @ref done or the close box / Esc hides it.
 */
class Dialog : public Fl_Double_Window {
public:
    /**
     * Create a dialog of @p w by @p h pixels with @p title on the frame.
     * @param[in] w,h Size in pixels, including the frame.
     * @param[in] title Title text; may be null.
     */
    Dialog(int w, int h, const char *title);

    /**
     * Left edge of the content area, in pixels from the dialog's left.
     * @return @ref metrics::dialog_x.
     */
    static int client_x() { return metrics::dialog_x(); }

    /**
     * Top edge of the content area, in pixels from the dialog's top.
     * @return @ref metrics::dialog_y.
     */
    static int client_y() { return metrics::dialog_y(); }

    /**
     * Width of the content area, in pixels.
     * @return `w() - 2 * client_x()`.
     */
    [[nodiscard]] int client_w() const { return w() - 2 * metrics::dialog_x(); }

    /**
     * Add a row of buttons, right-aligned at the bottom.
     *
     * Button @c i ends the dialog with result @c i; the first is the default
     * (Enter) while no button has the keyboard focus, such as from a text
     * field. Enter on a focused button presses that button, so Tab to another
     * button and Enter chooses it. The buttons follow the other widgets in
     * the focus order, left to right. The dialog owns the buttons.
     * @param[in] labels Button labels, left to right.
     * @return The first button (the default), or nullptr if @p labels is empty.
     */
    Fl_Button *add_buttons(const std::vector<std::string> &labels);

    /**
     * Y coordinate of the top of the button row, in pixels.
     * @return The row's top edge inside this dialog.
     */
    [[nodiscard]] int buttons_y() const;

    /**
     * Style the dialog, show it modal, and wait until it closes.
     *
     * Centered on the newest other visible window that is not a menu or
     * tooltip. Esc or the close box ends with result -1.
     * @return The result passed to @ref done, or -1 if the dialog was closed.
     */
    int run();

    /**
     * Close the dialog with @p result (hides the window so @ref run returns).
     * @param[in] result Value @ref run should return (0 is typically OK).
     */
    void done(int result);

    /**
     * The result of the last @ref run / @ref done; -1 means Esc or the close box.
     * @return The result code.
     */
    [[nodiscard]] int result() const { return result_; }

    /**
     * Handle title-bar dragging, the close box, Esc, and Enter on a focused button.
     * @param[in] event An FLTK event.
     * @return Non-zero if the event was used.
     */
    int handle(int event) override;

protected:
    /** Draw the frame, title, close box, and children. */
    void draw() override;

private:
    [[nodiscard]] static Rect close_box();
    std::vector<std::string> labels_;    // keep button labels alive
    int result_ = -1;
    int drag_x_ = 0, drag_y_ = 0;
    bool dragging_ = false;
};

/**
 * How a @ref message or @ref ask dialog is sized for a body of text, without showing it.
 */
struct Message_Layout {
    int width = 0;          ///< Dialog width in pixels, including the frame.
    int text_height = 0;    ///< Height of the text box, in pixels.
    bool wrap = false;      ///< true when the text wraps (when not preformatted).
};

/**
 * Compute the @ref Message_Layout of a @ref message or @ref ask dialog, without showing it.
 *
 * The text wraps at about 44 columns, or when @p preformatted is true the
 * dialog is as wide as the longest line (at most the screen) and at least as
 * wide as the buttons.
 * @param[in] text Message body.
 * @param[in] buttons Labels used to size the button row; defaults to OK.
 * @param[in] preformatted true to keep line breaks and size to the longest line.
 * @return The dialog width, text-box height, and whether the text wraps.
 */
Message_Layout message_layout(const std::string &text,
                              const std::vector<std::string> &buttons = {"&OK"},
                              bool preformatted = false);

/**
 * Show a modal message dialog with an OK button. @p text may hold several lines.
 *
 * The text wraps at about 44 columns. With @p preformatted it keeps its line
 * breaks and spacing, and the dialog is as wide as the longest line (at most
 * the screen), which suits a table of keys.
 * @param[in] title Dialog title; may be null.
 * @param[in] text Message body.
 * @param[in] preformatted true to show @p text as it is, without wrapping.
 */
void message(const char *title, const std::string &text, bool preformatted = false);

/**
 * Ask a question with @p buttons left to right; returns the index pressed, or -1 for Esc.
 * @param[in] title Dialog title; may be null.
 * @param[in] text Message body; may hold several lines.
 * @param[in] buttons Labels, left to right; the first is the default.
 * @param[in] preformatted true to show @p text as it is, without wrapping (see @ref message).
 * @return The index of the button that ended the dialog, or -1.
 */
int ask(const char *title, const std::string &text,
        const std::vector<std::string> &buttons = {"&Yes", "&No", "Cancel"}, bool preformatted = false);

/**
 * A one-line input dialog; returns false when canceled.
 *
 * @p value is the starting text and, on OK, the result.
 * @param[in] title Dialog title; may be null.
 * @param[in] prompt Field label; may be null.
 * @param[in,out] value Initial text, replaced on OK.
 * @return true if OK was pressed.
 */
bool input(const char *title, const char *prompt, std::string &value);

/**
 * Pick an interface font and size (@ref fltkr_fonts.H); the dialog shows a sample.
 *
 * @p id and @p size are the starting choice and, on OK (true), the result.
 * Apply it with @ref set_font and @ref Main_Window::refresh.
 * @param[in,out] id Font id, e.g. `"vga8x16"`.
 * @param[in,out] size Size in pixels.
 * @return true if OK was pressed.
 */
bool choose_font(std::string &id, int &size);

/**
 * `"Open a File"` or a save dialog; @p pattern is like `"*.{cpp,h}"`.
 *
 * @p path is the starting directory or file, and on OK the chosen path.
 * A save dialog asks before it accepts a file that exists; "No" (the default
 * button) returns to the dialog.
 * @param[in] title Dialog title; may be null.
 * @param[in] pattern Filename glob; empty or null means `"*"`.
 * @param[in,out] path Start path, replaced on OK.
 * @param[in] save true for a save dialog (`Save` instead of `Open`).
 * @param[in] confirm_overwrite false to skip the question for an existing file
 *            (for an application that asks itself); only used when @p save is true.
 * @return true if Open/Save was pressed.
 */
bool choose_file(const char *title, const char *pattern, std::string &path, bool save = false,
                 bool confirm_overwrite = true);

/**
 * `"Choose a Folder"`: the file dialog, listing folders only.
 *
 * A double click opens a folder; *Select* returns the folder in the field: the
 * one clicked, or the one being listed.
 * @param[in] title Dialog title; may be null.
 * @param[in,out] path Start folder, replaced on Select by an absolute path.
 * @return true if Select was pressed.
 */
bool choose_folder(const char *title, std::string &path);

/**
 * Whether a save dialog should ask before accepting a path that already exists.
 *
 * True only when @p save and @p confirm_overwrite are both true and the chosen
 * path already exists.
 * @param[in] save true if this is a save dialog.
 * @param[in] confirm_overwrite true if the save dialog should ask.
 * @param[in] exists true if the chosen path already exists.
 * @return true if the dialog should ask before accepting the path.
 */
inline bool needs_overwrite_confirm(const bool save, const bool confirm_overwrite, const bool exists)
{
    return save && confirm_overwrite && exists;
}

} // namespace FLTKRetro
