#pragma once
#include "gfx/Renderer.h"
#include <memory>
enum class Punkt : int { Schlafplatz, Kunstplatz, DeckeBruecke, BrzoskaTuer, Waescherei, Automat, DeckeWerktor, Adomeit, TomekHof, Wagen, Kanal, Ausfahrt, ANZAHL };

struct WeltZustand {
    float stunde = 7;          // 0..24
    bool schnee = false;       // ab Kapitel 8 faellt Schnee statt Regen
    float regen = 0;           // 0..1
    float zeit = 0;            // Sekunden, laeuft immer
    float zoneFill[16]{};
    bool wagenGekauft = false; // vorher steht er unter einer Plane auf Tomeks Hof
    float wagenX = 47;
    int wagenAusbau = 0;       // 0 nackt, 1 Lichterkette, 2 bemalt mit Schild
    bool decke = false; float deckeX = -44;   // ausgebreitete Verkaufsdecke
    float zugX = -999;         // Zug auf der Bruecke im Hintergrund, -999 = keiner
};
constexpr float SPRUEH_B = 1.95f, SPRUEH_H = 1.30f;      // so gross ist ein Graffiti
struct Rahmen { vec3 ecke[4]; vec3 normale; };   // links oben, rechts oben, rechts unten, links unten

class Viertel {
public:
    bool init(Renderer& r);
    void licht(FrameInfo& f, float camX, const WeltZustand& w) const;    // Himmelsfarben, Nebel, Lampen in der Naehe, zoneFill
    void draw(Renderer& r, float camX, const WeltZustand& w);
    void dynamisch(float camX, const WeltZustand& w, std::vector<Stroke>& s, std::vector<SolidVertex>& v);   // Feuer, Rauch, Dampf, Regen, Zug

    void wagen(Renderer& r, float x, int ausbau);                        // der Wagen allein, fuer die Innenstadt
    static vec3 ort(Punkt p);
    static const std::vector<vec3>& verstecke();
    static float minX() { return -60.f; }
    static float maxX() { return 90.f; }
    static Rahmen deckenPlatz(float deckeX, int i, float seitenverhaeltnis);    // i 0..2
    static Rahmen wagenHaken(float wagenX, int i, float seitenverhaeltnis);     // i 0..5
    // Wo ein verkauftes oder geschenktes Bild haengt: 0 Brzoskas Fenster, 1 Waescherei, 2 Tomeks Tor, 3 Pfoertnerhaus, 4 Kanalhalle, 5 Bauzaun, 6 Bahnbogen
    static Rahmen wandPlatz(int i, float seitenverhaeltnis);
    static bool freieWand(float x, float& z, float& y);      // ist hier genug glatte Wand fuer ein Graffiti? z = Tiefe, y = Mitte
private:
    std::shared_ptr<struct WeltDaten> d_;      // Aufbau siehe Szene.h (privat)
public:
    int striche() const; int dreiecke() const; // Messwerte fuer die Pruefprogramme
};
