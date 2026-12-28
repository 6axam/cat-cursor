#pragma once

#include <cairo.h>
#include <algorithm>
#include <cmath>
#include <string_view>

namespace cat_cursor {
struct Coat {
    std::string_view name;
    unsigned fur, marking, eye, pupil, outline, inner;
    double pupil_size;
};

inline constexpr Coat coats[] = {
    {"midnight",  0x050505, 0x2a2a2a, 0xe5b437, 0x050505, 0xfafaf7, 0x161616, .68},
    {"marmalade", 0xf08c2e, 0xb9531a, 0xffffff, 0x1a1210, 0xfafaf7, 0xf6b07a, .84},
    {"tuxedo",    0x17181c, 0xfbfaf6, 0x8ccb5e, 0x0b0b0b, 0xd9dce3, 0xe9a7a7, .70},
    {"calico",    0xfbf5ea, 0xe58a3a, 0x5b9e6b, 0x171310, 0xc9bba6, 0xf2b6ac, .74},
    {"siamese",   0xefe2cc, 0x4a382f, 0x6fb6e8, 0x14202b, 0xfafaf7, 0x6b5145, .62},
    {"smoke",     0x8e97a3, 0x59626f, 0xf2d24b, 0x15181c, 0xfafaf7, 0xc8a3a6, .66},
};
} // namespace cat_cursor

