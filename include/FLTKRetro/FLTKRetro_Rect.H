// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

/**
 * @file FLTKRetro_Rect.H
 * Integer rectangle and size, in pixels.
 */

#pragma once

namespace FLTKRetro {

/** Axis-aligned rectangle in pixels (top-left origin, as in FLTK). */
struct Rect {
    int x = 0;   ///< Left edge, in pixels.
    int y = 0;   ///< Top edge, in pixels.
    int w = 0;   ///< Width, in pixels.
    int h = 0;   ///< Height, in pixels.

    /**
     * Whether the point (px, py) lies inside the rectangle (right and bottom edges excluded).
     * @param[in] px X coordinate in pixels.
     * @param[in] py Y coordinate in pixels.
     * @return true if @p px is in [x, x + w) and @p py is in [y, y + h).
     */
    [[nodiscard]] bool contains(const int px, const int py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }

    /**
     * Equality of origin and size.
     * @param[in] o The other rectangle.
     * @return true if all four members are equal.
     */
    bool operator==(const Rect &o) const { return x == o.x && y == o.y && w == o.w && h == o.h; }
};

/** A width and height in pixels. */
struct Size {
    int w = 0;   ///< Width, in pixels.
    int h = 0;   ///< Height, in pixels.

    /**
     * Equality of width and height.
     * @param[in] o The other size.
     * @return true if both members are equal.
     */
    bool operator==(const Size &o) const { return w == o.w && h == o.h; }
};

} // namespace FLTKRetro
