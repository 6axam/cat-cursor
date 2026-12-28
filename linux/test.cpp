#include "motion.h"
#include "reactions.h"
#include "draw.h"
#include <cstdio>
#include <cstdlib>

static void check(bool condition) {
    if (!condition) std::abort();
}

int main(int argc, char** argv) {
    Reactions r;
    auto frame = [&](int x=0, int dx=0) { r.step(.02,x,0,dx,0); };
    for (int button=1; button<=3; ++button) {
        char key[]={char('0'+button),'+',0};
        r.event(key,0,0);
        for (int i=0;i<25;++i) frame();
        check(r.act==(button==1?"leftPaw":button==2?"rightPaw":"bothPaws") && r.t<=.16);
        key[1]='-';
        r.event(key,0,0);
        for (int i=0;i<25;++i) frame();
        check(r.act=="idle");
    }
    r.event("1+",0,0);
    frame(6,6); check(!r.dragging);
    frame(7,1); check(r.dragging && r.act=="drag");
    r.event("1-",7,0); check(!r.dragging);
    r.event("up",0,0); frame(); check(r.act=="roll" && r.poseTime()>0);
    for (int i=0;i<25;++i) frame();
    r.event("down",0,0); frame(); check(r.act=="roll" && r.poseTime()<0);
    for (int d: {20,100}) {
        r={};
        for (int i=0;i<6;++i) frame(0,i%2?d:-d);
        check(r.act==(d==20?"purr":"fall"));
    }
    r={};
    for (int i=0;i<2100;++i) {
        frame();
        if (i==360) check(r.act=="stretch");
        if (i==700) check(r.act=="play");
    }
    check(r.sleepTime()>9);
    frame(2,2); check(r.act=="wake");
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
        int painted = 0;
        for (int row=0; row<128; ++row)
            for (int col=0; col<128; ++col)
                painted += pixels[row*768+128*i+col] != 0;
        check(painted > 1500);
        ++i;
    }
    if (argc==2) check(cairo_surface_write_to_png(image,argv[1]) == CAIRO_STATUS_SUCCESS);
    cairo_destroy(cr);
    cairo_surface_destroy(image);
}
