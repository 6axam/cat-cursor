#pragma once
#include "rig.h"
#include <charconv>
#include <deque>
#include <optional>
#include <string_view>

namespace pet {
// Mirrors windows/Follower.cs. World coordinates are logical pixels, Y up.
struct Point {
    double x = 0, y = 0;
};
struct Mouse {
    int held = 0, pressed = 0;
    double scroll = 0; // signed wheel steps accumulated between frames
    std::optional<Point> down;
    void event(std::string_view key, Point pointer) {
        if (key == "reset") {
            *this = {};
            return;
        }
        if (key == "up" || key == "down") {
            scroll += key == "up" ? -1 : 1;
            return;
        }
        if (key.substr(0, 7) == "scroll:") {
            double steps;
            auto end = key.data() + key.size();
            auto result = std::from_chars(key.data() + 7, end, steps);
            if (result.ec == std::errc{} && result.ptr == end && std::isfinite(steps) && std::abs(steps) <= 1000)
                scroll += steps;
            return;
        }
        if (key.size() != 2 || key[0] < '1' || key[0] > '3') return;
        int bit = 1 << (key[0] - '1');
        if (key[1] == '+') {
            held |= bit;
            pressed |= bit; // Keep even a press and release between two rendered frames.
            if (bit == 1) down = pointer;
        } else if (key[1] == '-') {
            held &= ~bit;
            if (bit == 1) down.reset();
        }
    }
    void consume() { pressed = 0; scroll = 0; }
};

struct Follower {
    Animator anim;
    Plaything toy = Plaything::yarn;
    Point pos, last, trail;
    double size = .72, idle = 0, playFrom = 12, playFor = 15, nextStretch = 14;
    double velocity = 0, scrollIdle = 9, runX = 0, runStart = 0, clock = 0, cooldown = 0;
    bool busy = false;
    std::optional<float> volumeChange;
    float wanted = -2.3f;
    bool started = false, dragging = false, naps = true;
    struct Turn {
        double time, speed;
    };
    std::deque<Turn> turns;

