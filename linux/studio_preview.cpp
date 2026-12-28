// Offscreen Studio preview. The caller owns the tightly packed, top-down BGRA pixels.
#include "renderer.h"
#include "effects.h"
#include <epoxy/egl.h>
#include <glib.h>
#include "settings.h"
#include <memory>

namespace {
using namespace pet;

struct Preview {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLConfig config{};
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    int width = 0, height = 0;
    Renderer renderer;
    std::vector<unsigned char> pixels;

    bool bind(int w, int h) {
        if (!eglBindAPI(EGL_OPENGL_API)) return false;
        if (!context) {
            display = eglGetPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
            if (!display || !eglInitialize(display, nullptr, nullptr)) return false;
            EGLint attrs[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
                              EGL_ALPHA_SIZE, 8, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
            EGLint n = 0;
            if (!eglChooseConfig(display, attrs, &config, 1, &n) || n != 1) return false;
            context = eglCreateContext(display, config, EGL_NO_CONTEXT, nullptr);
            if (!context) return false;
        }
        if (width != w || height != h) {
            EGLint attrs[] = {EGL_WIDTH, w, EGL_HEIGHT, h, EGL_NONE};
            auto next = eglCreatePbufferSurface(display, config, attrs);
            if (!next) return false;
            if (surface) eglDestroySurface(display, surface);
            surface = next;
            width = w;
            height = h;
        }
        return eglMakeCurrent(display, surface, surface, context);
    }

    ~Preview() {
        if (surface) eglDestroySurface(display, surface);
        if (context) eglDestroyContext(display, context);
        // The surfaceless EGL display can be shared by other clients in this process.
    }
};

// GTK may have its own context current on the calling thread.
struct RestoreContext {
    EGLenum api = eglQueryAPI();
    EGLDisplay display = eglGetCurrentDisplay();
    EGLContext context = eglGetCurrentContext();
    EGLSurface draw = eglGetCurrentSurface(EGL_DRAW), read = eglGetCurrentSurface(EGL_READ);
    ~RestoreContext() {
        auto current = eglGetCurrentDisplay();
        if (current) eglMakeCurrent(current, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglBindAPI(api);
        if (context) eglMakeCurrent(display, draw, read, context);
    }
};

void drawBones(cairo_t* c, const RigFrame& frame) {
    constexpr unsigned colors[] = {0xe8536b, 0x4fb3e0, 0xe8536b, 0x4fb3e0,
                                   0x9a6be8, 0xe5b437, 0x62d08c, 0x62d08c};
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
    int i = 0;
    for (const auto& chain : frame.bones) {
        unsigned rgb = colors[i++ % 8];
        cairo_set_source_rgb(c, (rgb >> 16) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255.);
        cairo_set_line_width(c, 1.3);
        for (auto p : chain) cairo_line_to(c, p.x, p.y);
        cairo_stroke(c);
        cairo_set_line_width(c, .7);
        for (auto p : chain) {
            cairo_arc(c, p.x, p.y, 1.5, 0, 2 * PI);
            cairo_save(c);
            cairo_set_source_rgb(c, 1, 1, 1);
            cairo_fill_preserve(c);
            cairo_restore(c);
            cairo_stroke(c);
        }
    }
}

Animator sample(Act act, float time, float heading, int toy) {
    Animator a;
    a.act = act;
    a.heading = heading;
    a.gait = act == Act::run ? 2.7f : 1.5f;
    a.toy = toy == 1 ? Toys::Real[int(std::fmod(time / 8, 4))] : Plaything(std::clamp(toy, 2, 5));
    if (toy == 1 && act == Act::play) time = std::fmod(time, 8.f);
    if (float d = duration(act); d > 0) time = std::fmod(time, d);
    // seek() samples directly, so schedule the blink and ear twitch windows explicitly.
    a.blinkAt = 2 + 3.4f * std::floor((time + 1.24f) / 3.4f);
    a.twitchAt = 3 + 4.7f * std::floor((time + 1.45f) / 4.7f);
    a.seek(time);
    return a;
}
} // namespace

extern "C" int pet_render(unsigned char* out, int width, int height, const char* ini, int act,
                          float time, float heading, int bones, int toy) try {
    if (!out || !ini || width < 1 || height < 1 || width > 8192 || height > 8192 ||
        act < 0 || act > int(Act::play) || !std::isfinite(time) || !std::isfinite(heading)) return 0;
    std::unique_ptr<GKeyFile, decltype(&g_key_file_unref)> key(g_key_file_new(), g_key_file_unref);
    if (!g_key_file_load_from_data(key.get(), ini, -1, G_KEY_FILE_NONE, nullptr)) return 0;
    auto style = readStyle(key.get());
    auto a = sample(Act(act), std::max(0.f, time), heading, toy);
    auto frame = buildFrame(a, style);
    double scale = std::min(width / 240., height / 220.);
    int w = std::max(1, int(std::round(240 * scale))), h = std::max(1, int(std::round(220 * scale)));
    static thread_local Preview preview;
    bool picture = style.animal == Animal::picture;
    if (!picture) {
        RestoreContext restore;
        if (!preview.bind(w, h)) return 0;
        preview.renderer.draw(frame, w, h);
        preview.pixels.resize(w * h * 4);
        glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, preview.pixels.data());
        if (glGetError() != GL_NO_ERROR) return 0;
    }
    auto image = picture ? nullptr : cairo_image_surface_create_for_data(preview.pixels.data(), CAIRO_FORMAT_ARGB32, w, h, 4 * w);
    auto output = cairo_image_surface_create_for_data(out, CAIRO_FORMAT_ARGB32, width, height, 4 * width);
    auto c = cairo_create(output);
    cairo_translate(c, (width - w) / 2, (height - h) / 2 + h);
    cairo_scale(c, 1, -1);
    cairo_set_operator(c, CAIRO_OPERATOR_SOURCE);
    if (image) cairo_set_source_surface(c, image, 0, 0);
    else cairo_set_source_rgba(c, 0, 0, 0, 0);
    cairo_paint(c);
    cairo_set_operator(c, CAIRO_OPERATOR_OVER);
    cairo_scale(c, w / 240., w / 240.);
    effects(c, a, frame, style);
    if (bones && !picture) drawBones(c, frame);
    cairo_surface_flush(output);
    bool ok = cairo_status(c) == CAIRO_STATUS_SUCCESS;
    cairo_destroy(c);
    if (image) cairo_surface_destroy(image);
    cairo_surface_destroy(output);
    return ok;
} catch (...) {
    return 0;
}
