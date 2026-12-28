#pragma once
#include "rig.h"
#include <cairo.h>
#include <memory>

namespace pet {
// Studio writes immutable, padded PNGs. Rebuild the sticker only when its style changes.
inline cairo_surface_t* sticker(const Style& s) {
    using Surface = std::unique_ptr<cairo_surface_t, decltype(&cairo_surface_destroy)>;
    static thread_local Surface cached(nullptr, cairo_surface_destroy);
    static thread_local std::string file, emoji, outline;
    static thread_local float width;
    if (cached && file == s.imageFile && emoji == s.emoji && outline == s.outline && width == s.outlineWidth)
        return cached.get();
    file = s.imageFile;
    emoji = s.emoji;
    outline = s.outline;
    width = s.outlineWidth;
    Surface art(nullptr, cairo_surface_destroy);
    if (!file.empty()) art.reset(cairo_image_surface_create_from_png(file.c_str()));
    if (!art || cairo_surface_status(art.get()) != CAIRO_STATUS_SUCCESS) {
        art.reset(cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 360, 360));
        auto c = cairo_create(art.get());
        cairo_select_font_face(c, "Noto Color Emoji", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(c, 230);
        const char* glyph = emoji.empty() ? "🐾" : emoji.c_str();
        cairo_text_extents_t box{};
        cairo_text_extents(c, glyph, &box);
        cairo_move_to(c, 180 - box.x_bearing - box.width / 2, 180 - box.y_bearing - box.height / 2);
        cairo_show_text(c, glyph);
        cairo_destroy(c);
    }
    cached.reset(cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 360, 360));
    auto c = cairo_create(cached.get());
    auto edge = Style::Vec(outline);
    cairo_set_source_rgb(c, edge.x, edge.y, edge.z);
    if (width > 0) for (int i = 0; i < 32; ++i) {
        double angle = i * PI / 16;
        cairo_mask_surface(c, art.get(), cos(angle) * width * 10, sin(angle) * width * 10);
    }
    cairo_set_source_surface(c, art.get(), 0, 0);
    cairo_paint(c);
    cairo_destroy(c);
    return cached.get();
}

// Same ground anchor, squash and rotation as Picture.Draw in Windows Still.cs.
inline void drawPicture(cairo_t* c, const Animator& a, const Style& s) {
    double t = a.t, T = a.time, w = a.phase * 2 * PI, left = cos(a.heading) <= 0 ? 1 : -1;
    double x = 0, y = 0, rot = 0, sx = 1, sy = 1;
    switch (a.act) {
    case Act::walk: case Act::drag:
        y = fabs(sin(w)) * 9; rot = sin(w) * .12; sy += sin(w * 2) * .05; sx = 2 - sy; break;
    case Act::run:
        y = fabs(sin(w)) * 16; rot = left * .2 + sin(w) * .08; sy += fabs(sin(w)) * .1; sx = 2 - sy; break;
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: {
        double k = t < .07 ? t / .07 : std::max(0., 1 - (t - .07) / .3);
        sy -= .25 * k; sx += .2 * k; rot = left * .18 * k; break;
    }
    case Act::fall:
        rot = t < .8 ? t / .8 * 4 * PI : PI * .5 * left * std::clamp((2.6 - t) * 3, 0., 1.);
        y = t < .8 ? 8 : 0; break;
    case Act::purr: rot = sin(T * 12) * .12; x = sin(T * 40) * .8; break;
    case Act::roll: rot = a.rollAngle * left; break;
    case Act::sleep: {
        double k = std::min(1., t * 2);
        sy += sin(T * 1.6) * .03 - .28 * k; sx += .14 * k; break;
    }
    case Act::meow: sy += sin(std::min(1., t) * PI) * .14; sx = 2 - sy; break;
    case Act::stretch: case Act::wake: sx += sin(std::min(1., t) * PI) * .22; sy = 2 - sx; break;
    case Act::loading: rot = sin(T * 3) * .15; break;
    case Act::play:
        rot = left * .08 + sin(T * 8) * .1; y = fabs(sin(T * 4)) * 7; sy += sin(T * 8) * .05; sx = 2 - sy; break;
    default: sy += sin(T * 2.4) * .025; sx = 2 - sy; break;
    }
    bool spin = a.act == Act::roll || a.act == Act::fall;
    double foot = spin ? .5 : s.emoji.empty() ? .08 : .2;
    cairo_save(c);
    cairo_translate(c, 122 + 2 * sx, 58);
    cairo_scale(c, 30 * sx, 8);
    cairo_arc(c, 0, 0, 1, 0, 2 * PI);
    cairo_set_source_rgba(c, 0, 0, 0, 33. / 255);
    cairo_fill(c);
    cairo_restore(c);
    cairo_save(c);
    cairo_translate(c, 120 + x, 58 + y + (spin ? 78 * .42 : 0));
    cairo_rotate(c, rot);
    cairo_scale(c, sx * 78 / 360, -sy * 78 / 360);
    cairo_set_source_surface(c, sticker(s), -180, -360 * (1 - foot));
    cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_GOOD);
    cairo_paint(c);
    cairo_restore(c);
}
} // namespace pet
