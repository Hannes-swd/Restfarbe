#pragma once
#include "core/Basis.h"

// Das ganze Spiel besteht aus diesen Strichen: eine Kurve (a, b, c) mit Breite,
// Druck und Farbe. Der Shader macht daraus einen Oelkreidestrich auf rauem Papier.
enum class Kind : uint8_t {
    Fill = 0,   // Flaeche: verschwindet, wenn der Ort nur Skizze ist
    Line = 1,   // Umriss: immer da
    Glow = 2,   // leuchtet selbst (Fenster, Feuer)
    Sky  = 3,   // Himmel und Ferne, ohne Lampenlicht
    Text = 4,   // Schrift: runde Enden, gut lesbar
    Ui   = 5    // Kreide auf der Oberflaeche, ohne Licht
};

struct Stroke {
    vec3 a; float width;
    vec3 b; float seed;
    vec3 c; float press;
    vec3 n; uint32_t rgba;
    uint8_t bone = 0, zone = 0, kind = 0, flags = 0;
};
static_assert(sizeof(Stroke) == 68);

struct SolidVertex {
    vec3 p; vec3 n; uint32_t rgba;
    uint8_t bone = 0, zone = 0, kind = 0, flags = 0;
};
static_assert(sizeof(SolidVertex) == 32);

// Ein Pigment ist nie nur eine Farbe: beim Malen mischt man Nachbartoene hinein
struct Pigment {
    vec3 main{ 0.5f }; vec3 second{ 0.5f }; float mix = 0.25f; float vary = 0.10f;
    Pigment() = default;
    Pigment(uint32_t m, uint32_t s, float mx = 0.28f, float v = 0.10f) : main(hex(m)), second(hex(s)), mix(mx), vary(v) {}
    explicit Pigment(uint32_t m) : main(hex(m)), second(hex(m)), mix(0), vary(0.08f) {}
    vec3 pick(Rng& r) const {
        vec3 c = r.chance(mix) ? second : main;
        float k = 1.f + r.sym(vary);
        return glm::clamp(c * k + r.v3(vary * 0.12f), vec3(0), vec3(1));
    }
};

struct Geo {
    std::vector<Stroke> strokes;
    std::vector<SolidVertex> solids;
    void clear() { strokes.clear(); solids.clear(); }
    void append(const Geo& o) {
        strokes.insert(strokes.end(), o.strokes.begin(), o.strokes.end());
        solids.insert(solids.end(), o.solids.begin(), o.solids.end());
    }
};

inline Stroke makeStroke(vec3 a, vec3 b, vec3 c, float w, vec3 n, vec3 col, float press, float seed, Kind k, int zone = 0, int bone = 0, float glow = 0.f) {
    Stroke s; s.a = a; s.b = b; s.c = c; s.width = w; s.n = n; s.press = press; s.seed = seed;
    s.rgba = packRgba(col, glow); s.kind = uint8_t(k); s.zone = uint8_t(zone); s.bone = uint8_t(bone); s.flags = 0;
    return s;
}
