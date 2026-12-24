#pragma once
#include "gfx/Stroke.h"
// Ein Stueck Ton von der Scheibe und Farbtupfer auf dreidimensionalen Sachen
struct Tupfer { vec3 p; float r; vec3 f; int teil = -1; };     // im Koordinatensystem der Sache; r <= 0: das ganze Teil, f.x < 0: wieder abwischen, teil -1: alles in Reichweite
struct TeilMarke { std::string name; bool glanz = false; size_t striche = 0, ecken = 0; };      // ab hier gehoert alles zu diesem Teil; ohne Namen: laesst sich nicht bemalen (Dampf)
struct Malgeo {                                                // eine Sache, die man bemalen kann
    static constexpr uint8_t GLANZ = 64, ZU = 255;
    Geo g; std::vector<std::string> namen; std::vector<uint8_t> st, vt, sm; std::vector<uint32_t> so, vo;      // Teil je Strich und Ecke, bemalt, urspruengliche Farbe
    void fertig(const std::vector<TeilMarke>& marken); bool nurStriche(int teil) const;
    float anteil(std::vector<Tupfer>* farben = nullptr) const;     // wie viel ist bemalt (0..1), und mit welchen Farben (r = Gewicht)
};
bool tupfe(Malgeo& g, const Tupfer& t);                        // false: es hat sich nichts geaendert
struct Topf {
    static constexpr int RI = 20, WI = 24;                     // Ringe von unten nach oben, Winkel
    int id = 0, fuer = 0, tag = 0, status = 0; float note = 0; // fuer = Wer; status 0 bei dir, 1 weg, 2 steht an seinem Platz
    float hoch = .72f, loch = 0; float r[RI][WI]; std::vector<Tupfer> farbe;
    Topf() { neu(); }
    void neu();                                                // runder Klumpen
    float volumen() const; float breit() const;                // breit = groesster Durchmesser
    float radius(float y01) const;                             // im Schnitt ueber alle Winkel
    void druck(float y01, float ziel, float winkel, float kraft);      // winkel < 0: die Scheibe laeuft, der ganze Ring gibt nach. Der Ton wird nie mehr oder weniger.
    void bohre(float dt); void glatt(float kraft); float krumm() const;        // krumm 0 = glatt
    vec3 punkt(float y01, float a) const;
    Malgeo roh() const; void geo(Geo& g) const;                                    // Hoehe rund 0.7, Boden bei y = 0
};
