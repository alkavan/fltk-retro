// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/fltkr_art.H>

#include <FLTKRetro/fltkr_palette.H>

#include <FL/Fl.H>
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#ifdef RETRO_WITH_GL
#include <FL/Fl_Gl_Window.H>
#include <FL/gl.h>
#endif

namespace FLTKRetro {
namespace {

// ---- The scene, shared by both renderers ------------------------------------

// Stroke letters on a 4 x 7 grid (x, y pairs; -1 ends a stroke).
struct Glyph {
    char c;
    std::vector<float> strokes;
};
const std::vector<Glyph> &glyphs()
{
    static const std::vector<Glyph> g = {
        {.c = 'A', .strokes = {0, 0, 2, 7, 4, 0, -1, 1, 3.5f, 3, 3.5f, -1}},
        {.c = 'C', .strokes = {4, 6, 3, 7, 1, 7, 0, 6, 0, 1, 1, 0, 3, 0, 4, 1, -1}},
        {.c = 'E', .strokes = {4, 7, 0, 7, 0, 0, 4, 0, -1, 0, 3.5f, 3, 3.5f, -1}},
        {.c = 'F', .strokes = {4, 7, 0, 7, 0, 0, -1, 0, 3.5f, 3, 3.5f, -1}},
        {.c = 'G', .strokes = {4, 6, 3, 7, 1, 7, 0, 6, 0, 1, 1, 0, 3, 0, 4, 1, 4, 3, 2, 3, -1}},
        {.c = 'I', .strokes = {1, 7, 3, 7, -1, 2, 7, 2, 0, -1, 1, 0, 3, 0, -1}},
        {.c = 'K', .strokes = {0, 7, 0, 0, -1, 4, 7, 0, 3, 4, 0, -1}},
        {.c = 'L', .strokes = {0, 7, 0, 0, 4, 0, -1}},
        {.c = 'M', .strokes = {0, 0, 0, 7, 2, 4, 4, 7, 4, 0, -1}},
        {.c = 'N', .strokes = {0, 0, 0, 7, 4, 0, 4, 7, -1}},
        {.c = 'O', .strokes = {1, 0, 0, 1, 0, 6, 1, 7, 3, 7, 4, 6, 4, 1, 3, 0, 1, 0, -1}},
        {.c = 'R', .strokes = {0, 0, 0, 7, 3, 7, 4, 6, 4, 4.5f, 3, 3.5f, 0, 3.5f, -1, 2, 3.5f, 4, 0, -1}},
        {.c = 'T', .strokes = {0, 7, 4, 7, -1, 2, 7, 2, 0, -1}},
        {.c = 'V', .strokes = {0, 7, 2, 0, 4, 7, -1}},
    };
    return g;
}

constexpr float PITCH = 5.6f;   // letter advance

struct Seg {
    float x0, y0, z0, x1, y1, z1;
    Color color;
};

// The word as 3-D segments: a yellow front face, a cyan back face, light blue
// depth edges. Centered on the origin.
std::vector<Seg> word_segments(const std::string &word)
{
    std::vector<Seg> out;
    const float width = word.size() * PITCH - (PITCH - 4);
    for (size_t g = 0; g < word.size(); ++g) {
        const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(word[g])));
        const Glyph *glyph = nullptr;
        for (const Glyph &gl : glyphs()) {
            if (gl.c == c) {
                glyph = &gl;
            }
        }
        if (!glyph) {
            continue;
        }
        const float ox = g * PITCH - width / 2;
        const std::vector<float> &s = glyph->strokes;
        for (size_t i = 0; i + 3 < s.size(); i += 2) {
            if (s[i] < 0) {
                --i;   // the -1 marker is one value, not a pair
                continue;
            }
            if (s[i + 2] < 0) {
                continue;
            }
            for (const float z : {1.0f, -1.0f}) {
                out.push_back({
                    .x0 = ox + s[i],
                    .y0 = s[i + 1] - 3.5f,
                    .z0 = z,
                    .x1 = ox + s[i + 2],
                    .y1 = s[i + 3] - 3.5f,
                    .z1 = z,
                    .color = z > 0 ? Color::Yellow : Color::Cyan
                });
            }
        }
        for (size_t i = 0; i + 1 < s.size(); i += 2) {
            if (s[i] < 0) {
                --i;
                continue;
            }
            out.push_back({
                .x0 = ox + s[i],
                .y0 = s[i + 1] - 3.5f,
                .z0 = 1,
                .x1 = ox + s[i],
                .y1 = s[i + 1] - 3.5f,
                .z1 = -1, .color = Color::LightBlue
            });
        }
    }
    return out;
}

