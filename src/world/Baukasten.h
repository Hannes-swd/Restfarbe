#pragma once
// Baukasten fuer das Viertel: Waende, Kisten, Rohre, Kabel, Fenster. Alles endet als Kreidestrich.
#include "gfx/Stroke.h"
#include "gfx/Sdf.h"
#include <functional>

// Ebene im Raum: x laeuft nach u, y nach v, die Kreide liegt auf der Seite von n
struct Flaeche {
    vec3 o{ 0 }, u{ 1, 0, 0 }, v{ 0, 1, 0 }, n{ 0, 0, 1 };
    vec3 p(float x, float y, float z = 0.f) const { return o + u * x + v * y + n * z; }
    static Flaeche front(float z) { Flaeche f; f.o = vec3(0, 0, z); return f; }
    static Flaeche boden(float y = 0.f) { Flaeche f; f.o = vec3(0, y, 0); f.u = vec3(1, 0, 0); f.v = vec3(0, 0, -1); f.n = vec3(0, 1, 0); return f; }   // y der Flaeche = -z der Welt
};

struct Loch {
    float x0 = 0, y0 = 0, x1 = 1, y1 = 1; int bogen = 0;   // 0 gerade, 1 Halbkreis, 2 flacher Bogen
    float mitte() const { return (x0 + x1) * 0.5f; }
    float halb() const { return (x1 - x0) * 0.5f; }
    float oben(float x) const;
    bool spanne(float y, float& a, float& b) const;         // waagrechter Schnitt durch die Oeffnung
    bool drin(float x, float y, float rand = 0.f) const;
};
using Loecher = std::vector<Loch>;

struct ZiegelStil {
    float lang = 0.30f, hoch = 0.105f, dick = 0.088f;
    float press = 0.88f;
    float fehlt = 0.03f;      // einzelne Luecken
    float luecken = 0.24f;    // ganze Stellen, an denen nur Papier bleibt (0..1)
    float blass = 0.10f;
    float russ = 0.35f;       // unten dunkler
    std::function<vec3(float x, float y, vec3 c)> ton;
};
struct Hatch {
    float dichte = 40.f;      // Striche pro Quadratmeter
    float lang = 0.35f, dick = 0.07f, winkel = 60.f, streu = 10.f, press = 0.8f, krumm = 0.05f;
    Kind art = Kind::Fill;
};

struct Bau {
    Geo* g; Rng r; int zone;
    Bau(Geo& geo, int zone_, uint32_t seed) : g(&geo), r(seed), zone(zone_) {}

    // --- einzelne Striche
    void strich(vec3 a, vec3 c, float w, vec3 n, vec3 col, float press, Kind k = Kind::Fill, float krumm = 0.03f, float glow = 0.f);
    void bogen(vec3 a, vec3 b, vec3 c, float w, vec3 n, vec3 col, float press, Kind k = Kind::Line, float glow = 0.f);
    void linie(vec3 a, vec3 c, float w, vec3 col, float press = 0.82f, vec3 n = vec3(0, 0, 1));             // Umriss, von Hand gezogen
    void zug(const std::vector<vec3>& p, float w, vec3 col, float press = 0.82f, vec3 n = vec3(0, 0, 1), bool zu = false);
    void ring(vec3 m, vec3 u, vec3 v, float radius, float w, vec3 col, float press = 0.82f, float a0 = 0.f, float a1 = 360.f, int teile = 0, Kind k = Kind::Line, float glow = 0.f);
    void kabel(vec3 a, vec3 b, float durchhang, float w, vec3 col, float press = 0.75f);

    // --- dunkler Koerper darunter
    void dreieck(vec3 a, vec3 b, vec3 c, vec3 n, vec3 col, float deck = 0.f);
    void viereck(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, float deck = 0.f);
    void platte(const Flaeche& f, float x0, float y0, float x1, float y1, vec3 col, float deck = 0.f);
    void koerper(const Flaeche& f, float x0, float y0, float x1, float y1, const Loecher& l, vec3 col);

    // --- Oberflaechen
    void ziegel(const Flaeche& f, float x0, float y0, float x1, float y1, const Loecher& l, const Pigment& p, const ZiegelStil& s = {});
    void schraffur(const Flaeche& f, float x0, float y0, float x1, float y1, const Pigment& p, const Hatch& h, const Loecher& l = {});
    void wand(const Flaeche& f, float x0, float y0, float x1, float y1, const Loecher& l, const Pigment& p, const ZiegelStil& s = {});   // Koerper + Ziegel
    void leibung(const Flaeche& f, const Loch& l, float tiefe, const Pigment& p, float dick = 0.09f);
    void sturz(const Flaeche& f, const Loch& l, float hoehe, const Pigment& p, float dick = 0.085f);       // stehende Ziegel ueber einer Oeffnung

    // --- Koerper
    void kiste(vec3 mitte, vec3 halb, float yawGrad, const Pigment& p, const Hatch& h, vec3 kante, float kantenbreite = 0.03f, float kippGrad = 0.f);
    void rolle(vec3 a, vec3 b, float r0, float r1, const Pigment& p, float dichte, float dick, vec3 kante, bool quer = false, bool deckel = true);   // Zylinder
    void rohr(const std::vector<vec3>& p, float radius, const Pigment& pig, vec3 licht, bool flansch = true);
    void brett(vec3 a, vec3 b, float breite, vec3 n, const Pigment& p, vec3 kante);
    void knaeuel(vec3 m, vec3 radien, const Pigment& p, int anzahl, float lang, float dick, float press = 0.8f);   // Busch, Lumpen, Schrottnest

    // Sdf mit einem Strichstil, der hier ueberall passt
    void form(const Sdf& s, const std::vector<Pigment>& m, float zelle, float dichte, float lang, float dick, const mat4& platz = mat4(1), std::function<vec3(vec3, vec3)> dir = {});
};

inline vec3 misch(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline mat4 stelle(vec3 p, float yawGrad = 0.f, float s = 1.f) { return glm::scale(glm::rotate(glm::translate(mat4(1), p), glm::radians(yawGrad), vec3(0, 1, 0)), vec3(s)); }
