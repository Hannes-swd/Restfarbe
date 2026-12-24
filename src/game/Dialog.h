#pragma once
#include "core/Basis.h"
#include <map>
#include <memory>
// Gespraeche stehen in data/dialoge/*.txt, das Format ist in BAUPLAN.md beschrieben.
// Zusaetzlich zum Bauplan versteht das System:
//   {bedingung} vor jeder Anweisung (Zeile, Effekt, Aktion), nicht nur vor Wahlen
//   ~ x = tag+6            rechts darf gerechnet werden (Zahlen, Variablen, + und -)
//   -> a | b | c           reihum ein anderer Knoten (merkt sich das in den Variablen "_dreh....")
//   @extern knoten ...     diese Knoten startet das Spiel selbst (z.B. kontrolle)
//   Eine Wahl ohne Sprung laeuft nach der Wahlliste weiter.
struct Variablen {
    std::map<std::string, int> v;
    int get(const std::string& k) const { auto it = v.find(k); return it == v.end() ? 0 : it->second; }
    void set(const std::string& k, int x) { v[k] = k.rfind("v.", 0) == 0 ? std::clamp(x, -100, 100) : x; }   // Vertrauen bleibt in -100..100
    void add(const std::string& k, int x) { set(k, get(k) + x); }
};
bool bedingung(const std::string& ausdruck, const Variablen& v, std::string* fehler = nullptr);

struct DialogZeile { std::string wer, miene, text; };

// Szenen, die man nur zur richtigen Zeit am richtigen Ort sieht: "@szene knoten ort von bis bedingung wer,wer"
struct SzenenPlan { std::string datei, knoten, ort, bed; float von = 0, bis = 25; std::vector<std::string> wer; int zeile = 0; };

class Dialoge {
public:
    Dialoge(); ~Dialoge();
    bool laden(const std::string& ordner, std::string& fehler);
    bool hatKnoten(const std::string& person, const std::string& knoten) const;
    std::string spruch(const std::string& person, const std::string& art, uint32_t zufall) const;   // aus "%% art"-Listen, leer wenn keiner
    std::string auftrag(const std::string& person) const;   // Rohtext: "blau>=0.5 ruhig>=0.4 bunt<0.5 | Kurzbeschreibung", leer wenn keiner
    std::vector<SzenenPlan> szenen() const;
    std::vector<std::string> pruefe() const;          // tote Verweise, unerreichbare Knoten, unbekannte Mienen/Aktionen
    struct Daten; std::unique_ptr<Daten> d;
};

class Gespraech {
public:
    enum class Art { Zeile, Wahl, Aktion, Ende };
    void start(const Dialoge& d, const std::string& person, const std::string& knoten, Variablen& v);   // knoten "" = Einstiegsregeln
    Art art() const { return art_; }
    const DialogZeile& zeile() const { return zeile_; }
    const std::vector<std::string>& wahlen() const { return wahlText_; }
    const std::vector<std::string>& hinweise() const { return hinweise_; }   // je Wahl, leer wenn keiner
    void weiter();                       // nach einer Zeile
    void waehle(int i);                  // nach einer Wahl
    const std::string& aktion() const { return aktion_; }    // z.B. "zeigen" oder "farbe werkrot"
    void aktionFertig(int ergebnis);     // setzt Variable "ergebnis" und laeuft weiter
    const std::string& person() const { return person_; }
private:
    void lauf();
    bool springe(const std::string& ziel);
    const Dialoge* d_ = nullptr; Variablen* v_ = nullptr; std::string person_, knoten_; size_t pos_ = 0;
    Art art_ = Art::Ende; DialogZeile zeile_; std::vector<std::string> wahlText_, hinweise_; std::vector<size_t> wahlIdx_; std::string aktion_; std::vector<std::string> spur_;
public:
    const std::string& knoten() const { return knoten_; }                  // aktueller Knoten (Tests, Fehlersuche)
    const std::vector<std::string>& spur() const { return spur_; }         // alle Knoten seit start(), der Reihe nach
};
