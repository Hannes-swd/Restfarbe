#pragma once
// Privat fuer src/art: ein grosser Bogen je Papiersorte, aus dem jedes Blatt geschnitten wird
#include "art/Leinwand.h"
struct Bogen {
    int w = 0, h = 0;
    std::vector<float> korn;      // Hoehe des Korns 0..1, gleich verteilt (0.3 heisst: 30 % liegen tiefer)
    std::vector<vec3> ton;        // Papierfarbe mit Fasern und Flecken, noch ohne Schatten
};
const Bogen& papierBogen(Papier p);
constexpr uint32_t PAPIER_SCHNITTE = 64;
// Stelle im Bogen fuer Pixel x,y eines Blatts mit Schnitt 0..63
int bogenStelle(const Bogen& b, uint32_t schnitt, int x, int y, int w, int h);
float papierRelief(Papier p);     // wie stark das Korn Schatten wirft
