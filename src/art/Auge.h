#pragma once
#include "art/Leinwand.h"
#include <array>
// "Das Auge": sieht sich ein Bild an, ganz ohne KI-Dienst. Misst Pixel UND wie gearbeitet wurde.
enum Zug : int { Z_dunkel, Z_hell, Z_bunt, Z_ruhig, Z_wild, Z_warm, Z_kalt, Z_detail, Z_leer, Z_flaechig, Z_rot, Z_orange, Z_gelb, Z_gruen, Z_blau, Z_violett, Z_symmetrie, Z_kontrast, ZUG_ANZAHL };
const char* zugName(int z);                 // "dunkel", "hell", ... (so heissen sie auch in Auftraegen)
int zugIndex(const std::string& name);

struct Gutachten {
    std::array<float, ZUG_ANZAHL> zug{};    // jeweils 0..1
    float koennen = 0;                      // 0..100 Aufbau, Formen, Kontrast, Farben
    float muehe = 0;                        // 0..100 echte Malzeit, Striche, Vielfalt
    float wert = 0;                         // 0..100 zusammen
    float bedeckt = 0;                      // 0..1
    float aktivSekunden = 0; int striche = 0; int farben = 0; int formen = 0;
    bool leer = false, faul = false, gekritzel = false, kopie = false;
    std::array<uint8_t, 192> signatur{};    // 16x12 Miniatur zum Vergleichen
    std::vector<std::string> notizen;       // kurze ehrliche Saetze ("Du hast 2 Minuten gewartet, aber nur 9 Sekunden gemalt.")
};
Gutachten begutachte(const Leinwand& l, const std::vector<std::array<uint8_t, 192>>& fruehere);

struct Wunsch { int zug = 0; float min = 0.5f; bool nicht = false; };   // nicht: Zug muss UNTER min bleiben
struct AuftragErgebnis { bool erfuellt = false; std::vector<bool> einzeln; };
AuftragErgebnis pruefeAuftrag(const Gutachten& g, const std::vector<Wunsch>& w);
