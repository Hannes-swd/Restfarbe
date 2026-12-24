#pragma once
// Privat: was beim Bauen der Strasse gesammelt wird und was Viertel sich merkt.
#include "world/Baukasten.h"
#include "world/Viertel.h"

// Schrift erst benutzen, wenn die Umsetzung da ist
#if __has_include("gfx/Schrift.cpp")
#define RF_SCHRIFT 1
#include "gfx/Schrift.h"
#else
#define RF_SCHRIFT 0
#endif

// Etwas, das zu bestimmten Stunden leuchtet: Lampe + gezeichneter Schein + Spiegelung auf dem nassen Boden
struct Leuchte {
    vec3 pos{ 0 }; float radius = 6; vec3 col{ 1 };
    float an = 17.6f, aus = 7.5f;       // Stunden, laeuft ueber Mitternacht
    float flackern = 0;                 // 0 ruhig, 0.3 Feuer, >1 kaputte Lampe
    float blinken = 0;                  // Takt in Sekunden, 0 = nicht
    uint32_t seed = 0; int first = 0, count = 0;
    float zug = 1.f;                    // Wichtigkeit bei der Lampenauswahl
    float staerke(float h, float zeit) const;
};
struct Bullauge { vec3 m; float r; uint32_t seed; };
struct Pfuetze { float x, z, rx, rz; };
struct Waesche { vec3 a, b; float hang; uint32_t seed; int zone; };       // Leine mit Stuecken daran
struct Kamin { vec3 p; float r; float kraft; };                            // Rauch oben
struct Dampf { vec3 p; vec3 richtung; float kraft; };

struct Szene {
    Geo geo;
    std::vector<Stroke> schein;
    std::vector<Leuchte> leuchten;
    std::vector<Bullauge> bullaugen; std::vector<Pfuetze> pfuetzen; std::vector<Waesche> waesche; std::vector<Kamin> kamine; std::vector<Dampf> dampf;

    // neue Leuchte anfangen; alle folgenden glow()/hof()/spiegel() gehoeren dazu
    Leuchte& leuchte(vec3 pos, float radius, vec3 col, float an = 17.6f, float aus = 7.5f, float flackern = 0.f);
    void glow(Rng& r, vec3 a, vec3 c, float w, vec3 col, float press, float krumm = 0.03f, float alpha = 1.f, vec3 n = vec3(0, 0, 1), bool spiegel = false);
    void hof(Rng& r, vec3 m, float R, vec3 kern, vec3 rand, int n, float press = 0.8f, float unten = 1.f);      // Ringe aus Boegen um die Lampe
    void strahlen(Rng& r, vec3 m, float R, vec3 kern, vec3 rand, int n, float press = 0.8f);
    void spiegel(Rng& r, vec3 fuss, float breite, float z1, vec3 col, int n, float press = 0.6f);               // Striche auf dem nassen Pflaster
};

// Farben, die im Viertel immer wieder vorkommen
namespace farbe {
    const Pigment Bruecke(0xB4594A, 0x6C4668, 0.30f, 0.14f), BrueckeInnen(0xA45848, 0x5A4268, 0.34f, 0.14f), Werkrot(0xD0503C, 0x8C3450, 0.28f, 0.13f), Violett(0x8E62A8, 0x5C5490, 0.32f, 0.13f),
        Halle9(0x5E8C74, 0x3F6A74, 0.32f, 0.13f), Stein(0xA9A2A6, 0x7C86A4, 0.35f, 0.12f), SteinDunkel(0x77707E, 0x565E80, 0.35f, 0.12f), Eisen(0x5D6478, 0x8A5A48, 0.22f, 0.14f),
        Rost(0xB8643A, 0x7A4440, 0.35f, 0.16f), Holz(0xA67B52, 0x74556A, 0.28f, 0.14f), HolzAlt(0x8A7668, 0x5E5A74, 0.32f, 0.14f), Pflaster(0x77789A, 0x9A7C84, 0.24f, 0.18f), Gehweg(0x8D8A9C, 0x6C7698, 0.35f, 0.12f),
        Gelb(0xE2B83C, 0xC07A34, 0.28f, 0.12f), Blau(0x3F64B8, 0x4E4A9E, 0.30f, 0.14f), Pappe(0xB08A5E, 0x86695E, 0.25f, 0.10f);
    const vec3 Strich = hex(0xC9BFC4), StrichKalt = hex(0x9FAAC8), StrichWarm = hex(0xD8B08A), Dunkel = hex(0x2A2436), Lampe = hex(0xFFD58A), LampeRand = hex(0xE0762E), Feuer = hex(0xFFB347);
}

