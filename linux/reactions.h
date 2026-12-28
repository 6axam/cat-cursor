#pragma once
#include <algorithm>
#include <cmath>
#include <deque>
#include <string_view>

struct Reactions {
    using Name = std::string_view;
    Name act = "idle";
    double t = 0, duration = 0, clock = 0, idle = 0;
    double travel = 0, since = 0, cooldown = 0, roll = 0, direction = 1;
    int buttons = 0, downX = 0, downY = 0;
    bool dragging = false;
    struct Turn { double time, speed; };
    std::deque<Turn> turns;

    void begin(Name next, double seconds) {
        act = next;
        duration = seconds;
        t = 0;
    }
    void event(Name key, int x, int y) {
        if (key == "up" || key == "down") {
            if (buttons) return;
            idle = 0;
            direction = key == "up" ? 1 : -1;
            if (act != "roll") roll = 0;
            begin("roll", .37);
            return;
        }
        if (key.size()!=2 || key[0]<'1' || key[0]>'3') return;
        int bit = 1 << (key[0]-'1');
        if (key[1]=='+') {
            buttons |= bit;
            if (bit==1) { downX=x; downY=y; dragging=false; }
            begin(bit==1?"leftPaw":bit==2?"rightPaw":"bothPaws", .38);
        } else if (key[1]=='-') {
            buttons &= ~bit;
            if (bit==1 && dragging) {
                dragging=false;
                begin("idle",0);
            }
        } else return;
        idle = 0;
    }
    void step(double dt, int x, int y, int dx, int dy) {
        clock += dt;
        t += dt;
        double before = idle;
        idle = (dx || dy || buttons) ? 0 : idle+dt;
        if (buttons & 1) {
            if (!dragging && std::hypot(x-downX,y-downY)>6) {
                dragging = true;
                begin("drag",0);
            }
        }
        if (dragging) { act="drag"; return; }
        if (buttons) { t=std::min(.16,t); return; }
        // Five horizontal reversals in 1.3 s: pet gently or shake quickly.
        if (dx) {
            if (travel*dx<0) {
                if (std::abs(travel)>14 && clock-since<.6)
                    turns.push_back({clock,std::abs(travel)/std::max(.01,clock-since)});
                travel=0;
            }
            if (!travel || clock-since>.6) { travel=0; since=clock-dt; }
            travel+=dx;
        }
        while (!turns.empty() && clock-turns.front().time>1.3) turns.pop_front();
        if (turns.size()>=5 && clock>=cooldown) {
            double sum=0;
            for (auto r: turns) sum+=r.speed;
            begin(sum/turns.size()>1100?"fall":"purr",2);
            turns.clear();
            cooldown=clock+3;
        }
        if (act=="roll") roll += direction*dt*17;
        if (before>=40 && !idle) begin("wake",.5);
        if ((act=="play" || act=="stretch") && !idle) begin("idle",0);
        if (t>=duration && act!="idle") begin("idle",0);
        if (act=="idle") {
            if (before<7 && idle>=7) begin("stretch",1.5);
            if (before<12 && idle>=12) begin("play",14);
            if (before<30 && idle>=30) begin("stretch",1.5);
        }
    }
    double poseTime() const { return act=="roll"?roll:t; }
    double sleepTime() const { return idle>40 ? idle-32 : std::fmod(idle,3.8); }
};
