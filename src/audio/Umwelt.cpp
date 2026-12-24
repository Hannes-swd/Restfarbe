#include "Umwelt.h"

namespace tn {
Umwelt::Umwelt() {
    for (int c = 0; c < 2; ++c) {
        st1[c].set(150.f); st2[c].set(110.f); stB[c].set(260.f, 0.6f); rH[c].set(380.f); rT[c].set(5200.f); rP[c].set(c ? 3100.f : 2700.f, 0.8f);
        fT[c].set(170.f); fB[c].set(c ? 128.f : 108.f, 0.8f); wL[c].set(1300.f); wR[c].set(1300.f); vT[c].set(4300.f);
    }
    auto_.set(340.f, 0.7f); fZ.set(3200.f, 0.6f); kT.set(1500.f); bT.set(190.f);
    static constexpr float M[4] = { 47.f, 71.f, 98.f, 143.f }; for (int i = 0; i < 4; ++i) bM[i].set(M[i], 7.f);
    for (int i = 0; i < 3; ++i) { tr[i].wumm.set(260.f); tr[i].brumm.set(520.f); tr[i].nass.set(620.f + 130.f * float(i), 0.7f); tr[i].bauch.set(92.f + 11.f * float(i), 3.f); tr[i].t = float(i) * 7.f; tr[i].p = float(i) * 0.31f; }
    knopf.set(0, 2350.f, 0.05f, 0.6f); knopf.set(1, 3680.f, 0.035f, 0.35f); knopf.set(2, 1290.f, 0.04f, 0.5f); knopf.set(3, 5100.f, 0.02f, 0.15f);
    static constexpr float B[8] = { 87, 134, 171, 238, 316, 409, 533, 702 }; for (int i = 0; i < 8; ++i) blech.set(i, B[i], 0.075f - 0.004f * float(i), 0.018f);
    static constexpr float Q[8] = { 520, 790, 1240, 1710, 2350, 3100, 980, 340 }; for (int i = 0; i < 8; ++i) quietsch.set(i, Q[i], 0.05f, 0.25f / (1.f + 0.3f * float(i)));
    for (int i = 0; i < 5; ++i) { kF[i].a = kF[i].b = 300.f + 230.f * float(i); }
    wB[0].set(310.f, 1.2f); wB[1].set(390.f, 1.1f); uhrM.set(0, 1720.f, 0.030f, 0.5f); uhrM.set(1, 2890.f, 0.018f, 0.3f); uhrM.set(2, 640.f, 0.045f, 0.5f); uhrM.set(3, 4300.f, 0.012f, 0.12f);
    naehM.hart = 0.4f; naehM.set(0, 148.f, 0.045f, 0.8f); naehM.set(1, 410.f, 0.028f, 0.5f); naehM.set(2, 1130.f, 0.016f, 0.25f); naehM.set(3, 2260.f, 0.010f, 0.12f); raB.set(1250.f, 1.1f); raR.set(2100.f, 0.8f); naB.set(720.f, 1.0f);
    for (int i = 0; i < 6; ++i) mB[i].set(360.f + 135.f * float(i), 2.6f);
    for (int i = 0; i < 3; ++i) { vo[i].luecke = 1.5f + 2.6f * float(i); vo[i].art = i; }
}

template <size_t N> void Umwelt::tropf(std::array<Tropfen, N>& t, float f, float steig, float t60, float laut, float ort) {
    for (Tropfen& x : t) if (x.h < 1e-5f) { x.p = 0; x.f = f * DT; x.df = 1.f + steig * DT; x.h = laut; x.d = zerfall(t60); x.o = pan(ort); return; }
}
template <size_t N> void Umwelt::tropfenBlock(std::array<Tropfen, N>& t, Bus& b, float hall) {
    for (Tropfen& x : t) if (x.h >= 1e-5f) for (int i = 0; i < BLOCK; ++i) {
        dreh(x.p, x.f); x.f *= x.df; x.h *= x.d; float y = sinus(x.p) * x.h; b.l[i] += y * x.o.l; b.r[i] += y * x.o.r; b.h[i] += y * hall;
    }
}

void Umwelt::block(const Umgebung& u, Bus& b) {
    zeit += BDT; if (zeit > 1024.f) zeit -= 1024.f;
    const float s = std::fmod(u.stunde + 48.f, 24.f), nacht = std::max(smooth01(19.f, 22.5f, s), 1.f - smooth01(4.5f, 7.f, s));
    const float morgen = smooth01(5.f, 6.6f, s) * (1.f - smooth01(8.6f, 11.2f, s));
    sStadt.weiter(0.55f + 0.45f * nacht, 1.f); sRegen.weiter(clamp01(u.regen), 0.9f); sFeuer.weiter(clamp01(u.feuer), 0.35f); sWaesche.weiter(clamp01(u.waesche), 0.35f);
    sKanal.weiter(clamp01(u.kanal), 0.4f); sSchrott.weiter(clamp01(u.schrott), 0.4f); sBogen.weiter(clamp01(u.bogen), 0.5f); sVogel.weiter(morgen * (1.f - 0.8f * clamp01(u.regen * 1.5f)) * (1.f - 0.4f * u.bogen), 1.f);
    sInnen.weiter(clamp01(u.innen), 0.12f); const float trist = clamp01(-u.laune), warm = clamp01(1.f - 1.4f * u.schnee) * (1.f - clamp01(u.regen * 2.f)) * (1.f - u.stadt);
    sWind.weiter(std::max(0.60f * u.schnee, 0.55f * trist) * (1.f - 0.5f * u.stadt), 1.2f); sNachtT.weiter(nacht * warm * (1.f - 0.6f * trist), 1.5f); sMenge.weiter(clamp01(u.menge), 0.6f);
    sUhr.weiter(clamp01(u.uhr), 0.25f); sRadio.weiter(clamp01(u.radio), 0.25f); sNaeh.weiter(clamp01(u.naeh), 0.25f);
    aussen.leer(); Bus& strasse = aussen;
    stadt(u, strasse);
    if (!sRegen.still()) regen(strasse);
    if (!sFeuer.still()) feuer(b);
    if (!sWaesche.still()) waesche(b);
    if (!sKanal.still()) kanal(strasse);
    if (!sSchrott.still()) schrott(strasse);
    if (!sBogen.still()) bogen(b);
    if (!sVogel.still()) voegel(u, strasse);
    if (!sWind.still()) wind(strasse);
    if (!sNachtT.still()) nachttiere(strasse);
    if (!sMenge.still()) menge(b);
    if (!sUhr.still()) uhr(b);
    if (!sRadio.still()) radio(b);
    if (!sNaeh.still()) naeh(b);
    // Durch die Wand kommt nur, was tief ist
    const float f = 20000.f * std::pow(0.026f, sInnen.b); for (Tief* t : { &iL[0], &iL[1], &iR[0], &iR[1] }) t->set(f);
    for (int i = 0; i < BLOCK; ++i) { const float n = sInnen.bei(i), g = 1.f + n * (1.9f * sRegen.b - 0.35f), l = iL[1].tick(iL[0].tick(aussen.l[i])), r = iR[1].tick(iR[0].tick(aussen.r[i])); b.l[i] += lerp(aussen.l[i], l, n) * g; b.r[i] += lerp(aussen.r[i], r, n) * g; b.h[i] += aussen.h[i] * (1.f - 0.8f * n); }
}

// Wind um die Hausecken: zwei wandernde Baender, dazu ein leises Pfeifen in starken Boeen
void Umwelt::wind(Bus& b) {
    wT -= BDT; if (wT < 0) { wT = zf.r(2.f, 6.5f); wZ = zf.f(); } wBoe.weiter(0.25f + 0.75f * wZ, 1.6f); const float w0 = wBoe.b;
    wB[0].set(240.f + 300.f * w0 + 60.f * noise1(zeit * 0.7f, 90), 1.3f); wB[1].set(300.f + 360.f * w0 + 70.f * noise1(zeit * 0.6f, 91), 1.2f); wB[2].set(820.f + 260.f * w0 + 40.f * noise1(zeit * 1.9f, 92), 11.f);
    for (int i = 0; i < BLOCK; ++i) { const float g = sWind.bei(i) * wBoe.bei(i), w = rn.tick(), w2 = rn.tick(), p = wB[2].bp(w) * wBoe.b * wBoe.b * 0.030f; const float l = wB[0].bp(w) * 0.200f + p * 2.f, r = wB[1].bp(w2) * 0.200f + p * 1.4f; b.l[i] += l * g; b.r[i] += r * g; b.h[i] += (l + r) * 0.10f * g; }
}
// Warme Naechte: eine Grille im Unkraut, weit weg ein Kauz
void Umwelt::nachttiere(Bus& b) {
    kauzT -= BDT; if (kauzT < -3.4f) { kauzT = zf.r(16.f, 42.f); kauzO = zf.tick() * 0.8f; kauzF = zf.um(0.05f); } const Pan o = pan(kauzO), go = pan(0.45f);
    for (int i = 0; i < BLOCK; ++i) {
        const float g = sNachtT.bei(i); grT += DT; if (grT > 0.86f + 0.5f * grN) { grT = 0; grN = zf.f(); }      // drei Zirper, Pause
        const float z = grT / 0.052f, c = z < 3.f ? fenster((z - std::floor(z)) * 1.35f) : 0.f; dreh(grP, (3900.f + 60.f * grN) * DT); const float gr = sinus(grP) * c * 0.0045f;
        float h = 0, f = 640.f; if (kauzT < 0) { const float t = -kauzT + float(i) * DT; if (t < 0.75f) { h = fenster(t / 0.75f); f = 640.f - 50.f * t; } else if (t > 1.7f && t < 1.86f) h = fenster((t - 1.7f) / 0.16f) * 0.6f; else if (t > 1.95f && t < 3.2f) { h = std::pow(fenster(std::pow((t - 1.95f) / 1.25f, 0.6f)), 0.8f) * (0.75f + 0.25f * sinus(t * 9.f)); f = 665.f - 45.f * (t - 1.95f); } }
        kauzH += 0.003f * (h - kauzH); dreh(kauzP, f * kauzF * DT); const float k = (sinus(kauzP) + 0.06f * sinus(kauzP * 2.f)) * kauzH * 0.030f;
        b.l[i] += (gr * go.l + k * o.l) * g; b.r[i] += (gr * go.r + k * o.r) * g; b.h[i] += (k * 1.5f + gr * 0.3f) * g;
    }
}
// Viele Leute reden, keiner ist zu verstehen
void Umwelt::menge(Bus& b) {
    for (int k = 0; k < 6; ++k) { const float a = noise1(zeit * (3.6f + 0.55f * float(k)), 100u + uint32_t(k)), satz = smooth01(0.32f, 0.55f, noise1(zeit * (0.31f + 0.05f * float(k)), 110u + uint32_t(k))); mA[k].weiter(a * a * satz * 1.6f, 0.03f); mB[k].set((330.f + 130.f * float(k)) * (0.8f + 0.5f * noise1(zeit * 2.3f, 120u + uint32_t(k))), 2.8f); }
    for (int i = 0; i < BLOCK; ++i) { const float g = sMenge.bei(i), w = rn.tick(), w2 = rn.tick(); float l = 0, r = 0; for (int k = 0; k < 6; ++k) { const float y = mB[k].bp(k & 1 ? w : w2) * mA[k].bei(i); l += y * (k < 3 ? 1.f : 0.35f); r += y * (k < 3 ? 0.35f : 1.f); } b.l[i] += l * 0.130f * g; b.r[i] += r * 0.130f * g; b.h[i] += (l + r) * 0.018f * g; }
}
void Umwelt::uhr(Bus& b) {
    uhrT -= BDT; if (uhrT < 0) { uhrT += 0.5f; uhrHin = !uhrHin; uhrM.schlag(uhrHin ? 0.030f : 0.021f); }
    for (int i = 0; i < BLOCK; ++i) { const float y = uhrM.tick() * sUhr.bei(i); b.l[i] += y * 0.45f; b.r[i] += y * 0.85f; b.h[i] += y * 0.25f; }
}
// Ein kleines Radio spielt eine alte Fassung vom Lied der Strasse
void Umwelt::radio(Bus& b) {
    static constexpr int8_t M[32] = { 0, -1, 7, 9, 7, -1, -1, 4, 5, 2, -1, 0, -1, -1, 0, 7, 11, 9, -1, 5, 7, 4, 2, -1, -5, 0, -1, -1, -1, -1, -1, -1 };
    raT -= BDT; if (raT < 0) { raT += 0.34f; const int n = M[raN++ % 32]; if (n > -20 && n != -1) { raF = hz(float(67 + n)); raH = 1; } } const float d = zerfall(1.5f);
    for (int i = 0; i < BLOCK; ++i) { raH *= d; const float q = saege(raP, raF * (1.f + 0.004f * sinus(zeit * 5.f)) * DT) * raH, w = rn.tick(); const float y = (raB.bp(weich(q * 1.5f)) * 0.034f + raR.bp(w) * 0.0040f * (0.6f + 0.8f * noise1(zeit * 1.3f, 130))) * sRadio.bei(i); b.l[i] += y * 0.8f; b.r[i] += y * 0.4f; b.h[i] += y * 0.25f; }
}
// Naehmaschine: laeuft an, rattert eine Naht lang, bleibt stehen
void Umwelt::naeh(Bus& b) {
    naT -= BDT; if (naT < -naL) { naT = zf.r(2.5f, 8.f); naL = zf.r(1.2f, 4.f); } const float ziel = naT < 0 ? smooth01(0.f, 0.35f, -naT) * smooth01(0.f, 0.3f, naL + naT) : 0.f; const float vor = naP; naP += 12.5f * ziel * BDT; if (std::floor(naP) != std::floor(vor)) naehM.schlag(0.075f * (0.7f + 0.3f * zf.f())); if (naP > 1024.f) naP -= 1024.f;
    for (int i = 0; i < BLOCK; ++i) { const float g = sNaeh.bei(i), y = (naehM.tick() + naB.bp(rn.tick()) * 0.018f * ziel) * g; b.l[i] += y * 0.85f; b.r[i] += y * 0.5f; b.h[i] += y * 0.20f; }
}

// Ferne Stadt: tiefes Brummen, ab und zu ein Auto weit weg
void Umwelt::stadt(const Umgebung&, Bus& b) {
    autoT += BDT; if (autoT > autoD) { autoT = 0; autoD = zf.r(9.f, 22.f); autoP = zf.tick() * 0.8f; autoL = zf.r(0.35f, 1.f); }
    const float a = autoL * std::pow(fenster(autoT / autoD), 2.f), welle = 0.8f + 0.4f * noise1(zeit * 0.13f, 5); const Pan p = pan(autoP + 0.4f * (autoT / autoD - 0.5f));
    for (int i = 0; i < BLOCK; ++i) {
        float g = sStadt.bei(i), x[2];
        for (int c = 0; c < 2; ++c) { float w = rn.tick(), t = st2[c].tick(st1[c].tick(w)); x[c] = (t * 0.24f + stB[c].bp(t) * 0.36f) * welle * g; }
        float w = auto_.bp(rn.tick()) * a * 0.022f * g;
        b.l[i] += x[0] * 0.80f + x[1] * 0.20f + w * p.l; b.r[i] += x[1] * 0.80f + x[0] * 0.20f + w * p.r; b.h[i] += w * 0.4f;
    }
}

// Regen: feiner Schleier, Prasseln aus vielen kleinen Schlaegen, einzelne Tropfen aus der Dachrinne
void Umwelt::regen(Bus& b) {
    const float r = sRegen.b; rBoe.weiter(0.72f + 0.55f * noise1(zeit * 0.31f, 9), 0.4f);
    const float dichte = (500.f + 5200.f * r) * DT, hoch = (2600.f + 3800.f * r) * (1.f - 0.62f * sBogen.b);         // unter dem Bogen klingt er nur von draussen herein
    for (int c = 0; c < 2; ++c) rT[c].set(hoch);
    if (zf.chance((2.f + 12.f * r) * BDT)) { float n = zf.f(); tropf(rTr, 750.f + 1700.f * n, zf.r(4.f, 16.f), zf.r(0.03f, 0.08f), (0.006f + 0.022f * zf.f() * zf.f()) * std::sqrt(r) * (1.3f - 0.7f * n), zf.tick()); }
    rinne -= BDT; if (rinne < 0) { rinne = zf.r(0.32f, 1.15f); tropf(rTr, zf.r(380.f, 520.f), zf.r(3.f, 8.f), 0.11f, 0.030f * std::sqrt(r) * zf.r(0.5f, 1.f), -0.55f); }
    for (int i = 0; i < BLOCK; ++i) {
        float g = sRegen.bei(i), gs = (0.25f + 0.75f * g) * g * rBoe.bei(i), x[2];
        for (int c = 0; c < 2; ++c) {
            float w = rn.tick(), im = zf.f() < dichte ? zf.tick() * (0.3f + 1.7f * zf.f() * zf.f()) : 0.f;
            x[c] = rT[c].tick(rH[c].tick(rRosa[c].tick(w))) * 0.090f * gs + rP[c].bp(im) * 0.17f * g;
        }
        b.l[i] += x[0]; b.r[i] += x[1]; b.h[i] += (x[0] + x[1]) * 0.05f;
    }
    tropfenBlock(rTr, b, 0.35f);
}

// Feuertonne: Flattern der Luft, Glut, Knacken in Gruppen
void Umwelt::feuer(Bus& b) {
    const float s = sFeuer.b; if (zf.chance(0.35f * BDT)) glutZ = zf.f(); fGlut.weiter(0.35f + 0.65f * glutZ, 0.8f);
    fFl.weiter(0.45f + 0.9f * noise1(zeit * 7.3f, 21) * noise1(zeit * 2.1f, 22) * 2.f, 0.03f);
    float rate = (3.f + 19.f * fGlut.b * fGlut.b) * BDT; if (zf.chance(std::min(rate, 0.5f))) for (int k = 1 + (zf.chance(0.25f) ? zf.i(3) : 0); k > 0; --k)
        for (Knack& x : kn) if (x.h < 1e-5f) {
            float gross = std::pow(zf.f(), 3.f); x.h = 0.05f + 0.42f * gross; x.d = zerfall(0.004f + 0.022f * zf.f() + 0.03f * gross); x.f.null();
            x.f.set(4200.f * std::pow(0.22f, 0.7f * gross + 0.4f * zf.f()), zf.r(0.8f, 2.4f)); x.o = pan(zf.tick() * 0.35f); break;
        }
    for (int i = 0; i < BLOCK; ++i) {
        float g = sFeuer.bei(i), fl = fFl.bei(i), w = rn.tick(), w2 = rn.tick();
        float l = fB[0].bp(fT[0].tick(w)) * fl * 0.27f, r = fB[1].bp(fT[1].tick(w2)) * fl * 0.27f, z = fZ.bp(fR.tick(w)) * (0.006f + 0.016f * fGlut.b * fl);
        b.l[i] += (l + z) * g; b.r[i] += (r + z) * g; b.h[i] += (l + r) * 0.05f * g;
    }
    for (Knack& x : kn) if (x.h >= 1e-5f) for (int i = 0; i < BLOCK; ++i) { x.h *= x.d; float y = x.f.bp(rn.tick() * x.h) * 0.95f * s; b.l[i] += y * x.o.l; b.r[i] += y * x.o.r; b.h[i] += y * 0.22f; }
}

// Drei Maschinen: zwei waschen in wechselnder Richtung, eine schleudert. In einer klackert ein vergessener Knopf.
void Umwelt::waesche(Bus& b) {
    const float s = sWaesche.b, wand = 420.f + 1700.f * s * s; for (Tief* t : { &wL[0], &wL[1], &wR[0], &wR[1] }) t->set(wand);
    float l[BLOCK]{}, r[BLOCK]{};
    static constexpr float ORT[3] = { -0.45f, 0.1f, 0.5f };
    for (int m = 0; m < 3; ++m) {
        Trommel& t = tr[m]; const Pan o = pan(ORT[m]); const bool schleuder = m == 2; const float kreis = schleuder ? 46.f : 17.f; t.t += BDT; if (t.t > kreis) t.t -= kreis;
        float ziel, dreht, brummF;
        if (schleuder) { float c = t.t, hub = smooth01(6.f, 20.f, c) * (1.f - smooth01(34.f, 42.f, c)); ziel = 0.35f + 0.65f * hub; dreht = 0.9f + 5.4f * hub; brummF = 48.f + 74.f * hub; }
        else { float c = t.t; ziel = smooth01(0.f, 1.2f, c) * (1.f - smooth01(13.2f, 14.4f, c)); dreht = (0.74f + 0.09f * float(m)) * ziel; brummF = 49.f + 1.7f * float(m); }
        t.lauf += (ziel - t.lauf) * BDT * 3.f;
        float vor = t.p; t.p += dreht * BDT; float mal = schleuder ? 1.f : 2.f;
        if (std::floor(t.p * mal) != std::floor(vor * mal)) {
            t.schlag = schleuder ? 0.30f * t.lauf : zf.r(0.45f, 1.f) * t.lauf;
            if (m == 1 && zf.chance(0.45f)) knopf.schlag(0.030f * zf.r(0.4f, 1.f) * t.lauf);
        }
        if (t.p > 1024.f) t.p -= 1024.f;
        const float eier = 0.75f + 0.5f * fenster(t.p - std::floor(t.p));       // der Motor zieht ungleich, je nachdem wo die Waesche liegt
        const float dn = zerfall(0.16f), rausch = (schleuder ? 0.5f : 0.35f + 0.65f * std::pow(fenster(t.p * mal - std::floor(t.p * mal)), 2.f)) * t.lauf;
        for (int i = 0; i < BLOCK; ++i) {
            dreh(t.motor, brummF * DT); t.schlag *= dn; t.dumpf += 0.012f * (t.schlag - t.dumpf); float w = rn.tick(), st = t.wumm.tick(w) * t.dumpf;
            float brumm = t.brumm.tick(weich((1.5f * sinus(t.motor) + 1.1f * sinus(t.motor * 2.f) + (schleuder ? 0.35f : 0.12f) * sinus(t.motor * 5.f)) * eier)) * 0.0125f * t.lauf;
            float y = st * 0.44f + t.bauch.bp(st * 1.7f) * 0.62f + brumm + t.nass.bp(w) * rausch * 0.070f;
            l[i] += y * o.l; r[i] += y * o.r;
        }
    }
    for (int i = 0; i < BLOCK; ++i) {
        float k = knopf.tick(), g = sWaesche.bei(i); l[i] += k * 0.6f; r[i] += k * 0.8f;
        float x = wL[1].tick(wL[0].tick(l[i])) * g, y = wR[1].tick(wR[0].tick(r[i])) * g; b.l[i] += x; b.r[i] += y; b.h[i] += (x + y) * 0.10f;
    }
}

// Kanal: mehrere Rinnen, deren Tonhoehe wandert, Blasen und traeges Schwappen
void Umwelt::kanal(Bus& b) {
    const float s = sKanal.b; kSchwapp.weiter(0.55f + 0.45f * sinus(zeit * 0.27f) * noise1(zeit * 0.4f, 31) + 0.3f * noise1(zeit * 0.9f, 32), 0.15f);
    for (int k = 0; k < 5; ++k) {
        kF[k].weiter(230.f + 210.f * float(k) + (180.f + 90.f * float(k)) * noise1(zeit * (0.9f + 0.23f * float(k)), 40u + uint32_t(k)), 0.09f); kB[k].set(kF[k].b, 2.4f);
        float a = noise1(zeit * (1.3f + 0.31f * float(k)), 60u + uint32_t(k)); kA[k].weiter(a * a * 1.5f / (1.f + 0.38f * float(k)), 0.06f);
    }
    kGl -= BDT; if (kGl < 0) { kGl = zf.chance(0.45f) ? zf.r(0.05f, 0.16f) : zf.r(0.4f, 1.9f); tropf(kTr, zf.r(260.f, 820.f), zf.r(3.f, 11.f), zf.r(0.07f, 0.17f), zf.r(0.010f, 0.040f) * s, zf.tick() * 0.7f); }
    for (int i = 0; i < BLOCK; ++i) {
        float w = kT.tick(kR.tick(rn.tick()) * 1.4f), l = 0, r = 0;
        for (int k = 0; k < 5; ++k) { float y = kB[k].bp(w) * kA[k].bei(i); if (k & 1) { l += y; r += y * 0.45f; } else { r += y; l += y * 0.45f; } }
        float g = sKanal.bei(i) * kSchwapp.bei(i) * 0.33f; b.l[i] += l * g; b.r[i] += r * g; b.h[i] += (l + r) * g * 0.10f;
    }
    tropfenBlock(kTr, b, 0.3f);
}

// Schrottplatz: Wind durch Rohre, ein Blech flattert, Tuerklinken am Zaun klimpern, selten quietscht ein Scharnier
void Umwelt::schrott(Bus& b) {
    const float s = sSchrott.b; boeT -= BDT; if (boeT < 0) { boeT = zf.r(1.5f, 5.f); boeZ = zf.f() * zf.f(); }
    boe.weiter(0.18f + 0.82f * boeZ, 1.1f); flatter.weiter(0.3f + 0.9f * noise1(zeit * 9.f, 70), 0.03f); const float w0 = boe.b;
    sW[0].set(260.f + 330.f * w0, 1.5f); sW[1].set(300.f + 390.f * w0, 1.4f); sP.set(610.f + 260.f * w0 + 20.f * noise1(zeit * 3.f, 71), 14.f);
    klT -= BDT * (0.4f + 2.2f * w0);
    if (klT < 0) {
        klT = zf.chance(0.6f) ? zf.r(0.07f, 0.3f) : zf.r(1.5f, 5.f); int k = zf.i(4); float g = zf.r(760.f, 1650.f), t = zf.r(0.22f, 0.6f);
        static constexpr float V[8] = { 1.f, 1.52f, 2.17f, 2.74f, 3.62f, 4.31f, 1.009f, 5.4f };
        if (kl[k].kraft() < 1e-6f) { for (int i = 0; i < 8; ++i) kl[k].set(i, g * V[i], t / (1.f + 0.5f * float(i % 6)), 1.f / (1.2f + float(i))); klO[k] = pan(zf.tick() * 0.8f); }
        kl[k].schlag(0.042f * zf.r(0.25f, 1.f) * (0.4f + 0.6f * w0));
    }
    qT -= BDT; if (qT < 0) { qT = zf.r(9.f, 21.f); qN = 1.f; }
    if (qN > 0) qN -= BDT / 0.9f;
    const float q = qN > 0 ? std::pow(fenster(qN), 0.8f) : 0.f, qf = (62.f + 46.f * q + 9.f * noise1(zeit * 11.f, 72)) * DT;
    for (int i = 0; i < BLOCK; ++i) {
        float g = sSchrott.bei(i), bo = boe.bei(i), w = rn.tick(), w2 = rn.tick();
        float l = sW[0].bp(w) * bo * 0.050f, r = sW[1].bp(w2) * bo * 0.050f, p = sP.bp(w) * bo * bo * 0.030f, bl = blech.tick(w2 * bo * bo) * flatter.bei(i) * 1.0f, stoss = 0;
        qP += qf; if (qP >= 1.f) { qP -= 1.f; stoss = q * (0.7f + 0.3f * w); }
        float qu = quietsch.tick(stoss * 0.030f);
        b.l[i] += (l + p + bl * 0.8f + qu * 0.4f) * g; b.r[i] += (r + p + bl * 0.5f + qu * 0.9f) * g; b.h[i] += (p + bl * 0.2f + qu * 0.5f) * g;
    }
    for (int k = 0; k < 4; ++k) if (kl[k].kraft() > 1e-10f) for (int i = 0; i < BLOCK; ++i) { float y = kl[k].tick() * s; b.l[i] += y * klO[k].l; b.r[i] += y * klO[k].r; b.h[i] += y * 0.35f; }
}

// Unter dem Bahnbogen: stehende Luft im Gewoelbe, selten ein Tropfen mit viel Raum
void Umwelt::bogen(Bus& b) {
    const float s = sBogen.b; bTropf -= BDT; if (bTropf < 0) { bTropf = zf.r(3.5f, 10.f); tropf(bTr, zf.r(620.f, 980.f), zf.r(6.f, 14.f), 0.06f, 0.040f * s * zf.r(0.4f, 1.f), zf.tick() * 0.6f); }
    const float atem = 0.7f + 0.6f * noise1(zeit * 0.21f, 81);
    for (int i = 0; i < BLOCK; ++i) {
        float w = bT.tick(rn.tick()), y = w * 0.10f, m = 0; for (Svf& f : bM) m += f.bp(w); y = (y + m * 0.34f) * atem * sBogen.bei(i);
        b.l[i] += y; b.r[i] += y * 0.92f; b.h[i] += y * 0.25f;
    }
    tropfenBlock(bTr, b, 1.6f);
}

// Morgens: eine Amsel, ein Spatz, eine Taube, alle weit weg
void Umwelt::voegel(const Umgebung&, Bus& b) {
    float l[BLOCK]{}, r[BLOCK]{}, h[BLOCK]{};
    for (Vogel& v : vo) {
        if (v.t >= v.dauer && v.h < 1e-3f && (v.luecke -= BDT) <= 0.f) {      // naechster Ton, die Luecke zaehlt erst nach dem Ausklingen
            if (v.rest <= 0) { v.rest = v.art == 0 ? 3 + zf.i(4) : v.art == 1 ? 2 + zf.i(6) : 3; v.o = pan(zf.tick() * 0.85f); v.laut = zf.r(0.5f, 1.f); v.f0 = v.art == 0 ? 2100.f : v.art == 1 ? 3600.f : 430.f; }
            --v.rest; v.t = 0;
            if (v.art == 0) { v.f0 = std::clamp(v.f1 > 0 ? v.f1 * zf.r(0.80f, 1.26f) : 2100.f, 1650.f, 2950.f); v.f1 = v.f0 * zf.r(0.86f, 1.16f); v.dauer = zf.r(0.10f, 0.32f); v.tiefe = zf.chance(0.3f) ? 0.05f : 0.006f; v.rate = zf.r(16.f, 28.f); v.luecke = v.rest ? zf.r(0.03f, 0.12f) : zf.r(2.8f, 7.f); }
            else if (v.art == 1) { v.f0 = zf.r(3300.f, 4300.f); v.f1 = v.f0 * zf.r(0.62f, 0.85f); v.dauer = zf.r(0.05f, 0.10f); v.tiefe = 0.09f; v.rate = zf.r(38.f, 60.f); v.luecke = v.rest ? zf.r(0.10f, 0.30f) : zf.r(3.f, 9.f); }
            else { bool mitte = v.rest == 1; v.f0 = mitte ? 455.f : 418.f; v.f1 = mitte ? 432.f : 402.f; v.dauer = mitte ? 0.62f : 0.26f; v.tiefe = 0.012f; v.rate = 21.f; v.luecke = v.rest ? 0.10f : zf.chance(0.6f) ? 0.55f : zf.r(7.f, 14.f); }
        }
        if (v.t >= v.dauer && v.h < 1e-5f) continue;
        const float g = v.laut * (v.art == 0 ? 0.040f : v.art == 1 ? 0.022f : 0.050f);
        for (int i = 0; i < BLOCK; ++i) {
            float u = v.t / v.dauer; v.t += DT; dreh(v.tr, v.rate * DT); float z = sinus(v.tr), f = lerp(v.f0, v.f1, clamp01(u)) * (1.f + v.tiefe * z);
            dreh(v.p, f * DT); float ziel = u < 1.f ? std::sqrt(fenster(std::pow(clamp01(u), 0.7f))) : 0.f; v.h += 0.006f * (ziel - v.h);
            float y = (sinus(v.p) + (v.art == 2 ? 0.05f : 0.16f) * sinus(v.p * 2.f)) * v.h * g * (v.art == 2 ? 0.8f + 0.2f * z : 1.f);
            l[i] += y * v.o.l; r[i] += y * v.o.r; h[i] += y * 0.9f;
        }
    }
    for (int i = 0; i < BLOCK; ++i) { float g = sVogel.bei(i); b.l[i] += vT[0].tick(l[i]) * g; b.r[i] += vT[1].tick(r[i]) * g; b.h[i] += h[i] * g; }
}
}  // namespace tn
