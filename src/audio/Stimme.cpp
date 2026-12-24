#include "Stimme.h"

namespace tn {
// Vokale eines tiefen Erwachsenen in Hz: a e i o u ae oe ue und das kurze Murmel-e
static constexpr float VOKAL[9][3] = {
    { 730, 1250, 2500 }, { 420, 2050, 2650 }, { 290, 2250, 3000 }, { 440, 850, 2450 }, { 320, 760, 2300 }, { 610, 1750, 2500 }, { 430, 1480, 2300 }, { 300, 1700, 2250 }, { 500, 1450, 2450 } };
// Stimmbild einer Person
struct Person {
    float f0, spanne;            // Grundton, Umfang der Satzmelodie
    float rohr;                  // Laenge des Mundraums als Faktor auf die Formanten
    float offen;                 // Anteil, in dem die Stimmlippen offen sind: gross = weich
    float hauch, rauh, zittern, kippen;   // Luft, Rauheit, Tremor, Brueche
    float dauer, laut, hoch, hohl, hall;  // hoch = Tiefpass in Hz
    float vokal[9];              // wie oft welcher Vokal
};
static constexpr Person P[] = {
    // f0   spanne rohr  offen hauch rauh  zitt  kipp  dauer laut   hoch  hohl  hall    a  e  i  o  u  ae oe ue @
    { 148, 0.10f, 1.06f, 0.70f, 0.30f, 0.02f, 0.004f, 0.00f, 0.085f, 0.50f, 2500, 0.00f, 0.06f, { 2, 1, 0, 2, 1, 0, 1, 0, 4 } },   // Ich: leise, etwas Luft
    { 278, 0.18f, 1.16f, 0.52f, 0.20f, 0.12f, 0.034f, 0.16f, 0.098f, 0.52f, 3900, 0.00f, 0.08f, { 1, 3, 2, 0, 0, 4, 1, 1, 1 } },   // Brzoska: bruechig, hell
    {  78, 0.06f, 0.88f, 0.60f, 0.07f, 0.05f, 0.003f, 0.00f, 0.066f, 1.27f, 1700, 0.00f, 0.05f, { 1, 0, 0, 4, 4, 0, 1, 0, 1 } },   // Tomek: tief und kurz
    {  97, 0.12f, 0.94f, 0.74f, 0.04f, 0.00f, 0.004f, 0.00f, 0.122f, 0.98f, 2100, 0.00f, 0.08f, { 4, 0, 0, 4, 2, 0, 0, 0, 1 } },   // Wuttke: glatt und tief
    { 202, 0.15f, 1.12f, 0.46f, 0.22f, 0.42f, 0.006f, 0.05f, 0.080f, 0.62f, 3300, 0.00f, 0.06f, { 4, 1, 0, 1, 0, 3, 2, 0, 1 } },   // Kiki: rau
    { 120, 0.09f, 0.98f, 0.66f, 0.16f, 0.03f, 0.012f, 0.00f, 0.112f, 0.90f, 2300, 0.55f, 0.34f, { 1, 0, 0, 4, 3, 0, 2, 0, 1 } },   // Adomeit: hohl
    { 176, 0.05f, 1.08f, 0.56f, 0.12f, 0.00f, 0.001f, 0.00f, 0.102f, 0.60f, 4300, 0.00f, 0.14f, { 1, 4, 2, 0, 0, 1, 0, 3, 0 } },   // Sandmann: kuehl, fast ohne Melodie
    { 236, 0.20f, 1.10f, 0.68f, 0.14f, 0.02f, 0.006f, 0.00f, 0.070f, 0.74f, 2900, 0.00f, 0.07f, { 4, 1, 1, 3, 0, 1, 0, 0, 2 } },   // Nilay: schnell und warm
    { 345, 0.18f, 1.36f, 0.60f, 0.14f, 0.03f, 0.008f, 0.03f, 0.082f, 0.50f, 4600, 0.00f, 0.06f, { 3, 3, 4, 1, 0, 2, 0, 0, 0 } },   // Juri: hoch
    { 176, 0.05f, 1.08f, 0.56f, 0.12f, 0.00f, 0.001f, 0.00f, 0.102f, 0.00f, 4300, 0.00f, 0.14f, { 1, 1, 1, 1, 1, 1, 1, 1, 1 } },   // Hund: spricht nicht
    { 132, 0.24f, 0.96f, 0.58f, 0.24f, 0.00f, 0.004f, 0.02f, 0.094f, 0.70f, 3100, 0.00f, 0.10f, { 1, 3, 1, 1, 0, 3, 2, 2, 1 } },   // Vogt: weich, singt fast
    { 188, 0.16f, 1.04f, 0.78f, 0.06f, 0.10f, 0.003f, 0.00f, 0.078f, 0.98f, 2700, 0.00f, 0.09f, { 4, 0, 1, 3, 1, 1, 0, 0, 1 } },   // Quint: laut, gewohnt gegen Motoren zu reden
    { 164, 0.07f, 1.10f, 0.44f, 0.42f, 0.04f, 0.010f, 0.08f, 0.072f, 0.42f, 2400, 0.00f, 0.05f, { 0, 2, 3, 0, 2, 0, 0, 2, 3 } },   // Pohl: fast gefluestert
    { 214, 0.12f, 1.12f, 0.80f, 0.10f, 0.12f, 0.005f, 0.00f, 0.066f, 0.92f, 3500, 0.00f, 0.05f, { 4, 3, 0, 2, 0, 0, 1, 1, 0 } },   // Mara: schnell, knapp, etwas rau
    { 192, 0.09f, 1.02f, 0.62f, 0.20f, 0.05f, 0.012f, 0.05f, 0.108f, 0.66f, 3300, 0.00f, 0.16f, { 3, 1, 2, 1, 2, 1, 2, 0, 0 } },   // Ehmke: langsam und genau, wie eine Ansage
};

Stimmen::Stimmen() { for (Sprecher& s : sp) { s.gleich.set(55.f); s.zisch.set(3300.f, 0.8f); s.hauchF.set(1500.f, 0.5f); } }

void Stimmen::silbe(int wer, float betonung) {
    wer = std::clamp(wer, 0, 8); betonung = std::clamp(betonung, -1.f, 1.5f);
    Sprecher* s = nullptr;
    for (Sprecher& x : sp) if (x.wer == wer) s = &x;
    if (!s) { s = &sp[0]; for (Sprecher& x : sp) if (x.seit > s->seit) s = &x; }     // wer am laengsten schweigt, gibt seinen Platz
    if (s->wer != wer) { s->wer = wer; s->zahl = 0; s->f0 = P[wer].f0; s->seit = 9.f; s->tp.set(P[wer].hoch); s->tp2.set(P[wer].hoch * 1.3f); s->neigung.set(P[wer].f0 * (P[wer].offen > 0.62f ? 14.f : 42.f)); std::memset(s->hohl, 0, sizeof s->hohl); }
    neueSilbe(*s, betonung);
    haltZeit = 0.5f;
}

void Stimmen::neueSilbe(Sprecher& s, float betonung) {
    const Person& p = P[s.wer]; if (s.seit > 0.35f) { s.zahl = 0; s.kipp = 1; }      // nach einer Pause beginnt ein neuer Satz
    // Vokal nach Vorliebe, nicht zweimal derselbe
    auto waehle = [&](int nicht) { float sum = 0; for (int i = 0; i < 9; ++i) if (i != nicht) sum += p.vokal[i]; float z = zf.f() * sum; for (int i = 0; i < 9; ++i) if (i != nicht) { z -= p.vokal[i]; if (z <= 0) return i; } return 8; };
    auto laut = [&](int v) { Laut l; for (int i = 0; i < 3; ++i) l.f[i] = VOKAL[v][i] * p.rohr * zf.um(0.035f); return l; };
    int a = waehle(s.letzterVokal); s.letzterVokal = a; s.v1 = laut(a); s.v2 = zf.chance(0.4f) ? laut(waehle(a)) : s.v1;
    for (int i = 0; i < 3; ++i) s.v2.f[i] = lerp(s.v1.f[i], s.v2.f[i], 0.55f);      // Murmeln: Laute werden nur angedeutet
    // Anlaut: 0 weich, 1 Nasal (m n), 2 Verschluss (b d g), 3 Gleiter (l w r), 4 Reibelaut (s sch f)
    float z = zf.f(); s.art = s.zahl == 0 ? (z < 0.5f ? 1 : 3) : z < 0.12f ? 0 : z < 0.40f ? 1 : z < 0.66f ? 2 : z < 0.88f ? 3 : 4;
    static constexpr float ORT[3][3] = { { 260, 850, 2200 }, { 270, 1650, 2550 }, { 280, 1950, 2300 } }; int o = zf.i(3); for (int i = 0; i < 3; ++i) s.ort.f[i] = ORT[o][i] * p.rohr;
    s.dauer = std::clamp(p.dauer * zf.um(0.14f) * (1.f + 0.28f * betonung), 0.060f, 0.130f);
    s.kons = std::min(s.art == 0 ? 0.008f : s.art == 2 ? 0.024f : s.art == 4 ? 0.034f : 0.028f, s.dauer * 0.36f);
    // Satzmelodie: hoch beginnen, langsam sinken, kleine Spruenge; nach einigen Silben wieder ansetzen
    if (s.zahl > 8 && zf.chance(0.3f)) s.zahl = 1;
    float sinken = 0.55f - 0.16f * float(s.zahl), hub = p.spanne * (std::max(sinken, -0.8f) + zf.tick() * 0.55f + betonung * 1.1f);
    float neu = p.f0 * (1.f + hub); s.kipp = zf.chance(p.kippen) ? 1.32f : 1.f;
    s.von = s.seit < 0.2f ? lerp(s.f0, neu, 0.45f) : neu * 1.02f; s.bis = neu * (betonung > 0.6f ? 1.05f : 0.965f);
    s.laut = p.laut * (0.86f + 0.14f * zf.f()) * (1.f + 0.38f * betonung); s.t = 0; s.seit = 0; s.an = true; ++s.zahl;
}

void Stimmen::formanten(Sprecher& s, const Person& p) {
    const float u = s.t < s.kons ? 0.f : smooth01(0.f, 0.034f, s.t - s.kons), w = smooth01(0.35f, 1.f, s.t / s.dauer);
    static constexpr float BR[4] = { 75, 105, 150, 240 };
    for (int i = 0; i < 4; ++i) {
        float ziel = i < 3 ? lerp(s.art == 0 ? s.v1.f[i] : lerp(s.ort.f[i], s.v1.f[i], 0.25f), lerp(s.v1.f[i], s.v2.f[i], w), u) : 3550.f * p.rohr;
        s.F[i] += 0.075f * (ziel - s.F[i]);                                          // der Mund ist traege
        float bw = BR[i] * (1.f + 0.7f * p.hauch) * (s.art == 1 ? 1.8f - 0.8f * u : 1.f), r = std::exp(-PI * bw / SR);
        s.C[i] = -r * r; s.B[i] = 2.f * r * std::cos(2.f * PI * s.F[i] / SR); s.A[i] = 1.f - s.B[i] - s.C[i];
    }
}

void Stimmen::block(Bus& b) {
    haltZeit = std::max(0.f, haltZeit - BDT); redetZeit += (haltZeit > 0 ? 0.02f : 0.004f) * ((haltZeit > 0 ? 1.f : 0.f) - redetZeit);
    for (Sprecher& s : sp) {
        if (s.wer < 0) continue;
        s.seit += BDT; if (!s.an) continue;
        const Person& p = P[s.wer]; const Pan o = pan(s.wer == 0 ? -0.05f : 0.08f);
        for (int i = 0; i < BLOCK; ++i) {
            if ((i & 15) == 0) {
                formanten(s, p); if (zf.chance(0.02f)) s.wackelZ = zf.tick(); s.wackel += 0.03f * (s.wackelZ - s.wackel); dreh(s.zit, 5.6f * DT * 16.f);
                float ton = lerp(s.von, s.bis, smooth01(0.f, 1.f, s.t / s.dauer)) * (1.f + p.zittern * sinus(s.zit) + 0.012f * s.wackel);
                if (s.kipp > 1.f && s.t > s.dauer * 0.55f) ton *= s.kipp;           // Stimme bricht kurz nach oben
                s.f0 += 0.10f * (ton - s.f0);
            }
            // Stimmlippen: Ableitung des Luftstroms, oeffnet langsam, schliesst schnell
            float inc = s.f0 * s.jit * DT, alt = s.p; dreh(s.p, inc);
            if (s.p < alt) { s.wechsel = !s.wechsel; s.puls = 1.f + 0.03f * zf.tick() - p.rauh * (s.wechsel ? 0.95f : 0.f) + 0.4f * p.rauh * zf.tick(); s.jit = 1.f + (0.004f + 0.05f * p.rauh) * zf.tick(); }   // kein Puls gleicht dem naechsten
            const float tp = p.offen * 0.72f, tn_ = p.offen * 0.28f; float g = 0, offen = 0;
            if (s.p < tp) { float x = s.p / tp * 0.5f; g = sinus(x) * 0.5f / tp; offen = s.p / tp; }
            else if (s.p < tp + tn_) { float x = (s.p - tp) / tn_ * 0.25f; g = -sinus(x) / (2.f * tn_); offen = 1.f; }
            float zu = s.p - (tp + tn_); if (zu < 0) zu += 1.f; g += blep(zu, inc) * -0.25f / tn_;    // Schliessen ohne Spiegelungen
            float w = rn.tick(), quelle = s.neigung.tick(g * 0.42f) * s.puls + s.hauchF.hp(w) * p.hauch * (0.10f + 0.24f * offen);
            // Huelle: Anlaut leiser, dann auf, am Ende weich zu
            float ziel, t = s.t;
            if (t < s.kons) ziel = s.art == 1 ? 0.34f : s.art == 3 ? 0.42f : s.art == 0 ? 0.5f : s.art == 2 ? 0.05f : 0.10f; else ziel = t < s.dauer - 0.022f ? 1.f - 0.22f * (t - s.kons) / s.dauer : 0.f;
            s.h += (ziel > s.h ? 0.0042f : 0.0028f) * (ziel - s.h);
            float y = quelle * s.h;
            for (int k = 0; k < 4; ++k) { float v = s.A[k] * y + s.B[k] * s.y1[k] + s.C[k] * s.y2[k]; s.y2[k] = s.y1[k]; s.y1[k] = v; y = v; }
            if (s.art == 4) y += s.zisch.bp(w) * fenster(t / (s.kons * 1.5f)) * 0.16f;
            else if (s.art == 2 && t > s.kons * 0.7f) y += s.zisch.bp(w) * expS(-(t - s.kons * 0.7f) / 0.004f) * std::min((t - s.kons * 0.7f) / 0.0008f, 1.f) * 0.09f;
            y = s.tp2.tick(s.tp.tick(s.gleich.tick(y))) * s.lautG * 0.20f; s.lautG += 0.0025f * (s.laut - s.lautG);
            if (p.hohl > 0) { float v = s.hohl[(s.hw - 271) & 1023] * 0.55f + s.hohl[(s.hw - 613) & 1023] * 0.35f; s.hohl[s.hw & 1023] = y + v * 0.45f; ++s.hw; y = y * 0.8f + v * p.hohl; }
            b.l[i] += y * o.l; b.r[i] += y * o.r; b.h[i] += y * p.hall; s.t += DT;
        }
        if (s.t > s.dauer + 0.09f && s.h < 1e-4f) s.an = false;
    }
}
}  // namespace tn
