#pragma once

#include <algorithm>
#include <cmath>
#include <random>

namespace pet {

struct V2 {
    float x = 0, y = 0;
    constexpr V2() = default;
    constexpr V2(float x, float y) : x(x), y(y) {}
};

struct V3 {
    float x = 0, y = 0, z = 0;
    constexpr V3() = default;
    constexpr V3(float x, float y, float z) : x(x), y(y), z(z) {}

    V3 operator+(V3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    V3 operator-(V3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    V3 operator*(float k) const { return {x * k, y * k, z * k}; }
    V3 &operator+=(V3 b) { return *this = *this + b; }
    V3 &operator-=(V3 b) { return *this = *this - b; }

    float Length() const { return std::sqrt(x * x + y * y + z * z); }
    V3 Unit() const { return *this * (1 / Length()); }
    static V3 Cross(V3 a, V3 b) {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    }
    static V3 Mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
};

struct V4 {
    float x = 0, y = 0, z = 0, w = 0;
    constexpr V4() = default;
    constexpr V4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    constexpr V4(V3 v, float w) : V4(v.x, v.y, v.z, w) {}
};

inline constexpr float PI = 3.14159265358979323846f;
using std::abs;
using std::cos;
using std::hypot;
using std::sin;

inline float max(float a, float b) {
    return std::max(a, b);
}
inline float min(float a, float b) {
    return std::min(a, b);
}
inline float clamp(float x, float a, float b) {
    return max(a, min(b, x));
}
inline float clamp01(float x) {
    return clamp(x, 0, 1);
}
inline float smooth(float x) {
    float t = clamp01(x);
    return t * t * (3 - 2 * t);
}
inline float frac(float x) {
    return x - std::floor(x);
}
inline float wrapAngle(float a) {
    float x = std::fmod(a, 2 * PI);
    if (x > PI) x -= 2 * PI;
    if (x < -PI) x += 2 * PI;
    return x;
}
inline double random(double a, double b) {
    static thread_local std::mt19937 generator(std::random_device{}());
    return std::uniform_real_distribution<double>(a, b)(generator);
}

} // namespace pet
