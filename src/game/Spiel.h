#pragma once
#include "game/Leute.h"
#include "world/Raum.h"
#include "world/Topf.h"
#include <deque>
#include <map>

enum class WerkStatus : int { Eigen = 0, Ausgelegt, Verkauft, Verschenkt, Verloren, Wand, Verliehen };   // Wand: nachts heimlich an eine Mauer gemalt, "an" = welche
struct Werk {
    int id = 0; std::string titel; Papier papier{}; int w = 0, h = 0;
    std::vector<uint8_t> rgba;           // verkleinert, hoechstens 720 breit
    Gutachten g; int tag = 1; WerkStatus status = WerkStatus::Eigen; int an = -1; int preisCent = 0; int wunschCent = 0, altWunsch = 0;   // wunschCent steht auf dem Preisschild, 0 = Angebote
    float seiten() const { return h ? float(w) / float(h) : 1.33f; }
};

struct Person {
    enum Modus { Plan, ZurAuslage, Schaut, Wartet, Verfolgt, Sucht };
    vec3 pos{ 0 }; float yaw = 0, schritt = 0, hoch = 0; Tun tun = Tun::Stehen; Miene miene = Miene::Neutral;
    bool da = false; Modus modus = Plan; float uhr = 0, ziel = 0;
    std::vector<int> gesehen;            // Werk-ids, die diese Person heute schon angeschaut hat
    std::string blase; float blaseZeit = 0;
    int raum = 0; bool inSzene = false;   // in welchem Raum (enum Raum)
    float gang = -1; int gangTuer = 0, gangZu = 0; bool gangInnen = false, gangRaus = false; vec3 gangVon{ 0 }, gangBis{ 0 };      // geht gerade durch eine Tuer (Tueren.cpp): 0..1, danach gangZu: Raum, 0 Strasse, -1 weg, -2 bleibt da
    int angebotWerk = -1, angebotCent = 0;
    float beiMara = 0; float bettelPause = 0, spruchPause = 0;
};

struct Spieler { vec3 pos{ -52, 0, 0 }; float yaw = 40, schritt = 0; Tun tun = Tun::Stehen; bool versteckt = false; float puste = 1; bool erschoepft = false; };
struct Tuerblatt { float x, y, z, b, h; uint32_t farbe, kante; bool immer; }; Tuerblatt tuerblatt(Raum r); vec3 tuerSchwelle(Raum r, bool innen); float gangOffen(float k, bool raus); bool gangWeg(float k, bool raus); void gangSchritt(vec3& pos, float& yaw, float& schritt, Tun& tun, vec3 von, vec3 bis, float k, bool raus, float dt);
struct Steuerung { float x = 0, z = 0; bool rennen = false; };

struct Tier { float x = 0, z = 0, ri = 1, hoch = 0, schritt = 0, ziel = 0, uhr = 0; int tun = 0; bool da = false, fort = false; };      // tun: 0 steht, 1 geht, 2 rennt oder fliegt, 3 schnuppert, sitzt oder pickt
enum class Tat : int { Nichts, Reden, Angebot, Schlafen, Zeichnen, Auslegen, Einpacken, Betteln, Automat, Verstecken, Pfand, WagenPlatz, Ausfahrt, Tuer, Raus, Mieten, Einrichten, Schmuecken, Plan, Aufraeumen, Haengen, Oeffnen, Wand, Versammlung, Kleider, Brett, Job, Portraet, Leihen, Abholen, Versteigern, Sorry, Brief, Holz, Frost, Entscheiden, Schluss, MalRede, Malort, Extra, Toepfern, TopfVerkauf, Drucken, Zufall, Gratulieren, Nachtgast, Streicheln, Spruehen, Ausstellung, Fensternacht };
struct Zwischenfall { Wer wer; const char* griff; const char* ruf; const char* tat; const char* titel; const char* dank; const char* pech; int lohn; int suppe; float von, bis; }; const std::vector<Zwischenfall>& zwischenfaelle();
struct Stil { int a = -1, b = -1; float staerke = 0, m[2]{}; int zahl = 0; };      // a, b = die zwei Merkmale, an denen man dich erkennt
struct Paar { Wer a, b; bool liebe; const char* los; const char* gut; const char* schlecht; }; const std::vector<Paar>& paare(); void lebenPlan(Wer w, const Variablen& v, std::vector<Station>& p);
struct Extra { Wer wer; const char* wenn; const char* knoten; const char* text; }; const std::vector<Extra>& extras();
struct TopfWunsch { Wer wer; const char* was; const char* form; Raum raum; vec3 m; float gross; }; const std::vector<TopfWunsch>& topfWuensche(); bool topfPasst(const TopfWunsch& t, const Topf& f); int bunt(const std::vector<Tupfer>& t);
struct EndeInfo { const char* name; const char* art; const char* grund; }; const std::array<EndeInfo, 9>& enden();
struct Tagseite { int tag = 0, bild = 0; std::string text; };
struct Nachher { int stand = 1; std::string text; };
struct Malort { Wer wer; int ab; Raum raum; vec3 m; float b, h; Papier papier; const char* tat; const char* ziel; const char* wunsch; Wer gegen = Wer::Ich; const char* wunsch2 = ""; const char* beide = ""; const char* neu = "Neu übermalen"; };     // ab = Kapitel, gegen = wer dieselbe Flaeche anders haben will
constexpr int MAL_EINZEL = 8;      // ab hier wollen zwei Leute dieselbe Wand
const std::vector<Malort>& malorte(); Rahmen malRahmen(int i); vec4 malFeld(int i, int w, int h); void wandBild(struct Werk& b, const Leinwand& l, vec4 f); float graffitiX(const struct Werk& b); Rahmen graffitiRahmen(float x);
struct Projekt { const char* id; const char* name; const char* warum; const char* wirkt; int preis; int ab; float x; Wer wer; }; const std::vector<Projekt>& projekte();      // Rivale.cpp
struct Moeglich { Tat tat = Tat::Nichts; int wer = 0; std::string text; };

