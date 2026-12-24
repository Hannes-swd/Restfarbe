#include "Musik.h"

namespace tn {
int tagesphase(float s) { s = std::fmod(s + 48.f, 24.f); return s < 6.f ? 3 : s < 11.f ? 0 : s < 17.f ? 1 : s < 21.f ? 2 : 3; }

int klanglage(const Umgebung& u) { return u.stadt > 0.5f ? 4 : u.laune < -0.45f ? 3 : tagesphase(u.stunde); }

static int leiter(int platz) { static constexpr int H[7] = { 0, 2, 4, 5, 7, 9, 11 }; return 12 * (platz / 7 + 1) + H[platz % 7]; }   // weisse Tasten
static int buchstabe(char c) { return c == 'C' ? 0 : c == 'D' ? 1 : c == 'E' ? 2 : c == 'F' ? 3 : c == 'G' ? 4 : c == 'A' ? 5 : 6; }

struct Tagesklang { int tonika; float bpm, laut, hell; const char* a; const char* a2; const char* b; };
static const Tagesklang TAG[5] = {
    { 7 * 4 + 3, 69, 0.95f, 7000, "FCGFFGCF", "FCGFFGCD", "DCFGAGFC" },     // Morgen: F lydisch, offen
    { 7 * 4 + 4, 75, 0.90f, 6500, "GCFGGCDG", "GCFGGCDE", "CGFCECDG" },     // Tag: G mixolydisch, trottet
    { 7 * 4 + 1, 62, 1.00f, 5000, "DGCDDGAD", "DGCDDGAF", "FCGDFAGD" },     // Abend: D dorisch
    { 7 * 3 + 5, 54, 0.95f, 3600, "ACGAADEF", "ACGAADEA", "FGAADFEA" },     // Nacht: A aeolisch, dunkel
    { 7 * 4 + 0, 88, 0.90f, 7500, "CFGCCFGC", "CFGCAFGC", "AFCGFCDG" },     // Innenstadt: C dur, hat es eilig
};
// Motiv in Stufen (0 = Stufe unter dem Grundton, 8 = Oktave). '-' ist Luft. Drei Schlaege je Takt.
static const char* MOTIV[8] = {
    "1:1.5 5:.5 6:1 5:2 -:1 3:.5 4:.5 2:1 -:1 1:2 -:1 1:1.5 5:.5 7:1 6:1 4:1 -:1 5:.5 3:.5 2:1 0:1 1:2 -:1",
    "1:1.5 5:.5 6:1 5:1 -:2 3:.5 4:.5 2:1 -:1 -:3 1:1 -:.5 5:.5 7:1 6:1.5 5:.5 4:1 5:.5 3:.5 2:1 -:1 1:2 -:1",      // zoegert
    "1:1 1:.5 5:.5 6:1 5:.5 6:.5 5:1 -:1 3:.5 4:.5 2:.5 4:.5 2:1 1:1 -:2 1:1 1:.5 5:.5 8:1 7:.5 6:.5 4:1 -:1 5:.5 3:.5 2:1 0:1 -:1.5 1:1.5",   // stolpert, Schluss kommt zu spaet
    "1:1.5 5:.5 6:1 5:3 -:3 -:3 1:1.5 5:.5 7:1 6:3 -:3 -:1 1:2",                                                    // nur die Frage
    "5:1.5 6:.5 5:1 1:2 -:1 2:.5 4:.5 3:1 -:1 1:2 -:1 5:1 7:.5 6:.5 5:1 4:1 6:1 -:1 2:1 3:.5 2:.5 0:1 1:2 -:1",      // vom Ende her gedacht
    "1:3 5:3 6:2 5:1 -:3 3:3 4:1 2:2 1:3 -:3",                                                                       // ganz breit, wie im Schnee
    "1:.5 5:.5 1:.5 5:.5 6:1 5:1 3:1 -:1 3:.5 4:.5 3:.5 4:.5 2:1 1:1 -:2 1:.5 5:.5 1:.5 5:.5 7:1 8:1 6:1 -:1 5:.5 4:.5 3:.5 2:.5 0:1 1:2 -:1",      // kreiselt
    "8:1 7:.5 6:.5 5:1 6:2 -:1 4:1 3:.5 2:.5 3:1 5:2 -:1 8:1 7:.5 6:.5 4:1 5:1 3:1 -:1 2:1.5 0:.5 1:1 -:3",          // von oben herunter
};
static const char* LIED[10] = {
    "A4:1.5 F4:.5 A4:1 G4:2 -:1 C5:1.5 A4:.5 F4:1 G4:2 -:1 C5:1 B4:.5 A4:.5 E5:1 D5:2 -:1 C5:.5 A4:.5 F4:1 A4:1 G4:2 -:1",
    "E5:1 D5:.5 C5:.5 E5:1 D5:1 B4:1 -:1 C5:.5 C5:.5 A4:1 F4:1 G4:2 -:1 B4:1 E5:.5 D5:.5 B4:1 C5:1 E5:1 -:1 D5:.5 C5:.5 A4:1 F4:1 -:1 G4:2",
    "A4:2 C5:1 C5:.5 G4:.5 E4:1 -:1 D4:1.5 G4:.5 B4:1 A4:2 -:1 C5:1.5 A4:.5 F4:1 E4:1 C5:1 -:1 B4:1 A4:.5 G4:.5 F4:1 D4:2 -:1",
    "C4:1.5 A3:.5 F4:1 D4:2 -:1 E4:1 C4:1 -:1 -:3 F4:1.5 E4:.5 D4:1 C4:2 -:1 B3:1 E4:1 D4:.5 B3:.5 A3:2 -:1",
    "E5:.5 C5:.5 A4:1 C5:1 A4:.5 C5:.5 F5:1 C5:1 E5:1.5 G5:.5 -:1 D5:1 B4:1 G4:1 A4:.5 A4:.5 C5:1 A4:1 G4:1 C5:1 -:1 D5:.5 F5:.5 A5:1 F5:1 D5:2 -:1",
    // die zweiten Strophen, gleiche Akkorde
    "A4:1 F4:1 A4:1 G4:2 E4:1 A4:.5 C5:.5 F5:2 D5:1.5 B4:.5 -:1 C5:1 E5:1 C5:1 B4:1 D5:2 C5:.5 A4:.5 F4:1 A4:1 G4:2 -:1",
    "E5:1.5 G5:.5 E5:1 D5:1 B4:1 -:1 C5:.5 A4:.5 C5:1 A4:1 G4:2 -:1 B4:.5 E5:.5 G5:1 E5:1 C5:1 E5:1 -:1 D5:.5 F5:.5 D5:1 A4:1 B4:1 G4:1 -:1",
    "C5:1 A4:2 G4:1 E4:1 G4:1 B4:1.5 D5:.5 -:1 A4:2 -:1 A4:1 C5:1 F5:1 E5:2 C5:1 D5:1 B4:.5 G4:.5 B4:1 A4:1 D4:1 -:1",
    "A3:1 C4:1 F4:1 D4:2 -:1 E4:1 C4:1 A3:1 -:1 E4:1 A4:1 F4:1.5 D4:.5 A3:1 C4:2 -:1 B3:1 E4:.5 D4:.5 B3:1 A3:2 -:1",
    "C5:1 E5:.5 D5:.5 C5:1 A4:2 -:1 G4:.5 C5:.5 E5:1 G5:1 D5:2 -:1 F5:1 E5:.5 C5:.5 A4:1 E5:1 C5:1 -:1 F5:1 D5:1 A4:1 B4:.5 D5:.5 G4:1 -:1",
};

Musik::Phrase Musik::lies(const char* s) {
    Phrase p; float t = 0;
    while (*s) {
        while (*s == ' ') ++s;
        if (!*s) break;
        int w = -100;
        if (*s == '-') ++s;
        else if (*s >= 'A' && *s <= 'G') { w = buchstabe(*s) + 7 * (s[1] - '0'); s += 2; }
        else { w = 0; while (*s >= '0' && *s <= '9') w = w * 10 + (*s++ - '0'); }
        ++s; float d = 0, st = 0;               // ':' und Laenge
        for (; *s && *s != ' '; ++s) { if (*s == '.') st = 0.1f; else if (st > 0) { d += float(*s - '0') * st; st *= 0.1f; } else d = d * 10.f + float(*s - '0'); }
        if (w > -100 && p.n < 48) { p.t[p.n].beat = t; p.t[p.n].dauer = d; p.t[p.n].wert = w; ++p.n; }
        t += d;
    }
    return p;
}

Musik::Musik(uint32_t seed) : orch(seed + 11), rn(seed + 3) {
    for (int i = 0; i < 8; ++i) motiv[i] = lies(MOTIV[i]);
    for (int i = 0; i < 10; ++i) lied[i] = lies(LIED[i]);
    pt.set(210.f); hell.a = hell.b = 5000.f; laut.a = laut.b = 1.f;
}

void Musik::setze(int inst, float b, int midi, float l, float dauer, int art, float biege) {
    if (nNoten >= int(noten.size()) || !(solo >> inst & 1u)) return;
    static constexpr float LOCKER[INST_N] = { .022f, .02f, .018f, .03f, .012f, .012f, .03f, .002f, .035f };     // Sandmann spielt auf den Punkt, Juri nicht
    Ton_& t = noten[nNoten++]; t.beat = std::max(0.f, b + rn.tick() * LOCKER[inst]); t.inst = inst; t.midi = midi; t.laut = l * rn.um(inst == KLAVIER ? 0.05f : 0.13f); t.dauer = dauer; t.art = art; t.biege = biege;
}

void Musik::melodie(const Phrase& p, bool stufen, int inst, float von, float bis, float l) {
    for (int i = 0; i < p.n; ++i) {
        const auto& t = p.t[i]; if (t.beat < von || t.beat >= bis) continue;
        int m = leiter(stufen ? tonPlatz + t.wert - 1 : t.wert), oktave = 0;
        if (inst == FLOETE) oktave = m < 64 ? 24 : 12;
        else if (inst == GLOCKE) oktave = m < 60 ? 36 : 24;
        else if (inst == KLAVIER) oktave = m < 60 ? 12 : 0;
        float takt = std::fmod(t.beat, 3.f), v = l * (takt < 0.1f ? 1.f : takt < 1.1f ? 0.80f : 0.88f) * (t.dauer >= 2.f ? 1.f : 0.92f);
        setze(inst, t.beat, m + oktave, v, inst == FLOETE ? t.dauer * 0.96f + 0.1f : t.dauer + 0.8f);
        if (nMel < int(mel.size())) { mel[nMel].beat = t.beat; mel[nMel].dauer = t.dauer; mel[nMel].midi = m; ++nMel; }
        // selten ein Vorschlag von oben, wie ein Schluckauf
        if (inst != FLOETE && t.dauer >= 1.f && t.beat > 1.f && rn.chance(phase == 1 ? 0.12f : 0.05f)) setze(inst, t.beat - 0.13f, leiter((stufen ? tonPlatz + t.wert - 1 : t.wert) + 1) + oktave, v * 0.5f, 0.3f);
    }
}

void Musik::begleitung(const bool* an, const char* akk, int takte, bool ruht) {
    const float l = ruht ? 0.85f : 1.f;
    int gebunden = 0, gliss = rn.i(3), fl = 0;
    const int weise = rn.chance(phase == 1 ? 0.55f : 0.2f) ? 2 : rn.i(2);      // Harmonium: 0 liegend, 1 mit Atempausen, 2 hinkender Walzer (die Eins fehlt)
    for (int t = 0; t < takte; ++t) {
        const float b0 = float(t) * 3.f; const int g = buchstabe(akk[t % 8]), folge = buchstabe(akk[(t + 1) % 8]);
        const bool letzter = t == takte - 1; auto spielt = [&](int i) { return an[i] && t >= ein[i] && t < raus[i]; }; auto ton = [&](int stufe, int oktave) { return leiter(oktave * 7 + g + stufe); };   // stufe 0 2 4 = Dreiklang

        if (spielt(0)) {                            // Harmonium: liegende Dreiklaenge, kleinster Weg zum naechsten
            if (gebunden > 0) --gebunden;
            else {
                int best = 0, kost = 1 << 20;
                for (int u = 0; u < 9; ++u) {
                    int platz[3] = { 7 * (3 + u / 3) + g, 7 * (3 + u / 3) + g + 2, 7 * (3 + u / 3) + g + 4 }; for (int k = 0; k < u % 3; ++k) platz[k] += 7;
                    int m[3] = { leiter(platz[0]), leiter(platz[1]), leiter(platz[2]) }; std::sort(m, m + 3); int ko = 0;
                    for (int k = 0; k < 3; ++k) ko += std::abs(m[k] - harmAlt[k]);
                    if (m[0] < 52) ko += 40; if (m[2] > 73) ko += 40;
                    if (ko < kost) { kost = ko; best = u; }
                }
                int o = 7 * (3 + best / 3), platz[3] = { o + g, o + g + 2, o + g + 4 }; for (int k = 0; k < best % 3; ++k) platz[k] += 7;
                for (int k = 0; k < 3; ++k) harmAlt[k] = leiter(platz[k]);
                std::sort(harmAlt, harmAlt + 3); const bool schluss = letzter || t + 1 >= raus[0];
                if (!schluss && akk[(t + 1) % 8] == akk[t % 8]) gebunden = 1;
                if (weise == 2) gebunden = 0;
                float dau = 3.f * float(1 + gebunden) + 0.45f; const float v[3] = { 0.75f, 0.62f, 0.70f };
                for (int k = 0; k < 3; ++k) {
                    if (atelier && k == 1) continue;
                    if (weise == 2) { setze(HARMONIUM, b0 + 1.f, harmAlt[k], v[k] * l * 1.1f, 0.62f); setze(HARMONIUM, b0 + 2.f, harmAlt[k], v[k] * l * 0.85f, schluss ? 1.6f : 0.55f); }
                    else if (weise == 0 || t % 4 < 2 || ruht) setze(HARMONIUM, b0 + float(k) * 0.03f, harmAlt[k], v[k] * l, schluss || (weise == 1 && t % 4 == 1) ? 3.3f : dau);
                }
            }
        }
        if (spielt(1)) {                            // Nilays Saite: schnelle Brechungen, die mitten im Satz abbrechen
            static constexpr int MUSTER[4][6] = { { 0, 4, 7, 9, 11, 9 }, { 0, 4, 9, 7, -1, 4 }, { 0, 7, 4, 9, -1, -1 }, { 0, 4, 7, -1, 9, 11 } };
            const int m = (t + gliss) % 4 == 3 ? 2 : rn.i(4), bis = (t % 4 == 3 || (ruht && t % 2)) ? 2 + rn.i(2) : 6;
            for (int k = 0; k < bis; ++k) if (MUSTER[m][k] >= 0 && !(atelier && k % 2)) setze(SAITE, b0 + float(k) * 0.5f, ton(MUSTER[m][k], 3), (k == 0 ? 0.80f : 0.52f + 0.10f * float(k % 2 == 0)) * l, 1.2f);
        }
        if (spielt(2) && !atelier) {                // Tomek redet wenig: ein Blech, ein Klinken, alle vier Takte ein gestimmtes Rohr
            if (t % 4 == 0) setze(METALL, b0, ton(4, 4), 0.62f * l, 1, ROHR);
            else if (t % 4 == 2 && rn.chance(0.6f)) setze(METALL, b0 + 2.f, ton(0, 5), 0.45f * l, 1, ROHR);
            if (t % 2 == 0) setze(METALL, b0, 0, 0.55f * l, 1, TROMMEL);
            setze(METALL, b0 + (t % 4 == 3 ? 1.5f : 1.f), 0, 0.50f * l, 1, BLECH);
            if (rn.chance(0.55f)) setze(METALL, b0 + 2.5f, 0, 0.5f * l, 1, KLINKE);
        }
        if (spielt(3)) {                            // Wuttke: Grundton, hoeflich, und ein Schritt zum naechsten Takt
            int m = leiter(7 * 2 + g); if (m > 43) m -= 12;
            setze(BASS, b0, m, 0.85f * l, 2.1f);
            if (!letzter && t % 2 == 1) { int z = leiter(7 * 2 + (folge + 1) % 7); if (z > 45) z -= 12; setze(BASS, b0 + 2.f, z, 0.55f * l, 0.9f); }
            else if (t % 4 == 2) { int z = leiter(7 * 2 + g + 4); if (z > 47) z -= 12; setze(BASS, b0 + 2.f, z, 0.50f * l, 0.9f); }
        }
        if (spielt(4) && !atelier) {                // Kiki: trockener Besen, leicht geschoben
            setze(BESEN, b0, 0, 0.75f * l, 1.1f, WISCH); setze(BESEN, b0 + 1.f, 0, 0.60f * l, 0.2f, TUPF); setze(BESEN, b0 + 2.f, 0, 0.72f * l, 0.2f, TUPF);
            if (t % 2) setze(BESEN, b0 + 2.62f, 0, 0.40f * l, 0.2f, TUPF);
            if (t % 4 == 3) { setze(BESEN, b0 + 1.62f, 0, 0.45f * l, 0.2f, TUPF); setze(BESEN, b0 + 2.31f, 0, 0.35f * l, 0.2f, TUPF); }
        }
        if (spielt(5) && t >= fl && (t % 4 == 1 || t % 4 == 3 || (ruht && t % 2 == 0))) {      // Adomeit: lange Toene, wenn die Melodie Luft holt
            int p = 7 * 5 + g + (rn.chance(0.5f) ? 2 : 4); while (leiter(p) > 82) p -= 7; while (leiter(p) < 69) p += 7;
            bool lang = t + 1 < takte && rn.chance(0.4f); int nf = (g - folge + 7) % 7;
            if (lang && (nf == 0 || nf == 2 || nf == 5)) { setze(FLOETE, b0 + 0.5f, leiter(p), 0.62f * l, 5.f); fl = t + 2; }
            else { setze(FLOETE, b0 + 0.5f, leiter(p), 0.60f * l, 1.55f); setze(FLOETE, b0 + 2.f, leiter(p - 1), 0.42f * l, 0.5f); setze(FLOETE, b0 + 2.5f, leiter(p - 2), 0.48f * l, letzter ? 1.8f : 0.9f); }
        }
        if (spielt(6) && t % 2 == 0) {              // Sandmann: offene Quinten, viel Abstand
            setze(KLAVIER, b0, ton(0, 3), 0.62f * l, 5.4f); setze(KLAVIER, b0, ton(4, 3), 0.48f * l, 5.4f);
            setze(KLAVIER, b0 + 1.f, ton(9, 3), 0.42f * l, 4.4f); if (t % 4 == 0) setze(KLAVIER, b0 + 2.f, ton(11, 3), 0.36f * l, 3.4f);
        }
        if (spielt(7)) {                            // Juri aefft das Ende der letzten Phrase nach, manchmal erst daneben
            int letzte = -1; for (int i = 0; i < nMel; ++i) if (mel[i].beat < b0 + 1.6f && mel[i].beat + mel[i].dauer > b0 - 1.2f) letzte = i;
            if (!ruht && t % 2 == 1 && letzte >= 1) {
                for (int k = 0; k < 2; ++k) {
                    int m = mel[letzte - 1 + k].midi; while (m < 79) m += 12;
                    if (k == 1 && rn.chance(0.22f)) { setze(GLOCKE, b0 + 2.38f, m + (m % 12 == 4 || m % 12 == 11 ? 1 : 2), 0.3f, 0.3f); setze(GLOCKE, b0 + 2.62f, m, 0.42f * l, 1); }
                    else setze(GLOCKE, b0 + 2.f + 0.5f * float(k), m, (0.50f - 0.08f * float(k)) * l, 1);
                }
            } else if (ruht && t % 2 == 1) for (int k = 0; k < 3; ++k) { int m = ton(k == 1 ? 4 : 2 * (k / 2), 5); while (m < 79) m += 12; setze(GLOCKE, b0 + 0.5f + 0.5f * float(k), m, 0.36f * l, 1); }
        }
    }
}

void Musik::plane(const Umgebung& u) {
    nNoten = naechste = nMel = 0; beat = 0;
    const int altePhase = phase; phase = klanglage(u); const Tagesklang& tk = TAG[phase];
    tonPlatz = tk.tonika; tonika = leiter(tonPlatz); bpm = tk.bpm * (1.f + 0.05f * std::max(u.laune, 0.f) - 0.10f * std::max(-u.laune, 0.f)) * (1.f - 0.05f * u.schnee) * (1.f + 0.06f * u.fest); atelier = u.atelier; const int tief = tonika > 59 ? tonika - 12 : tonika;
    bool da[8]; int n = 0; for (int i = 0; i < 8; ++i) { da[i] = u.freund[i] > 0.06f; n += da[i]; }
    enum { MOTIV_, LIED_, LUFT_ }; static constexpr int FOLGE[8] = { MOTIV_, LUFT_, LIED_, MOTIV_, LUFT_, MOTIV_, LIED_, LUFT_ };
    int form = FOLGE[zaehler % 8]; if (altePhase != phase || neu >= 0) form = MOTIV_;
    // Wer spielt mit? Wer am laengsten geschwiegen hat, ist zuerst dran. Jeder vierte Abschnitt gehoert allen.
    bool an[8]{}; int platz = form == LUFT_ ? 2 : form == LIED_ ? 5 : (zaehler % 8 == 3 ? 8 : zaehler % 8 == 5 ? 4 : 3);
    if (u.fest > 0.5f && form == LUFT_) form = LIED_;
    if (u.fest > 0.5f) platz = 8; else if (u.laune < -0.3f) platz = std::min(platz, 2); else if (u.laune > 0.3f) ++platz;      // Wuetende spielen nicht mit
    if (u.atelier) platz = std::min(platz, 2);
    if (neu >= 0) { an[neu] = true; platz = std::min(2, n); }
    for (int c = neu >= 0 ? 1 : 0; c < std::min(platz, n); ++c) {
        int w = -1; float best = -1; for (int i = 0; i < 8; ++i) if (da[i] && !an[i]) { float p = float(pause[i]) + rn.f() * 1.5f; if (p > best) { best = p; w = i; } }
        if (w >= 0) an[w] = true;
    }
    for (int i = 0; i < 8; ++i) pause[i] = an[i] ? 0 : pause[i] + 1;

    // Nicht alle zugleich: Einsaetze gestaffelt, dazwischen Luft
    const bool alle = n > 3 && platz >= n; int rang = rn.i(8);
    for (int i = 0; i < 8; ++i) {
        int r = (i * 3 + rang) % 8; ein[i] = 0; raus[i] = 99; if (form == LUFT_ || i == neu) continue;
        if (alle) { static constexpr int S[8] = { 0, 0, 1, 2, 2, 3, 4, 4 }; ein[i] = S[r]; }
        else if (r < 3 || i == 0) { if (rn.chance(0.5f)) ein[i] = rn.chance(0.5f) ? 4 : 2; else raus[i] = 6; }
    }

    if (form == LUFT_) {
        const int takte = n ? 4 : (rn.chance(0.4f) ? 4 : 3); laenge = float(takte) * 3.f;
        if (n) begleitung(an, tk.b, takte, true);
        else if (rn.chance(0.6f)) { setze(DOSE, 3.f, tief, 0.42f, 3); if (rn.chance(0.5f)) setze(DOSE, 4.5f, tief + 7, 0.34f, 3); }
    } else {
        laenge = 24.f + (n ? 1.5f : 3.f) + (u.atelier ? 6.f : 0.f);
        const bool istMotiv = form == MOTIV_; int v = 0;
        if (istMotiv && zaehler > 0 && neu < 0) v = u.schnee > 0.5f && rn.chance(0.4f) ? 5 : rn.chance(0.28f) ? 0 : 1 + rn.i(7);
        if (u.atelier && istMotiv && rn.chance(0.5f)) v = 3;
        const Phrase& p = istMotiv ? motiv[v] : lied[phase + (rn.chance(0.5f) ? 5 : 0)];
        // Melodie: meist die Dose, sonst ein Freund; die zweite Haelfte darf ein anderer uebernehmen
        int traeger[2] = { DOSE, DOSE }; static constexpr int SINGT[4] = { 1, 5, 6, 7 };
        for (int h = 0; h < 2; ++h) if (rn.chance(h ? 0.55f : 0.30f)) { int k = SINGT[rn.i(4)]; if (an[k]) traeger[h] = k + 1; }
        if (neu >= 0) { traeger[0] = DOSE; traeger[1] = (neu == 1 || neu >= 5) ? neu + 1 : DOSE; }
        for (int h = 0; h < 2; ++h) {
            float l = traeger[h] == DOSE ? 0.80f : traeger[h] == SAITE ? 0.95f : traeger[h] == GLOCKE ? 0.55f : 0.72f;
            melodie(p, istMotiv, traeger[h], float(h) * 12.f, float(h) * 12.f + 12.f, l * (u.atelier ? 0.85f : 1.f));
        }
        if (n == 0 || rn.chance(0.35f)) for (int h = 0; h < 2; ++h) setze(DOSE, float(h) * 12.f, tief, 0.38f, 3);     // leiser Daumen auf dem Grundton
        // Wer die Melodie hat, begleitet nicht gleichzeitig
        for (int h = 0; h < 2; ++h) if (traeger[h] == FLOETE || traeger[h] == GLOCKE) an[traeger[h] - 1] = false;
        begleitung(an, istMotiv ? (rn.chance(0.4f) && neu < 0 ? tk.a2 : tk.a) : tk.b, 8, false);
    }
    std::sort(noten.begin(), noten.begin() + nNoten, [](const Ton_& a, const Ton_& b) { return a.beat < b.beat; });
    neu = -1; ++zaehler;
}

void Musik::block(const Umgebung& echt, float zurueck, Bus& bus) {
    Umgebung u = echt; if (u.stadt > 0.5f) { static constexpr float S[8] = { .55f, .5f, 0.f, .85f, .7f, .3f, .9f, .5f }; for (int i = 0; i < 8; ++i) u.freund[i] = S[i]; }      // in der Stadt spielt eine fremde Kapelle
    // Neue Freundschaft: der laufende Abschnitt endet mit dem naechsten Takt, dann stellt sich das Instrument vor
    for (int i = 0; i < 8; ++i) {
        if (u.stadt < 0.5f && gesehen[i] <= 0.5f && echt.freund[i] > 0.5f && zaehler > 0 && neu < 0) { neu = i; laenge = std::min(laenge, (std::floor(beat / 3.f) + 1.f) * 3.f); }
        gesehen[i] = echt.freund[i];
    }
    const Tagesklang& tk = TAG[klanglage(u)]; const float boese = std::max(-u.laune, 0.f), sp = clamp01(u.spannung);
    spann.weiter(sp, 0.7f); laut.weiter((u.atelier ? 0.52f : 1.f) * tk.laut * (1.f - 0.45f * clamp01(zurueck)), 0.8f);
    hell.weiter(tk.hell * (u.atelier ? 0.55f : 1.f) * (1.f - 0.6f * sp) * (1.f - 0.35f * boese) * (1.f - 0.25f * u.innen), 0.9f);
    static constexpr float WEG[INST_N] = { 1.f, 0.72f, 0.92f, 0.6f, 0.25f, 0.6f, 1.f, 0.95f, 1.f };        // Gefahr nimmt die Melodie weg
    for (int i = 0; i < INST_N; ++i) { float f = i == DOSE ? 1.f : smooth01(0.f, 1.f, u.freund[i - 1]); if (i == FLOETE || i == GLOCKE || i == BESEN) f *= 1.f - 0.7f * boese; staerke[i].weiter(f * (1.f - WEG[i] * sp), 1.1f); }

    if (warte > 0) { warte -= BDT; if (warte <= 0) plane(u); }
    else {
        // langsamer werden am Ende, etwas draengen bei Gefahr
        float zieh = 1.f - 0.13f * smooth01(laenge - 4.5f, laenge - 1.f, beat);
        float schritt = bpm / 60.f * BDT * zieh * (u.atelier ? 0.9f : 1.f) * (1.f + 0.14f * spann.b); beat += schritt; pBeat += schritt;
        while (naechste < nNoten && noten[naechste].beat <= beat) {
            const Ton_& t = noten[naechste++];
            if (t.beat < laenge && staerke[t.inst].b > 0.004f) orch.note(t.inst, t.midi, t.laut, t.dauer * 60.f / bpm, t.art, t.biege);
        }
        if (beat >= laenge) plane(u);
    }
    Bus m; orch.block(staerke, m);

    // gedaempfter Puls, zwei Schlaege wie ein Herz
    if (!spann.still()) {
        auto schlag = [&](float s) { pn = 0; pLaut = s; };
        float vor = pBeat - bpm / 60.f * BDT, a = pBeat - std::floor(pBeat), v = vor - std::floor(vor);
        if (a < v) schlag(1.f); else if (v < 0.34f && a >= 0.34f) schlag(0.62f);
        for (int i = 0; i < BLOCK; ++i, ++pn) {
            float t = float(pn) * DT, h = std::min(t / 0.006f, 1.f) * expS(-t / 0.085f) * pLaut; ph += 0.02f * (h - ph);
            dreh(pp, (58.f + 40.f * expS(-t / 0.03f)) * DT);
            float y = pt.tick(weich(sinus(pp) * ph * 2.4f)) * 0.185f * spann.bei(i);
            m.l[i] += y; m.r[i] += y; m.h[i] += y * 0.12f;
        }
    } else pn = 1 << 20;

    for (Tief* t : { &tl[0], &tl[1], &tr[0], &tr[1] }) t->set(hell.b);
    for (int i = 0; i < BLOCK; ++i) {
        float g = laut.bei(i);
        bus.l[i] += tl[1].tick(tl[0].tick(m.l[i])) * g; bus.r[i] += tr[1].tick(tr[0].tick(m.r[i])) * g; bus.h[i] += m.h[i] * g;
    }
}
}  // namespace tn