// Abschnitte der Strasse
void bauePlanschild(Szene& s, float x, uint32_t seed); void baueStrasse(Szene& s); void baueBahnbogen(Szene& s); void baueMietshaus(Szene& s); void baueWaescherei(Szene& s);
void baueWerktor(Szene& s); void baueSchrott(Szene& s); void baueKanal(Szene& s); void baueAusfahrt(Szene& s); void baueFerne(Szene& s);
void baueWagen(Geo& g, int stufe); void bauePlane(Geo& g); void baueDecke(Geo& g);

// Wiederkehrende Dinge
void laterne(Szene& s, Bau& b, float x, float z, float hoehe, float arm, bool kaputt = false, vec3 col = vec3(1.55f, 1.02f, 0.55f));
struct FensterStil { float an = 0, aus = 0; vec3 licht = vec3(1.25f, 0.85f, 0.45f); int vorhang = 1; bool kreuz = true, scherben = false; float tief = 0.20f; float lampe = 3.6f; Pigment rahmen = Pigment(0xB9AFA6, 0x8088A0); };
void fenster(Szene& s, Bau& b, const Flaeche& f, const Loch& l, const FensterStil& st);
void tonne(Bau& b, vec3 p, float r, float h, const Pigment& pig);      // Fass
void muelltonne(Bau& b, vec3 p, float yaw, const Pigment& pig);
void reifen(Bau& b, vec3 m, float R, float dick, vec3 achse);
void schrift3d(Bau& b, const std::string& t, vec3 pos, float size, vec3 col, float dicke, float druck = 0.9f, Kind k = Kind::Line, vec3 rechts = vec3(1, 0, 0), vec3 oben = vec3(0, 1, 0));   // pos = Mitte der Grundlinie
void zettel(Bau& b, const Flaeche& f, float x, float y, float w, float h, const Pigment& p, int art);   // Plakat oder Blatt
float gleisZ(float x); float gleisY(float x);                          // Bahnstrecke: vorn ueber den Boegen, dann hinten vorbei

// Tageszeit
struct Stimmung {
    vec3 zenit, mitte, rand, gluehen;      // Himmel von oben nach unten, gluehen = Rand rechts bei der Ausfahrt
    vec3 ambOben, ambUnten, sonne, sonnenRichtung, nebel; float dichte, druck, sterne;
};
Stimmung stimmung(float stunde, float regen);
void maleHimmel(float camX, const WeltZustand& w, const Stimmung& st, std::vector<Stroke>& s, std::vector<SolidVertex>& v);

struct Teil { GpuGeo g; float zHinten = 0; };
struct WeltDaten {
    std::vector<Teil> teile; GpuGeo wagen[3], plane, decke;
    std::vector<Stroke> schein; std::vector<Leuchte> leuchten;
    std::vector<Bullauge> bullaugen; std::vector<Pfuetze> pfuetzen; std::vector<Waesche> waesche; std::vector<Kamin> kamine; std::vector<Dampf> dampf;
    std::vector<Stroke> strich; std::vector<SolidVertex> koerper;     // Puffer pro Bild
    float blick = 0.60f;                                              // halbe Bildbreite pro Meter Abstand
    int striche = 0, dreiecke = 0;
};
// Fabrikteile, vorn und in der Ferne benutzt
void shedhalle(Szene& s, Bau& b, float x0, float x1, float z, float wand, int zaehne, float zahn, const Pigment& p, bool rechts, float licht = 0.f);   // Saegezahndach
void schornstein(Szene& s, Bau& b, float x, float z, float h, float r0, float r1, const Pigment& p, float rauch);
void werkfenster(Szene& s, Bau& b, const Flaeche& f, const Loch& l, int nx, int ny, float licht, vec3 col);    // Sprossenfenster mit kaputten Scheiben
