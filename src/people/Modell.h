#pragma once
// Privat: Knochen, Masse, Gesicht und Bauhelfer der Figuren.
#include "people/Figur.h"
#include "gfx/Sdf.h"
#include <glm/gtc/quaternion.hpp>

// Bindepose: steht, schaut nach +z, Arme haengen etwas ab. L = eigene linke Seite = +x.
enum Kn : int {
    Huefte = 0, Bauch, Brust, Hals, Kopf,
    OarmL, UarmL, HandL, FingL, OarmR, UarmR, HandR, FingR,
    BeinL, WadeL, FussL, BeinR, WadeR, FussR,
    Rock = 19,        // 8 Stoffbahnen oben
    RockU = 27,       // 8 Stoffbahnen unten
    Extra = 35,       // Ohrenklappen, Netz, Bommel, Schal ...
    KN_MAX = 48
};
// Hund
enum KnHund : int { HRumpf = 0, HBrust, HHals, HKopf, HKiefer, HOhrL, HOhrR, HSchwanz1, HSchwanz2, HBeinVL, HPfoteVL = 10, HBeinVR, HPfoteVR, HBeinHL, HPfoteHL, HBeinHR, HPfoteHR, HMarke, HUND_KN };

struct Skelett { vec3 p[KN_MAX]{}; int vater[KN_MAX]{}; int n = Extra; };

// Pendel haengt immer nach unten, Wippe federt mit dem Schritt
struct Anhang { int kn = 0; enum Art { Pendel, Wippe, Schal } art = Pendel; float staerke = 1.f; };

struct Masse {
    float huefte = 0.80f, schulterH = 1.24f, schulterB = 0.16f;
    vec3 kopf{ 0, 1.47f, 0.05f }; float k = 1.f;      // Kopfmitte und Kopfgroesse (1 = 0.37 m)
    float armO = 0.27f, armU = 0.25f, armAb = 16.f;   // Oberarm, Unterarm, Winkel in Bindepose
    float beinB = 0.085f, knoechel = 0.085f, hand = 1.1f, fuss = 1.f;
    float rockOben = 0.78f, rockMitte = 0.55f, rockUnten = 0.3f, rockR = 0.2f; bool rock = false;
    float groesse = 1.68f;
};

// Wie jemand geht und steht
struct Gang {
    float L = 1.15f, duty = 0.62f, hub = 0.07f, wippen = 0.f, hueftRoll = 3.f, dreh = 5.f, armSchwung = 22.f, armBeuge = 16.f, neigung = 3.f;
    float spur = 0.08f, auswaerts = 8.f, kopfNick = 1.5f, rennL = 2.1f;
    float ruecken = 0.f, brust = 0.f, halsVor = 0.f, kopfHoch = 0.f, tempo = 1.f;     // Grundhaltung in Grad
};

struct GesichtDef {
    vec2 auge{ 0.066f, 0.012f }; float augeB = 0.036f, augeH = 0.027f, schraeg = 0.f, lid = 0.f, unterlid = 0.75f;
    vec3 weiss = hex(0xEFE6D4), iris = hex(0x5A6A58); float irisR = 0.0175f, pupille = 0.0105f;
    vec3 linie = hex(0x1C1420);
    float wimpern = 0.f; vec3 lidschatten{ -1.f };
    vec2 braue{ 0.066f, 0.066f }; float braueB = 0.045f, braueD = 0.014f, braueNeig = 0.f; vec3 braueF = hex(0x3A2C34);
    vec2 mund{ 0.f, -0.098f }; float mundB = 0.045f, mundKurve = 0.f, mundD = 0.010f; vec3 lippe = hex(0xA8504A), mundF = hex(0x3A1822);
    float zaehne = 1.f; bool luecke = false;
    vec3 wange = hex(0xD8604E); vec2 wangePos{ 0.085f, -0.05f }; float wangeImmer = 0.25f;
    vec2 nase{ 0.017f, -0.053f };      // halbe Breite und Hoehe der Nasenloecher
    float ringe = 0.f;                 // Augenringe
    float falten = 0.f;                // Stirn- und Lachfalten
    float mienenSpiel = 1.f;           // wie stark sich das Gesicht bewegt
    float lebhaft = 1.f;               // Blickspruenge, Blinzeln
};

// Fertige Werte fuer eine Miene, weich mischbar
struct Ausdruck {
    float v[24]{};
    enum I { Auf, Unten, BrInnen, BrAussen, BrAsym, Kurve, Breite, Offen, Asym, Rund, Rot, BlickX, BlickY, Neig, Nick, Pup, Zorn, Muede, Traene, Zieh, Rede };
    float operator[](int i) const { return v[i]; }
};

struct Kante { vec3 p, n, farbe; float len, breite; uint8_t bone; };
struct Naht { vec3 p[3], n, farbe; float lang; uint8_t bone[3]; };      // Stoffdreieck zwischen zwei Bahnen: wird es gedehnt, braucht es neue Striche
struct Huelle { Geo geo; GpuGeo gpu; std::vector<Kante> kanten; std::vector<Naht> naehte; };

