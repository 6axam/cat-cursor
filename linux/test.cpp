#include "motion.h"
#include "draw.h"
#include <cstdio>
#include <cstdlib>

static void check(bool condition) {
    if (!condition) std::abort();
}

int main(int argc, char** argv) {
    Motion m;
    m.step(.02, 0, 0, 1920, 1080, 88);
    check(m.x == 0 && m.y == 0);
    m.step(.02, 1919, 1079, 1920, 1080, 88);
    check(m.x > 0 && m.x < 1832 && m.speed > 0);
    for (int i=0; i<500; ++i) m.step(.02, 1919, 1079, 1920, 1080, 88);
    check(m.idle > 9 && m.speed < .001 && std::round(m.x)==1832 && std::round(m.y)==992);
    m.step(.02, 20, 50, 1920, 1080, 88);
    check(!m.idle && m.facing == -1);

    auto image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 6*128, 128);
    auto cr = cairo_create(image);
    int i = 0;
    for (auto& coat : cat_cursor::coats) {
        cairo_save(cr);
        cairo_translate(cr, 64+128*i, 64);
        draw_pet(cr, coat.name.data(), 1, i%3==1 ? .85 : 0, 1.2, i%3==2 ? 10 : 0);
        cairo_restore(cr);
        check(cairo_status(cr) == CAIRO_STATUS_SUCCESS);
        cairo_surface_flush(image);
        auto pixels = reinterpret_cast<unsigned*>(cairo_image_surface_get_data(image));
        check(pixels[64*768+64+128*i] != 0);
        ++i;
    }
    if (argc==2) check(cairo_surface_write_to_png(image,argv[1]) == CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(image);
}