struct Ereignis {
    enum T { Hinweis, Geld, Schreck, Kontrolle, Verkauft, Faden, NeuerTag, Pfand, Entkommen, Farbe, Ziel, Kapitel, Szene } typ; std::string text; int wer = 0; int zahl = 0;
};

struct Reaktion { std::string art; std::string text; float gefallen = 0; int wertCent = 0; };   // art = Spruchliste (bild_liebt ...)
struct Mischung { vec3 farbe{ 1 }; std::string name; };
struct Ziel { std::string text; int ist = 0, soll = 1; bool fertig() const { return ist >= soll; } };
enum class Lust { Nichts, Geschichte, Bitte, Zeit };      // was jemand heute von sich aus hat (Ruhe.cpp)
struct PlanZiel { std::string text; std::vector<float> x; int neben = 0; };      // x auf der Strasse, neben = kein Kapitelziel
struct KleidTeil { bool hut; int nr; const char* name; const char* text; int preis; Wer mag; };      // mag: diese Person zahlt dir darin etwas mehr
const std::vector<KleidTeil>& kleiderListe(); const KleidTeil& kleidTeil(bool hut, int nr); float kleidPlatz(bool hut, int nr);
struct Deko { enum { BILD = 0, TOPF, FOTO }; int art = 0, id = 0; vec3 p{ 6, 1.8f, 0 }; float gross = .8f, dreh = 0; int rahmen = 0, platz = 0; std::string datei; };      // p ab x0 vom Atelier; platz: 0 Wand, 1 Boden, 2 Regal, 3 eigenes Wandbrett
vec2 dekoMass(const Deko& d, float seiten); Rahmen dekoRahmen(const Deko& d, float seiten, int lage); void dekoAnWand(Deko& d, float seiten, vec2 ort); void dekoTopf(Deko& d, const Topf& t, vec3 auge, vec3 richtung, int atelier);      // Deko.cpp
struct AtelierTeil { int bit; const char* ding; const char* name; const char* wozu; int preis; };
const std::vector<AtelierTeil>& atelierTeile();
struct Handel { bool satt = false; int wer = 0, werk = -1, angebot = 0, wert = 0, budget = 0; int grenze = 0; bool letztes = false, erklaert = false; float geduld = 1; int runde = 0; std::string text; bool zuarm = false; };
struct Vorlage { Wer wer; const char* text; const char* wunsch; int lohn; const char* griff; float ort; };   // ein Zettel am Brett: griff leer = Bild gesucht
const std::vector<Vorlage>& vorlagen(); constexpr float BRETT_X = -33.5f; constexpr float PLAN_X[3] = { -47.4f, 14.2f, 63.2f };
struct Auktion { int werk = -1, gebot = 0, wer = 0, hammer = 0; float uhr = 0; bool ende = false; int grenze[WER_ANZAHL]{}; std::vector<int> rede; };
constexpr int SCHUELER = 500;      // Werk.an fuer Bilder vom Lehrling
struct Thema { const char* name; const char* wort; int zug[2]; }; const std::vector<Thema>& themen(); float themaPasst(const Thema& t, const struct Werk& b);
struct Schau { int thema = 0; std::vector<int> bilder, gaeste, punkte; float passt = 0, uhr = 0; int dran = 0, wer = 0, werk = 0, kauf = 0, verkauft = 0, summe = 0, fremde = 0, eintritt = 0; bool ende = false; std::string text; };
struct Erinnerung { const char* text; const char* wunsch; const char* farbe; };      // was jemand erzaehlt und wie ein Bild davon aussieht
const Erinnerung& erinnerung(Wer w);
enum class HandelAntwort { Ja, Nein, Beleidigt };

