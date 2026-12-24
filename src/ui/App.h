#pragma once
#include "audio/Ton.h"
#include "game/Spiel.h"
#include "gfx/Ui.h"
#include "gfx/Vorschau.h"
#include "people/Figur.h"
#include "world/Gegenstand.h"
#include "world/Raum.h"
#include "world/Viertel.h"
#include <deque>
#include <map>

struct Eingabe {
    vec2 maus{ 0 }; bool links = false, klick = false, los = false; float rad = 0;
    bool halt[512]{}, neu[512]{}; std::string text; float druck = 1.f; bool stift = false;
    void naechstesBild() { klick = los = false; rad = 0; text.clear(); for (bool& b : neu) b = false; }
};
struct Optionen { float gesamt = .8f, musik = .7f, geraeusch = .8f; bool zittern = true; bool vollbild = true; float schaerfe = 1.f; void laden(); void speichern() const; };

enum class Schirm { Titel, Welt, Gespraech, PapierWahl, Atelier, Gutachten, BildWahl, Handel, Automat, Kleidung, Wagen, Buch, Pause, Optionen, Nacht, Mischen, Handgriff, Moment, Einrichten, Kapitel, Brett, Auktion };

class App {
public:
    bool init(int w, int h, bool ton, std::string& fehler);
    void bild(float dt, const Eingabe& e, int w, int h);    // ein Bild rechnen und zeichnen (noch nicht ins Fenster)
    Renderer& renderer() { return r_; }
    bool ende() const { return ende_; }
    bool vollbildGewechselt() { bool b = vollbildNeu_; vollbildNeu_ = false; return b; }
    const Optionen& optionen() const { return opt_; }
    bool mausVerstecken() const { return schirm_ == Schirm::Atelier && ueberLeinwand_; }
    void sichern();
    // fuer Testskripte
    int testspieler(int weg);
    bool befehl(const std::string& zeile);
    Spiel& spiel() { return s_; }
    Schirm schirm() const { return schirm_; }
private:
    // Ablauf (App.cpp)
    void wechsel(Schirm s); void starteGespraech(const std::string& person, const std::string& knoten); void gespraechWeiter(); void aktion(const std::string& a); void fertigAktion(int erg);
    void tat(const Moeglich& m); void ereignisse(); void tonBild(float dt); void hinweis(const std::string& t, vec3 farbe = vec3(.92f, .88f, .8f));
    // Welt (AppWelt.cpp)
    void zeichneWelt(float dt, int w, int h); void portraets(); unsigned werkTextur(int id); void blasen(); vec2 aufSchirm(vec3 p) const;
    // Bildschirme (AppSchirme.cpp)
    void sTitel(); void sHud(float dt); void sGespraech(float dt); void sPapier(); void sAtelier(float dt); void sGutachten(float dt); void sBildWahl(); void sHandel(); void sAutomat(); void sKleidung(); void sWagen(); void sBuch(float dt); void sPause(); void sOptionen(); void sNacht(float dt);
    bool zurueckKnopf(const char* t = "Zurück"); void bildRahmen(unsigned tex, vec4 r, float seiten, bool aktiv); vec4 einpassen(vec4 r, float seiten) const;
    // Neues (AppNeu.cpp)
    void sBrett(); void sAuktion(float dt); std::string jobZeile() const; void starteMalPortraet(int w); void portraetEnde(); void handgriffEnde(int erg);
    Auktion auktion_; std::string aukText_; int portraet_ = 0; float portraetZeit_ = 0; bool hgJob_ = false;
    void sMischen(); void sHandgriff(float dt); void sMoment(float dt); void sEinrichten(); void sKapitel(float dt); void zeigeZiele(); void starteHandgriff(const std::string& art, const std::string& text);
    void moment(const std::string& ding, const std::string& titel, const std::string& text, int art = 0, vec3 farbe = vec3(1), bool dialog = false); void momentWelt(std::vector<Stroke>& dyn); vec3 malFarbe() const; void rahmenGross(const Rahmen& r, float f, unsigned t); void naechstes(); void wandFertig(); void testNachtWand(); void aktionTestWagen(); void leinwandTextur();
    void seiteFaeden(); void seiteMappe(); void seiteZettel();
    bool taste(int k) const { return e_ && k >= 0 && k < 512 && e_->neu[k]; }
    std::string euro(int cent) const; std::string uhrzeit() const;

