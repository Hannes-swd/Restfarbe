#pragma once
#include "core/Basis.h"
#include <memory>
// Jeder Klang wird im Code erzeugt, es gibt keine Audiodateien.
enum class Klang : int { Auswahl, Bestaetigen, Blaettern, Muenze, MuenzeWeg, Tuer, Automat, Bellen, Zug, Faden, Farbe, Schreck, Verlust, Freude, Sprung, ANZAHL };
struct Umgebung {
    float stunde = 12, regen = 0;
    float feuer = 0, waesche = 0, kanal = 0, schrott = 0, bogen = 0;   // Naehe 0..1
    float spannung = 0;                 // Nachtschicht ist nah
    float freund[8]{};                  // 0..1 in der Reihenfolge Brzoska..Juri: jede Freundschaft bringt ein Instrument
    bool atelier = false;               // am Zeichnen: Musik wird leiser und ruhiger
};
class Ton {
public:
    Ton(); ~Ton();
    bool start();                       // Soundkarte oeffnen; false = Spiel laeuft stumm weiter
    void lautstaerke(float gesamt, float musik, float geraeusch);
    void umgebung(const Umgebung& u);   // jedes Bild
    void kreide(float tempo01, int werkzeug, float druck);   // jedes Bild, tempo 0 = still; werkzeug wie enum Werkzeug
    void schritt(float pan, bool rennen, bool nass);
    void murmeln(int wer, float betonung);   // eine Silbe in der Stimme dieser Person (0 = Ich ... 8 = Juri)
    void spiele(Klang k, float pan = 0, float laut = 1);
    void render(float* stereo, int frames);  // 48 kHz, auch fuer Tests ohne Soundkarte
private:
    struct Innen; std::unique_ptr<Innen> d;
};