// Tiefenbild des Gesichts von vorn: damit sitzen Augen und Mund genau auf der Haut
struct Gesichtsfeld {
    static constexpr int N = 56;
    vec3 mitte{ 0 }; float r = 0.2f; std::vector<vec3> p, n;
    void bau(const Sdf& haut, vec3 mitte, float radius);
    void auf(vec2 xy, vec3& punkt, vec3& normale) const;      // xy in Metern relativ zur Kopfmitte
};

struct Entwurf {
    Wer wer = Wer::Ich; int zone = 0; uint32_t saat = 1;
    Skelett s; Masse m; Gang g; GesichtDef f; Gesichtsfeld feld;
    std::vector<Pigment> mats; std::vector<Anhang> anhang;
    std::vector<Huelle> leib, kopf;
    float sparLeib = 1.f, sparKopf = 1.f;  // weniger, dafuer breitere Striche (Grenze: rund 12000 pro Figur)
    Huelle schal[2], baender; vec3 anstecker{ 0 };      // Schal im Winter / dunkler Schal bei Wut, Leuchtstreifen der Nachtschicht, Platz fuer die Papierblume
    Huelle lampe, pappe, kappe;            // Requisiten, haengen an Handknochen
    vec3 umriss = hex(0xD8CDB8); float umrissMix = 0.35f, umrissDruck = 0.75f;
};

// ---- Bauen ----
using Maler = std::function<vec3(vec3 p, vec3 n, vec3 c)>;
using Wahl = std::function<int(vec3 p)>;

struct Bauer {
    Entwurf& e; Huelle& h; Rng r; float kantenMal = 1.f;
    Bauer(Entwurf& en, Huelle& ziel, uint32_t saat) : e(en), h(ziel), r(saat) {}
    // Form bauen und bemalen. unter: Striche, die tief in dieser Form liegen, fallen weg
    void teil(const Sdf& s, int bone, float cell, const ScatterStyle& st, const Maler& malen = {}, const Wahl& wahl = {}, const Sdf* unter = nullptr, const mat4& platz = mat4(1));
    // Kreidelinie, die an der Form klebt (s = nullptr: frei im Raum)
    void linie(const Sdf* s, int bone, const std::vector<vec3>& pts, float breite, vec3 farbe, float druck = 1.f, Kind k = Kind::Line, float heben = 0.f, const Wahl& wahl = {}, vec3 n = vec3(0, 0, 1));
    void punkt(const Sdf* s, int bone, vec3 p, float radius, vec3 farbe, float heben = 0.f, const Wahl& wahl = {}, vec3 n = vec3(0, 0, 1));
    void hand(int seite, int mat, const ScatterStyle& st, const Maler& malen = {}, bool handschuh = false);
    void schuh(int seite, int mat, int sohle, const ScatterStyle& st, float laenge, float breite, float hoch, int art);   // art 0 Stiefel, 1 Turnschuh, 2 Pantoffel, 3 Pumps, 4 Gummistiefel
};
vec3 haft(const Sdf& s, vec3 p);
ScatterStyle stil(float dichte, float len, float breite, float druck, float curl, vec3 richtung);
ScatterStyle stil(float dichte, float len, float breite, float druck, float curl, std::function<vec3(vec3, vec3)> richtung);
Maler stoff(uint32_t saat, float tiefe = 0.45f, float bahnen = 5.f);          // Faltenwurf in hell und dunkel
void skelett(Entwurf& e);                                                      // aus Masse
int anhaengen(Entwurf& e, int vater, vec3 p, Anhang::Art art, float staerke);
Wahl rumpfWahl(const Entwurf& e);                                              // Brust, Bauch, Huefte, Stoffbahnen
void saeule(Sdf& s, vec3 unten, vec3 oben, vec2 ru, vec2 ro, int mat, float blend); // ovaler Rumpf: (halbe Breite, halbe Tiefe)

void entwirf(Entwurf& e, Wer w);          // Entwurf.cpp: baut Geometrie auf der CPU (laeuft in eigenem Faden)
void entwirfHund(Entwurf& e);
void ichStueck(Entwurf basis, Huelle& h, bool hut, int nr, int farbe);      // ein Kleidungsstueck in einer Farbe, laeuft in eigenem Faden

// ---- Bewegen ----
struct Haltung {
    vec3 P[KN_MAX]{}; mat3 W[KN_MAX]{};
    float kopfZu = 0;                      // wie weit der Kopf schon zur Kamera gedreht ist (Grad)
    int requisit = 0;                      // 1 Kappe, 2 Pappe und Kohle
};
void stelle(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, Haltung& h);
void stelleHund(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, Haltung& h);
void mische(const Skelett& s, Haltung& ziel, const Haltung& von, float t);     // t = 0 von, 1 ziel
mat3 dreh(float nick, float gier, float roll);                                 // Grad

// ---- Gesicht ----
Ausdruck ausdruck(const Entwurf& e, const FigurZustand& z);
Ausdruck misch(const Ausdruck& a, const Ausdruck& b, float t);
void gesicht(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, const mat4& kopf, vec3 blick, std::vector<Stroke>& dyn);
void gesichtHund(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, const mat4& kopf, vec3 blick, std::vector<Stroke>& dyn);
