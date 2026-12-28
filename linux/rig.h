#pragma once

#include "pose.h"
#include <charconv>
#include <string>
#include <utility>
#include <vector>

namespace pet {

// Numeric values are shared with the shader in the original order.
enum class Animal { cat, fox, bunny, bear, dog, picture };
enum class Pattern { solid, tabby, tuxedo, patches, points, spots };
enum class Accessory { none, collar, bow, santa };
enum class Part { body, neck, head, foreleg, forelow, hindleg, hindlow, paw, ear, tail, acc, white, muzzle };

struct Style {
    std::string id = "midnight", name = "Midnight";
    Animal animal = Animal::cat;
    Pattern pattern = Pattern::solid;
    std::string fur = "050505", fur2 = "2A2A2A", eye = "E5B437", pupil = "050505";
    float pupilSize = 0.68f, eyeSize = 1;
    std::string outline = "FAFAF7";
    float outlineWidth = 1;
    std::string inner = "161616";
    bool nose = false;
    std::string accent = "E5B437";
    Accessory accessory = Accessory::none;
    std::string accessoryColor = "D8392F";
    float chub = 1, head = 1, ears = 1, tail = 1, fluff = 1;
    std::string word = "MEOW!", emoji = "🐸", imageFile;

    static const std::vector<Style> Builtins;
    static V4 Vec(const std::string &hex) {
        unsigned rgb = 0;
        auto result = std::from_chars(hex.data(), hex.data() + hex.size(), rgb, 16);
        if (result.ec != std::errc{} || result.ptr != hex.data() + hex.size()) rgb = 0;
        return V4((rgb >> 16 & 255) / 255.f, (rgb >> 8 & 255) / 255.f, (rgb & 255) / 255.f, 1);
    }
};

inline const std::vector<Style> Style::Builtins = [] {
    std::vector<Style> styles;
    auto add = [&](const char *id, const char *name) -> Style & {
        Style &s = styles.emplace_back();
        s.id = id;
        s.name = name;
        return s;
    };
    add("midnight", "Midnight");

    auto &marmalade = add("marmalade", "Marmalade");
    marmalade.pattern = Pattern::tabby;
    marmalade.fur = "F08C2E";
    marmalade.fur2 = "B9531A";
    marmalade.eye = "FFFFFF";
    marmalade.pupil = "1A1210";
    marmalade.pupilSize = 0.84f;
    marmalade.inner = "F6B07A";

    auto &tuxedo = add("tuxedo", "Tuxedo");
    tuxedo.pattern = Pattern::tuxedo;
    tuxedo.fur = "17181C";
    tuxedo.fur2 = "FBFAF6";
    tuxedo.eye = "8CCB5E";
    tuxedo.pupil = "0B0B0B";
    tuxedo.pupilSize = 0.7f;
    tuxedo.outline = "D9DCE3";
    tuxedo.inner = "E9A7A7";
    tuxedo.nose = true;
    tuxedo.accessory = Accessory::bow;

    auto &calico = add("calico", "Calico");
    calico.pattern = Pattern::patches;
    calico.fur = "FBF5EA";
    calico.fur2 = "E58A3A";
    calico.eye = "5B9E6B";
    calico.pupil = "171310";
    calico.pupilSize = 0.74f;
    calico.outline = "C9BBA6";
    calico.inner = "F2B6AC";
    calico.nose = true;

    auto &siamese = add("siamese", "Siamese");
    siamese.pattern = Pattern::points;
    siamese.fur = "EFE2CC";
    siamese.fur2 = "4A382F";
    siamese.eye = "6FB6E8";
    siamese.pupil = "14202B";
    siamese.pupilSize = 0.62f;
    siamese.inner = "6B5145";

    auto &smoke = add("smoke", "Smoke");
    smoke.pattern = Pattern::tabby;
    smoke.fur = "8E97A3";
    smoke.fur2 = "59626F";
    smoke.eye = "F2D24B";
    smoke.pupil = "15181C";
    smoke.pupilSize = 0.66f;
    smoke.inner = "C8A3A6";
    smoke.nose = true;
    smoke.accessory = Accessory::collar;
    smoke.chub = 1.1f;

    auto &fox = add("fox", "Fox");
    fox.animal = Animal::fox;
    fox.pattern = Pattern::tuxedo;
    fox.fur = "E2642B";
    fox.fur2 = "FFF6EA";
    fox.eye = "2A1712";
    fox.pupil = "1A0E0A";
    fox.pupilSize = 0.9f;
    fox.eyeSize = 0.85f;
    fox.inner = "3A2019";
    fox.nose = true;
    fox.ears = 1.05f;
    fox.tail = 1.05f;
    fox.fluff = 2.6f;
    fox.word = "YIP!";

    auto &bunny = add("bunny", "Bunny");
    bunny.animal = Animal::bunny;
    bunny.fur = "FFF9F3";
    bunny.fur2 = "F3DCD3";
    bunny.eye = "3A2B2B";
    bunny.pupil = "241919";
    bunny.pupilSize = 0.9f;
    bunny.outline = "D9C6BF";
    bunny.inner = "F6B8BE";
    bunny.nose = true;
    bunny.accent = "F08CA0";
    bunny.word = "SQUEAK!";

    auto &bear = add("bear", "Bear");
    bear.animal = Animal::bear;
    bear.fur = "8A5A3A";
    bear.fur2 = "D9B48C";
    bear.eye = "20130C";
    bear.pupil = "160C07";
    bear.pupilSize = 0.9f;
    bear.eyeSize = 0.8f;
    bear.inner = "D9B48C";
    bear.nose = true;
    bear.chub = 1.18f;
    bear.word = "ROAR!";

    auto &puppy = add("puppy", "Puppy");
    puppy.animal = Animal::dog;
    puppy.pattern = Pattern::patches;
    puppy.fur = "FFF4E2";
    puppy.fur2 = "A86A3D";
    puppy.eye = "2A1B12";
    puppy.pupil = "1B110B";
    puppy.pupilSize = 0.9f;
    puppy.outline = "CDB79C";
    puppy.inner = "A86A3D";
    puppy.nose = true;
    puppy.accessory = Accessory::collar;
    puppy.accessoryColor = "3E8EDE";
    puppy.word = "WOOF!";

    auto &santa = add("santa", "Santa Paws");
    santa.accessory = Accessory::santa;

    auto &frog = add("frog", "Emoji");
    frog.animal = Animal::picture;
    frog.word = "RIBBIT!";
    return styles;
}();

struct Prim {
    V4 a, b; // x, y, depth, radius
    V4 sh;   // shadow endpoints on the ground
    V4 up;   // dorsal direction in view space, w = blend softness
    V4 info; // part, t0, t1, ear side
};

struct Uniforms {
    V4 view, headC, headF, headL, headU, fur, fur2, eye, pupil, outline, line, inner, acc;
    V4 p1; // pattern, outline width, eye mode, eye open
    V4 p2; // mouth, spinner, nose, eye size
    V4 p3; // shadow alpha, pupil size, animal, unused
};

static_assert(sizeof(Prim) == 5 * 16 && sizeof(Uniforms) == 16 * 16);

struct RigFrame {
    std::vector<Prim> prims;
    Uniforms u;
    V2 head, earTop, paw;
    std::vector<std::vector<V2>> bones;
};

// Canvas coordinates are y up, with the origin at the cat's feet.
class Rig {
public:
    static constexpr float CanvasW = 240, CanvasH = 220, OriginX = 120, OriginY = 58;
    static V2 ProjectGround(float x, float y) { return {x, y * camS}; }

