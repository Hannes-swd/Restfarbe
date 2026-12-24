#include "Effekte.h"

namespace tn {
enum { SCHRITT = 100, SCHRITT_NASS = 101, SCHRITT_SCHNEE = 102 };
Effekte::Effekte() { for (Rampe& r : voll) r.a = r.b = 1.f; }

Effekte::Platz& Effekte::neu(int art, float sek, float o, float laut, float hall) {
    // Sind fast alle Plaetze belegt, wird der aelteste kurz ausgeblendet; vier Plaetze bleiben als Reserve
    int belegt = 0; for (Platz& p : pl) belegt += p.an && p.dRaus == 0;
    if (belegt >= int(pl.size()) - 4) { Platz* alt = nullptr; for (Platz& p : pl) if (p.an && p.dRaus == 0 && (!alt || p.n > alt->n)) alt = &p; if (alt) alt->dRaus = 1.f / 300.f; }
    Platz* w = nullptr; for (Platz& p : pl) if (!p.an) { w = &p; break; }
    if (!w) { w = &pl[0]; for (Platz& p : pl) if (p.raus < w->raus) w = &p; }
    Platz& p = *w; p.an = true; p.art = art; p.n = 0; p.ende = int(sek * SR); p.nStoss = p.naechst = 0; p.pan = p.panZiel = o; p.laut = laut; p.hall = hall; p.raus = 1; p.dRaus = 0;
    p.a.leer(); p.b.leer(); p.f1.null(); p.f2.null(); p.f3.null(); p.t1.y = 0; p.e1 = p.e2 = p.p = p.p2 = p.h = p.x = p.y = 0; p.d1 = p.d2 = zerfall(0.02f);
    return p;
}
void Effekte::note(float nach, int inst, int midi, float laut, float dauer, float biege) {
    for (Note& t : no) if (t.warte < 0) { t.warte = int(nach / BDT); t.inst = inst; t.midi = midi; t.laut = laut; t.dauer = dauer; t.biege = biege; return; }
}

void Effekte::schritt(float o, bool rennen, Boden boden, float laut) {
    const bool nass = boden == Boden::Nass, schnee = boden == Boden::Schnee, holz = boden == Boden::Holz;
    links = !links; const float v = laut * zf.r(0.82f, 1.12f) * (rennen ? 1.35f : 1.f), g = zf.r(0.90f, 1.10f) * (links ? 1.03f : 0.97f);
    Platz& p = neu(schnee ? SCHRITT_SCHNEE : nass ? SCHRITT_NASS : SCHRITT, schnee ? 0.36f : nass ? 0.34f : 0.24f, o + (links ? -0.04f : 0.04f), v, 0.16f); p.a.hart = rennen ? 0.12f : 0.08f; p.t1.set(4200.f);
    p.a.set(0, 88 * g, 0.075f, 0.9f); p.a.set(1, 163 * g, 0.05f, 0.7f); p.a.set(2, 322 * g, 0.028f, 0.35f); p.a.set(3, 710 * g, 0.014f, 0.16f);
    const float zehe = (rennen ? 0.034f : 0.082f) * zf.um(0.18f);
    p.stoss(0, 0.115f, 1 | 8); p.stoss(zehe, 0.058f * zf.r(0.7f, 1.2f), 1 | 16);
    p.f1.set((nass ? 620.f : 980.f) * g, 0.7f); p.d1 = zerfall(0.035f); p.f2.set((nass ? 1500.f : 2300.f) * g, 0.6f); p.d2 = zerfall(rennen ? 0.05f : 0.08f);
    p.x = zehe; p.f3.set((nass ? 2500.f : 3600.f) * g, 0.6f);
    if (nass) for (int i = 0; i < 4; ++i) { p.b.set(i, zf.r(900.f, 2500.f), 0.045f, 0.5f); p.b.set(i + 4, zf.r(700.f, 1700.f), 0.05f, 0.5f); if (i < 2) p.stoss(zf.r(0.05f, 0.15f), 0.010f * v, i ? 2 : 4); }
    if (holz) { p.a.set(0, 104 * g, 0.11f, 0.62f); p.a.set(1, 187 * g, 0.08f, 0.60f); p.a.set(2, 301 * g, 0.06f, 0.38f); p.a.set(3, 520 * g, 0.03f, 0.2f); p.f2.set(1200 * g, 0.7f); }      // Dielen: hohl und warm
    if (schnee) { p.a.set(0, 74 * g, 0.06f, 0.5f); p.f1.set(1150 * g, 0.9f); p.f2.set(2700 * g, 0.8f); p.x = zehe; }
    std::sort(p.st, p.st + p.nStoss, [](const Stoss& a, const Stoss& b) { return a.n < b.n; });
}

void Effekte::spiele(Klang k, float o, float laut) {
    laut = std::clamp(laut, 0.f, 1.5f); auto r = [&](float w) { return zf.um(w); };
    auto muenze = [&](Modi<8>& m, int von, float g, float t) {         // Euro-Stueck: dicht liegende, unharmonische Teiltoene
        static constexpr float V[4] = { 1.f, 1.007f, 1.72f, 2.61f }, T[4] = { 0.30f, 0.24f, 0.15f, 0.09f }, A[4] = { 0.7f, 0.5f, 0.55f, 0.35f };
        for (int i = 0; i < 4; ++i) m.set(von + i, g * V[i], T[i] * t, A[i]);
    };
    switch (k) {
    case Klang::Auswahl: {                      // Kreidespitze tippt aufs Papier
        Platz& p = neu(int(k), 0.10f, o, laut, 0.05f); float g = r(0.06f); p.a.set(0, 415 * g, 0.03f, 0.5f); p.a.set(1, 890 * g, 0.018f, 0.3f); p.a.set(2, 1510 * g, 0.012f, 0.18f);
        p.f1.set(2100 * g, 0.8f); p.d1 = zerfall(0.022f); p.stoss(0.001f, 0.055f, 1 | 8);
        break; }
    case Klang::Bestaetigen: {                  // kurzer Strich, dann klopft der Knoechel auf Holz
        Platz& p = neu(int(k), 0.32f, o, laut, 0.09f); p.a.hart = 0.20f; float g = r(0.04f); p.a.set(0, 192 * g, 0.09f, 0.9f); p.a.set(1, 388 * g, 0.06f, 0.6f); p.a.set(2, 655 * g, 0.045f, 0.35f); p.a.set(3, 1180 * g, 0.025f, 0.2f);
        p.f1.set(1700 * g, 0.7f); p.d1 = zerfall(0.03f); p.f2.set(1400, 0.7f); p.stoss(0.062f, 0.13f, 1 | 8);
        break; }
    case Klang::Blaettern: {
        Platz& p = neu(int(k), 0.46f, o + 0.25f, laut, 0.08f); p.panZiel = o - 0.25f; p.a.set(0, 128, 0.05f, 0.5f); p.a.set(1, 236, 0.035f, 0.3f); p.stoss(0.30f, 0.05f, 1 | 8);
        p.f1.set(1100, 0.6f); p.d1 = zerfall(0.05f); p.f3.set(3400, 0.7f); p.y = r(0.1f);
        break; }
    case Klang::Muenze: {                       // faellt auf Karton und tanzt aus
        Platz& p = neu(int(k), 1.0f, o, laut, 0.16f); float g = 2480.f * r(0.05f); muenze(p.b, 0, g, 1.f); muenze(p.b, 4, g * 1.17f, 0.8f); p.a.set(0, 285, 0.035f, 0.5f); p.a.set(1, 510, 0.025f, 0.3f);
        p.f1.set(3600, 0.8f); p.d1 = zerfall(0.006f); float t = 0, s = 0.060f, d = 0.13f * r(0.15f);
        for (int i = 0; i < 9 && d > 0.008f; ++i) { p.stoss(t, s, 1 | (i & 1 ? 4 : 2) | 8); t += d; d *= 0.66f; s *= 0.68f; }
        break; }
    case Klang::MuenzeWeg: {                    // schiebt ueber Holz, faellt in eine fremde Tasche
        Platz& p = neu(int(k), 0.62f, o, laut, 0.10f); float g = 2150.f * r(0.05f); muenze(p.b, 0, g, 0.42f); muenze(p.b, 4, g * 0.86f, 0.34f); p.f2.set(1900, 0.8f);
        p.f1.set(620, 0.7f); p.d1 = zerfall(0.07f); p.a.set(0, 170, 0.05f, 0.7f); p.a.set(1, 340, 0.03f, 0.3f); p.stoss(0.25f, 0.034f, 2 | 8); p.stoss(0.315f, 0.024f, 4); p.stoss(0.36f, 0.06f, 1 | 8);
        break; }
    case Klang::Tuer: {                         // Klinke, trockenes Scharnier, Holz faellt ins Schloss
        Platz& p = neu(int(k), 1.55f, o, laut, 0.24f); p.b.hart = 0.30f; float g = r(0.05f);
        p.b.set(0, 1290 * g, 0.05f, 0.5f); p.b.set(1, 2130 * g, 0.035f, 0.4f); p.b.set(2, 3050, 0.025f, 0.25f); p.b.set(3, 640, 0.05f, 0.4f);
        p.b.set(4, 71 * g, 0.24f, 1.f); p.b.set(5, 117 * g, 0.17f, 0.7f); p.b.set(6, 208, 0.10f, 0.45f); p.b.set(7, 395, 0.06f, 0.25f);
        static constexpr float K[8] = { 305, 470, 780, 1210, 1790, 2540, 920, 1480 }; for (int i = 0; i < 8; ++i) p.a.set(i, K[i] * g, 0.045f, 0.5f / (1.f + 0.35f * float(i)));
        p.f1.set(330, 0.6f); p.d1 = zerfall(0.11f); p.stoss(0, 0.040f, 2); p.stoss(0.075f, 0.026f, 2); p.stoss(1.02f, 0.20f, 4 | 8); p.stoss(1.055f, 0.045f, 2);
        break; }
    case Klang::Automat: {                      // Muenze rutscht, Drehknauf rastet, unten poltert die Farbe heraus
        Platz& p = neu(int(k), 2.7f, o, laut, 0.18f); p.b.hart = 0.35f; muenze(p.a, 0, 2300, 0.35f);
        static constexpr float B[4] = { 131, 224, 367, 592 }; for (int i = 0; i < 4; ++i) p.b.set(4 + i, B[i] * r(0.02f), 0.28f - 0.04f * float(i), 0.9f - 0.15f * float(i));
        p.b.set(0, 610, 0.035f, 0.5f); p.b.set(1, 1420, 0.028f, 0.45f); p.b.set(2, 2280, 0.02f, 0.3f); p.b.set(3, 860, 0.03f, 0.3f);
        p.f1.set(480, 0.6f); p.d1 = zerfall(0.09f); p.f2.set(2700, 0.8f); p.d2 = zerfall(0.012f);
        float t = 0; for (int i = 0; i < 5; ++i) { p.stoss(t, 0.040f * r(0.3f), 1 | 16); t += 0.05f + 0.035f * zf.f(); }
        t = 0.52f; for (int i = 0; i < 9; ++i) { p.stoss(t, (0.065f + 0.008f * float(i)) * r(0.18f), 2 | 16); t += (0.078f + 0.004f * float(i)) * r(0.10f); }
        p.x = 0.50f; p.y = t; p.stoss(t + 0.16f, 0.10f, 2 | 4 | 8); p.stoss(t + 0.40f, 0.15f, 4 | 8); p.stoss(t + 0.52f, 0.075f, 4 | 8); p.stoss(t + 0.60f, 0.036f, 4); p.stoss(t + 0.78f, 0.03f, 2); p.stoss(t + 0.92f, 0.018f, 2);
        break; }
    case Klang::Bellen: {                       // Sicherung: kleine Beine, grosse Meinung
        Platz& p = neu(int(k), 0.72f, o, laut, 0.26f); p.a.hart = 0.06f; p.x = 395.f * r(0.06f); p.a.set(0, 176, 0.05f, 0.8f); p.a.set(1, 305, 0.04f, 0.4f); p.stoss(0, 0.05f, 1); p.stoss(0.30f, 0.06f, 1); p.t1.set(3800);
        break; }
    case Klang::Zug: {                          // rollt ueber das Viadukt, zieht von einer Seite zur anderen
        Platz& p = neu(int(k), 9.f, o - 0.75f, laut, 0.22f); p.a.hart = 0.10f; p.panZiel = o + 0.75f; static constexpr float S[8] = { 78, 143, 251, 402, 655, 1090, 1720, 118 }; for (int i = 0; i < 8; ++i) p.a.set(i, S[i], 0.20f / (1.f + 0.3f * float(i % 7)), 1.f / (1.f + 0.6f * float(i % 7)));
        static constexpr float R[8] = { 803, 871, 1130, 1187, 1621, 1741, 2283, 2390 }; for (int i = 0; i < 8; ++i) p.b.set(i, R[i], 0.16f, 0.0045f); p.f1.set(120, 0.7f); p.f2.set(430, 0.6f); p.t1.set(120.f);
        for (float t = 0.6f; t < 8.4f; t += 0.70f) { float s = 0.10f * std::pow(fenster(t / 9.f), 1.2f); p.stoss(t, s * r(0.2f), 1); p.stoss(t + 0.105f, s * 0.8f * r(0.2f), 1); p.stoss(t + 0.29f, s * 0.95f * r(0.2f), 1); p.stoss(t + 0.395f, s * 0.7f * r(0.2f), 1); }
        break; }
    case Klang::Faden: {                        // ein Faden wird gespannt, dann klingt der Anfang des Motivs
        Platz& p = neu(int(k), 0.62f, o, laut, 0.2f); p.f1.set(1500, 1.3f);
        note(0.42f, SAITE, 62, 0.85f * laut, 2.6f); note(0.66f, SAITE, 69, 0.80f * laut, 2.4f); note(0.90f, SAITE, 71, 0.62f * laut, 0.5f); note(1.20f, SAITE, 69, 0.85f * laut, 2.2f); note(1.22f, SAITE, 74, 0.60f * laut, 2.2f); note(0.42f, HARMONIUM, 57, 0.30f * laut, 2.6f); note(1.2f, HARMONIUM, 62, 0.34f * laut, 2.0f);
        platzZeit = 2.4f;
        break; }
    case Klang::Farbe: {                        // Kreidestriche von links nach rechts, jeder deckt einen Ton auf
        Platz& p = neu(int(k), 3.2f, o - 0.6f, laut, 0.24f); p.panZiel = o + 0.6f; p.f1.set(1500, 0.8f); p.f2.set(2600, 0.7f);
        static constexpr int T[9] = { 53, 60, 67, 69, 72, 76, 79, 81, 84 }; float t = 0.05f;
        for (int i = 0; i < 9; ++i) { p.st[p.nStoss++] = { int(t * SR), 0.8f + 0.2f * zf.f(), 0 }; note(t + 0.05f, i < 4 ? SAITE : DOSE, T[i], (0.45f + 0.03f * float(i)) * laut, 2.4f); if (i > 5) note(t + 0.09f, GLOCKE, T[i] + 12, 0.28f * laut, 2.f); t += 0.34f - 0.022f * float(i); }
        note(0.1f, HARMONIUM, 53, 0.42f * laut, 3.6f); note(0.6f, HARMONIUM, 60, 0.40f * laut, 3.1f); note(1.2f, HARMONIUM, 67, 0.36f * laut, 2.5f);
        platzZeit = 3.2f;
        break; }
    case Klang::Schreck: {                      // Luft anhalten, dumpfer Schlag, Blech, das Herz
        Platz& p = neu(int(k), 1.35f, o, laut, 0.30f); p.a.hart = 0.035f; p.f2.set(900, 1.0f); p.f1.set(210, 0.6f); p.d1 = zerfall(0.16f);
        static constexpr float S[4] = { 52, 79, 127, 196 }; for (int i = 0; i < 4; ++i) p.a.set(i, S[i], 0.34f - 0.05f * float(i), 1.f - 0.2f * float(i));
        static constexpr float D[8] = { 523, 741, 1103, 1567, 2230, 407, 911, 1810 }; for (int i = 0; i < 8; ++i) p.b.set(i, D[i], 0.42f, 0.35f / (1.f + 0.4f * float(i)));
        p.stoss(0.17f, 0.23f, 1 | 8); p.stoss(0.17f, 0.050f, 2 | 4); p.stoss(0.62f, 0.10f, 1); p.stoss(0.80f, 0.065f, 1); note(0.17f, BASS, 34, 0.6f * laut, 0.5f); note(0.17f, BASS, 33, 0.6f * laut, 0.5f);
        platzZeit = 1.0f;
        break; }
    case Klang::Verlust: {                      // Papier wird zerknuellt, dem Harmonium geht die Luft aus
        Platz& p = neu(int(k), 0.75f, o, laut, 0.12f); p.f1.set(1700, 0.6f); p.f2.set(3200, 0.7f);
        note(0.15f, HARMONIUM, 65, 0.75f * laut, 1.9f, -2.6f); note(0.15f, HARMONIUM, 69, 0.62f * laut, 1.9f, -3.4f); note(0.15f, HARMONIUM, 57, 0.6f * laut, 1.9f, -1.8f); note(1.55f, DOSE, 57, 0.55f * laut, 2.f); note(2.05f, DOSE, 50, 0.55f * laut, 2.f);
        platzZeit = 2.4f;
        break; }
    case Klang::Freude:                         // das Motiv huepft und stolpert ueber die eigenen Fuesse
        note(0.00f, DOSE, 67, 0.75f * laut, 1); note(0.13f, DOSE, 74, 0.75f * laut, 1); note(0.26f, DOSE, 76, 0.80f * laut, 1); note(0.46f, DOSE, 74, 0.45f * laut, 0.5f); note(0.60f, DOSE, 79, 0.90f * laut, 2);
        note(0.60f, GLOCKE, 91, 0.45f * laut, 2); for (int i = 0; i < 5; ++i) { static constexpr int G[5] = { 43, 50, 59, 62, 67 }; note(0.58f + 0.022f * float(i), SAITE, G[i], 0.60f * laut, 1.6f); }
        note(0.f, BESEN, 0, 0.5f * laut, 0.2f); note(0.6f, METALL, 0, 0.35f * laut, 0.2f); platzZeit = 1.4f;
        break;
    case Klang::Sprung: {                       // Sohle scharrt, der Mantel flattert
        Platz& p = neu(int(k), 0.44f, o, laut, 0.07f); p.f1.set(1500 * r(0.1f), 0.7f); p.d1 = zerfall(0.06f); p.stoss(0, 0.16f, 8); p.f2.set(600, 0.8f); p.a.set(0, 118, 0.05f, 0.6f); p.stoss(0.002f, 0.07f, 1); p.y = r(0.15f);
        break; }
    // ---- Tiere
    case Klang::Miau: { Platz& p = neu(int(k), 0.72f, o, laut, 0.22f); p.x = r(0.10f); p.t1.set(4200); break; }
    case Klang::Schnurren: { Platz& p = neu(int(k), 3.0f, o, laut, 0.05f); p.f1.set(165, 0.9f); p.f2.set(420, 0.8f); p.x = 24.f * r(0.06f); break; }
    case Klang::Schnuppern: { Platz& p = neu(int(k), 1.15f, o, laut, 0.08f); p.x = r(0.12f); break; }
    case Klang::Flattern: { Platz& p = neu(int(k), 1.4f, o, laut, 0.18f); p.panZiel = std::clamp(o * 2.2f, -1.f, 1.f); p.f1.set(520, 0.7f); p.f2.set(1500, 0.7f); p.x = r(0.08f); break; }
    case Klang::Kraehe: { Platz& p = neu(int(k), 1.05f, o, laut, 0.40f); p.f1.set(1180 * r(0.05f), 1.6f); p.f2.set(1900, 1.8f); p.x = 470.f * r(0.07f); p.t1.set(3600); break; }
    // ---- Welt
    case Klang::Donner: { Platz& p = neu(int(k), 6.0f, o, laut, 0.25f); p.f1.set(72, 0.7f); p.f2.set(230, 0.6f); p.f3.set(35, 0.7f); p.t1.set(420); p.x = zf.f() * 50.f; break; }
    case Klang::Bahn: {                        // zwei Glockenschlaege, dann surrt der Motor vorbei
        Platz& p = neu(int(k), 6.5f, o - 0.7f, laut, 0.20f); p.panZiel = o + 0.7f; p.b.hart = 0.5f; static constexpr float B[4] = { 1046, 1770, 2810, 4110 }; for (int i = 0; i < 4; ++i) p.b.set(i, B[i], 0.9f - 0.18f * float(i), 0.6f / (1.f + 0.7f * float(i))); p.stoss(0.9f, 0.055f, 2); p.stoss(1.35f, 0.055f, 2); p.f1.set(210, 0.7f); p.f2.set(1300, 0.8f); p.t1.set(700); break; }
    // ---- Handgriffe
    case Klang::Kamera: {                      // Verschluss, dann wird der Film weitergedreht
        Platz& p = neu(int(k), 0.95f, o, laut, 0.08f); p.a.set(0, 1460, 0.02f, 0.5f); p.a.set(1, 2650, 0.014f, 0.4f); p.a.set(2, 610, 0.03f, 0.4f); p.f1.set(3000, 0.8f); p.d1 = zerfall(0.016f); p.stoss(0, 0.10f, 1 | 8); p.stoss(0.045f, 0.13f, 1 | 8); float t = 0.34f; for (int i = 0; i < 9; ++i) { p.stoss(t, 0.030f * r(0.2f), 1 | 8); t += 0.052f - 0.002f * float(i); } break; }
    case Klang::Ratsche: { Platz& p = neu(int(k), 0.30f, o, laut, 0.08f); float g = r(0.06f); p.a.set(0, 1180 * g, 0.05f, 0.5f); p.a.set(1, 1990 * g, 0.035f, 0.4f); p.a.set(2, 3170 * g, 0.02f, 0.2f); p.a.set(3, 430 * g, 0.04f, 0.4f); p.f1.set(2600, 0.8f); p.d1 = zerfall(0.01f); for (int i = 0; i < 4; ++i) p.stoss(0.042f * float(i) * r(0.08f), 0.055f * r(0.2f), 1 | 8); break; }
    case Klang::Wischen: { Platz& p = neu(int(k), 0.34f, o, laut, 0.07f); p.x = r(0.14f); p.y = zf.chance(0.35f) ? 1.f : 0.15f; break; }
    case Klang::Nadel: { Platz& p = neu(int(k), 0.36f, o, laut, 0.05f); p.a.set(0, 240, 0.03f, 0.6f); p.a.set(1, 420, 0.02f, 0.4f); p.stoss(0, 0.10f, 1); p.x = r(0.1f); break; }
    case Klang::Kiste: { Platz& p = neu(int(k), 0.60f, o, laut, 0.16f); p.a.hart = 0.22f; float g = r(0.07f); static constexpr float H[8] = { 112, 196, 318, 471, 688, 940, 1310, 254 }; for (int i = 0; i < 8; ++i) p.a.set(i, H[i] * g, 0.13f / (1.f + 0.35f * float(i % 7)), 0.8f / (1.f + 0.5f * float(i % 7))); p.f1.set(900, 0.7f); p.d1 = zerfall(0.03f); p.stoss(0, 0.26f, 1 | 8); p.stoss(0.075f, 0.09f, 1); p.stoss(0.125f, 0.04f, 1); break; }
    case Klang::Giessen: { Platz& p = neu(int(k), 0.42f, o, laut, 0.06f); p.x = zf.r(300.f, 430.f); p.f1.set(1500, 0.7f); break; }
    case Klang::Reissen: { Platz& p = neu(int(k), 0.75f, o, laut, 0.10f); p.panZiel = o + 0.2f; p.x = r(0.1f); break; }
    case Klang::Hammer: { Platz& p = neu(int(k), 0.95f, o, laut, 0.38f); p.a.hart = 0.45f; static constexpr float H[4] = { 296, 583, 961, 1490 }; for (int i = 0; i < 4; ++i) p.a.set(i, H[i], 0.13f - 0.02f * float(i), 0.9f / (1.f + 0.6f * float(i))); p.f1.set(1700, 0.8f); p.d1 = zerfall(0.015f); p.stoss(0, 0.20f, 1 | 8); p.stoss(0.24f, 0.30f, 1 | 8); break; }
    case Klang::Funk: { Platz& p = neu(int(k), 0.55f, o, laut, 0.04f); p.f1.set(1700, 0.9f); p.x = zf.r(700.f, 1900.f); break; }
    case Klang::Matsch: { Platz& p = neu(int(k), 0.42f, o, laut, 0.05f); p.x = r(0.18f); p.y = zf.f() * 90.f; break; }
    case Klang::Kapitel:                       // das Motiv, einmal gross: D A H A, darunter wandert der Bass
        note(0.f, BASS, 38, 0.8f * laut, 1.4f); note(0.f, HARMONIUM, 57, 0.5f * laut, 2.0f); note(0.f, HARMONIUM, 62, 0.5f * laut, 2.0f); note(0.02f, KLAVIER, 62, 0.7f * laut, 1.8f); note(0.62f, KLAVIER, 69, 0.75f * laut, 1.6f); note(0.62f, SAITE, 57, 0.6f * laut, 1.6f);
        note(1.02f, KLAVIER, 71, 0.75f * laut, 1.4f); note(1.02f, BASS, 43, 0.75f * laut, 1.3f); note(1.02f, HARMONIUM, 59, 0.5f * laut, 1.2f); note(1.75f, KLAVIER, 69, 0.8f * laut, 3.2f); note(1.75f, BASS, 38, 0.85f * laut, 3.f); note(1.75f, HARMONIUM, 57, 0.55f * laut, 3.f); note(1.75f, HARMONIUM, 65, 0.45f * laut, 3.f);
        for (int i = 0; i < 4; ++i) { static constexpr int G[4] = { 50, 57, 62, 65 }; note(1.75f + 0.05f * float(i), SAITE, G[i], 0.6f * laut, 2.6f); } note(2.2f, GLOCKE, 86, 0.40f * laut, 2.f); note(2.55f, GLOCKE, 93, 0.32f * laut, 2.f); platzZeit = 4.2f;
        break;
    default: break;
    }
}

void Effekte::block(Bus& bus) {
    platzZeit = std::max(0.f, platzZeit - BDT); platzHalt += (platzZeit > 0 ? 0.012f : 0.002f) * ((platzZeit > 0 ? 1.f : 0.f) - platzHalt);
    for (Note& t : no) if (t.warte >= 0 && t.warte-- == 0) orch.note(t.inst, t.midi, t.laut, t.dauer, t.inst == METALL ? int(KLINKE) : int(TUPF), t.biege);
    for (Rampe& r : voll) r.weiter(1.f, 1.f);
    orch.block(voll, bus);

    for (Platz& p : pl) if (p.an) {
        const float t0 = float(p.n) * DT, u0 = float(p.n) / float(p.ende); const Pan o = pan(lerp(p.pan, p.panZiel, u0)), o2 = pan(lerp(p.pan, p.panZiel, float(p.n + BLOCK) / float(p.ende)));
        // Dinge, die sich langsam aendern
        switch (p.art) {
        case int(Klang::Blaettern): p.f2.set(lerp(1000.f, 2900.f, fenster(u0 * 1.15f)) * p.y, 0.55f); break;
        case int(Klang::Automat): p.f3.set(520.f + 130.f * sinus(t0 * 11.f), 1.2f); break;
        case int(Klang::Bellen): { float u = t0 < 0.30f ? t0 / 0.15f : (t0 - 0.30f) / 0.19f, m = fenster(clamp01(u)); p.f1.set(620.f + 520.f * m, 2.6f); p.f2.set(1500.f + 380.f * m, 3.2f); p.f3.set(2900.f, 3.f); break; }
        case int(Klang::Zug): { float n = fenster(u0); p.t1.set(130.f + 1900.f * n * n); break; }
        case int(Klang::Faden): p.f1.set(900.f + 2100.f * u0 * u0, 1.6f); break;
        case int(Klang::Farbe): p.f1.set(1000.f + 900.f * noise1(t0 * 6.f, 3) + 500.f * u0, 0.8f); break;
        case int(Klang::Schreck): p.f2.set(700.f + 2100.f * clamp01(t0 / 0.18f), 1.1f); break;
        case int(Klang::Sprung): p.f2.set(lerp(420.f, 980.f, fenster(u0)) * p.y, 0.8f); break;
        case int(Klang::Miau): { float m = fenster(std::pow(u0, 0.7f)); p.f1.set((480.f + 620.f * m) * p.x, 2.6f); p.f2.set((1500.f + 700.f * m) * p.x, 3.f); break; }
        case int(Klang::Schnuppern): p.f1.set((1250.f + 900.f * fenster(t0 * 5.2f - std::floor(t0 * 5.2f))) * p.x, 1.1f); break;
        case int(Klang::Bahn): p.t1.set(260.f + 1300.f * fenster(u0)); break;
        case int(Klang::Wischen): p.f1.set(lerp(700.f, 1900.f, u0) * p.x, 0.8f); break;
        case int(Klang::Nadel): p.f1.set(lerp(1700.f, 3900.f, u0) * p.x, 1.1f); break;
        case int(Klang::Reissen): p.f1.set(lerp(1500.f, 3300.f, u0) * p.x, 0.8f); break;
        case int(Klang::Matsch): p.f1.set((260.f + 520.f * noise1(t0 * 17.f + p.y, 4)) * p.x, 1.8f); break;
        default: break;
        }
        const float mal = p.art >= SCHRITT ? 1.75f : p.art == int(Klang::Auswahl) ? 1.7f : p.art == int(Klang::MuenzeWeg) ? 1.7f : p.art == int(Klang::Sprung) ? 1.6f : p.art == int(Klang::Bellen) ? 0.72f : p.art == int(Klang::Zug) ? 0.62f : p.art == int(Klang::Kamera) || p.art == int(Klang::Ratsche) ? 2.1f : 1.f;
        const float rausAb = float(p.ende) - 480.f;
        for (int i = 0; i < BLOCK && p.an; ++i) {
            const float t = float(p.n) * DT, w = rn.tick(); float y = 0;
            while (p.naechst < p.nStoss && p.st[p.naechst].n <= p.n) {
                const Stoss& s = p.st[p.naechst++];
                if (s.was & 1) p.a.schlag(s.s); if (s.was & 2) p.b.schlag(s.s, 0, 4); if (s.was & 4) p.b.schlag(s.s, 4, 8); if (s.was & 8) p.e1 = std::max(p.e1, s.s); if (s.was & 16) p.e2 = std::max(p.e2, s.s);
                if (s.was == 0) p.x = s.s;
            }
            p.e1 *= p.d1; p.e2 *= p.d2;
            switch (p.art) {
            case SCHRITT: { float k = zf.f() < 0.02f ? zf.tick() * expS(-std::fabs(t - p.x) / 0.03f) : 0.f; y = p.a.tick() + p.f1.bp(w * p.e1) * 1.1f + p.f2.bp(w * p.e2) * 1.0f + p.f3.bp(p.t1.tick(k)) * 0.17f; break; }
            case SCHRITT_NASS: { float sp = std::min(t / 0.007f, 1.f) * expS(-t / 0.045f) + 0.6f * (t > p.x ? std::min((t - p.x) / 0.01f, 1.f) * expS(-(t - p.x) / 0.05f) : 0.f); float k = zf.f() < 0.035f ? zf.tick() * 2.2f : w * 0.55f; y = p.a.tick() * 0.75f + p.b.tick() + p.f1.bp(w * p.e1) * 0.9f + p.f2.bp(w * p.e2) * 0.7f + p.f3.bp(k) * sp * 0.050f; break; }
            case SCHRITT_SCHNEE: {                    // Koerner brechen erst unter der Ferse, dann unter dem Ballen
                float h = 0.75f * fenster(t / 0.11f) + (t > p.x ? fenster((t - p.x) / 0.17f) : 0.f), k = zf.f() < 0.055f * h ? zf.tick() * (0.4f + zf.f()) : 0.f; y = p.a.tick() * 0.5f + (p.f1.bp(k * 1.1f + w * 0.05f * h) * 0.16f + p.f2.bp(k * 0.8f) * 0.09f) * h; break; }
            case int(Klang::Bestaetigen): y = p.a.tick() + p.f1.bp(w * p.e1) * 0.8f + p.f2.bp(w) * fenster(t / 0.062f) * 0.10f; break;
            case int(Klang::Blaettern): {
                float h = std::pow(fenster(t / 0.30f), 0.8f) * 0.8f + 0.5f * fenster((t - 0.26f) / 0.17f), k = zf.f() < 0.014f ? zf.tick() * std::fabs(zf.tick()) : 0.f; p.h += 0.01f * (h - p.h);
                y = p.f2.bp(w * 0.5f) * p.h * 0.16f + p.f3.bp(k) * p.h * 0.55f + p.a.tick() + p.f1.bp(w * p.e1); break; }
            case int(Klang::MuenzeWeg): { float s = fenster(t / 0.25f), k = zf.f() < 0.03f ? zf.tick() : 0.f; y = p.a.tick() + p.b.tick(k * s * 0.0022f) + p.f1.bp(w * p.e1) + p.f2.bp(w * 0.5f + k * 1.4f) * s * 0.050f; break; }
            case int(Klang::Tuer): {
                float c = (t - 0.14f) / 0.80f, h = c > 0 && c < 1 ? std::pow(fenster(std::pow(c, 0.8f)), 0.6f) * (0.5f + 0.5f * fenster(c * 2.3f - std::floor(c * 2.3f))) : 0.f, stoss = 0;
                if (h > 0) { p.p += (34.f + 42.f * fenster(c) + 12.f * sinus(c * 1.7f)) * DT; if (p.p >= 1.f) { p.p -= 1.f + 0.22f * zf.f(); stoss = h * zf.r(0.6f, 1.f); } }
                y = p.a.tick(stoss * 0.105f) + p.b.tick() + p.f1.bp(w * p.e1) * 1.2f; break; }
            case int(Klang::Automat): { float d = t > p.x && t < p.y ? std::min((t - p.x) / 0.03f, 1.f) * std::min((p.y - t) / 0.03f, 1.f) : 0.f; y = p.a.tick() + p.b.tick() + p.f1.bp(w * p.e1) + p.f2.bp(w * p.e2) * 1.3f + p.f3.bp(w) * d * 0.030f; break; }
            case int(Klang::Bellen): {
                bool zwei = t >= 0.30f; float u = zwei ? (t - 0.30f) / 0.19f : t / 0.15f, h = u < 1.f ? std::min(u / 0.07f, 1.f) * std::pow(std::max(1.f - u, 0.f), 0.8f) : 0.f; p.h += 0.012f * (h - p.h);
                float f = p.x * (zwei ? 1.08f : 1.f) * (0.80f + 0.62f * fenster(clamp01(u * 0.8f + 0.12f))) * (1.f + 0.05f * w); float q = saege(p.p, f * DT) * (0.8f + 0.35f * w) + 0.45f * w; dreh(p.p2, f * 0.5f * DT); q *= 1.f + 0.35f * sinus(p.p2);
                y = p.t1.tick(weich((p.f1.bp(q) * 1.25f + p.f2.bp(q) * 0.75f + p.f3.bp(q) * 0.28f) * p.h * 1.7f)) * 0.36f + p.a.tick(); break; }
            case int(Klang::Zug): {
                float n = fenster(float(p.n) / float(p.ende)), l = std::pow(n, 1.4f); float g = p.f1.lp(w) * 1.5f + p.f2.bp(w) * 0.16f * n;
                y = p.t1.tick(g * l * 0.80f + p.a.tick() * 0.9f) + p.b.tick(w * l * n * p.h) * 0.45f; p.h = p.h * 0.99993f + (p.naechst != int(p.x) ? 0.5f : 0.f); p.h = std::min(p.h, 1.f); p.x = float(p.naechst); break; }
            case int(Klang::Faden): { float u = float(p.n) / float(p.ende), k = zf.f() < 0.02f + 0.03f * u ? zf.tick() : 0.f; y = p.f1.bp(w * 0.35f + k * 1.8f) * std::pow(fenster(std::pow(u, 1.7f)), 0.9f) * 0.060f; break; }
            case int(Klang::Farbe): { p.x *= 0.99985f; p.h += (p.x > p.h ? 0.0016f : 0.0006f) * (p.x * (p.x > 0.35f ? 1.f : 0.2f) - p.h); float k = zf.f() < 0.05f ? zf.tick() : 0.f; y = (p.f1.bp(w) * 0.085f + p.f2.bp(k) * 0.13f) * p.h; break; }
            case int(Klang::Schreck): { float h = t < 0.19f ? std::pow(t / 0.19f, 1.6f) * std::min((0.19f - t) / 0.012f, 1.f) : 0.f; y = p.f2.bp(w) * h * 0.20f + weich(p.a.tick() * 1.6f) * 0.75f + p.b.tick() + p.f1.bp(w * p.e1) * 0.8f; break; }
            case int(Klang::Verlust): { float h = std::pow(fenster(std::pow(t / 0.75f, 0.6f)), 0.8f) * (0.35f + 0.65f * noise1(t * 24.f, 7)), k = zf.f() < 0.012f ? zf.tick() * std::fabs(zf.tick()) * 2.f : 0.f; p.h += 0.004f * (h - p.h); y = (p.f1.bp(w) * 0.10f + p.f2.bp(k) * 0.55f) * p.h; break; }
            case int(Klang::Sprung): { float u = clamp01((t - 0.03f) / 0.38f), h = std::pow(fenster(std::pow(u, 0.8f)), 1.1f) * (0.72f + 0.28f * sinus(t * 21.f)); y = p.a.tick() + p.f1.bp(w * p.e1) + p.f2.bp(w) * h * 0.17f; break; }
            case int(Klang::Miau): {
                float u = t / 0.62f, h = u < 1.f ? std::min(u / 0.12f, 1.f) * std::pow(1.f - u, 0.7f) : 0.f; p.h += 0.006f * (h - p.h); float f = p.x * (440.f + 330.f * fenster(std::pow(clamp01(u), 0.65f)) - 60.f * u) * (1.f + 0.012f * sinus(t * 7.f));
                float q = saege(p.p, f * DT) + 0.10f * w; y = p.t1.tick(weich((p.f1.bp(q) * 1.1f + p.f2.bp(q) * 0.6f + 0.15f * sinus(p.p)) * p.h * 1.3f)) * 0.18f; break; }
            case int(Klang::Schnurren): { bool ein = std::fmod(t, 1.5f) < 0.75f; dreh(p.p, p.x * (ein ? 1.f : 0.88f) * DT); float a = std::pow(1.f - p.p, 3.f), at = std::pow(fenster(std::fmod(t, 0.75f) / 0.75f), 0.4f) * (ein ? 1.f : 0.75f) * fenster(std::pow(u0, 0.8f) * 0.999f + 0.0005f); p.h += 0.02f * (a * at - p.h); y = (p.f1.bp(w) * 0.62f + p.f2.bp(w) * 0.22f) * p.h; break; }
            case int(Klang::Schnuppern): { float z = t * 5.2f, n = std::floor(z), f = z - n, h = n < 5.f && n != 3.f ? std::pow(fenster(f / 0.62f), 1.3f) : 0.f; p.h += 0.01f * (h - p.h); y = p.f1.bp(w) * p.h * 0.13f; break; }
            case int(Klang::Flattern): { float z = t * (13.f - 3.f * t) * p.x, f = z - std::floor(z), h = std::pow(fenster(f * 1.25f), 1.6f) * std::exp(-1.7f * t); p.h += 0.01f * (h - p.h); y = (p.f1.bp(w) * 0.30f + p.f2.bp(w) * 0.13f) * p.h; break; }
            case int(Klang::Kraehe): {
                bool zwei = t > 0.42f; float u = (zwei ? t - 0.42f : t) / 0.31f, h = u < 1.f ? std::min(u / 0.10f, 1.f) * std::pow(1.f - u, 0.6f) * (zwei ? 0.8f : 1.f) : 0.f; p.h += 0.008f * (h - p.h);
                float f = p.x * (1.12f - 0.30f * u) * (1.f + 0.05f * w), q = saege(p.p, f * DT); dreh(p.p2, 63.f * DT); q = q * (0.55f + 0.45f * sinus(p.p2)) + 0.30f * w; y = p.t1.tick(weich((p.f1.bp(q) + p.f2.bp(q) * 0.7f) * p.h * 2.f)) * 0.20f; break; }
            case int(Klang::Donner): { float h = std::min(t / 0.10f, 1.f) * std::exp(-0.62f * t) * (0.35f + 1.1f * noise1(t * 3.1f + p.x, 5) * noise1(t * 9.f + p.x, 6) * 2.f); p.h += 0.0015f * (h - p.h); float q = p.t1.tick(w); y = p.f3.hp((p.f1.lp(q) * 3.4f + p.f2.bp(q) * 1.5f * std::exp(-1.2f * t)) * p.h); break; }      // unter 35 Hz hoert man nichts, es frisst nur Platz
            case int(Klang::Bahn): { float n = std::pow(fenster(float(p.n) / float(p.ende)), 1.3f), f = 82.f + 46.f * fenster(t / 6.5f * 0.8f); float q = saege(p.p, f * DT) * 0.5f + sinus(p.p) * 0.4f; dreh(p.p2, f * 6.02f * DT); y = p.t1.tick(q * 0.10f + p.f1.bp(w) * 0.55f) * n + p.f2.bp(w) * n * 0.020f + sinus(p.p2) * n * 0.006f + p.b.tick(); break; }
            case int(Klang::Wischen): { p.h += 0.01f * (std::pow(fenster(t / 0.33f), 0.8f) - p.h); dreh(p.p, (900.f + 500.f * t / 0.34f) * p.x * DT); y = (p.f1.bp(w) * 0.13f + sinus(p.p) * 0.018f * p.y * (0.6f + 0.4f * w)) * p.h; break; }
            case int(Klang::Nadel): { float h = t > 0.05f ? fenster((t - 0.05f) / 0.30f) : 0.f; p.h += 0.01f * (h - p.h); y = p.a.tick() + p.f1.bp(w) * p.h * 0.080f; break; }
            case int(Klang::Giessen): { p.h += 0.008f * (fenster(t / 0.41f) - p.h); dreh(p.p, p.x * (1.f + 1.6f * t + 0.10f * sinus(t * 19.f)) * DT); y = (sinus(p.p) * 0.075f * (0.55f + 0.45f * sinus(t * 13.f)) + p.f1.bp(w) * 0.035f) * p.h; break; }
            case int(Klang::Reissen): { float u = t / 0.72f, h = std::pow(fenster(std::pow(clamp01(u), 1.5f)), 0.7f), kn = zf.f() < 0.010f + 0.07f * h ? zf.tick() * (0.5f + zf.f()) : 0.f; p.h += 0.01f * (h - p.h); y = p.f1.bp(kn * 1.2f + w * 0.13f) * p.h * 0.36f; break; }
            case int(Klang::Funk): { p.h += 0.01f * ((t < 0.5f ? 0.6f + 0.6f * noise1(t * 23.f + p.x, 8) : 0.f) - p.h); dreh(p.p, p.x * (1.f + 0.5f * sinus(t * 1.9f)) * DT); y = (p.f1.bp(w) * 0.13f + sinus(p.p) * 0.014f) * p.h; break; }
            case int(Klang::Matsch): { p.h += 0.008f * (fenster(std::pow(t / 0.42f, 0.7f)) - p.h); float kn = zf.f() < 0.006f ? zf.tick() * 1.6f : 0.f; y = p.f1.bp(w * 0.8f + kn) * p.h * 0.24f; break; }
            default: y = p.a.tick() + p.b.tick() + p.f1.bp(w * p.e1) + p.f2.bp(w * p.e2); break;
            }
            if (p.dRaus > 0) { p.raus -= p.dRaus; if (p.raus <= 0) { p.raus = 0; p.an = false; } }
            y *= p.laut * p.raus * mal; if (float(p.n) > rausAb) y *= clamp01((float(p.ende) - float(p.n)) / 480.f);
            float f = float(i) / float(BLOCK); bus.l[i] += y * lerp(o.l, o2.l, f); bus.r[i] += y * lerp(o.r, o2.r, f); bus.h[i] += y * p.hall;
            if (++p.n >= p.ende) p.an = false;
        }
    }
}
}  // namespace tn
