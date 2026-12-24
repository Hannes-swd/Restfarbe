#pragma once
#include "core/Basis.h"
enum class Werkzeug : int { Kreide = 0, Kohle, Pinsel, Finger, Radierer, Feder, Marker, ANZAHL };
inline bool maltFarbe(int w) { return w <= int(Werkzeug::Pinsel) || w >= int(Werkzeug::Feder); }
enum class Papier : int { Karton = 0, Packpapier, Schwarz, Weiss, Leinen, Platte, ANZAHL };
struct PapierInfo { const char* id; const char* name; int w, h; vec3 farbe; int preisCent; float rau; };
const PapierInfo& papierInfo(Papier p);
struct Farbton { const char* id; const char* name; vec3 farbe; int preisCent; };   // id wird in Dialogen benutzt ("werkrot")
const std::vector<Farbton>& farbtoene();
int farbtonIndex(const std::string& id);     // -1 wenn unbekannt

struct StrichLog { double start = 0; float dauer = 0, laenge = 0, radius = 0; int werkzeug = 0; vec3 farbe{ 0 }; int kehren = 0; vec2 lo{ 0 }, hi{ 0 }, von{ 0 }, bis{ 0 }; float kleb = 0; };      // kleb: Anteil vom Blatt, den ein aufgeklebter Schnipsel deckt

class Leinwand {
public:
    void neu(Papier p, uint32_t seed);
    void strichStart(vec2 p, Werkzeug w, vec3 farbe, float radius, float druck);   // p in Pixeln, druck 0..1
    void strichWeiter(vec2 p, float druck);
    void strichEnde();
    bool zurueck();                 // letzten Strich zuruecknehmen
    bool wieder();                  // und doch wieder hinmalen
    bool kannZurueck() const { return !rueck_.empty(); }
    bool kannWieder() const { return !vor2_.empty(); }
    void gerade(vec2 a, vec2 b, Werkzeug w, vec3 farbe, float radius, float druck, float sekunden);      // ein ruhig gezogener gerader Strich
    void fuellen(const std::vector<vec2>& rand, Werkzeug w, vec3 farbe, float radius, float druck, float sekunden);   // umrandete Flaeche ausschraffieren, zaehlt als ein Strich
    void kleben(const std::vector<uint8_t>& lage, float sekunden);      // RGBA so gross wie das Blatt; ein Schnipsel, ein Schritt zurueck
    void leeren();
    void tick(float dt);            // jede Sekunde vor der Leinwand zaehlt, aber nur Malen ist "aktiv"

    int w() const { return w_; }
    int h() const { return h_; }
    Papier papier() const { return papier_; }
    const std::vector<uint8_t>& rgba() const { return px_; }
    float farbeAuf(int x, int y) const { return lage_[size_t(y) * size_t(w_) + size_t(x)].m; }     // wie dick die Farbe liegt, 0 = nackter Grund
    void setzeRgba(const std::vector<uint8_t>& px, Papier p);     // zum Laden
    const std::vector<StrichLog>& log() const { return log_; }
    float gesamtSekunden() const { return gesamt_; }
    float aktivSekunden() const { return aktiv_; }
    bool amZeichnen() const { return zeichnet_; }
    float tempo() const { return tempo_; }                        // Pixel pro Sekunde, fuer den Ton
    // geaenderter Bereich seit dem letzten Aufruf (x0,y0,x1,y1); false = nichts
    bool dirty(int& x0, int& y0, int& x1, int& y1);
private:
    friend struct AugeBlick;        // das Auge darf Papier und Pigment direkt lesen
    // Pigment je Pixel: r,g,b als 1/(Farbe+E). Darin gemischt wird aus Gelb und Blau wirklich Gruen. m = wie dick es liegt.
    struct Pigm { float r, g, b, m; };
    // Zuruecknehmen: nur die 32er-Kacheln, die der Strich beruehrt hat
    struct Rueck { std::vector<int> kachel; std::vector<Pigm> lage; std::vector<uint8_t> px; bool geleert = false; std::vector<StrichLog> log; float aktiv = 0; size_t bytes() const; };

    int w_ = 0, h_ = 0; Papier papier_ = Papier::Karton; uint32_t seed_ = 1;
    std::vector<uint8_t> px_, pxVor_, grund_; std::vector<float> korn_;
    std::vector<Pigm> lage_, lageVor_;
    std::vector<uint8_t> kachelAn_;
    std::vector<StrichLog> log_; std::vector<Rueck> rueck_, vor2_;
    float gesamt_ = 0, aktiv_ = 0, tempo_ = 0; bool zeichnet_ = false;
    Werkzeug werkzeug_{}; vec3 farbe_{ 0 }; float radius_ = 8; vec2 letzter_{ 0 }, vor_{ 0 }; float letzterDruck_ = 1, rest_ = 0; vec2 letzteRichtung_{ 0 };
    std::vector<float> finger_; bool fingerVoll_ = false;
    StrichLog strich_; vec3 spitze_{ 0 };           // laufender Strich; Farbe an der Spitze (wird vom Untergrund schmutzig)
    vec2 ort_{ 0 }; float ortDruck_ = 1, weite_ = 0; // wo der letzte Stempel sitzt, Weg seit Strichbeginn
    bool bewegt_ = false, amZiel_ = false; float ruhe_ = 1, weg_ = 0;
    vec2 kehrPunkt_{ 0 }; float kehrWinkel_ = 0, kehrSumme_ = 0; bool kehrStart_ = false;
    uint32_t strichSaat_ = 1;
    std::vector<int> spanA_, spanB_; int spanY0_ = 1 << 30, spanY1_ = -1;   // geaenderte Pixel je Zeile
    int d0_ = 1 << 30, d1_ = 1 << 30, d2_ = -1, d3_ = -1;

    void papierLegen(); void tausche(Rueck& r); void zug(vec2 a, vec2 b, float druck); void gebraucht(float sekunden);
    void bogen(vec2 a, vec2 b, vec2 c, float d0, float d1);   // weiche Kurve a..c mit Zug nach b
    void stempel(vec2 p, vec2 richtung, float druck);
    void kreide(vec2 p, vec2 t, float druck);
    void kohle(vec2 p, vec2 t, float druck);
    void pinsel(vec2 p, vec2 t, float druck);
    void wischen(vec2 p, float druck);
    void radieren(vec2 p, vec2 t, float druck);
    void feder(vec2 p, vec2 t, float druck); void marker(vec2 p);
    void kruemel(vec2 p, vec2 t, float druck);
    float abstand() const; float dichte() const;
    bool kasten(vec2 p, float r, int& x0, int& y0, int& x1, int& y1);
    void zeigen();                  // geaenderte Pixel neu mischen
    void ablegen(bool geleert);     // Kacheln fuer zurueck() sichern
    void merke(int x0, int y0, int x1, int y1);
};
