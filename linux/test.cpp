#include "follower.h"
#include "renderer.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #x);                                   \
            std::exit(1);                                                                                    \
        }                                                                                                    \
    } while (false)

int main() {
    using namespace pet;
    Mouse m;
    Follower f;
    Point p = {350, -250};
    auto advance = [&](int n) {
        while (n-- > 0)
            f.step(1. / 60, p, m);
    };
    advance(60);
    CHECK(f.anim.act == Act::idle);
    for (int i = 1; i <= 3; ++i) {
        char key[] = {char('0' + i), '+', 0};
        m.event(key, p);
        advance(35);
        CHECK(f.anim.act == (i == 1 ? Act::leftPaw : i == 2 ? Act::rightPaw : Act::bothPaws));
        CHECK(f.anim.t < .19 && f.anim.t >= .16f);
        if (i != 2) CHECK(f.anim.pose.fl.x > 30);
        if (i != 1) CHECK(f.anim.pose.fr.x > 30);
        key[1] = '-';
        m.event(key, p);
        advance(40);
        CHECK(f.anim.act == Act::idle);
    }
    m.event("1+", p);
    m.event("1-", p);
    advance(1);
    CHECK(f.anim.act == Act::leftPaw && !f.anim.held);
    m.event("1+", p);
    advance(1);
    p.x += 6;
    advance(1);
    CHECK(!f.dragging);
    p.x += 1;
    advance(12);
    CHECK(f.dragging && f.anim.act == Act::drag);
    CHECK(f.anim.pose.fl.x > 30 && f.anim.pose.fr.x > 30);
    m.event("1-", p);
    advance(1);
    CHECK(!f.dragging && f.anim.act != Act::drag);
    advance(50);
    for (auto key : {"up", "down"}) {
        m.event(key, p);
        advance(10);
        CHECK(f.anim.act == Act::roll);
        CHECK((key[0] == 'u' ? -1 : 1) * f.anim.pose.rollY > 1);
        advance(50);
        CHECK(f.anim.act == Act::idle && std::abs(f.anim.pose.rollY) < .05);
    }
    p.y += 300;
    advance(1);
    CHECK(f.anim.act == Act::run);
    advance(14);
    CHECK(std::sin(f.anim.heading) > .9);
    advance(80);
    CHECK(std::sin(f.anim.heading) < 0);
    advance(300);
    CHECK(f.anim.act == Act::sit);
    advance(480);
    CHECK(f.anim.act == Act::play && f.anim.toyShow > .5);
    advance(4200);
    CHECK(f.anim.act == Act::sleep && f.anim.eyes() == EyeMode::closed);
    p.x += 10;
    advance(2);
    CHECK(f.anim.act == Act::wake);
    for (double dx : {18., 100.}) {
        f = {};
        advance(3);
        for (int i = 0; i < 6; ++i) {
            p.x += i % 2 ? -dx : dx;
            advance(2);
        }
        CHECK(f.anim.act == (dx == 18. ? Act::purr : Act::fall));
    }
    f = {};
    m.event("1+", p);
    m.event("1-", p);
    advance(1);
    m.event("down", p);
    advance(1);
    CHECK(f.anim.act == Act::roll);
    for (int i = 0; i < 60; ++i) {
        if (i % 3 == 0) m.event("up", p);
        advance(1);
        CHECK(f.anim.act == Act::roll);
    }
    CHECK(f.anim.pose.rollY < -6);
    advance(55);
    CHECK(f.anim.act == Act::idle);
    int frames = 0;
    for (const auto& style : Style::Builtins) {
        if (style.animal == Animal::picture) continue;
        for (int i = 0; i <= int(Act::play); ++i) {
            Animator a;
            a.play(Act(i));
            for (int j = 0; j < 48; ++j) {
                a.heading += .12f;
                a.step(1.f / 30);
                auto frame = buildFrame(a, style);
                CHECK(frame.prims.size() <= 100 && frame.prims.size() == frame.u.view.z);
                CHECK(std::isfinite(frame.u.headC.x) && std::isfinite(frame.paw.y));
                for (const auto& bone : frame.prims)
                    CHECK(std::isfinite(bone.a.x + bone.b.y + bone.a.z + bone.b.w) && bone.a.w > 0);
                ++frames;
            }
        }
    }
    std::printf("Mouse gestures, idle cycle and %d rig frames passed.\n", frames);
}
