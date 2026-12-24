#pragma once
#include "Orchester.h"
#include "Ton.h"
// Einzelne Klaenge und Schritte: feste Zahl von Plaetzen, jeder mit Schlagliste, zwei schwingenden Koerpern und Reibung
namespace tn {
class Effekte {
public:
    Effekte();
    void spiele(Klang k, float pan, float laut);
    void schritt(float pan, bool rennen, Boden boden, float laut);
    void block(Bus& b);
    float platz() const { return platzHalt; }      // 0..1: Musik soll zuruecktreten
private:
    struct Stoss { int n; float s; int was; };     // was: 1 Koerper a, 2 Koerper b (0..3), 4 Koerper b (4..7), 8 Reibung f1, 16 Reibung f2
    struct Platz {
        bool an = false; int art = 0, n = 0, ende = 0, nStoss = 0, naechst = 0; float pan = 0, panZiel = 0, laut = 1, hall = 0.2f, raus = 1, dRaus = 0;
        Stoss st[72]{}; Modi<8> a, b; Svf f1, f2, f3; Tief t1; float e1 = 0, e2 = 0, d1 = 0, d2 = 0, p = 0, p2 = 0, h = 0, x = 0, y = 0;
        void stoss(float sek, float s, int was) { if (nStoss < 72) st[nStoss++] = { int(sek * SR), s, was }; }
    };
    struct Note { int warte = -1, inst = 0, midi = 0, art = 0; float laut = 0, dauer = 0, biege = 0; };
    Platz& neu(int art, float sek, float pan, float laut, float hall);
    void note(float nach, int inst, int midi, float laut, float dauer, float biege = 0);
    std::array<Platz, 30> pl; std::array<Note, 40> no; Orchester orch{ 77 }; Rampe voll[INST_N];
    Rauschen rn{ 31 }, zf{ 32 }; float platzHalt = 0, platzZeit = 0; bool links = false;
};
}  // namespace tn
