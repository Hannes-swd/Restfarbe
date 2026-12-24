#pragma once
#include "Dsp.h"
// Zeichengeraeusch: Reibung auf Papier. Folgt Tempo und Druck, bleibt weich und ermuedet nicht.
namespace tn {
class Kratzen {
public:
    Kratzen();
    void block(float tempo, int werkzeug, float druck, Bus& b);
private:
    struct Satz { float mitte, hub, guete, korn, dichte, koernung, tief, oben, laut; };
    static const Satz SATZ[5];
    float w[9]{}; bool erst = true, lief = false;             // aktueller Klangsatz, gleitet beim Werkzeugwechsel
    Rampe v, dr, pegel, mitte; Rauschen rn{ 61 }, zf{ 62 }; Svf leib, korn, breite, wumm; Tief rau, langsam, oben[2]; Modi<4> tisch; float zeit = 0, muede = 0, welle = 0, wz = 0;
};
}  // namespace tn
