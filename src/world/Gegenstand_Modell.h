#pragma once
// Privat: Werkzeug fuer die kleinen Gegenstaende. Jedes Modell wird etwa 2 Einheiten gross gebaut (-1..1) und erst beim Zeichnen auf Metermass gebracht.
#include "world/Baukasten.h"
#include "world/Gegenstand.h"
#include "gfx/Schrift.h"

constexpr uint8_t SCHMALSEITE = 2;      // Strich auf der Kante einer duennen Platte: bei kleinen Dingen in der Welt weglassen
using Umriss = std::vector<vec2>;
using Weg = std::vector<vec3>;
using Ton = std::function<vec3(float u, float v, vec3 c)>;            // Farbe je Stelle

struct Modell {
    Geo g; Bau b; Rng& r;
    mat4 T{ 1 }; std::function<vec3(vec3)> verzug;                    // erst verbeulen, dann stellen
    float W = 0.055f, L = 0.30f, druck = 1.0f;                        // Strichbreite, Strichlaenge, Druck
    vec3 farbe{ 1 };
    mat4 schau{ 1 }; float hoch = 14.f;                               // Haltung und Blickhoehe fuer das grosse Bild
    bool duenn = false;                                               // Blatt oder Platte: nicht hineinruecken
    std::vector<TeilMarke> marken; void teil(const char* name, bool glanz = false) { marken.push_back({ name, glanz, g.strokes.size(), g.solids.size() }); }      // Namen nur bei Sachen, die man bemalen kann
    explicit Modell(uint32_t seed) : b(g, 0, seed), r(b.r) {}

    vec3 t(vec3 p) const { return vec3(T * vec4(verzug ? verzug(p) : p, 1.f)); }
    vec3 tn(vec3 n) const { return glm::normalize(mat3(T) * n); }
    template<class F> void mit(const mat4& m, F f) { mat4 alt = T; T = T * m; f(); T = alt; }
    template<class F> void fein(float w, float l, F f) { float a = W, c = L; W = w; L = l; f(); W = a; L = c; }

    // Haut ueber P(u,v), Normale zeigt nach dP/du x dP/dv. laengsV: Striche laufen nach v. rund: u ist geschlossen
    void haut(const std::function<vec3(float, float)>& P, int nu, int nv, const Pigment& p, bool laengsV = false, bool rund = false, const Ton& ton = {});
    void dreh(const Umriss& profil, const Pigment& p, bool laengs = false, const Ton& ton = {});      // Drehkoerper um y; Profil (Radius, Hoehe) von unten aussen nach oben, innen wieder herunter
    void rohr(const Weg& w, float r0, float r1, const Pigment& p, bool zu = false, bool glatt = true, const Ton& ton = {});
    void kugel(vec3 m, vec3 radien, const Pigment& p, const Ton& ton = {});
    void quader(vec3 m, vec3 halb, const Pigment& p, vec3 kante = vec3(0), float kb = 0.03f, bool laengsY = false);
    void platte(const Umriss& rand, float z0, float z1, const Pigment& p, float winkel = 20.f, const std::vector<Umriss>& loecher = {}, const Ton& ton = {});
    void viereck(vec3 a, vec3 bb, vec3 c, vec3 d, const Pigment& p, bool laengsV = false, const Ton& ton = {});     // gegen den Uhrzeiger, von vorn gesehen
    void linie(const Weg& w, float dick, vec3 col, bool zu = false, bool glatt = true, vec3 n = vec3(0, 0, 1), float press = 1.f, Kind k = Kind::Line, float glow = 0.f);
    void linie2(const Umriss& w, float z, float dick, vec3 col, bool zu = false, bool glatt = false);                // auf einer Vorderseite
    void punkt(vec3 m, float radius, vec3 col, vec3 n = vec3(0, 0, 1), Kind k = Kind::Line, float glow = 0.f);        // kleiner runder Fleck
    void text(const std::string& s, vec3 mitte, float size, vec3 col, float dicke = 0.f, vec3 rechts = vec3(1, 0, 0), vec3 oben = vec3(0, 1, 0));
    void dampf(vec3 p, float h, float staerke = 0.9f);
};
Umriss kreis(vec2 m, float rx, float ry, int n = 28, float a0 = 0.f, float a1 = 360.f);
Umriss eck(float x0, float y0, float x1, float y1, float rund = 0.f);
inline Weg raum(const Umriss& u, float z) { Weg w; for (vec2 p : u) w.push_back(vec3(p, z)); return w; }
inline Pigment pig(vec3 a, vec3 c, float mix = 0.3f, float vary = 0.08f) { Pigment p; p.main = a; p.second = c; p.mix = mix; p.vary = vary; return p; }
inline mat4 versetzt(vec3 p) { return glm::translate(mat4(1), p); }
inline mat4 gedreht(float x, float y, float z) { return glm::rotate(mat4(1), glm::radians(y), vec3(0, 1, 0)) * glm::rotate(mat4(1), glm::radians(x), vec3(1, 0, 0)) * glm::rotate(mat4(1), glm::radians(z), vec3(0, 0, 1)); }

struct DingPlan { DingInfo info; void (*bau)(Modell&); bool steht; bool gefaerbt; };      // steht: Ursprung am Boden, sonst in der Mitte
const std::vector<DingPlan>& dingPlaene();
namespace ding {
    void brief(Modell&); void suppe(Modell&); void foto(Modell&); void brille(Modell&); void klinke(Modell&); void schraube(Modell&); void horn(Modell&); void schluessel(Modell&); void uhr(Modell&); void quittung(Modell&); void spraydose(Modell&);
    void mietvertrag(Modell&); void kanne(Modell&); void kopfhoerer(Modell&); void fahrrad(Modell&); void kronkorken(Modell&); void nagel(Modell&); void visitenkarte(Modell&); void plakat(Modell&); void muetze(Modell&); void jacke(Modell&); void mantel(Modell&);
    void hut(Modell&); void lichterkette(Modell&); void schild(Modell&); void palette(Modell&); void kamera(Modell&); void kreide(Modell&); void mischkreide(Modell&); void papier(Modell&); void pinsel(Modell&); void radierer(Modell&); void geld(Modell&); void lampe(Modell&);
    void staffelei(Modell&); void regal(Modell&); void ofen(Modell&); void sofa(Modell&); void bauplan(Modell&); void kassette(Modell&); void teller(Modell&); void wagenrad(Modell&); void wasserhahn(Modell&); void hundeleine(Modell&); void schere(Modell&); void marker(Modell&);
}
