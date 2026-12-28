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
                     double phase, double idle, const char* act = "idle", double t = 0) {
    const std::string_view name = style ? style : "midnight";
    const auto* coat = &cat_cursor::coats[0];
    for (const auto& candidate : cat_cursor::coats)
        if (candidate.name == name) coat = &candidate;

    const auto& c = *coat;
    const bool tabby = name == "marmalade" || name == "smoke";
    const bool tux = name == "tuxedo";
    const bool points = name == "siamese";
    const bool calico = name == "calico";
    const std::string_view action = act ? act : "idle";
    const bool drag = action == "drag", play = action == "play";
    const bool purr = action == "purr", dizzy = action == "fall";
    const bool roll = action == "roll", wake = action == "wake";
    const bool left = action == "leftPaw" || action == "bothPaws";
    const bool right = action == "rightPaw" || action == "bothPaws";
    auto ease = [](double u) {
        u = std::clamp(u, 0., 1.);
        return u * u * (3 - 2 * u);
    };
    auto pulse = [&](double duration) {
        return std::sin(3.14159265 * std::clamp(t / duration, 0., 1.));
    };
    const double tap = (left || right) ? ease(t / .08) * ease((.38 - t) / .19) : 0;
    const double bow = action == "stretch" ? pulse(1.5) : 0;
    const double jump = wake ? pulse(.5) : 0;
    const double wobble = dizzy ? pulse(2) * std::sin(10 * t) : 0;
    const double bat = play ? .5 + .5 * std::sin(7 * t) : 0;
    const double sleep = wake ? 1 - ease(t / .24) :
                         action == "idle" ? ease((idle - 8) / 1.2) : 0;
    speed *= 1 - sleep;
    if (drag || roll || play || dizzy || wake || bow > 0) speed = 0;
    const double stride = std::sin(phase);
    const double leap = speed * std::max(0., stride);
    const double bob = -7 * leap + 1.1 * stride * (1 - speed) - 11 * jump
                       - 4 * tap + 6 * bat + (purr ? .8 * std::sin(40 * t) : 0);
    const double hip = -14 - speed * (3 + 3 * stride) - 6 * bow;
    const double head = drag ? 0 : roll ? 7 : 14 + speed * (8 + 2 * stride) + 6 * bow - 6 * tap;
    const double ground = 35 - 10 * sleep;
    const double tail_x = drag ? -37 + 8 * std::sin(5 * t) :
                          -47 - 4 * speed + 4 * std::sin(phase * .5) + 10 * sleep;
    const double tail_y = drag ? 44 : -39 + speed * 42 + 7 * std::cos(phase) + 58 * sleep - 8 * bow;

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
    color(0, drag ? 0 : .14 - .06 * speed);
    cairo_fill(cr);

    cairo_save(cr);
    if (roll) {
        cairo_rotate(cr, t);
        cairo_scale(cr, .8, .8);
    }
    if (play) cairo_translate(cr, -2, 0);
    if (dizzy) cairo_rotate(cr, .18 * wobble);
    if (drag) cairo_rotate(cr, .1 * std::sin(5 * t));

    // Paint all outlines first so the limbs and torso share one silhouette.
    for (bool outline : {true, false}) {
        const double border = outline ? 4 : 0;
        auto shape = [&](unsigned rgb) {
            if (outline) stroke(c.outline, border);
            else fill(rgb);
        };
        auto tail = [&] {
            cairo_move_to(cr, hip, 8 + bob);
            cairo_curve_to(cr, -54, 15, -55, drag ? 33 : -21 + speed * 40 + sleep * 48,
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
            // Diagonal pairs trot together, then converge into a gallop.
            const double gallop = ease((speed - .4) / .5);
            const double angle = phase + (front ? 0 : 3.14159265)
                               - (near ? 0 : 3.14159265 - 2.6 * gallop);
            const double lift = std::max(0., std::cos(angle)) * speed;
            double foot = x + speed * std::sin(angle) * 17 + 3 + sleep * 5;
            double y = ground - (near ? 0 : 5) - 12 * lift - 5 * leap - 8 * jump;
            if (front) foot += 20 * bow;
            if (purr) y -= 6 * std::max(0., (near ? 1 : -1) * std::sin(11 * t));
            if (drag) {
                foot = (near ? -9 : 10) + 5 * std::sin(6 * t);
                y = 49 + (near ? 3 : -3) * std::cos(8 * t);
            }
            if (roll) {
                foot = x * .5;
                y = 23;
            }
            auto limb = [&] {
                cairo_move_to(cr, x, 12 + bob);
                cairo_line_to(cr, (x + foot) * .5 + (front ? -6 : 6) * lift, (12 + bob + y) * .5);
                cairo_line_to(cr, foot - 3, y);
                cairo_line_to(cr, foot, y);
            };
            limb();
            stroke(outline ? c.outline : c.fur, 13 + border);
            if (!outline) {
                oval(foot, y, 7, 6.5);
                fill(tux || points ? c.marking : c.fur);
                if (!near) {
                    limb();
                    color(0, .2);
                    cairo_set_line_width(cr, 13);
                    cairo_stroke(cr);
                }
            }
        };
        leg(false, false);
        if (!drag && !right && !play) leg(true, false);
        cairo_save(cr);
        cairo_translate(cr, 0, 6 + bob + 3 * sleep);
        cairo_rotate(cr, bow * .37 + .09 * speed * std::cos(phase));
        oval(-4, 0, drag ? 20 : 34 + speed * (3 + 4 * stride) + 4 * bow,
             drag ? 31 : (name == "smoke" ? 25 : 23) - 6 * sleep - 4 * bow);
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
        if (!drag && !left) leg(true, true);

        cairo_save(cr);
        cairo_translate(cr, head, drag ? -19 : -10 + bob + 17 * sleep + 5 * speed + 23 * bow);
        cairo_rotate(cr, .14 * sleep + .04 * speed * stride + .14 * bow + .12 * wobble
                         + (purr ? .12 * std::sin(5 * t) : 0));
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
            if (dizzy) {
                for (int d : {-1, 1}) {
                    cairo_move_to(cr, x - 4, 1 - 4 * d);
                    cairo_line_to(cr, x + 4, 1 + 4 * d);
                }
                stroke(c.eye, 2.6);
            } else if (purr || bow > .6 || sleep > .55 ||
                       (action == "idle" && std::fmod(idle, 3.8) > 3.65)) {
                cairo_move_to(cr, x - 5, 1);
                const double arc = purr ? -4 : 5;
                cairo_curve_to(cr, x - 3, arc, x + 3, arc, x + 5, 1);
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

    // Draw swatting paws over the cheeks, including the pads at contact.
    auto paw = [&](double x, double y, double reach) {
        cairo_move_to(cr, x, 18 + bob);
        cairo_line_to(cr, x + reach, y);
        color(c.outline);
        cairo_set_line_width(cr, 17);
        cairo_stroke_preserve(cr);
        stroke(c.fur, 13);
        spot(x + reach, y, 10, 10, c.outline);
        spot(x + reach, y, 8, 8, tux || points ? c.marking : c.fur);
        spot(x + reach, y + 2, 3.5, 2.6, 0xf393a3);
        for (int i : {-1, 0, 1})
            spot(x + reach + i * 4, y - 4 + std::abs(i), 1.5, 1.7, 0xf393a3);
    };
    if (drag) {
        paw(-14, -29, -11);
        paw(14, -29, 11);
    }
    if (left) paw(head - 10, ground - tap * 35, 3 - tap * 8);
    if (right) paw(head + 5, ground - 5 - tap * 36, 3 + tap * 20);
    if (play) {
        const double x = 45 + 7 * std::sin(7 * t);
        const double y = 30 - 10 * std::abs(std::cos(7 * t));
        paw(head + 5, 10 + 13 * bat, 9 + 14 * bat);
        cairo_move_to(cr, x, y);
        cairo_curve_to(cr, x - 5, 55, 54, 41, 63, 48);
        stroke(0xd83e65, 2);
        cairo_save(cr);
        cairo_translate(cr, x, y);
        cairo_rotate(cr, (x - 46) / 10);
        spot(0, 0, 11, 11, 0xa7234c);
        spot(0, 0, 9, 9, 0xf35179);
        for (int i : {-4, 0, 4}) {
            cairo_move_to(cr, -7, i - 2);
            cairo_curve_to(cr, -4, i + 2, 4, i + 2, 7, i - 2);
            stroke(0xffb0bc, 1.6);
        }
        cairo_restore(cr);
    }
    cairo_restore(cr);

    if (purr || dizzy) {
        for (int i : {-1, 0, 1}) {
            cairo_save(cr);
            if (purr) {
                const double age = std::fmod(t + .33 * (i + 1), 1.);
                const double size = std::max(.01, 7 * pulse(2) * std::sin(age * 3.14159265));
                cairo_translate(cr, -19 + i * 16 + 4 * std::sin(age * 6), -21 - 33 * age);
                cairo_scale(cr, size, size);
                cairo_move_to(cr, 0, 1);
                cairo_curve_to(cr, -2.3, -.6, -.6, -1.5, 0, -.6);
                cairo_curve_to(cr, .6, -1.5, 2.3, -.6, 0, 1);
                fill(0xff5479);
            } else {
                const double angle = 5 * t + i * 2.0943951;
                cairo_translate(cr, 12 + 31 * std::cos(angle), -49 + 6 * std::sin(angle));
                cairo_rotate(cr, 3 * t);
                for (int j = 0; j < 10; ++j) {
                    cairo_line_to(cr, 0, j % 2 ? -2.8 : -7);
                    cairo_rotate(cr, .62831853);
                }
                fill(0xffc335);
            }
            cairo_restore(cr);
        }
    }
    cairo_restore(cr);
}
