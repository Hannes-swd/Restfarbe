#pragma once
#include "game/Leute.h"
#include "world/Raum.h"
#include <deque>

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
    int angebotWerk = -1, angebotCent = 0;
    float bettelPause = 0, spruchPause = 0;
};

struct Spieler { vec3 pos{ -52, 0, 0 }; float yaw = 40, schritt = 0; Tun tun = Tun::Stehen; bool versteckt = false; float puste = 1; bool erschoepft = false; };
struct Steuerung { float x = 0, z = 0; bool rennen = false; };

enum class Tat : int { Nichts, Reden, Angebot, Schlafen, Zeichnen, Auslegen, Einpacken, Betteln, Automat, Verstecken, Pfand, WagenPlatz, Ausfahrt, Tuer, Raus, Mieten, Einrichten, Aufraeumen, Haengen, Oeffnen, Wand, Versammlung, Kleider, Brett, Job, Portraet, Leihen, Abholen, Versteigern };
struct Moeglich { Tat tat = Tat::Nichts; int wer = 0; std::string text; };

struct Ereignis {
    enum T { Hinweis, Geld, Schreck, Kontrolle, Verkauft, Faden, NeuerTag, Pfand, Entkommen, Farbe, Ziel, Kapitel, Szene } typ; std::string text; int wer = 0; int zahl = 0;
};

struct Reaktion { std::string art; std::string text; float gefallen = 0; int wertCent = 0; };   // art = Spruchliste (bild_liebt ...)
struct Mischung { vec3 farbe{ 1 }; std::string name; };
struct Ziel { std::string text; int ist = 0, soll = 1; bool fertig() const { return ist >= soll; } };
struct KleidTeil { bool hut; int nr; const char* name; const char* text; int preis; Wer mag; };      // mag: diese Person zahlt dir darin etwas mehr
const std::vector<KleidTeil>& kleiderListe(); const KleidTeil& kleidTeil(bool hut, int nr); float kleidPlatz(bool hut, int nr);
struct AtelierTeil { int bit; const char* ding; const char* name; const char* wozu; int preis; };
const std::vector<AtelierTeil>& atelierTeile();
struct Handel { bool satt = false; int wer = 0, werk = -1, angebot = 0, wert = 0, budget = 0; int grenze = 0; bool letztes = false, erklaert = false; float geduld = 1; int runde = 0; std::string text; bool zuarm = false; };
struct Vorlage { Wer wer; const char* text; const char* wunsch; int lohn; const char* griff; float ort; };   // ein Zettel am Brett: griff leer = Bild gesucht
const std::vector<Vorlage>& vorlagen(); constexpr float BRETT_X = -33.5f;
struct Auktion { int werk = -1, gebot = 0, wer = 0, hammer = 0; float uhr = 0; bool ende = false; int grenze[WER_ANZAHL]{}; std::vector<int> rede; };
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
    void geheIn(Raum r);
    int kapitel() const { return std::max(1, var.get("kapitel")); }
    const char* kapitelName() const;
    std::vector<Ziel> ziele() const;
    void pruefeZiele(bool still);
    int dreh() const { return std::max(1, var.get("dreh")); }
    int tagesArt() const; std::string tagesText() const;    // jeder Tag kann etwas Besonderes haben
    float gefaellt(Wer w, const Werk& b) const;
    void neuerDurchgang(uint32_t seed, int runde, int alterDreh);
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
    void raumTaten(std::vector<Moeglich>& m) const; Zug tagesFarbe() const;
    void bewegeLeute(float dt); void streife(float dt); void kunden(float dt); void geheZu(Person& p, float x, float z, float tempo, float dt);
    void sage(Wer w, const std::string& art); void neuerMorgen(); void szenen(float dt); void sinnvollHin(int i, const Station& st, float dt);
    Rng rng_{ 7 }; int geldVor_ = 0; float kundenUhr_ = 8, zugUhr_ = 30, alarm_ = 0, ruhe_ = 0; uint32_t seed_ = 1;
    float zielUhr_ = 0; std::vector<char> zielAlt_; int zielKap_ = 0; std::string szeneAktiv_; int kundeRund_ = 0;
    struct Vorher { bool da = false; int raum = 0; float x = 0; } vorher_[WER_ANZAHL];
    int tagesVertrauen_[WER_ANZAHL]{};
};