struct Star {
    float x, y, z;
};

float rnd() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }

// Animation state and the projection both renderers use.
struct Scene {
    std::vector<Seg> segments;
    std::vector<Star> stars;
    float t = 0;
    float span = 1;   // word width, for the camera distance

    explicit Scene(const char *word) : segments(word_segments(word ? word : ""))
    {
        for (int i = 0; i < 160; ++i) {
            stars.push_back({.x = rnd() * 2 - 1, .y = rnd() * 2 - 1, .z = rnd()});
        }
        span = std::strlen(word ? word : "") * PITCH;
    }

    void step()
    {
        t += 1.0f / 30;
        for (Star &s : stars) {
            s.z -= 0.01f;
            if (s.z <= 0.02f) {
                s = {.x = rnd() * 2 - 1, .y = rnd() * 2 - 1, .z = 1.0f};
            }
        }
    }

    // Model to screen: swing around y and x, perspective, center of a w x h box.
    void project(const float x, const float y, const float z,
                 const int w, const int h, float &sx, float &sy) const
    {
        const float ay = 0.45f * std::sin(t * 1.3f), ax = 0.14f * std::sin(t * 0.7f);
        const float x1 = x * std::cos(ay) + z * std::sin(ay);
        float z1 = -x * std::sin(ay) + z * std::cos(ay);
        const float y1 = y * std::cos(ax) - z1 * std::sin(ax);
        z1 = y * std::sin(ax) + z1 * std::cos(ax);
        const float dist = span * 1.35f + 8;
        const float f = 0.9f * w;
        sx = w / 2.0f + f * x1 / (dist - z1);
        sy = h / 2.0f - f * y1 / (dist - z1);
    }
};

Color star_color(const Star &s) { return s.z < 0.3f ? Color::White : s.z < 0.6f ? Color::LightGray : Color::DarkGray; }

// ---- Software renderer --------------------------------------------------------

class SoftLogo : public Fl_Widget {
public:
    SoftLogo(const int x, const int y, const int w, const int h, const char *word)
    : Fl_Widget(x, y, w, h), scene_(word)
    {
        Fl::add_timeout(1.0 / 30, tick, this);
    }
    ~SoftLogo() override { Fl::remove_timeout(tick, this); }

private:
    static void tick(void *data)
    {
        auto *v = static_cast<SoftLogo *>(data);
        v->scene_.step();
        v->redraw();
        Fl::repeat_timeout(1.0 / 30, tick, data);
    }

    void draw() override
    {
        fl_push_clip(x(), y(), w(), h());
        fl_color(fl(Color::Black));
        fl_rectf(x(), y(), w(), h());
        for (const Star &s : scene_.stars) {
            if (s.z > 0.85f) {
                continue;
            }
            fl_color(fl(star_color(s)));
            const int sx = x() + static_cast<int>(w() / 2 + s.x / s.z * 0.3f * w() / 2);
            const int sy = y() + static_cast<int>(h() / 2 - s.y / s.z * 0.3f * h() / 2);
            fl_rectf(sx, sy, 2, 2);
        }
        fl_line_style(FL_SOLID, 2);
        for (const auto &[x0_, y0_, z0_, x1_, y1_, z1_, color_] : scene_.segments) {
            float ax, ay, bx, by;
            scene_.project(x0_, y0_, z0_, w(), h(), ax, ay);
            scene_.project(x1_, y1_, z1_, w(), h(), bx, by);
            fl_color(fl(color_));
            fl_line(x() + static_cast<int>(ax), y() + static_cast<int>(ay),
                    x() + static_cast<int>(bx), y() + static_cast<int>(by));
        }
        fl_line_style(0);
        fl_color(fl(Color::Black));   // scanlines: every third row
        for (int py = y() + 2; py < y() + h(); py += 3) {
            fl_xyline(x(), py, x() + w() - 1);
        }
        fl_pop_clip();
    }

