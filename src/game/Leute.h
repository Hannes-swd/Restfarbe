#pragma once
#include "art/Auge.h"
#include "game/Dialog.h"
#include "people/Figur.h"
#include <array>
// Wer die Leute sind: Geschmack, Geldbeutel, Tagesablauf. Alles von Hand festgelegt.
struct Profil {
    Wer wer; const char* id; const char* name; const char* kurz;   // kurz: eine Zeile fuers Skizzenbuch
    std::array<float, ZUG_ANZAHL> geschmack{};  // -1..1 pro Merkmal
    int budgetCent = 500;                       // so viel gibt die Person hoechstens fuer ein Bild aus
    float geiz = 0.7f;                          // erstes Angebot als Anteil vom wahren Wert
    float tempo = 1.2f;                         // m/s
    float rufGewicht = 1.f;                     // wie sehr es zaehlt, wenn diese Person ein Bild hat
    int wandPlatz = -1;                         // wo gekaufte Bilder draussen haengen (Viertel::wandPlatz), -1 nirgends
    int raum = 0;                               // enum Raum: hier wohnt oder arbeitet die Person
    float raumX = 0; Tun raumTun = Tun::Stehen;
};
const Profil& profil(Wer w);
Wer werVonId(const std::string& id);             // Wer::ANZAHL wenn unbekannt

struct Station { float bis; float x, z; Tun tun; float yaw; bool drin; float hoch; };   // bis = Spielstunde
std::vector<Station> tagesplan(Wer w, int tag, const Variablen& v);

float gefallen(const Profil& p, const Gutachten& g);     // -1..1
std::vector<Wunsch> leseWuensche(const std::string& roh, std::string* beschreibung = nullptr);   // "blau>=0.5 bunt<0.4 | Text"