class Spiel {
public:
    bool ladeDialoge(std::string& fehler);
    void neu(uint32_t seed = 1);
    void update(float dt, const Steuerung& s, bool zeichnetGerade);
    float zeitFaktor = 1.f;

    // Zustand
    Variablen var; Dialoge dialoge; Spieler ich; Person leute[WER_ANZAHL];
    int cent = 0, tag = 1; float stunde = 7, regen = 0; float ruf = 0;
    std::vector<Werk> werke; int naechsteId = 1;
    std::vector<char> farben; int papier[int(Papier::ANZAHL)]{}; bool werkzeug[int(Werkzeug::ANZAHL)]{};
    int kleidung = 0, hut = 0; bool kleidungHat[KLEID_ZAHL]{ true }; bool hutHat[HUT_ZAHL]{ true }; int kleidFarbe[KLEID_ZAHL]{}, hutFarbe[HUT_ZAHL]{};
    void nimmKleid(bool istHut, int nr, int farbe, bool bezahlt); bool traegtLiebling(Wer w) const;
    bool wagen = false; float wagenX = 47; int wagenAusbau = 0;
    bool auslage = false; float auslageX = -44; bool auslageWagen = false; int auslageWerk[6]{ -1,-1,-1,-1,-1,-1 };
    bool satt = false; int hunger = 0; bool bettelt = false;
    float zoneFill[16]{};                 // laeuft weich hinterher
    float zugX = -999; std::vector<vec2> pfand; bool neuerTag = false;
    std::deque<Ereignis> ereignisse;
    std::vector<Mischung> misch;          // selbst gemischte Farben, hoechstens 8
    bool palette = false; int atelier = 0; int halle = 0; int feuer = 1;   // atelier: Bits aus atelierTeile()
    int nacht = 0;                        // wie viele Naechte geschlafen

    int phase() const { return stunde < 11 ? 0 : stunde < 17 ? 1 : stunde < 21 ? 2 : 3; }
    int zufall = -1; float zufallX = 0, zufallUhr = 0; void zufallStart(int i); void zufallTick(float dt); void zufallFertig(bool gut);      // was gerade auf der Strasse passiert (Zufall.cpp)
    // Laune im Viertel, Tiere, Nachtgestalten (Tiere.cpp)
    float laune = 0; std::array<Tier, 7> tiere; bool wuetend(Wer w) const; float launeZiel() const; static float tuerX(Wer w); void launeTick(float dt); void tiereTick(float dt); void nachtLeute(float dt); Wer nachtGast() const; std::string nachtRede(Wer w); void streicheln();
    float spannung() const;
    int vertrauen(Wer w) const { return var.get(std::string("v.") + profil(w).id); }
    void vertrauenPlus(Wer w, int n);
    bool kennt(Wer w) const { return var.get(std::string("kennt_") + profil(w).id) != 0; }
    Werk* werk(int id); const Werk* werk(int id) const;
    int eigeneBilder() const;
    const char* rufWort() const;

    std::vector<Moeglich> moeglich() const;     // wichtigste zuerst
    void aufheben();                            // Pfand
    void verstecken(bool an);
    void betteln(bool an);
    bool auslegen(const std::vector<int>& ids); // an der Decke oder am Wagen in der Naehe
    void einpacken();
    void schlafen();

