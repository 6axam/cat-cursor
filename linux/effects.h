#pragma once
#include "rig.h"
#include "pictures.h"
#include <cairo.h>

namespace pet {
// Draw the screen-space marks from Effects.cs above the 3D character.
inline void effects(cairo_t* c, const Animator& a, const RigFrame& f, const Style& s) {
    if (s.animal == Animal::picture) drawPicture(c, a, s);
    cairo_save(c);
    cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
    auto color = [&](unsigned rgb, double alpha = 1.) {
        cairo_set_source_rgba(c, (rgb >> 16) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255., alpha);
    };
    auto stroke = [&](unsigned rgb, double w, double alpha = 1.) {
        color(rgb, alpha);
        cairo_set_line_width(c, w);
        cairo_stroke(c);
    };
    auto edge = [&](double alpha = 1., double w = 2.) {
        color(0xfafaf7, alpha);
        cairo_set_line_width(c, w);
        cairo_stroke_preserve(c);
    };
    auto fill = [&](unsigned rgb) {
        color(rgb);
        cairo_fill(c);
    };
    auto spot = [&](double x, double y, double r, unsigned rgb) {
        cairo_arc(c, x, y, r, 0, 2 * PI);
        fill(rgb);
    };
    auto accent = Style::Vec(s.accent);
    auto mark = [&](double alpha) {
        edge(alpha, 2.3);
        cairo_set_source_rgba(c, accent.x, accent.y, accent.z, alpha);
        cairo_fill(c);
    };
    const double t = a.t, x = f.head.x, y = f.head.y, top = f.earTop.y;
    if (a.act == Act::meow && !s.word.empty() && t < 1.1) {
        cairo_save(c);
        cairo_select_font_face(c, "Noto Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(c, 20);
        cairo_text_extents_t bounds{};
        cairo_text_extents(c, s.word.c_str(), &bounds);
        double width = std::max(60.,bounds.width+26);
        double scale = std::min(228./width, (.62+.5*a.loudness)*std::min(1.,t/.13));
        double half = width*scale/2;
        cairo_translate(c, std::clamp(x + (cos(a.heading)>.2 ? 26 : -26),half+4,236-half),
                         std::min(198.,top+25));
        cairo_scale(c, std::max(.001,scale), -std::max(.001,scale));
        cairo_push_group(c);
        cairo_arc(c, width/2-17, 0, 17, -pet::PI/2, pet::PI/2);
        cairo_arc(c, 17-width/2, 0, 17, pet::PI/2, 3*pet::PI/2);
        cairo_close_path(c);
        fill(0xfffaf5);
        spot(0,22,3.5,0xfffaf5);
        spot(-3,29,2,0xfffaf5);
        cairo_move_to(c, -.5*bounds.width-bounds.x_bearing,-.5*bounds.height-bounds.y_bearing);
        color(0x241b20);
        cairo_show_text(c,s.word.c_str());
        cairo_pop_group_to_source(c);
        cairo_paint_with_alpha(c,std::min(1.,(1.1-t)/.22));
        cairo_restore(c);
    }
    if (a.toyShow > .02f) {
        const auto toy = Toys::At(a.toy, a.toyTime);
        const auto v = toy.p;
        double px = 120 + v.x * cos(a.heading) - v.y * sin(a.heading);
        double py = 58 + (v.x * sin(a.heading) + v.y * cos(a.heading)) * .42;
        cairo_save(c);
        cairo_translate(c, px, py);
        cairo_save(c);
        cairo_scale(c, 1, .32);
        color(0, .14 * a.toyShow);
        cairo_arc(c, 1, 0, 10, 0, 2 * PI);
        cairo_fill(c);
        cairo_restore(c);
        cairo_translate(c, 0, v.z * .9075);
        if (a.toy == Plaything::feather) {
            cairo_move_to(c, 0, 0);
            cairo_curve_to(c, 0, 45, (120 - px) * .3, 75, (120 - px) * .55, 150);
            stroke(0x916e62, 1.3, .7);
        }
        cairo_scale(c, a.toyShow * (toy.back ? -1 : 1), a.toyShow);
        cairo_rotate(c, toy.turn * (cos(a.heading) <= 0 ? -1 : 1));
        switch (a.toy) {
        case Plaything::mouse:
            cairo_move_to(c, -8, 0);
            cairo_curve_to(c, -19, 6, -16, -8, -25, sin(a.toyTime * 14) * 3);
            edge(1, 4);
            stroke(0xe58b98, 1.8);
            cairo_move_to(c, -4, 5);
            cairo_line_to(c, -4, 12);
            cairo_rel_line_to(c, 4, 0);
            stroke(0xe3a82d, 2);
            cairo_move_to(c, 13, -2);
            cairo_curve_to(c, -4, 18, -17, 2, -9, -6);
            cairo_curve_to(c, -6, -9, 10, -8, 13, -2);
            edge();
            fill(0x9aa6b5);
            spot(3, 6, 4, 0xc8d0dd);
            spot(3, 6, 2, 0xf0a9b4);
            spot(8, 1, 1.3, 0x1d1d1f);
            spot(13, -2, 1.4, 0xe58b98);
            break;
        case Plaything::fish:
            cairo_move_to(c, -8, 0);
            cairo_line_to(c, -16, 6 + 2 * sin(a.toyTime * 13));
            cairo_rel_line_to(c, 0, -13);
            cairo_close_path(c);
            edge();
            fill(0xf08a4b);
            cairo_move_to(c, 14, 0);
            cairo_curve_to(c, 8, 10.5, -4, 9, -10, 0);
            cairo_curve_to(c, -4, -9, 8, -10.5, 14, 0);
            edge();
            fill(0x4fa9d8);
            for (int i = -4; i <= 4; i += 4) {
                cairo_move_to(c, i, 4);
                cairo_curve_to(c, i + 3, 2, i + 3, -2, i, -4);
                stroke(0xffffff, 1.2, .8);
            }
            spot(8, 1, 1.5, 0x1d1d1f);
            break;
        case Plaything::feather:
            for (int i : {-1, 1, 0}) {
                cairo_save(c);
                cairo_rotate(c, i * (.62 + .06 * sin(a.toyTime * 11)));
                int n = i ? 15 : 19;
                cairo_move_to(c, 0, 0);
                cairo_curve_to(c, -6, -6, -4, -n, 0, -n);
                cairo_curve_to(c, 4, -n, 6, -6, 0, 0);
                edge();
                fill(i < 0 ? 0x37a6a0 : i > 0 ? 0xf0a33a : 0xe0567a);
                cairo_move_to(c, 0, 0);
                cairo_line_to(c, 0, -11);
                stroke(0xffffff, 1, .7);
                cairo_restore(c);
            }
            spot(0, 0, 2.8, 0x7a4b2e);
            break;
        default:
            cairo_move_to(c, 6, -6);
            cairo_curve_to(c, 10, -11, 12, -1, 17, -5);
            edge(1, 3.6);
            stroke(0xc23a54, 1.5);
            cairo_arc(c, 0, 0, 8.5, 0, 2 * PI);
            edge(1, 3.6);
            color(0xc23a54);
            cairo_fill_preserve(c);
            cairo_clip(c);
            for (int i : {-2, 2}) {
                cairo_move_to(c, i, -9);
                cairo_curve_to(c, i - 4, -1, i - 3, 4, i + 2, 9);
                stroke(0, 1, .25);
            }
            for (int j : {-5, -1, 3}) {
                cairo_move_to(c, -9, j);
                cairo_curve_to(c, -3, j + 4, 4, j + 4, 9, j - 2);
                stroke(0xffffff, 1, .6);
            }
        }
        cairo_restore(c);
    }
    if (a.act == Act::leftPaw || a.act == Act::rightPaw || a.act == Act::bothPaws) {
        double k = (t - .09) / .3;
        if (k > 0 && k < 1)
            for (int i = -2; i <= 2; i++) {
                double q = std::atan2(sin(a.heading) * .42, cos(a.heading)) + i * .5;
                double r = 9 + 7 * k, len = 7 * (1 - k * .6);
                cairo_move_to(c, f.paw.x + cos(q) * r, f.paw.y + sin(q) * .75 * r);
                cairo_rel_line_to(c, cos(q) * len, sin(q) * .75 * len);
                edge(.8 * (1 - k), 4.1);
                stroke(0x191919, 1.7, 1 - k);
            }
    } else if (a.act == Act::sleep && t > 1.2) {
        for (int i = 0; i < 3; ++i) {
            double k = std::fmod((t - 1.2) / 2.7 + i / 3., 1.), w = 7 + 6 * k;
            cairo_move_to(c, x + 12 + 17 * k + sin(k * 7) * 2, top + 2 + 36 * k + w);
            cairo_rel_line_to(c, w, 0);
            cairo_rel_line_to(c, -w, -w);
            cairo_rel_line_to(c, w, 0);
            edge(1 - k, 5);
            stroke(0x262626, 2, 1 - k);
        }
    } else if (a.act == Act::purr) {
        for (int i = 0; i < 4; i++) {
            double k = t / 1.5 - i * .16;
            if (k <= 0 || k >= 1) continue;
            double u = x + (i % 2 ? -1 : 1) * (17 + i * 4) + sin(k * 8) * 2, v = top - 8 + 34 * k,
                   r = 5.5 + i % 3 * 1.6;
            cairo_move_to(c, u, v - r);
            cairo_curve_to(c, u - 2 * r, v + .25 * r, u - .6 * r, v + 1.5 * r, u, v + .5 * r);
            cairo_curve_to(c, u + .6 * r, v + 1.5 * r, u + 2 * r, v + .25 * r, u, v - r);
            mark(1 - k * k);
        }
    } else if (a.act == Act::fall && t > .8) {
        for (int i = 0; i < 5; i++) {
            double q = i * .4 * PI + t * 4, u = x + cos(q) * 23, v = y + 27 + sin(q) * 7;
            cairo_new_sub_path(c);
            for (int j = 0; j < 10; j++) {
                double r = (j % 2 ? .45 : 1) * (4.2 - sin(q));
                cairo_line_to(c, u + r * sin(j * PI / 5), v + r * cos(j * PI / 5));
            }
            cairo_close_path(c);
            mark(clamp01((t - .8) * 5) * clamp01((2.6 - t) * 4));
        }
    }
    cairo_restore(c);
}
} // namespace pet
