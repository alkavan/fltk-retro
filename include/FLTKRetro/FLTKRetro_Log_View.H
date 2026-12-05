// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Log_View.H
 * Message log view for a pane, with one color per kind of line.
 */

#pragma once
#include <FLTKRetro/fltkr_theme.H>

#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include <string>

namespace FLTKRetro {

/** Kind of a log line; each kind uses a message-role color. */
enum class Msg_Kind {
    Text,      ///< Ordinary text (`Role::MsgText`).
    Error,     ///< An error (`Role::MsgError`).
    Warning,   ///< A warning (`Role::MsgWarning`).
    Note       ///< A note (`Role::MsgNote`).
};

/** A pane view that appends colored log lines. */
class Log_View : public Fl_Text_Display, public Themed {
public:
    /**
     * Create a log view at @p x, @p y, @p w, @p h in pixels. The widget owns its buffers.
     * @param[in] x,y,w,h Position and size in pixels.
     */
    Log_View(int x, int y, int w, int h);

    /** Destroy the view and its text buffers. */
    ~Log_View() override;

    /**
     * Append a line of @p kind and a trailing newline, and scroll to the end.
     * @param[in] kind Color category for the line.
     * @param[in] line Text without a trailing newline.
     */
    void append(Msg_Kind kind, const std::string &line);

    /**
     * @brief Clear all text and style buffers, then reset the scroll position to the top.
     */
    void clear_log();

    /** Apply the current scheme's message colors to the style table. */
    void apply_theme() override;

    /**
     * Copy the lines from @p old when it is a @ref Log_View (used by @ref Desktop::rebuild).
     * @param[in] old The view being replaced; may be null or a different type.
     */
    void take_over(Fl_Widget *old) override;

private:
    Fl_Text_Buffer text_, styles_;
    Style_Table_Entry table_[4]{};
};

} // namespace FLTKRetro
