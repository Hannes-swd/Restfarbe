#pragma once
#include "core/Basis.h"
#include <memory>
// Jeder Klang wird im Code erzeugt, es gibt keine Audiodateien.
enum class Klang : int { Auswahl, Bestaetigen, Blaettern, Muenze, MuenzeWeg, Tuer, Automat, Bellen, Zug, Faden, Farbe, Schreck, Verlust, Freude, Sprung,
    Miau, Schnurren, Schnuppern, Flattern, Kraehe, Donner, Bahn, Kamera, Ratsche, Wischen, Nadel, Kiste, Giessen, Reissen, Hammer, Funk, Matsch, Kapitel, ANZAHL };
enum class Boden : int { Stein, Nass, Schnee, Holz };
struct Umgebung {
    float stunde = 12, regen = 0;
    float feuer = 0, waesche = 0, kanal = 0, schrott = 0, bogen = 0;   // Naehe 0..1
    float spannung = 0;                 // Nachtschicht ist nah
    float freund[8]{};                  // 0..1 in der Reihenfolge Brzoska..Juri: jede Freundschaft bringt ein Instrument
    float laune = 0;                    // -1 alle wuetend .. 1 alle froh: Tempo, Tonart, Wind
    float schnee = 0, stadt = 0, innen = 0;            // Winter; Innenstadt (eigenes Lied); 1 = im Haus, draussen klingt gedaempft
    float uhr = 0, radio = 0, naeh = 0, menge = 0;     // Wanduhr, Radio, Naehmaschine, Stimmengewirr
    float fest = 0;                     // grosser Abend: alle Instrumente zugleich
    bool atelier = false;               // am Zeichnen: Musik wird leiser und ruhiger
};
class Ton {
public:
    Ton(); ~Ton();
    bool start();                       // Soundkarte oeffnen; false = Spiel laeuft stumm weiter
    void lautstaerke(float gesamt, float musik, float geraeusch, float stimme = 1, float umwelt = 1, float schritte = 1);
    void umgebung(const Umgebung& u);   // jedes Bild
    void kreide(float tempo01, int werkzeug, float druck);   // jedes Bild, tempo 0 = still; werkzeug wie enum Werkzeug, 5 = Feder
    void schritt(float pan, bool rennen, Boden boden, float laut = 1);
    void murmeln(int wer, float betonung);   // eine Silbe in der Stimme dieser Person (0 = Ich ... 8 = Juri)
    void spiele(Klang k, float pan = 0, float laut = 1);
    void render(float* stereo, int frames);  // 48 kHz, auch fuer Tests ohne Soundkarte
private:
    struct Innen; std::unique_ptr<Innen> d;
};
