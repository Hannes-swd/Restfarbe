#pragma once
#include "Orchester.h"
#include "Ton.h"
// Endlose Musik. Alles bleibt in den weissen Tasten, nur der Grundton wandert mit der Tageszeit:
// Morgen F lydisch, Tag G mixolydisch, Abend D dorisch, Nacht A aeolisch. Das Motiv (Stufen 1 5 6 5) bleibt gleich.
namespace tn {
int tagesphase(float stunde);                   // 0 Morgen, 1 Tag, 2 Abend, 3 Nacht
int klanglage(const Umgebung& u);               // wie tagesphase, aber 4 = Innenstadt; sind alle wuetend, bleibt es bei der dunklen Nachtleiter
class Musik {
public:
    explicit Musik(uint32_t seed = 1);
    void block(const Umgebung& u, float zurueck, Bus& b);     // zurueck 0..1: macht Platz fuer Sprache und Zeichenklaenge
    uint32_t solo = ~0u;                        // nur fuer Tests: Bit je Instrument
    int grundton() const { return tonika; }     // Midi
    int abschnitt() const { return zaehler; }
private:
    struct Ton_ { float beat = 0, dauer = 0, laut = 0, biege = 0; int inst = 0, midi = 0, art = 0; };
    struct Phrase { int n = 0; struct { float beat, dauer; int wert; } t[48]{}; };   // wert: Leiterplatz (C0 = 0), bei Motiven Stufe
    static Phrase lies(const char* s);
    void plane(const Umgebung& u);
    void setze(int inst, float beat, int midi, float laut, float dauer, int art = 0, float biege = 0);
    void melodie(const Phrase& p, bool stufen, int inst, float von, float bis, float laut);
    void begleitung(const bool* an, const char* akkorde, int takte, bool melodieRuht);
    Orchester orch; Rauschen rn;
    Phrase motiv[8], lied[10];
    std::array<Ton_, 640> noten; int nNoten = 0, naechste = 0;
    std::array<Ton_, 96> mel; int nMel = 0;     // Melodie des Abschnitts, fuer Echos
    float beat = 0, laenge = 0, bpm = 60, warte = 1.6f; int zaehler = 0, phase = -1, tonika = 62, tonPlatz = 29, neu = -1; bool atelier = false;
    int harmAlt[3] = { 57, 62, 65 }, pause[8]{}, ein[8]{}, raus[8]{};      // ein, raus: Takte, in denen ein Freund mitspielt
    float gesehen[8]{};
    Rampe staerke[INST_N], hell, laut; Tief tl[2], tr[2], tl2[2], tr2[2];
    // Puls bei Gefahr
    float pp = 0, ph = 0, pLaut = 0, pBeat = 0; int pn = 1 << 20; Tief pt; Rampe spann;
};
}  // namespace tn