    void jump(Point p) {
        started = true;
        pos = last = trail = p;
    }
    void step(double dt, Point p, Mouse& mouse, std::optional<Point> ball = {}) {
        if (!started) jump(p);
        clock += dt;
        cooldown -= dt;
        double dx = p.x - last.x, moved = hypot(dx, p.y - last.y);
        last = p;
        bool left = mouse.held & 1;
        if (moved > .5 || mouse.pressed || mouse.scroll || mouse.held) {
            if (idle > 0) {
                nextStretch = random(12, 17);
                playFrom = random(11, 14);
                playFor = random(14, 20);
            }
            idle = 0;
        } else
            idle += dt;

        if (dx) {
            if (dx * runX < 0) {
                if (abs(runX) > 14 && clock - runStart < .6)
                    turns.push_back({clock, abs(runX) / std::max(.01, clock - runStart)});
                runX = 0;
            }
            if (!runX) runStart = clock - dt;
            runX += dx;
        }
        while (!turns.empty() && clock - turns.front().time > 1.3)
            turns.pop_front();
        std::optional<Act> shake;
        if (turns.size() >= 5 && cooldown <= 0 && !left) {
            double sum = 0;
            for (auto turn : turns)
                sum += turn.speed;
            shake = sum / turns.size() > 1100 ? Act::fall : Act::purr;
            turns.clear();
            cooldown = 3;
        }
        // Keep idle timing tied to the real pointer while chasing the ball.
        if (ball && idle > .6 && idle < 5) p = *ball;
        const Act act = anim.act;
        const double dist = hypot(p.x - pos.x, p.y - pos.y);
        // A short trail stabilizes the angle on small movements. Account for the
        // camera looking down on the ground, then turn through the front.
        double px = p.x - trail.x, py = p.y - trail.y, leash = hypot(px, py);
        if (leash > 12 * size + 1e-6) {
            trail = {p.x - px / leash * 12 * size, p.y - py / leash * 12 * size};
            wanted = std::atan2(py / .62, px);
        } else if (idle > .35 && !left && act != Act::fall && act != Act::purr)
            wanted = cos(wanted) <= 0 ? -2.35f : -.8f;
        bool locked = (act == Act::fall || act == Act::purr) && !anim.finished();
        if (!locked) {
            float turn = wrapAngle(wanted - anim.heading);
            if (abs(turn) > 2.2f && sin(wanted) < .4f && sin(anim.heading + turn / 2) > .1f)
                turn -= turn > 0 ? 2 * PI : -2 * PI;
            float now = clamp(turn * (1 - std::exp(-18 * dt)), -15 * dt, 15 * dt);
            anim.heading = wrapAngle(anim.heading + now);
            anim.turnRate += (now / dt - anim.turnRate) * (1 - std::exp(-20 * dt));
        } else
            anim.turnRate = 0;
        auto g = Rig::ProjectGround(cos(anim.heading) * 33, sin(anim.heading) * 33);
        double ex = p.x - g.x * size - pos.x, ey = p.y - g.y * size + 1 - pos.y, err = hypot(ex, ey);
        double pull = locked ? std::max(0., 1 - 90 / std::max(err, 1.)) : 1.;
        double f = (1 - std::exp(-(left ? 22. : 11.) * dt)) * pull;
        pos.x += ex * f;
        pos.y += ey * f;
        double unit = err * f / dt / size, push = (unit - velocity) * (1 - std::exp(-9 * dt));
        velocity += push;
        anim.push = clamp(push / dt / 2200, -1, 1);
        anim.held = mouse.held != 0;
        if (!left || (mouse.pressed & 1)) dragging = false;
        if (left && mouse.down && hypot(p.x - mouse.down->x, p.y - mouse.down->y) > 6) dragging = true;
        scrollIdle = mouse.scroll ? 0 : scrollIdle + dt;
        bool moving = unit > 26 || err > 9 * size;
        if (shake) {
            if (*shake == Act::fall) wanted = anim.heading = cos(anim.heading) <= 0 ? -2.75f : -.4f;
            anim.play(*shake, true);
        } else if (mouse.pressed & 1)
            anim.play(Act::leftPaw, true);
        else if (mouse.pressed & 2)
            anim.play(Act::rightPaw, true);
        else if (mouse.pressed & 4)
            anim.play(Act::bothPaws, true);
        else if (dragging)
            anim.play(Act::drag);
        else if (volumeChange) {
            anim.loudness = *volumeChange;
            anim.play(Act::meow, true);
            if (act == Act::meow) anim.step(.13f);
        } else if (mouse.scroll && !mouse.held)
            anim.play(Act::roll); // A quick swipe just after a tap should still roll.
        else if (duration(act) > 0 && !anim.finished() &&
                 !(moving && (act == Act::stretch || act == Act::wake) && dist > 70 * size)) {
            // Let a tap or other one-shot animation finish.
        } else if (scrollIdle < .55 && act == Act::roll)
            anim.play(Act::roll);
        else if (moving) {
            if (act == Act::sleep && anim.t > 3 && dist < 90 * size)
                anim.play(Act::wake);
            else
                anim.play(unit > (act == Act::run ? 190 : 260) ? Act::run : Act::walk);
        } else if (busy)
            anim.play(Act::loading);
        else if (act == Act::sleep && idle < .1)
            anim.play(Act::wake);
        else if (naps && idle > (toy == Plaything::none ? 40 : 80))
            anim.play(Act::sleep);
        else if (toy != Plaything::none && idle > playFrom) {
            anim.toys = toy;
            if (idle < playFrom + playFor)
                anim.play(Act::play, act == Act::play && toy != Plaything::any && anim.toy != toy);
            else {
                playFrom = idle + random(8, 14);
                playFor = random(14, 20);
                anim.play(Act::sit);
            }
        } else if (idle > 6) {
            if (idle > nextStretch) {
                nextStretch = idle + random(14, 24);
                anim.play(Act::stretch, true);
            } else
                anim.play(Act::sit);
        } else
            anim.play(Act::idle);
        anim.gait = anim.act == Act::run ? clamp(unit / 120, 2, 3.4f) : clamp(unit / 55, 1.1f, 2.6f);
        if (anim.act == Act::roll)
            anim.rollTarget += mouse.scroll * (PI / 6); // 12 detents per revolution
        anim.step(float(dt));
        volumeChange.reset();
        mouse.consume();
    }
};
} // namespace pet