    Scene scene_;
};

// ---- OpenGL renderer ----------------------------------------------------------

#ifdef RETRO_WITH_GL
// The same three depths as gray levels for OpenGL.
float star_shade(const Star &s) { return s.z < 0.3f ? 1.0f : s.z < 0.6f ? 0.67f : 0.33f; }

class GlLogo : public Fl_Gl_Window {
public:
    GlLogo(int x, int y, int w, int h, const char *word) : Fl_Gl_Window(x, y, w, h), scene_(word)
    {
        mode(FL_RGB | FL_DOUBLE);
        Fl::add_timeout(1.0 / 30, tick, this);
    }
    ~GlLogo() override { Fl::remove_timeout(tick, this); }

private:
    static void tick(void *data)
    {
        auto *v = static_cast<GlLogo *>(data);
        v->scene_.step();
        v->redraw();
        Fl::repeat_timeout(1.0 / 30, tick, data);
    }

    static void gl_palette(const Color c, const float alpha = 1)
    {
        const unsigned v = rgb(c);
        glColor4f((v >> 16 & 255) / 255.0f, (v >> 8 & 255) / 255.0f, (v & 255) / 255.0f, alpha);
    }

    void draw() override
    {
        const int pw = pixel_w(), ph = pixel_h();
        if (!valid()) {
            glViewport(0, 0, pw, ph);
        }
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, w(), h(), 0, -1, 1);   // FLTK coordinates: y down
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glPointSize(2);
        glBegin(GL_POINTS);
        for (const Star &s : scene_.stars) {
            if (s.z > 0.85f) {
                continue;
            }
            const float b = star_shade(s);
            glColor3f(b, b, b);
            glVertex2f(w() / 2.0f + s.x / s.z * 0.3f * w() / 2, h() / 2.0f - s.y / s.z * 0.3f * h() / 2);
        }
        glEnd();

        // A soft glow pass under the sharp lines: the CRT bloom.
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        for (int pass = 0; pass < 2; ++pass) {
            glLineWidth(pass == 0 ? 6.0f : 2.0f);
            glBegin(GL_LINES);
            for (const auto &[x0_, y0_, z0_, x1_, y1_, z1_, color_] : scene_.segments) {
                float ax, ay, bx, by;
                scene_.project(x0_, y0_, z0_, w(), h(), ax, ay);
                scene_.project(x1_, y1_, z1_, w(), h(), bx, by);
                gl_palette(color_, pass == 0 ? 0.25f : 1.0f);
                glVertex2f(ax, ay);
                glVertex2f(bx, by);
            }
            glEnd();
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glLineWidth(1);
        glColor4f(0, 0, 0, 0.45f);   // scanlines
        glBegin(GL_LINES);
        for (int y = 2; y < h(); y += 3) {
            glVertex2f(0, y + 0.5f);
            glVertex2f(static_cast<float>(w()), y + 0.5f);
        }
        glEnd();
        glDisable(GL_BLEND);
    }

    Scene scene_;
};
#endif

} // namespace

bool gl_built()
{
#ifdef RETRO_WITH_GL
    return true;
#else
    return false;
#endif
}

Fl_Widget *make_logo(const int x, const int y, const int w, const int h,
                     const char *word, const bool prefer_gl)
{
#ifdef RETRO_WITH_GL
    if (prefer_gl && Fl_Gl_Window::can_do(FL_RGB | FL_DOUBLE)) {
        return new GlLogo(x, y, w, h, word);
    }
#else
    (void)prefer_gl;
#endif
    return new SoftLogo(x, y, w, h, word);
}

} // namespace FLTKRetro