// Local coordinates are centred on the pet, with a 128-unit square viewport.
inline void draw_pet(cairo_t* cr, const char* style, double facing, double speed,
                     double phase, double idle) {
    const std::string_view name = style ? style : "midnight";
    const auto* coat = &cat_cursor::coats[0];
    for (const auto& candidate : cat_cursor::coats)
        if (candidate.name == name) coat = &candidate;

    const auto& c = *coat;
    const bool tabby = name == "marmalade" || name == "smoke";
    const bool tux = name == "tuxedo";
    const bool points = name == "siamese";
    const bool calico = name == "calico";
    const double sleep = std::clamp((idle - 8) / 1.2, 0., 1.);
    const double stride = std::sin(phase);
    const double bob = -7 * speed * stride * stride + 1.1 * std::sin(phase) * (1 - speed);
    const double hip = -14 - 4 * speed;
    const double head = 14 + 10 * speed;
    const double ground = 35 - 10 * sleep;
    const double tail_x = -47 - 4 * speed + 4 * std::sin(phase * .5) + 10 * sleep;
    const double tail_y = -39 + speed * 42 + 7 * std::cos(phase) + 58 * sleep;

    cairo_save(cr);
    cairo_new_path(cr);
    cairo_scale(cr, facing < 0 ? -1 : 1, 1);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    auto color = [&](unsigned rgb, double alpha = 1.) {
        cairo_set_source_rgba(cr, (rgb >> 16) / 255., ((rgb >> 8) & 255) / 255.,
                              (rgb & 255) / 255., alpha);
    };
    auto oval = [&](double x, double y, double w, double h) {
        cairo_save(cr);
        cairo_translate(cr, x, y);
        cairo_scale(cr, w, h);
        cairo_new_sub_path(cr);
        cairo_arc(cr, 0, 0, 1, 0, 6.283185307179586);
        cairo_close_path(cr);
        cairo_restore(cr);
    };
    auto fill = [&](unsigned rgb) {
        color(rgb);
        cairo_fill(cr);
    };
    auto stroke = [&](unsigned rgb, double width) {
        color(rgb);
        cairo_set_line_width(cr, width);
        cairo_stroke(cr);
    };
    auto spot = [&](double x, double y, double w, double h, unsigned rgb) {
        oval(x, y, w, h);
        fill(rgb);
    };

    oval(0, ground + 4, 38 + 7 * speed, 6);
    color(0, .14 - .06 * speed);
    cairo_fill(cr);

    // Paint all outlines first so the limbs and torso share one silhouette.
    for (bool outline : {true, false}) {
        const double border = outline ? 4 : 0;
        auto shape = [&](unsigned rgb) {
            if (outline) stroke(c.outline, border);
            else fill(rgb);
        };
        auto tail = [&] {
            cairo_move_to(cr, hip, 8 + bob);
            cairo_curve_to(cr, -54, 15, -55, -21 + speed * 40 + sleep * 48,
                           tail_x, tail_y);
        };
        tail();
        stroke(outline ? c.outline : (points || calico ? c.marking : c.fur), 11 + border);
        if (!outline && (tabby || tux || calico)) {
            const double bands[] = {4, 6};
            cairo_save(cr);
            if (tabby) cairo_set_dash(cr, bands, 2, 0);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
            if (tabby) tail();
            else oval(tail_x, tail_y, 5.5, 5.5);
            if (tabby) stroke(c.marking, 11);
            else fill(tux ? c.marking : c.fur);
            cairo_restore(cr);
        }

        auto leg = [&](bool front, bool near) {
            const double x = (front ? head - 6 : hip) + (near ? -4 : 5);
            const double swing = (front == near ? 1 : -1) * speed;
            const double foot = x + swing * stride * 17 + 3 + sleep * 5;
            const double y = ground - (near ? 0 : 5) - 11 * std::max(0., swing * std::cos(phase));
            cairo_move_to(cr, x, 12 + bob);
            cairo_line_to(cr, foot - 3, y);
            cairo_line_to(cr, foot, y);
            stroke(outline ? c.outline : c.fur, 13 + border);
            if (!outline) {
                oval(foot, y, 7, 6.5);
                fill(tux || points ? c.marking : c.fur);
                if (!near) {
                    cairo_move_to(cr, x, 12 + bob);
                    cairo_line_to(cr, foot - 3, y);
                    cairo_line_to(cr, foot, y);
                    color(0, .2);
                    cairo_set_line_width(cr, 13);
                    cairo_stroke(cr);
                }
            }
        };
        leg(false, false);
        leg(true, false);
        cairo_save(cr);
        cairo_translate(cr, 0, 6 + bob + 3 * sleep);
        oval(-4, 0, 34 + 5 * speed, (name == "smoke" ? 25 : 23) - 6 * sleep);
        if (!outline) {
            color(c.fur);
            cairo_fill_preserve(cr);
            cairo_clip(cr);
            if (tux) spot(11, 8, 13, 19, c.marking);
            if (calico) {
                spot(-27, 0, 12, 15, c.marking);
                spot(-8, -15, 11, 9, 0x43312b);
            }
            if (tabby) {
                for (int x : {-26, -17, -8}) {
                    cairo_move_to(cr, x, -24);
                    cairo_curve_to(cr, x - 3, -16, x, -10, x + 3, -6);
                    stroke(c.marking, 3);
                }
            }
        } else shape(c.fur);
        cairo_restore(cr);
        leg(false, true);
        leg(true, true);

        cairo_save(cr);
        cairo_translate(cr, head, -10 + bob + 17 * sleep + 5 * speed);
        cairo_rotate(cr, .14 * sleep + .04 * speed * stride);
        if (!outline && (tux || name == "smoke")) {
            cairo_move_to(cr, -21, 11);
            cairo_curve_to(cr, -18, 22, 8, 24, 17, 14);
            stroke(0xd8392f, 4);
            if (tux) {
                spot(-13, 20, 8, 6, 0xd8392f);
                spot(2, 21, 8, 6, 0xd8392f);
                spot(-5, 21, 4, 4, 0xa51f20);
            } else spot(-4, 22, 4, 4, 0xfafaf7);
        }
        cairo_move_to(cr, -24, -6);
        cairo_curve_to(cr, -24, -15, -23, -24, -20, -32);
        cairo_curve_to(cr, -18, -36, -11, -24, -6, -20);
        cairo_line_to(cr, 6, -20);
        cairo_curve_to(cr, 13, -26, 18, -36, 20, -32);
        cairo_curve_to(cr, 23, -24, 24, -15, 24, -6);
        cairo_curve_to(cr, 30, 24, -30, 24, -24, -6);
        cairo_close_path(cr);
        if (outline) {
            shape(c.fur);
            cairo_restore(cr);
            continue;
        }
        color(c.fur);
        cairo_fill_preserve(cr);
        cairo_save(cr);
        cairo_clip(cr);
        if (points) spot(5, 3, 21, 22, c.marking);
        if (calico) {
            spot(18, -14, 17, 20, c.marking);
            spot(-22, -15, 12, 17, 0x43312b);
        }
        if (tux) {
            cairo_move_to(cr, 3, -12);
            cairo_curve_to(cr, 1, 8, -12, 2, -10, 16);
            cairo_line_to(cr, 17, 16);
            cairo_curve_to(cr, 19, 2, 5, 8, 3, -12);
            fill(c.marking);
        }
        if (tabby) {
            for (int x : {-6, 0, 6}) {
                cairo_move_to(cr, x - 4, -22);
                cairo_curve_to(cr, x, -18, x + 2, -12, x + 2, -8 + std::abs(x) * .4);
                stroke(c.marking, 2.5);
            }
        }
        cairo_restore(cr);
        for (int side : {-1, 1}) {
            cairo_move_to(cr, 19 * side, -27);
            cairo_line_to(cr, 21 * side, -13);
            cairo_line_to(cr, 11 * side, -18);
            fill(c.inner);
            const double x = 4 + side * 10;
            if (sleep > .55 || (idle > 0 && std::fmod(idle, 3.8) > 3.65)) {
                cairo_move_to(cr, x - 5, 1);
                cairo_curve_to(cr, x - 3, 5, x + 3, 5, x + 5, 1);
                stroke(c.eye, 2.4);
            } else {
                spot(x, 1, 6.6, 6.6, c.eye);
                const double pupil = 6.6 * c.pupil_size;
                spot(x + .8, 1, pupil, pupil, c.pupil);
                spot(x + 2, -1, 1.2, 1.2, 0xffffff);
            }
        }
        if (tux || calico || name == "smoke") spot(4, 8, 2.3, 1.6, 0xec8c91);
        cairo_restore(cr);
    }
    cairo_restore(cr);
}
