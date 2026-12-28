// Offscreen regression preview, using the live shader and follower. No desktop access.
// make preview && ./preview | ffmpeg -f rawvideo -pix_fmt bgra -s 600x240 -r 30 -i - preview.mp4
#include "renderer.h"
#include "follower.h"
#include "effects.h"
#include <epoxy/egl.h>
#include <cstdio>
#include <stdexcept>

int main() {
    constexpr int width = 600, height = 240;
    auto display = eglGetPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    if (!eglInitialize(display, nullptr, nullptr) || !eglBindAPI(EGL_OPENGL_API)) return 1;
    EGLint attrs[] = {EGL_SURFACE_TYPE,
                      EGL_PBUFFER_BIT,
                      EGL_RENDERABLE_TYPE,
                      EGL_OPENGL_BIT,
                      EGL_ALPHA_SIZE,
                      8,
                      EGL_RED_SIZE,
                      8,
                      EGL_GREEN_SIZE,
                      8,
                      EGL_BLUE_SIZE,
                      8,
                      EGL_NONE};
    EGLConfig cfg;
    EGLint n;
    if (!eglChooseConfig(display, attrs, &cfg, 1, &n) || n != 1) return 2;
    EGLint pb[] = {EGL_WIDTH, 240, EGL_HEIGHT, 220, EGL_NONE};
    auto buffer = eglCreatePbufferSurface(display, cfg, pb);
    auto context = eglCreateContext(display, cfg, EGL_NO_CONTEXT, nullptr);
    if (!eglMakeCurrent(display, buffer, buffer, context)) return 3;
    pet::Renderer renderer;
    auto image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 240, 220);
    auto output = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    pet::Follower f;
    pet::Mouse m;
    f.size = 1;
    auto ramp = [](double t) { return pet::smooth(t); };
    for (int i = -60; i < 480; ++i) {
        double t = i / 60.;
        double x = 112 + 362 * ramp((t - .3) / .84) - 278 * ramp((t - 2.7) / 1.16) +
                   264 * ramp((t - 4.02) / .8) - 348 * ramp((t - 6) / 1.3);
        double y = 160 - 38 * ramp((t - .45) / .7) + 38 * ramp((t - 1.5) / .45) - 40 * ramp((t - 4) / .8) +
                   40 * ramp((t - 6.3) / .7);
        pet::Point p{x, -y};
        switch (i) {
        case 92:
            m.event("1+", p);
            break;
        case 97:
            m.event("1-", p);
            break;
        case 126:
            m.event("2+", p);
            break;
        case 131:
            m.event("2-", p);
            break;
        case 150:
            m.event("1+", p);
            break;
        case 235:
            m.event("1-", p);
            break;
        case 302:
        case 311:
        case 321:
        case 331:
            m.event("up", p);
            break;
        case 449:
            m.event("3+", p);
            break;
        case 453:
            m.event("3-", p);
            break;
        }
        f.step(1. / 60, p, m);
        if (i < 0 || i % 2) continue;
        auto frame = pet::buildFrame(f.anim, pet::Style::Builtins[0]);
        renderer.draw(frame, 240, 220);
        cairo_surface_flush(image);
        glReadPixels(0, 0, 240, 220, GL_BGRA, GL_UNSIGNED_BYTE, cairo_image_surface_get_data(image));
        if (glGetError() != GL_NO_ERROR) return 4;
        cairo_surface_mark_dirty(image);
        auto c = cairo_create(output);
        cairo_set_source_rgb(c, .155, .175, .216);
        cairo_paint(c);
        cairo_save(c);
        cairo_translate(c, std::round(f.pos.x - 120), std::round(-f.pos.y + 58));
        cairo_scale(c, 1, -1);
        cairo_set_source_surface(c, image, 0, 0);
        cairo_paint(c);
        pet::effects(c, f.anim, frame, pet::Style::Builtins[0]);
        cairo_restore(c);
        // Preview only. The live app leaves the actual desktop cursor alone.
        cairo_move_to(c, x, y);
        cairo_rel_line_to(c, 1, 23);
        cairo_rel_line_to(c, 6, -6);
        cairo_rel_line_to(c, 5, 11);
        cairo_rel_line_to(c, 5, -2);
        cairo_rel_line_to(c, -5, -11);
        cairo_rel_line_to(c, 8, 0);
        cairo_close_path(c);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_width(c, 3);
        cairo_set_source_rgb(c, .05, .05, .05);
        cairo_stroke_preserve(c);
        cairo_set_source_rgb(c, 1, 1, 1);
        cairo_fill(c);
        cairo_destroy(c);
        cairo_surface_flush(output);
        if (std::fwrite(cairo_image_surface_get_data(output), 4, width * height, stdout) != width * height)
            return 5;
    }
    renderer.release();
    cairo_surface_destroy(output);
    cairo_surface_destroy(image);
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(display, context);
    eglDestroySurface(display, buffer);
    eglTerminate(display);
}