    // Raeume und Geschichte (Fortschritt.cpp)
    Raum raum() const { return raumVonX(ich.pos.x); }
    std::string tuerZu(Raum r) const;           // leer = offen, sonst warum nicht
    void geheIn(Raum r); bool zuSehen(const Person& p, float x) const; void starteGang(Person& p, Raum tuer, bool innen, bool raus, int zu); bool gangTick(Person& p, float dt);
    int kapitel() const { return std::max(1, var.get("kapitel")); }
    const char* kapitelName() const;
    void dranMorgen(); void erlebt(Wer w); bool verschnaufen() const; Lust lust(Wer w) const; void ruheVars(); int extraRoh(Wer w) const;    // Ruhe.cpp
    std::vector<Ziel> ziele() const; std::vector<PlanZiel> planZiele() const;
    void pruefeZiele(bool still);
    int dreh() const { return std::max(1, var.get("dreh")); }
    int tagesArt() const; std::string tagesText() const;    // jeder Tag kann etwas Besonderes haben
    float gefaellt(Wer w, const Werk& b) const;
    void neuerDurchgang(uint32_t seed, int runde, int alterDreh);
    int streitOffen() const; std::string streitKnoten(Wer w) const; int malAufgabe() const; std::string malText() const; std::string malKnoten(Wer w) const; void malTaten(std::vector<Moeglich>& m, int wer) const; int malortFertig(int i, const Leinwand& l);    // Malorte.cpp
    // Ende.cpp: Kapitel 8 bis 10 und die neun Enden
    bool gegangen(Wer w) const; bool verletzt(Wer w) const; bool freund(Wer w) const; int zaehle(bool (Spiel::*f)(Wer) const) const;
    int endeNummer() const; Nachher nachher(Wer w) const; std::vector<Ziel> zieleSchluss() const; void schlussTaten(std::vector<Moeglich>& m, int wer) const;
    void hierVars(); void frostAbend(); int letzterAbend(); void stelle(Raum r, const std::vector<int>& l); bool winter() const { return kapitel() >= 8; }
    void versammle(Raum r, bool nurDabei);                   // stellt Leute fuer eine grosse Szene auf
    void szeneFertig();
    static float nachtWandX(int i) { static const float X[] = { -46.1f, 78.5f, 82.7f }; return X[i]; }   // passt zu Viertel::wandPlatz 6, 4, 5
    std::string teuerSatz(Wer w, int cent) const; std::string passtSatz(Wer w, int cent) const;
    bool draussenZu(Wer w) const;                            // Regen oder Nacht: bleibt drin

    // Kunst
    int fertig(const Leinwand& l, const std::string& titel);    // legt ein Werk an, gibt die id
    std::string titelVorschlag(const Gutachten& g) const;
    Reaktion reagiere(Wer w, const Werk& b, uint32_t zufall) const;
    int preisVorschlag(const Werk& b) const;
    int wertFuer(Wer w, const Werk& b) const;
    Handel handelStart(Wer w, int werkId);
    std::string erklaere(Handel& h);                            // ueber das Bild reden, kann den Wert heben
    HandelAntwort fordere(Handel& h, int cent);                 // verlangt einen Preis
    void verkaufe(Wer w, int werkId, int cent);
    void verschenke(Wer w, int werkId);

    // Abstand, Kauflust und andere Wege zu Geld (Arbeit.cpp)
    void abstand(float dt, int fest = -1, bool alleStehen = false); float freierPlatz(int raum, float x, float z, int ausser) const;
    int heuteGekauft(Wer w) const; bool mehrKauft(Wer w) const; float kaufLust(Wer w) const; std::string sattSatz(Wer w) const;
    std::vector<int> aushang() const; int lohnFuer(int n) const; bool nimmZettel(int n); AuftragErgebnis liefereBrett(int id); void jobFertig();
    bool magPortraet(Wer w) const; int portraetLohn(Wer w, const Gutachten& g) const; int portraetVoll(Wer w) const; void portraetFertig(Wer w, int id, int lohn);
    Wer wirt(Raum r) const; int leihZahl(Wer w) const; bool leihe(Wer w, int id); void holeLeihbilder(Wer w); void morgenGeld(); std::vector<std::string> post;   // post: Nachrichten am Morgen
    bool auktionstag() const; bool auktionOffen() const; Auktion auktionStart(int id); bool auktionWeiter(Auktion& a, float dt); std::string auktionRede(Auktion& a, int zug);

    // Naehe (Naehe.cpp)
    int naehe(Wer w) const; bool schwererTag(Wer w) const; std::string zeitKnoten(Wer w) const; std::string gemeinsam(Wer w) const; void zeitVerbracht(Wer w, const std::string& knoten); bool erinnerungGemalt(Wer w, int id);

    // Atelierleben.cpp
    int schuelerBild(); bool ausstellungGeht() const; std::string kommtNicht(Wer w) const; Schau schauStart(int thema, const std::vector<int>& bilder, const std::vector<int>& gaeste); bool schauWeiter(Schau& s, float dt); void besuchWaehlen(int wer); void besuchJetzt() { besuchUhr_ = 0; }
    // Graffiti.cpp
    bool spruehen = false; bool kannSpruehen(float x) const; int graffitiZahl() const; int graffitiFertig(const Leinwand& l, float x, bool erwischt); void graffitiWeg();
    void erlebnis(const char* was, int zahl = 0, const std::string& text = ""); void schreibeTagebuch(); std::vector<Tagseite> tagebuch;      // Tagebuch.cpp

