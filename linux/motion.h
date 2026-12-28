#pragma once
#include <algorithm>
#include <cmath>

// The exponential pursuit and velocity smoothing follow windows/Follower.cs.
// All coordinates here are monitor-local logical pixels, y down.
struct Motion {
    double x = 0, y = 0, facing = 1, speed = 0, phase = 0, idle = 0;
    int turnX = 0, lastX = 0, lastY = 0;
    bool started = false;

    void step(double dt, int px, int py, int width, int height, int size, bool dragging=false) {
        if (started && px == lastX && py == lastY) idle += dt;
        else idle = 0;
        if (!started) turnX=px;
        if (std::abs(px-turnX)>6) {
            facing = px>turnX ? 1 : -1;
            turnX = px - 6*facing;
        }
        lastX = px;
        lastY = py;
        // Leave the hotspot clear and stay visible near the edges.
        double tx = std::clamp(px - size * (.5 + facing * .42), 0., double(std::max(0, width-size)));
        double ty = std::clamp(py - size * .85, 0., double(std::max(0, height-size)));
        if (!started) {
            x = tx;
            y = ty;
            started = true;
        }
        double pull = 1 - std::exp(-(dragging ? 22 : 11) * dt);
        double dx = (tx-x)*pull, dy = (ty-y)*pull;
        x += dx;
        y += dy;
        double target = std::min(1., std::hypot(dx,dy) / (dt * size * 3));
        speed += (target-speed) * (1-std::exp(-9*dt));
        phase += dt * (2 + 17*speed);
    }
};
