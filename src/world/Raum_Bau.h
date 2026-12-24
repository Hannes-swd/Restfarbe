#pragma once
// Privat: was die Innenraeume gemeinsam haben. Szene sammelt Striche und Lampen, hier kommt dazu, was sich in Raeumen bewegt.
#include "world/Raum.h"
#include "world/Szene.h"

struct Ausblick { Loch l; float z = -3.f; int art = 0; float klar = 1.f; };   // Fenster: art 0 Strasse, 1 nur Himmel, 2 Schrottplatz, 3 Farbwerk, 4 Kanal. klar 0..1 = wie sauber
struct Uhr { vec3 m; float r; float fest = -1; };                             // fest >= 0: steht auf dieser Stunde
struct Funken { vec3 m; };
struct Feuer { vec3 m; float gr; bool nurTonne = false; };                    // nurTonne: brennt nur bei RaumZustand.feuer
struct Tropfen { vec3 oben; float unten; };
struct RaumSzene : Szene {
    std::vector<Ausblick> blicke; std::vector<Uhr> uhren; std::vector<Funken> funken; std::vector<Feuer> feuer; std::vector<Tropfen> tropfen;
};
// Ein Teil eines Raums, das nur bei bestimmten Zustaenden da ist (Atelier-Ausbau, Halle)
struct Stueck { RaumSzene s; GpuGeo g; std::function<bool(const RaumZustand&)> da; };
struct RaumDaten { std::vector<Stueck> teile[int(Raum::ANZAHL)]; std::vector<Stroke> strich; std::vector<SolidVertex> koerper; };

namespace raum {
constexpr float ZH = -3.f, ZV = 1.5f, WAND = 0.3f;        // Rueckwand, Schnittkante vorn, Abstand der Seitenwaende vom begehbaren Bereich

struct Platz { float x, y, b, h; };                       // Bildplatz, x ab x0 des Raums
const std::vector<Platz>& plaetze(Raum r);
void naegel(Bau& b, Raum r);                              // ein Nagel je Bildplatz, verschwindet hinter dem Bild

// --- Flaechen, die wirklich zu sind
Hatch strichel(float lang, float dick, float winkel, float deckung = 1.7f, float press = 0.95f, float streu = 5.f);
void feld(Bau& b, const Flaeche& f, float x0, float y0, float x1, float y1, const Pigment& p, float lang, float dick, float winkel, const Loecher& l = {}, float deckung = 1.8f, bool koerper = true);
void karo(Bau& b, float x0, float x1, float gr, const Pigment& a, const Pigment& c);
void dielen(Bau& b, float x0, float x1, float breite, const Pigment& p, vec3 fuge);
void schale(Bau& b, const RaumInfo& i, float H, const Loecher& l, const Pigment& rueck, const Pigment& seite, const Pigment& decke, const Pigment& boden, const Pigment& schnitt);
inline Flaeche linkeWand(float x) { Flaeche f; f.o = { x, 0, 0 }; f.u = { 0, 0, -1 }; f.n = { 1, 0, 0 }; return f; }        // y nach oben, x der Flaeche = -z
inline Flaeche rechteWand(float x) { Flaeche f; f.o = { x, 0, 0 }; f.u = { 0, 0, 1 }; f.n = { -1, 0, 0 }; return f; }       // x der Flaeche = z

// --- Einrichtung
void tuer(Bau& b, float x, float hoehe, const Pigment& p, vec3 kante, bool glas = false);
void fensterrahmen(RaumSzene& s, Bau& b, const Loch& l, int nx, int ny, const Pigment& p, int art, float klar = 1.f);
void kasten(Bau& b, vec3 m, vec3 h, const Pigment& p, float winkel = 0.f, float yaw = 0.f, vec3 kante = vec3(-1));
void dose(Bau& b, vec3 p, float r, float h, const Pigment& pig, float r1 = -1.f);
void flasche(Bau& b, vec3 p, float h, const Pigment& pig);
void tasse(Bau& b, vec3 p, const Pigment& pig);
void buecher(Bau& b, float x0, float x1, float y, float z, float h, const std::vector<uint32_t>& farben, float dick = 0.05f);
void tisch(Bau& b, vec3 m, vec3 h, const Pigment& p, float platte = 0.03f);          // h = halbe Breite, Hoehe, halbe Tiefe
void stuhl(Bau& b, vec3 m, float yaw, const Pigment& p);
void rahmen(Bau& b, float x, float y, float w, float h, const Pigment& holz, vec3 grund, float z = ZH);     // leerer Bilderrahmen, Mitte
void schein(RaumSzene& s, Rng& r, vec3 m, float R, vec3 hell, vec3 rand);      // kurzer Strahlenfaecher unter einer Lampe
void haengelampe(RaumSzene& s, Bau& b, vec3 p, float decke, float R, const Pigment& schirm, vec3 licht, float weite, float hof = 0.7f, float flackern = 0.f);
void klinke(Bau& b, vec3 m, float gr, const Pigment& p, int art);
void sofa(Bau& b, vec3 m, float halb, const Pigment& p, const Pigment& kissen);
void fahrrad(Bau& b, vec3 m, vec3 farbe, float gr);
void teppich(Bau& b, float x0, float x1, float z0, float z1, const std::vector<uint32_t>& farben);
void lichterkette(RaumSzene& s, Bau& b, vec3 a, vec3 c, float hang, int n);

void kueche(RaumSzene& s, const RaumInfo& i); void waschraum(RaumSzene& s, const RaumInfo& i); void werkstatt(RaumSzene& s, const RaumInfo& i); void pforte(RaumSzene& s, const RaumInfo& i);
void halle(RaumSzene& s, const RaumInfo& i); void halleKaputt(RaumSzene& s, const RaumInfo& i); void halleSauber(RaumSzene& s, const RaumInfo& i); void halleAusstellung(RaumSzene& s, const RaumInfo& i);
void stadt(RaumSzene& s, const RaumInfo& i); void stadtBahn(RaumSzene& s, const RaumInfo& i); void toepferscheibe(RaumSzene& s, const RaumInfo& i);      // Raum_Stadt.cpp
void kaufhaus(RaumSzene& s, const RaumInfo& i); void kaufhausAlt(RaumSzene& s, const RaumInfo& i); void kaufhausNeu(RaumSzene& s, const RaumInfo& i); void kopierladen(RaumSzene& s, const RaumInfo& i);      // Raum_Stadtinnen.cpp
void hof(RaumSzene& s, const RaumInfo& i); void halle9(RaumSzene& s, const RaumInfo& i);
void laden(RaumSzene& s, const RaumInfo& i); void kleid(Bau& b, vec3 haken, int nr, float gr = 1.f); void hut(Bau& b, vec3 m, int nr);      // Raum_Laden.cpp
float gewoelbe(float x);                                  // Hoehe des Ziegelgewoelbes im Atelier, x ab x0
void atelier(RaumSzene& s, const RaumInfo& i); void atelierTeil(RaumSzene& s, const RaumInfo& i, int bit, bool gekauft);
void bewege(const RaumSzene& s, const RaumInfo& i, const RaumZustand& w, const Stimmung& st, std::vector<Stroke>& out, std::vector<SolidVertex>& v);
}
