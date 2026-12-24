#include "Orchester.h"

namespace tn {
Orchester::Orchester(uint32_t seed) : rn(seed) {
    harmF.set(880.f, 1.1f); harmL.set(2300.f, 0.7f); harmH.set(110.f);
    korpus1.set(196.f, 2.2f); korpus2.set(430.f, 1.6f); saiteH.set(95.f);
    bassF.set(1000.f, 0.6f); floeteF.set(3800.f, 0.6f); borsten.set(5200.f, 0.6f); faser.set(420.f); dosenluft.set(5200.f);
}

// Freie Stimme suchen, sonst die aelteste. Schlaginstrumente treffen denselben Ton noch einmal.
template <class V, size_t N> V& Orchester::nimm(std::array<V, N>& v, int midi) {
    V* w = nullptr;
    for (V& s : v) if (s.an && midi > 0 && s.midi == midi) { w = &s; break; }
    if (!w) for (V& s : v) if (!s.an) { w = &s; break; }
    if (!w) { w = &v[0]; for (V& s : v) if (s.n > w->n) w = &s; }
    if (w->an) w->rest += w->letzte;
    w->an = true; w->n = 0; w->midi = midi;
    return *w;
}

void Orchester::note(int inst, int midi, float laut, float sek, int art, float biege) {
    const float f = hz(float(midi)); const int dauer = std::max(int(sek * SR), 480);
    switch (inst) {
    case DOSE: {                                // Daumenklavier aus einer Konservendose
        SDose& s = nimm(dose, midi); s.m.leer(); float t = 2.1f * std::sqrt(262.f / f);
        s.m.set(0, f, t, 1.f); s.m.set(1, f * 1.0035f, t * 0.6f, 0.30f); s.m.set(2, f * 2.003f, t * 0.28f, 0.13f); s.m.set(3, f * 5.93f, 0.14f, 0.10f);
        s.m.set(4, 372.f * rn.um(0.02f), 0.085f, 0.34f); s.m.set(5, 905.f, 0.055f, 0.20f); s.m.set(6, 1730.f, 0.035f, 0.13f); s.m.set(7, f * 3.01f, 0.20f, 0.05f);
        s.m.schlag(laut * 0.21f); s.f.set(2300.f * rn.um(0.15f), 0.8f); s.ne = laut * 0.075f; s.ende = int(SR * t * 1.15f);
        break; }
    case HARMONIUM: {
        SHarm& s = nimm(harm, 0); s.f = f; s.biege = biege; s.h = s.h2 = 0; s.laut = laut * 0.078f; s.ende = dauer; s.midi = midi;
        break; }
    case SAITE: {                               // zwei Saiten je Chor, minimal verstimmt
        SSaite& s = nimm(saite, 0); float t = 2.6f * std::sqrt(196.f / f), hell = 1500.f + 3200.f * laut;
        s.a.zupfen(f * 0.9996f, t, 5200.f, 0.17f * rn.um(0.15f), hell, laut * 0.085f, rn); s.b.zupfen(f * 1.0011f, t * 0.8f, 4600.f, 0.23f, hell * 0.8f, laut * 0.060f, rn);
        s.ende = std::min(int(SR * t), dauer + int(SR * 1.2f)); s.midi = midi;
        break; }
    case METALL: {
        SMetall& s = nimm(metall, 0); s.m.leer(); s.laut = laut; float v = rn.um(0.012f);
        auto satz = [&](const float (&z)[8][3], float grund) { for (int i = 0; i < 8; ++i) s.m.set(i, z[i][0] * grund, z[i][1] * rn.um(0.1f), z[i][2]); };
        if (art == ROHR) { static const float z[8][3] = { { 1, .95f, 1 }, { 1.004f, .7f, .3f }, { 2.756f, .30f, .38f }, { 5.404f, .11f, .20f }, { 8.93f, .05f, .10f }, { .52f, .06f, .3f }, { 3.9f, .06f, .1f }, { 12.f, .03f, .05f } }; satz(z, f); s.ne = .10f; s.nd = zerfall(0.03f); s.f.set(2600, 1.f); s.m.schlag(laut * 0.17f); s.ende = int(SR * 1.2f); }
        else if (art == BLECH) { static const float z[8][3] = { { 212, .16f, .7f }, { 341, .19f, .6f }, { 476, .15f, .55f }, { 688, .13f, .5f }, { 951, .12f, .35f }, { 1377, .09f, .28f }, { 2040, .07f, .2f }, { 3110, .05f, .14f } }; satz(z, v); s.ne = .22f; s.nd = zerfall(0.09f); s.f.set(1900, .7f); s.m.schlag(laut * 0.10f); s.ende = int(SR * 0.45f); }
        else if (art == TROMMEL) { static const float z[8][3] = { { 98, .30f, 1 }, { 147, .22f, .6f }, { 263, .17f, .5f }, { 402, .20f, .42f }, { 655, .13f, .25f }, { 1120, .08f, .18f }, { 1730, .05f, .1f }, { 60, .2f, .5f } }; satz(z, v); s.ne = .12f; s.nd = zerfall(0.04f); s.f.set(700, .7f); s.m.schlag(laut * 0.16f); s.ende = int(SR * 0.6f); }
        else { static const float z[8][3] = { { 1180, .10f, .6f }, { 1830, .08f, .5f }, { 2570, .07f, .4f }, { 3420, .05f, .25f }, { 640, .05f, .4f }, { 4600, .03f, .12f }, { 905, .06f, .3f }, { 2210, .05f, .2f } }; satz(z, v); s.ne = .08f; s.nd = zerfall(0.015f); s.f.set(3000, .8f); s.m.schlag(laut * 0.055f); s.ende = int(SR * 0.3f); }
        break; }
    case BASS: {
        SBass& s = nimm(bass, 0); s.s.zupfen(f, 2.3f, 620.f + 500.f * laut, 0.21f, 380.f + 420.f * laut, laut * 0.17f, rn);
        s.t.set(190.f); s.ne = laut * 0.5f; s.ende = dauer + int(SR * 0.5f);
        break; }
    case BESEN: {
        SBesen& s = nimm(besen, 0); s.art = art; s.laut = laut; s.h = 0; s.f.set((art == WISCH ? 3000.f : 2300.f) * rn.um(0.12f), 0.65f);
        s.ende = art == WISCH ? std::max(dauer, int(SR * 0.3f)) : int(SR * 0.16f);
        break; }
    case FLOETE: {
        float von = f; for (SFloete& s : floete) if (s.an) { von = s.f; s.ende = std::min(s.ende, s.n + 5000); }          // gebunden: alter Ton klingt aus
        SFloete& s = nimm(floete, 0); s.f = f; s.von = lerp(f * 0.985f, von, 0.12f); s.h = 0; s.laut = laut; s.chiff = laut; s.pv = 0; s.ende = dauer; s.luft.set(f * 1.5f, 1.1f);
        break; }
    case KLAVIER: {                             // kuehl: gerade Teiltoene schwach, langer Nachklang
        SKlavier& s = nimm(klavier, midi); s.m.leer(); float t = 5.2f * std::pow(131.f / f, 0.55f);
        for (int k = 1; k <= 8; ++k) {
            float fk = f * float(k) * std::sqrt(1.f + 0.00045f * float(k * k)), a = std::pow(float(k), -1.35f) * std::fabs(std::sin(PI * float(k) * 0.128f)) * 2.3f * (k % 2 ? 1.f : 0.5f) * (0.6f + 0.5f * laut);
            float tk = t / (1.f + 0.55f * float(k - 1)); s.m.set(k * 2 - 2, fk, tk * 0.38f, a * 0.62f); s.m.set(k * 2 - 1, fk * 1.0007f, tk, a * 0.38f);
        }
        s.m.schlag(laut * 0.24f); s.t.set(420.f); s.ne = laut * 0.35f; s.ende = dauer;
        break; }
    case GLOCKE: {
        SGlocke& s = nimm(glocke, midi); s.m.leer(); float t = 1.9f * std::sqrt(1047.f / f);
        s.m.set(0, f, t, 1.f); s.m.set(1, f * 1.0022f, t * 0.7f, 0.35f); s.m.set(2, f * 2.756f, t * 0.28f, 0.20f); s.m.set(3, f * 5.404f, t * 0.09f, 0.07f); s.m.set(4, 610.f, 0.03f, 0.22f);
        s.m.schlag(laut * 0.15f); s.ne = laut * 0.03f; s.ende = int(SR * t * 1.1f);
        break; }
    default: break;
    }
}

void Orchester::block(const Rampe* g, Bus& b) {
    static constexpr float ORT[INST_N] = { -0.06f, -0.38f, 0.32f, 0.55f, 0.04f, -0.5f, 0.18f, -0.22f, 0.46f };
    static constexpr float HALL[INST_N] = { 0.34f, 0.26f, 0.24f, 0.30f, 0.06f, 0.10f, 0.42f, 0.40f, 0.42f };
    float tmp[BLOCK];
    // Eine Stimme fertig machen: Rest vom Neubelegen und weiches Ende
    auto fertig = [](Stimme& s, float y, int raus) {
        if (s.n > s.ende - raus) y *= clamp01(float(s.ende - s.n) / float(raus));
        s.letzte = y; y += s.rest; s.rest *= 0.992f;
        if (++s.n >= s.ende) { s.an = false; s.rest = 0; }
        return y;
    };
    auto irgend = [](const auto& v) { for (const auto& s : v) if (s.an) return true; return false; };
    auto raus = [&](int inst) {
        Pan p = pan(ORT[inst]);
        for (int i = 0; i < BLOCK; ++i) { float v = tmp[i] * g[inst].bei(i); b.l[i] += v * p.l; b.r[i] += v * p.r; b.h[i] += v * HALL[inst]; }
    };
    auto leer = [&] { std::memset(tmp, 0, sizeof tmp); };

    if (irgend(dose)) {
        leer(); const float nd = zerfall(0.018f);
        for (SDose& s : dose) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) { s.ne *= nd; tmp[i] += fertig(s, s.m.tick() * std::min(float(s.n) / 110.f, 1.f) + s.f.bp(rn.tick() * s.ne), 2400); }
        for (float& v : tmp) v = dosenluft.tick(v);
        raus(DOSE);
    }
    // Harmonium: zwei Zungenreihen und eine leise Oktave, der Balg atmet
    if (irgend(harm)) {
        leer(); if (balgR.chance(BDT * 1.3f)) balgZiel = balgR.tick(); balg += (balgZiel - balg) * BDT * 1.6f; dreh(trem, 4.7f * BDT);
        const float druck = 1.f + 0.22f * balg + 0.025f * sinus(trem), auf = 1.f - std::exp(-DT / 0.085f), ab = 1.f - std::exp(-DT / 0.11f);
        for (SHarm& s : harm) if (s.an) {
            float fb = s.f * (s.biege != 0.f ? std::pow(2.f, s.biege * smooth01(0.15f, 1.f, float(s.n) / float(s.ende)) / 12.f) : 1.f) * (1.f + 0.0008f * balg), inc = fb * DT;
            for (int i = 0; i < BLOCK && s.an; ++i) {
                bool halt = s.n < s.ende - 24000 || s.n < s.ende * 3 / 4;      // Abklingen gehoert zur Laenge
                float k = halt ? auf : ab; s.h += k * ((halt ? 1.f : 0.f) - s.h); s.h2 += k * (s.h - s.h2);
                float y = saege(s.p1, inc) * 0.55f + saege(s.p2, inc * 1.0021f) * 0.45f + saege(s.p3, inc * 2.0012f) * 0.16f + rn.tick() * 0.035f;
                tmp[i] += fertig(s, y * s.h2 * s.laut * druck, 480);
            }
        }
        for (float& v : tmp) { float x = harmL.lp(harmH.tick(v)); v = x * 0.8f + harmF.bp(x) * 0.55f; }
        raus(HARMONIUM);
    }
    if (irgend(saite)) {
        leer();
        for (SSaite& s : saite) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) tmp[i] += fertig(s, s.a.tick() + s.b.tick(), 7200);
        for (float& v : tmp) { float x = saiteH.tick(v); v = x * 0.75f + korpus1.bp(x) * 0.5f + korpus2.bp(x) * 0.45f; }
        raus(SAITE);
    }
    if (irgend(metall)) {
        leer();
        for (SMetall& s : metall) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) { s.ne *= s.nd; tmp[i] += fertig(s, s.m.tick() + s.f.bp(rn.tick()) * s.ne * s.laut * std::min(float(s.n) / 30.f, 1.f), 1200); }
        raus(METALL);
    }
    if (irgend(bass)) {
        leer(); const float nd = zerfall(0.05f);
        for (SBass& s : bass) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) { s.ne *= nd; tmp[i] += fertig(s, s.s.tick() + s.t.tick(rn.tick() * s.ne), 9600); }
        for (float& v : tmp) { v = weich(bassF.lp(v) * 2.9f) * 0.30f; }        // Saettigung: auch kleine Lautsprecher hoeren den Ton
        raus(BASS);
    }
    if (irgend(besen)) {
        leer();
        for (SBesen& s : besen) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) {
            float u = float(s.n) / float(s.ende), z = s.art == WISCH ? std::pow(fenster(std::sqrt(u)), 1.3f) * 0.55f : expS(-float(s.n) * DT / 0.026f);
            s.h += 0.02f * (z - s.h); float w = rn.tick(), st = faser.tick(rn.tick()) * 7.f;       // einzelne Borsten
            tmp[i] += fertig(s, s.f.bp(w * (0.55f + 0.45f * std::fabs(st))) * s.h * s.laut * 0.50f, 480);
        }
        for (float& v : tmp) v = borsten.lp(v);
        raus(BESEN);
    }
    if (irgend(floete)) {
        leer();
        for (SFloete& s : floete) if (s.an || s.h > 1e-4f) for (int i = 0; i < BLOCK && s.an; ++i) {
            float t = float(s.n) * DT, rein = clamp01(t / 0.09f), vib = smooth01(0.35f, 1.1f, t); dreh(s.pv, 4.6f * DT);
            float zitter = sinus(s.pv), f = lerp(s.von, s.f, 1.f - expS(-t / 0.035f)) * (1.f + 0.0045f * vib * zitter);
            dreh(s.p, f * DT); float h = s.h; h += 0.0011f * (rein - h); s.h = h; s.chiff *= 0.99975f;
            float w = s.luft.bp(rn.tick()), y = sinus(s.p) + 0.20f * h * sinus(s.p * 2.f) + 0.09f * h * sinus(s.p * 3.f);
            tmp[i] += fertig(s, (y * h * (1.f + 0.06f * vib * zitter) + w * (0.16f * h + 0.35f * s.chiff * rein)) * s.laut * 0.115f, 5000);
        }
        for (float& v : tmp) v = floeteF.lp(v);
        raus(FLOETE);
    }
    if (irgend(klavier)) {
        leer(); const float nd = zerfall(0.045f);
        for (SKlavier& s : klavier) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) { s.ne *= nd; tmp[i] += fertig(s, s.m.tick() * std::min(float(s.n) / 150.f, 1.f) + s.t.tick(rn.tick() * s.ne), 14400); }
        raus(KLAVIER);
    }
    if (irgend(glocke)) {
        leer(); const float nd = zerfall(0.008f);
        for (SGlocke& s : glocke) if (s.an) for (int i = 0; i < BLOCK && s.an; ++i) { s.ne *= nd; tmp[i] += fertig(s, s.m.tick() * std::min(float(s.n) / 50.f, 1.f) + rn.tick() * s.ne, 2400); }
        raus(GLOCKE);
    }
}
}  // namespace tn
