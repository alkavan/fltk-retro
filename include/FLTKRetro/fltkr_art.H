// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file fltkr_art.H
 * About-box logo: a starfield behind text in 3-D stroke glyphs.
 */

#pragma once

class Fl_Widget;

namespace FLTKRetro {

/**
 * Whether this build compiled the OpenGL logo path (`RETRO_WITH_GL`).
 * @return true when the OpenGL logo was compiled in (a GL visual is still required at run time).
 */
bool gl_built();

/**
 * A logo widget: a swinging 3-D word over a starfield, with CRT scan lines.
 *
 * Drawn with OpenGL (`Fl_Gl_Window`) when @p prefer_gl is true, this build
 * has `RETRO_WITH_GL`, and a GL visual is available; otherwise with FLTK's
 * own drawing. Palette colors only.
 *
 * The text is drawn in stroke glyphs: the letters A to Z (lowercase letters
 * are drawn as capitals), the digits 0 to 9, space, and the punctuation
 * `- . , : / + ! ? _ & ' ( )`. Other characters are skipped but keep their
 * place. A `'\n'` starts a new line (a carriage return is ignored); each line is
 * centered, and the lines are stacked and centered vertically. Several
 * lines are scaled down when needed so they fit the widget's height.
 *
 * The caller owns the returned widget and should add it to a parent group
 * (which then deletes it).
 * @param[in] x,y,w,h Position and size in pixels.
 * @param[in] word Text to draw, one or more lines; may be empty or null.
 * @param[in] prefer_gl Try OpenGL first when it is compiled in.
 * @return A new widget; never null.
 */
Fl_Widget *make_logo(int x, int y, int w, int h, const char *word, bool prefer_gl = true);

} // namespace FLTKRetro
