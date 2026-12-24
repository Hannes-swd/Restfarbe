#pragma once
// Grundlagen: Mathe, Zufall, Rauschen, Farben
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using glm::ivec2; using glm::mat3; using glm::mat4;
using glm::vec2; using glm::vec3; using glm::vec4;

constexpr float PI = 3.14159265f;

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth01(float a, float b, float x) { float t = clamp01((x - a) / (b - a)); return t * t * (3.f - 2.f * t); }
inline float approach(float cur, float target, float rate, float dt) { return target + (cur - target) * std::exp(-rate * dt); }
inline float moveTo(float cur, float target, float step) { return cur < target ? std::min(cur + step, target) : std::max(cur - step, target); }

inline uint32_t hashU(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline float hashF(uint32_t x) { return float(hashU(x) & 0xffffffu) / float(0x1000000); }

struct Rng {
    uint32_t s = 1;
    explicit Rng(uint32_t seed = 1) : s(hashU(seed + 0x9e3779b9u) | 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return float(next() & 0xffffffu) / float(0x1000000); }
    float range(float a, float b) { return a + (b - a) * f(); }
    float sym(float a) { return range(-a, a); }
    int i(int n) { return n <= 0 ? 0 : int(next() % uint32_t(n)); }
    bool chance(float p) { return f() < p; }
    vec3 v3(float a) { return { sym(a), sym(a), sym(a) }; }
};

inline float noise1(float x, uint32_t seed = 0) {
    float fl = std::floor(x), t = x - fl; int i = int(fl);
    float a = hashF(uint32_t(i) * 7919u + seed), b = hashF(uint32_t(i + 1) * 7919u + seed);
    t = t * t * (3.f - 2.f * t);
    return a + (b - a) * t;
}
inline float noise2(float x, float y, uint32_t seed = 0) {
    float fx = std::floor(x), fy = std::floor(y), tx = x - fx, ty = y - fy; int ix = int(fx), iy = int(fy);
    auto h = [&](int a, int b) { return hashF(uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u ^ seed * 83492791u); };
    tx = tx * tx * (3.f - 2.f * tx); ty = ty * ty * (3.f - 2.f * ty);
    return lerp(lerp(h(ix, iy), h(ix + 1, iy), tx), lerp(h(ix, iy + 1), h(ix + 1, iy + 1), tx), ty);
}

// Farben: 0xRRGGBB, damit man Pigmente im Code leicht liest
inline vec3 hex(uint32_t c) { return { float((c >> 16) & 255) / 255.f, float((c >> 8) & 255) / 255.f, float(c & 255) / 255.f }; }
inline float luma(vec3 c) { return c.r * 0.30f + c.g * 0.55f + c.b * 0.15f; }
inline uint32_t packRgba(vec3 c, float a = 0.f) {
    auto q = [](float v) { return uint32_t(clamp01(v) * 255.f + 0.5f); };
    return q(c.r) | (q(c.g) << 8) | (q(c.b) << 16) | (q(a) << 24);
}

// Pfade: Daten neben der exe, sonst aus dem Quellordner. Spielstand in %USERPROFILE%/Restfarbe
std::string dataPath(const std::string& rel);
std::string savePath(const std::string& rel);
std::string readText(const std::string& path);
void logLine(const std::string& s);