    Renderer r_; Ui ui_; Figuren fig_; Viertel welt_; Ton ton_; Spiel s_; Optionen opt_;
    const Eingabe* e_ = nullptr; Schirm schirm_ = Schirm::Titel, vorher_ = Schirm::Welt; bool ende_ = false, vollbildNeu_ = false;
    float zeit_ = 0, schirmZeit_ = 0, dunkel_ = 0; vec3 kam_{ -50, 2.1f, 0 }; float zoom_ = 1; mat4 vp_{ 1 }; int w_ = 0, h_ = 0; bool stand_ = false; int bestaetigen_ = 0;
    // Gespraech
    Gespraech g_; int partner_ = -1; float gezeigt_ = 0, silbe_ = 0; float sprechen_ = 0; std::string zuletzt_; bool imGespraech_ = false; Schirm nachGespraech_ = Schirm::Welt; float seite_ = 1; int wahl_ = 0;
    // Malen
    Leinwand lw_; unsigned lwTex_ = 0; int lwW_ = 0, lwH_ = 0; Werkzeug wz_ = Werkzeug::Kreide; int farbe_ = 0; float radius_ = 12; bool ueberLeinwand_ = false, malt_ = false; std::string titel_; int neuesWerk_ = -1; Gutachten gut_; int wegwerfen_ = 0;
    // Bildwahl
    enum class Zweck { Zeigen, Schenken, Liefern, Auslegen, Haengen, Leihen, Brett, Versteigern } zweck_{}; std::vector<int> gewaehlt_; int scroll_ = 0; Handel handel_; Reaktion reaktion_; int lieferWer_ = 0; std::string handelText_; int handelEnde_ = -1;
    // Sonstiges
    int buchSeite_ = 0, buchWahl_ = -1; std::map<int, unsigned> tex_; unsigned portrait_[WER_ANZAHL]{}; int probeKleid_ = -1, probeHut_ = -1, probeKF_ = 0, probeHF_ = 0, kWahl_ = -1; float probeDreh_ = 20;
    struct Notiz { std::string t; float zeit; vec3 farbe; }; std::vector<Notiz> notizen_;
    Raeume raeume_; Gegenstaende ding_; int zeigDing_ = -1; unsigned zeigBild_ = 0; std::string thema_; float blick_ = -9999; std::deque<std::pair<std::string, std::string>> kette_; int kapitelNeu_ = 0; float zielZeit_ = 9, bildDt_ = 0; std::string zielText_; std::string startKnoten_, redner_; bool ohneNotiz_ = false;
    struct Augenblick { int ding = -1; std::string titel, text; int art = 0; vec3 farbe{ 1 }; bool dialog = false; int alt = 0; Schirm danach = Schirm::Welt; }; Augenblick mo_;     // art: 0 bekommen, 1 aus dem Automaten, 2 Wagen, 3 Atelier
    std::string hgArt_, hgText_; float hgZeit_ = 0, hgA_ = 0, hgAlt_ = 0; int hgN_ = 0, hgZug_ = -1; std::vector<vec4> hgP_; bool hgTreffer_ = false;
    std::vector<int> klecks_; std::string mischName_; Schirm mischZurueck_ = Schirm::Atelier; int nachtWand_ = -1; int preis_ = 0; std::string preisText_; int preisFeld_ = -1; struct Fliegt { vec2 von; float t; }; std::vector<Fliegt> muenzen_; float geldZeig_ = 0; int geldDiff_ = 0; float schrittAlt_ = 0; std::string nachtText_;
    float farbZone_[16]{}; float titelFreund_[8]{}; void merkeFreunde(); bool schlafOffen_ = false; Gespraech nacht_; float tagZeig_ = -1;
    void antworten(const std::vector<std::string>& w, const std::vector<char>& an, float y0, int& treffer, const std::vector<std::string>& hinweise = {});   // Antwortzeilen unten im Bild
    void rede(const std::string& wer, const std::string& text, float gezeigt, float druck);
};
void malDemo(Leinwand& l, int art);     // malt ueber die echte Schnittstelle ein Testbild