    static RigFrame Build(const Pose &pose, const Style &s, float heading, EyeMode eyes, float spinner,
                          float time, float shadow = 1) {
        return Rig(pose, heading).Run(s, eyes, spinner, time, shadow);
    }

private:
    static constexpr float camS = 0.42f, camC = 0.9075f;
    RigFrame o;
    const Pose &pose;
    float ch, sh, cx, sx, cy, sy;
    bool rolling;
    V3 F, L, U;
    float hs;

    Rig(const Pose &p, float heading) : pose(p) {
        o.prims.reserve(80);
        o.bones.reserve(8);
        ch = cos(heading);
        sh = sin(heading);
        cx = cos(p.rollX);
        sx = sin(p.rollX);
        cy = cos(p.rollY);
        sy = sin(p.rollY);
        rolling = abs(p.rollX) > 0.01f || abs(p.rollY) > 0.01f;
    }
    V3 Rot(V3 v) {
        if (!rolling) return v;
        auto a = V3(v.x * cy + v.z * sy, v.y, -v.x * sy + v.z * cy);
        return V3(a.x, a.y * cx - a.z * sx, a.y * sx + a.z * cx);
    }
    V3 World(V3 q) {
        const float pivot = 23;
        q.z -= pivot;
        q = Rot(q);
        q.z += pivot;
        q.x *= 1 - pose.squash * 0.5f;
        q.y *= 1 - pose.squash * 0.5f;
        q.z = q.z * (1 + pose.squash) + pose.lift;
        return V3(q.x * ch - q.y * sh, q.x * sh + q.y * ch, q.z);
    }
    V3 ViewDir(V3 d) {
        auto q = Rot(d);
        auto w = V3(q.x * ch - q.y * sh, q.x * sh + q.y * ch, q.z);
        return V3(w.x, w.y * camS + w.z * camC, -w.y * camC + w.z * camS);
    }
    static V3 Proj(V3 w) {
        return V3(w.x + OriginX, w.y * camS + w.z * camC + OriginY, -w.y * camC + w.z * camS);
    }
    static V2 Ground(V3 w) {
        return V2(w.x + w.z * 0.24f + OriginX, (w.y - w.z * 0.02f) * camS + OriginY - 1);
    }
    V2 Flat(V3 p) {
        auto q = Proj(World(p));
        return V2(q.x, q.y);
    }
    V3 H(float f, float l, float u) { return pose.head + (F * f + L * l + U * u) * hs; }

