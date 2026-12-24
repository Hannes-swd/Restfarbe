#pragma once
// Privat fuer src/art: alle Messwerte, aus denen das Auge sein Urteil baut (kunst_test zeigt sie zum Eichen)
#include "art/Leinwand.h"
#include <array>
struct Feld {
    vec3 lab{ 0 };                  // was man sieht (L 0..100)
    float deck = 0;                 // wie viel davon bemalt ist 0..1
    float bunt = 0;                 // Saettigung des Pigments
    vec3 pig{ 0 };                  // Lab des Pigments allein, ohne Papier
    std::array<float, 6> ton{};     // Anteil rot, orange, gelb, gruen, blau, violett
};
struct Messung {
    int w = 0, h = 0; std::vector<Feld> f;          // verkleinertes Bild, 160 Felder breit
    // Flaeche und Farbe
    float bedeckt = 0, mittelL = 0, spanne = 0, bunteFlaeche = 0, tonVielfalt = 1, farbKlang = 0, tonStufen = 0;
    std::array<float, 6> farbFlaeche{}, farbAnteil{}; float warmFlaeche = 0, warmAnteil = 0, kaltFlaeche = 0, kaltAnteil = 0;
    int farben = 0; bool hellAufDunkel = false;
    // Struktur
    float unruhe = 0, tief = 0, zusammenhang = 0, kantenAnteil = 0, richtungen = 0, ordnung = 0, ruhigeFlaeche = 0, spiegel = 0;
    int formen = 0, linien = 0; float formenWert = 0, fest = 0, loecher = 0;
    // Aufteilung
    float aufbau = 0, schief = 0, rang = 0; int ortX = 1, ortY = 1; int blickX = 1, blickY = 1, blickFarbe = -1; float blickStark = 0, blickAnteil = 1;   // wo das Auge zuerst landet
    // Arbeitsweise
    float arbeit = 0, weg = 0, striche = 0, ruhigeStriche = 0, vielfalt = 0, hektik = 0, wirr = 0, eile = 0, chaos = 0; int kehren = 0, kurze = 0;
    float aehnlich = 0;
};
Messung messe(const Leinwand& l);
vec3 rgbZuLab(vec3 c);
float bildGleichheit(const std::array<uint8_t, 192>& a, const std::array<uint8_t, 192>& b, bool gespiegelt);   // 0..1
std::array<float, 6> farbArt(vec3 lab);             // weiche Zuordnung zu den sechs Farbwoertern
