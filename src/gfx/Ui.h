#pragma once
#include "gfx/Renderer.h"
// Oberflaeche aus Kreide. Koordinaten: Entwurf 1920x1080, wird auf das Fenster skaliert.
struct UiEingabe { vec2 maus{ 0 }; bool gedrueckt = false, geklickt = false, losgelassen = false; float rad = 0; bool taste[10]{}; };
enum class Links { Links, Mitte, Rechts };

class Ui {
public:
    void beginn(int fensterW, int fensterH, const UiEingabe& e, float zeit);   // e.maus in Fensterpixeln
    const UiList& liste() const { return list_; }
    vec2 maus() const { return maus_; }           // in Entwurfskoordinaten
    bool geklickt() const { return ein_.geklickt; }
    bool gedrueckt() const { return ein_.gedrueckt; }
    float rad() const { return ein_.rad; }
    float zeit() const { return zeit_; }
    bool ueber(vec4 rect) const;

    void papier(vec4 rect, vec3 farbe, uint32_t seed, float riss = 8.f, float kippen = 0.f);   // Papierfetzen mit gerissenem Rand
    void flaeche(vec4 rect, vec3 farbe);                                                       // glatte dunkle Flaeche
    void linie(vec2 a, vec2 b, float breite, vec3 farbe, float druck = 0.9f, float krumm = 0.02f);
    void kurve(const std::vector<vec2>& p, float breite, vec3 farbe, float druck = 0.9f, bool zu = false);   // weich durch alle Punkte
    void kreis(vec2 m, float r, float breite, vec3 farbe, float druck = 0.9f);                 // mit der Hand gezogen, trifft sich nie genau
    void scheibe(vec2 m, float r, vec3 farbe, float druck = 0.9f);                             // ausgemalt
    void schraffur(vec4 rect, vec3 farbe, float winkelGrad, float abstand, float breite, float druck = 0.8f);
    void rahmen(vec4 rect, float breite, vec3 farbe, float druck = 0.9f);

    // Text: pos = Grundlinie. Gibt die Breite zurueck.
    float text(vec2 pos, const std::string& s, float size, vec3 farbe, Links aus = Links::Links, float druck = 1.f);
    float textBreite(const std::string& s, float size) const;
    std::vector<std::string> umbruch(const std::string& s, float size, float breite) const;
    float absatz(vec2 pos, const std::string& s, float size, float breite, vec3 farbe, float zeile = 1.75f);   // gibt Hoehe zurueck

    // Knopf ohne Kasten: ein Wort, das beim Draufzeigen mit Kreide unterstrichen wird
    bool knopf(vec4 rect, const std::string& s, float size, vec3 farbe, Links aus = Links::Links, bool aktiv = true);
    void bild(unsigned tex, vec4 rect, float alpha = 1.f); void bildFrei(unsigned tex, const vec2 ecke[4], float alpha = 1.f);      // links oben, rechts oben, rechts unten, links unten
    // Symbole: muenze herz herz_kaputt mond sonne daemmerung stern kreide kohle pinsel finger radierer auge faden hand suppe zeit schloss tasche haken kreuz pfeil_links pfeil_rechts pfeil_oben pfeil_unten zurueck diskette ton papier wagen frage ausruf hut
    void symbol(const std::string& name, vec2 mitte, float groesse, vec3 farbe);
    void ausschnitt(vec4 rect);      // alles danach wird darauf beschnitten; rect.z <= 0 hebt auf
private:
    UiCmd& cmd(UiCmd::T t, unsigned tex = 0);
    void strich(vec2 a, vec2 b, vec2 c, float breite, vec3 farbe, float druck, Kind k = Kind::Ui);
    void zug(const std::vector<vec2>& p, float breite, vec3 farbe, float druck, Kind k = Kind::Ui);   // dichte Punktfolge als Kreidestriche
    vec2 px(vec2 p) const { return off_ + p * s_; }                                                  // Entwurf -> Fensterpixel
    UiList list_; UiEingabe ein_; vec2 maus_{ 0 }; float zeit_ = -1, s_ = 1; vec2 off_{ 0 }, fenster_{ 1920, 1080 }; vec4 clip_{ -1 };
    uint32_t heiss_ = 0; float heissSeit_ = 0, fett_ = 1; bool heissGesehen_ = false, steht_ = false;   // Knopf unter der Maus
};