    void Add(V3 a, float ra, V3 b, float rb, Part part, float k, V3 up = V3(0, 0, 1), float t0 = 0,
             float t1 = 1, float side = 0) {
        V3 wa = World(a), wb = World(b);
        V2 ga = Ground(wa), gb = Ground(wb);
        o.prims.push_back({V4(Proj(wa), ra), V4(Proj(wb), rb), V4(ga.x, ga.y, gb.x, gb.y), V4(ViewDir(up), k),
                           V4(static_cast<float>(part), t0, t1, side)});
    }
    void Leg(V3 root, V3 paw, bool front) {
        auto knee = V3::Mix(root, paw, 0.52f) + V3(front ? -2 : 4, 0, 0);
        auto foot = paw + V3(3.2f, 0, 0);
        Add(root, front ? 8 : 9.4f, knee, 6.7f, front ? Part::foreleg : Part::hindleg, 6, V3(0, 0, 1), 0,
            0.5f);
        Add(knee, 6.7f, paw, 6, front ? Part::forelow : Part::hindlow, 4, V3(0, 0, 1), 0.5f);
        Add(paw, 6.2f, foot, 6, Part::paw, 2);
        o.bones.push_back({Flat(root), Flat(knee), Flat(paw), Flat(foot)});
    }

    RigFrame Run(const Style &s, EyeMode eyes, float spinner, float time, float shadow) {
        // Torso
        auto axis = (pose.chest - pose.hip).Unit();
        auto dorsal = (V3(-axis.z, 0, axis.x) + V3(0, 0, 0.001f)).Unit();
        float hr = pose.hipR * s.chub, cr = pose.chestR * s.chub;
        Add(pose.hip, hr, pose.chest, cr, Part::body, 0, dorsal);

        // Head frame
        float cyaw = cos(pose.headYaw), syaw = sin(pose.headYaw), cp = cos(pose.headPitch),
              sp = sin(pose.headPitch), cr2 = cos(pose.headRoll), sr = sin(pose.headRoll);
        F = V3(cyaw * cp, syaw * cp, sp);
        V3 L0 = V3(-syaw, cyaw, 0), U0 = V3::Cross(F, L0);
        L = L0 * cr2 + U0 * sr;
        U = U0 * cr2 - L0 * sr;
        hs = s.head * 1.1f;
        auto neckEnd = V3::Mix(pose.chest, pose.head, 0.6f);
        Add(pose.chest, cr * 0.92f, neckEnd, 13 * hs, Part::neck, 9, dorsal);
        float R = 19 * hs;
        Add(H(-1.5f, 0, 2), 18 * hs, H(3, 0, -3), 16 * hs, Part::head, 8, U);
        bool fox = s.animal == Animal::fox;
        if (fox || s.animal == Animal::dog)
            Add(H(8, 0, -6), 10 * hs, H(fox ? 23 : 19, 0, -7), (fox ? 3.2f : 7) * hs, Part::muzzle, 5, U);
        if (s.animal == Animal::bear) Add(H(8, 0, -6), 9 * hs, H(15, 0, -6), 7 * hs, Part::muzzle, 3, U);

        // Ears
        float e = s.ears, back = pose.earBack;
        for (float side : {1.f, -1.f}) {
            if (s.animal == Animal::bunny) {
                float flop = 0.12f + back * 0.7f;
                V3 mid = H(-3 - 18 * flop, side * 9, 12 + 22 * e),
                   tip = H(-4 - 46 * flop, side * (11 + 6 * flop), 10 + 46 * e * (1 - flop * 0.5f));
                Add(H(-1, side * 7, 11), 6, mid, 7.2f, Part::ear, 5, F, 0, 0.5f, side);
                Add(mid, 7.2f, tip, 3.6f, Part::ear, 3, F, 0.5f, 1, side);
            } else if (s.animal == Animal::bear)
                Add(H(-2, side * 12, 12), 7 * e, H(-3 - 4 * back, side * 14, 17), 7 * e, Part::ear, 2, F, 0,
                    1, side);
            else if (s.animal == Animal::dog) {
                Add(H(-2, side * 13, 12), 6, H(-3 - 6 * back, side * 20, 6), 7.5f * e, Part::ear, 3, F, 0,
                    0.5f, side);
                Add(H(-3 - 6 * back, side * 20, 6), 7.5f * e, H(-2 - 12 * back, side * 21, 6 - 15 * e), 6 * e,
                    Part::ear, 2, F, 0.5f, 1, side);
            } else { // Two bones, wide in the middle, for a leaf shape instead of a spike.
                float tall = (24 - 6 * back) * e * (1 - pose.tuck * 0.55f);
                V3 mid = H(-2.5f - 4 * back, side * (11 + 2 * back), 9 + tall * 0.5f),
                   tip = H(-4 - 11 * back, side * (13 + 6 * back), 9 + tall);
                Add(H(-2, side * 9, 7), 10.5f, mid, 6.9f, Part::ear, 6, F, 0, 0.5f, side);
                Add(mid, 6.9f, tip, 1.5f + pose.tuck * 3, Part::ear, 5, F, 0.5f, 1, side);
            }
        }

        Leg(pose.chest + V3(0, 6, -3), pose.fl, true);
        Leg(pose.chest + V3(0, -6, -3), pose.fr, true);
        Leg(pose.hip + V3(-1, 7, -3), pose.hl, false);
        Leg(pose.hip + V3(-1, -7, -3), pose.hr, false);

        // Tail
        auto tp = pose.hip + pose.tailBase;
        float el = pose.tailUp, sd = pose.tailSide;
        std::vector<V2> tail{Flat(pose.hip), Flat(tp)};
        if (s.animal == Animal::bunny || s.animal == Animal::bear) {
            auto n = pose.hip + V3(-hr * 0.95f, 0, 4);
            Add(n, 7 * s.tail, n + V3(-1, 0, 1), 7 * s.tail,
                s.animal == Animal::bunny ? Part::white : Part::tail, 1);
        } else {
            const int n = 18;
            float seg = 60 * s.tail * (1 - pose.tuck * 0.55f) / n;
            auto Rad = [&](float t) {
                return 5.2f - 2.2f * t + (s.fluff - 1) * 4.2f * sin(PI * min(1, 0.12f + t * 0.86f)) +
                       (t == 0 ? 0.8f : 0);
            };
            for (int i = 0; i < n; i++) {
                auto q = tp + V3(-cos(el) * cos(sd), cos(el) * sin(sd), sin(el)) * seg;
                if (!rolling) q.z = max(q.z, 4.5f);
                float t0 = (float)i / n, t1 = (float)(i + 1) / n;
                Add(tp, Rad(t0), q, Rad(t1), Part::tail, i == 0 ? 7 : 1.5f, V3(-1, 0, 0), t0, t1);
                tp = q;
                tail.push_back(Flat(q));
                // Curls more towards the tip, with a slow wave running down it.
                float w = (float)i / (n - 1), share = 7.f / n * (0.55f + 0.9f * w);
                el += pose.tailCurl * 1.16f * share;
                sd += (pose.tailSideCurl + pose.tailWave * sin(time * 3.2f - w * 3.4f)) * share;
            }
        }

        // Accessories
        if (s.accessory == Accessory::collar || s.accessory == Accessory::bow) {
            V3 n = V3::Mix(pose.chest, pose.head, 0.42f), f = (pose.head - pose.chest).Unit(),
               fw = (V3(f.z, 0, -f.x) + V3(0.001f, 0, 0)).Unit();
            float r = 12.6f * max(s.chub, hs);
            auto prev = n + fw * (r * 0.9f);
            for (int i = 1; i <= 10; i++) {
                float a = i / 10.f * 2 * PI;
                auto q = n + (fw * (cos(a) * 0.9f) + V3(0, 1, 0) * sin(a)) * r;
                Add(prev, 2.6f, q, 2.6f, Part::acc, 0);
                prev = q;
            }
            auto c = n + fw * (r + 2.5f) - f;
            if (s.accessory == Accessory::collar)
                Add(c - f * 2.5f, 4, c - f * 3, 4, Part::white, 0);
            else {
                for (float y : {1.f, -1.f})
                    Add(c + V3(0, y, 0), 1.6f, c + V3(0, y * 8.5f, 0) + f * 0.5f, 5, Part::acc, 0);
                Add(c + fw * 2, 2.6f, c + fw * 2, 2.5f, Part::white, 0);
            }
        } else if (s.accessory == Accessory::santa) {
            float tilt = sin(time * 2) * 2;
            auto prev = H(1, 12.5f, 14.5f);
            for (int i = 1; i <= 10; i++) {
                float a = i / 10.f * 2 * PI;
                auto q = H(1 + 10 * -sin(a), 12.5f * cos(a), 14.5f);
                Add(prev, 3.6f, q, 3.6f, Part::white, 0);
                prev = q;
            }
            Add(H(0, 0, 17), 11.5f, H(-5, 4, 33), 5.5f, Part::acc, 0);
            Add(H(-5, 4, 33), 5.5f, H(-12, 14 + tilt, 34), 2.6f, Part::acc, 1);
            Add(H(-13, 18 + tilt, 30), 4.8f, H(-13, 18 + tilt, 30.1f), 4.8f, Part::white, 0);
        }

        // Face frame, colours and switches for the shader
        auto hc = Proj(World(H(1.2f, 0, 0)));
        auto fur = Style::Vec(s.fur);
        float lum = fur.x * 0.3f + fur.y * 0.59f + fur.z * 0.11f;
        auto Line = [&](float x) { return lum < 0.25f ? x + (1 - x) * 0.26f : x * 0.72f; };
        o.u.headC = V4(hc, R);
        o.u.headF = V4(ViewDir(F), 0);
        o.u.headL = V4(ViewDir(L), 0);
        o.u.headU = V4(ViewDir(U), 0);
        o.u.fur = fur;
        o.u.fur2 = Style::Vec(s.fur2);
        o.u.eye = Style::Vec(s.eye);
        o.u.pupil = Style::Vec(s.pupil);
        o.u.outline = Style::Vec(s.outline);
        o.u.inner = Style::Vec(s.inner);
        o.u.acc = Style::Vec(s.accessoryColor);
        o.u.line = V4(Line(fur.x), Line(fur.y), Line(fur.z), 1);
        o.u.p1 = V4((int)s.pattern, 3.4f * s.outlineWidth, (int)eyes, pose.eyeOpen);
        o.u.p2 = V4(pose.mouth, spinner, s.nose ? 1 : 0, s.eyeSize);
        o.u.p3 = V4(0.17f * shadow, s.pupilSize, (int)s.animal, 0);
        o.u.view.z = static_cast<float>(o.prims.size());
        o.u.view.w = time;
        o.head = V2(hc.x, hc.y);
        o.earTop = V2(hc.x, max(Flat(H(-4, 13, 38)).y, Flat(H(-4, -13, 38)).y));
        o.paw = Flat(V3::Mix(pose.fl, pose.fr, clamp01((pose.fr.x - pose.fl.x) / 12 + 0.5f)) + V3(5, 0, -4));
        o.bones.push_back(std::move(tail));
        o.bones.push_back({Flat(pose.hip), Flat(V3::Mix(pose.hip, pose.chest, 0.5f)), Flat(pose.chest),
                           Flat(neckEnd), Flat(pose.head)});
        o.bones.push_back({Flat(pose.head), Flat(H(-2, 9, 14)), Flat(H(-4, 13, 36))});
        o.bones.push_back({Flat(pose.head), Flat(H(-2, -9, 14)), Flat(H(-4, -13, 36))});
        return std::move(o);
    }
};

} // namespace pet
