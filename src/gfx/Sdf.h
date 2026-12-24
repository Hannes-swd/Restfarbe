#pragma once
#include "gfx/Stroke.h"
#include <functional>

// Mini-Modellierer: Formen aus weichen Grundkoerpern (wie Ton zusammendruecken).
// Daraus wird ein Netz gebaut und dessen Oberflaeche mit Kreidestrichen bedeckt.
struct Prim {
    enum Type { Ellipsoid, Cone, Box, Torus } type = Ellipsoid;
    vec3 a{ 0 }, b{ 0 };
    float r1 = 0.1f, r2 = 0.1f;
    mat3 inv{ 1 };           // Weltpunkt -> lokaler Punkt
    float blend = 0.02f;
    int mat = 0;
    bool cut = false;
};

struct Sdf {
    std::vector<Prim> prims;
    Sdf& ball(vec3 c, vec3 radii, int mat, float blend = 0.02f, vec3 rotDeg = vec3(0));
    Sdf& cone(vec3 a, vec3 b, float r1, float r2, int mat, float blend = 0.02f);
    Sdf& box(vec3 c, vec3 half, float round, int mat, float blend = 0.01f, vec3 rotDeg = vec3(0));
    Sdf& torus(vec3 c, float R, float r, int mat, float blend = 0.01f, vec3 rotDeg = vec3(0));
    Sdf& cut();              // das letzte Teil wird abgezogen statt dazugeklebt
    float eval(vec3 p, int* mat = nullptr) const;
    vec3 normal(vec3 p) const;
    void bounds(vec3& lo, vec3& hi) const;
    bool ray(vec3 o, vec3 d, float maxT, vec3& hit) const;
};

struct ScatterStyle {
    float density = 900.f;    // Striche pro Quadratmeter
    float len = 0.09f, width = 0.022f;
    float press = 0.85f;
    float curl = 0.15f;       // wie stark die Hand abweicht
    float underpaint = 1.f;
    std::function<vec3(vec3 p, vec3 n)> dir;   // Strichrichtung; leer = an der Form herab
};

void buildSdf(const Sdf& s, const std::vector<Pigment>& mats, float cell, const ScatterStyle& st, int bone, int zone, uint32_t seed, Geo& out, const mat4& place = mat4(1));