    // Stil.cpp, Leben.cpp, Handwerk.cpp
    Stil stil() const; float stilPasst(const Werk& b, const Stil& s) const; std::string stilWort() const;
    int paarStand(int i) const; int extraFuer(Wer w) const; void extraFertig(const std::string& knoten);
    std::vector<Deko> deko; bool steht(const Topf& t) const; bool haengt(int werk) const; void dekoStart(); void dekoAufraeumen(); std::vector<Topf> toepfe; std::map<std::string, std::vector<Tupfer>> sachen; int tonOffen() const; void topfFertig(Topf& t, float sekunden, float anteil = -1, const std::vector<Tupfer>& farben = {}); int topfWert(const Topf& t, Wer w) const; int verkaufeTopf(Wer w); void bemalt(const std::string& ding, const std::vector<Tupfer>& t, float anteil = -1, const std::vector<Tupfer>& farben = {});
    int freude = 0, vertrauenVor_ = 0; void merkStart(); void merkNach(Wer w); Zug lieblingsfarbe(Wer w) const; void farbFreude(Wer w, float anteil); void farbFreude(Wer w, const std::vector<Tupfer>& t); void merkTaten(std::vector<Moeglich>& m, int wer) const; std::string gratuliere(Wer w);      // Merken.cpp, freude: wer sich gerade freut
    bool maraTag() const; bool maraDa() const; float maraStandX() const; void maraStrasse(Person& p, float dt); bool zuMara(Person& p); bool maraKunde(Person& p, float dt); void rivaleMorgen(); int projektBits() const { int b = 0, i = 0; for (auto& p : projekte()) b |= int(var.get(std::string("pj_") + p.id) != 0) << i++; return b; } bool projektBauen(int i);      // Rivale.cpp
    void stadtLeute(float dt); std::string stadtZu() const; void drucke(int id);      // Stadt.cpp
    void sagt(Wer w, const std::string& art) { sage(w, art); }

    // Auftraege: 0 keiner, 1 offen, 3 abgeliefert
    std::vector<Wunsch> auftragWuensche(Wer w, std::string* text = nullptr) const;
    AuftragErgebnis liefere(Wer w, int werkId);

    // Gespraeche
    void vorDialog(Wer w);
    void nachSchritt();            // Geldaenderungen aus dem Gespraech uebernehmen
    void nachDialog(Wer w);
    void setzeVars(); bool kaufe(int cent);          // zahlt, wenn genug da ist
    void gib(int cent);

    bool speichern(const std::string& ordner) const;
    bool laden(const std::string& ordner);
    static bool gibtStand(const std::string& ordner);
private:
    void besuchTick(float dt); float besuchUhr_ = 7; int besucher_ = 0; std::string besuchLos_;
    struct Erlebnis { std::string was; int zahl; std::string text; }; std::vector<Erlebnis> erlebt_; void graffitiMorgen(); void graffitiTick(float dt); float sprayUhr_ = 3; void merkMorgen(); void merkGruss(int i); void stilMorgen(); void stilGruss(int i); void lebenMorgen(); void lebenGruss(int i); void stadtMorgen(); int topfId_ = 0; float stadtUhr_ = 4;
    void raumTaten(std::vector<Moeglich>& m) const; Zug tagesFarbe() const;
    void bewegeLeute(float dt); void streife(float dt); void kunden(float dt); void geheZu(Person& p, float x, float z, float tempo, float dt);
    void sage(Wer w, const std::string& art); void neuerMorgen(); void naeheMorgen(); void naeheGruss(int i); void szenen(float dt); void sinnvollHin(int i, const Station& st, float dt);
    float grussRuhe_ = 0; float zufallPause_ = 40;      // grussRuhe_ zaehlt fuer alle Leute gemeinsam, laeuft also etwa zehnmal so schnell
 int zufallTag_ = -1;
    Rng rng_{ 7 }; int geldVor_ = 0; float kundenUhr_ = 8, zugUhr_ = 30, alarm_ = 0, ruhe_ = 0; uint32_t seed_ = 1;
    float zielUhr_ = 0; std::vector<char> zielAlt_; int zielKap_ = 0; std::string szeneAktiv_; int kundeRund_ = 0;
    bool launeDa_ = false, tierNah_ = false; int tierTag_ = -1; float stillUhr_ = 0;
    struct Vorher { bool da = false; int raum = 0; float x = 0; } vorher_[WER_ANZAHL];
    int tagesVertrauen_[WER_ANZAHL]{};
};
