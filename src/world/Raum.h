#pragma once
#include "world/Viertel.h"
// Innenraeume. Jeder Raum steht im selben Koordinatensystem weit rechts der Strasse und ist zur Kamera hin offen (Puppenhaus).
enum class Raum : int { Strasse = 0, Kueche, Waschraum, Werkstatt, Pforte, Halle, Hof, Halle9, Atelier, Laden, Stadt, Kaufhaus, Kopierladen, ANZAHL };
struct RaumInfo { const char* id; const char* name; float x0, x1; float tuerX; float strasseX; int zone; bool draussen; };   // x0..x1 begehbar, tuerX = Tuer innen, strasseX = Tuer auf der Strasse
const RaumInfo& raumInfo(Raum r);
inline Raum draussenVor(Raum r) { return r == Raum::Kaufhaus || r == Raum::Kopierladen ? Raum::Stadt : Raum::Strasse; }      // wo man steht, wenn man hinausgeht
inline bool inStadt(Raum r) { return r >= Raum::Stadt && r < Raum::ANZAHL; }
struct Stroke; struct Light; void projektLicht(int bits, float stunde, float cam, std::vector<Light>& l); void projektWelt(int bits, float stunde, float cam, float zeit, std::vector<Stroke>& o);      // Projekte.cpp
 void maraStand(vec3 m, std::vector<Stroke>& o, bool zusammen);      // Raum_Stadtinnen.cpp
Raum raumVonX(float x);                         // x < 150 ist immer die Strasse
Raum raumVonId(const std::string& id);          // Strasse, wenn unbekannt

struct RaumZustand {
    float stunde = 12, regen = 0, zeit = 0; bool schnee = false; float zoneFill[16]{};
    int atelier = 0;        // Ausbau: Bit 1 Lampe, 2 Staffelei, 4 Regal, 8 Ofen, 16 Sofa, 32 grosses Fenster geputzt
    int halle = 0;          // 0 dunkel und kaputt, 1 aufgeraeumt mit Licht, 2 Ausstellung (Lichterketten, Stellwaende)
    int kleider = 0;        // schon gekauft: Bit nr = Jacke, Bit 8+nr = Hut
    int scheibe = 0;        // Werkstatt: Toepferscheibe steht da
    int kaufhaus = 0;       // 0 muss alles raus, 1 gerettet
    int feuer = 0;          // Hof: 1 = Feuertonne brennt
};
class Raeume {
public:
    bool init(Renderer& r);
    void licht(FrameInfo& f, float camX, const RaumZustand& w) const;
    void draw(Renderer& r, float camX, const RaumZustand& w);
    void dynamisch(float camX, const RaumZustand& w, std::vector<Stroke>& s, std::vector<SolidVertex>& v);
    static Rahmen wand(Raum r, int i, float seitenverhaeltnis);    // Platz fuer Bilder an der Wand, i 0..wandZahl-1
    static int wandZahl(Raum r);                                   // Kueche 3, Waschraum 3, Werkstatt 3, Pforte 3, Halle9 3, Atelier 6, Halle 8, Hof 0
private:
    std::shared_ptr<struct RaumDaten> d_;
};
