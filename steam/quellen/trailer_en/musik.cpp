// Musik fuer den englischen Trailer. Instrumente: das Orchester aus dem Spiel, dazu grosse Trommeln und tiefe Blaeser.
// Das Schlagwerk kommt aus Spielgeraeuschen: Kreide, Kisten, Hammer, Ratsche. 100 Schlaege je Minute, 28 Takte = 67,2 s.
#include "audio/Orchester.h"
#include "audio/Ton.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>
using namespace tn;
constexpr int BEAT = 28800, TAKT = BEAT * 4, TAKTE = 28, N = TAKT * TAKTE;
struct Spur { std::vector<float> l, r, h; Spur() : l(size_t(N)), r(size_t(N)), h(size_t(N)) {} };
static Spur orch, blech, trommel, schlag, wirkung; static Rauschen zz(4711);
static int tk(double takt, double beat = 0) { return int((takt * 4 + beat) * BEAT); }

// ---------------------------------------------------------------- Orchester aus dem Spiel
struct Note { int t, inst, midi; float laut, sek; int art; float biege; }; static std::vector<Note> noten;
static void n(double takt, double beat, int inst, int midi, float laut, double beats, int art = 0) { noten.push_back({ tk(takt, beat) + int(zz.r(0, 260)), inst, midi, laut * zz.um(.08f), float(beats * .6), art, 0 }); }

// ---------------------------------------------------------------- Blaeser: verstimmte Saegen hinter einem Filter, der sich oeffnet
static void b(double takt, double beat, int midi, float laut, double beats, float hell, float ort = 0, float an = .05f) {
    const int s = tk(takt, beat), len = int(beats * BEAT), aus = 14000; float p[5], f = hz(float(midi)); for (float& x : p) x = zz.f(); static const float D[5] = { -9, -4, 0, 5, 10 }; Svf fl, fr; const Pan pa = pan(ort);
    for (int i = 0; i < len + aus && s + i < N; i++) {
        const float t = float(i) * DT, h = std::min(1.f, t / an) * (i > len ? std::exp(-float(i - len) / 4200.f) : 1.f), e = hell * (.35f + .65f * std::min(1.f, t / (an * 3))) * (.75f + .25f * std::exp(-t * 1.5f));
        if (i % 32 == 0) { fl.set(std::min(9000.f, f * 1.2f + 3600.f * e * h), .8f); fr.set(std::min(9000.f, f * 1.2f + 3500.f * e * h), .8f); }
        float a = 0, c = 0; for (int k = 0; k < 5; k++) { const float v = saege(p[k], f * std::exp2(D[k] / 1200.f) * DT); a += v * (k & 1 ? .35f : 1.f); c += v * (k & 1 ? 1.f : .35f); }
        a = weich(fl.lp(a * .4f) * 1.4f); c = weich(fr.lp(c * .4f) * 1.4f); const float g = laut * h * .28f; const size_t j = size_t(s + i); blech.l[j] += a * g * pa.l * 1.4f; blech.r[j] += c * g * pa.r * 1.4f; blech.h[j] += (a + c) * g * .28f;
    }
}
// ---------------------------------------------------------------- Grosse Trommel
static void bumm(double takt, double beat, float laut, float f0 = 46, float lang = .55f) {
    const int s = tk(takt, beat); float p = 0; Svf k, w; k.set(1900, .7f); w.set(240, .9f);
    for (int i = 0; i < int(SR * 2.2f) && s + i < N; i++) { const float t = float(i) * DT; dreh(p, f0 * (1.f + 2.3f * std::exp(-t / .032f)) * DT); const float r = zz.tick();
        float x = sinus(p) * std::exp(-t / lang) + .55f * k.bp(r) * std::exp(-t / .012f) + .75f * w.bp(r) * std::exp(-t / .11f); x = weich(x * 1.7f) * laut; const size_t j = size_t(s + i); trommel.l[j] += x * .62f; trommel.r[j] += x * .62f; trommel.h[j] += x * .30f; }
}
static void fell(double takt, double beat, float laut, float f0, float ort) { const int s = tk(takt, beat); float p = 0; Svf w; w.set(f0 * 5, .8f); const Pan pa = pan(ort);
    for (int i = 0; i < int(SR * .9f) && s + i < N; i++) { const float t = float(i) * DT; dreh(p, f0 * (1.f + .7f * std::exp(-t / .03f)) * DT); float x = weich((sinus(p) * std::exp(-t / .22f) + .8f * w.bp(zz.tick()) * std::exp(-t / .05f)) * 1.4f) * laut; const size_t j = size_t(s + i); trommel.l[j] += x * pa.l; trommel.r[j] += x * pa.r; trommel.h[j] += x * .28f; } }
// ---------------------------------------------------------------- Geraeusche aus dem Spiel als Schlagwerk
struct Probe { std::vector<float> l, r; };
static Probe nimm(const std::function<void(Ton&, int)>& f, float sek) {      // f wird vor jedem Bild (1/60 s) gerufen
    Ton t; t.lautstaerke(1, 0, 1, 1, 0, 1); std::vector<float> x(1600); for (int i = 0; i < 40; i++) t.render(x.data(), 800);
    Probe p; for (int i = 0; i < int(sek * 60); i++) { f(t, i); t.render(x.data(), 800); for (int k = 0; k < 800; k++) { p.l.push_back(x[size_t(k) * 2]); p.r.push_back(x[size_t(k) * 2 + 1]); } }
    float m = 1e-5f; for (size_t i = 0; i < p.l.size(); i++) m = std::max({ m, std::abs(p.l[i]), std::abs(p.r[i]) }); for (float& v : p.l) v /= m; for (float& v : p.r) v /= m; return p;
}
static void s(const Probe& p, double takt, double beat, float laut, float tempo = 1, float ort = 0, float hall = .2f) { const int st = tk(takt, beat); const Pan pa = pan(ort);
    for (int i = 0; st + i < N; i++) { const float q = float(i) * tempo; const size_t k = size_t(q); if (k + 1 >= p.l.size()) break; const float u = q - float(k), a = p.l[k] + (p.l[k + 1] - p.l[k]) * u, c = p.r[k] + (p.r[k + 1] - p.r[k]) * u; const size_t j = size_t(st + i); schlag.l[j] += a * laut * pa.l * 1.4f; schlag.r[j] += c * laut * pa.r * 1.4f; schlag.h[j] += (a + c) * laut * hall; } }
// ---------------------------------------------------------------- Anstieg, Rueckwaertsschlag, tiefer Fall
static void anstieg(double von, double bis, float laut) { const int a = tk(von), e = tk(bis); Svf f, g; float p = 0, q = 0; for (int i = a; i < e && i < N; i++) { const float u = float(i - a) / float(e - a); if (i % 32 == 0) { f.set(250.f * std::pow(28.f, u), 2.2f); g.set(320.f * std::pow(26.f, u), 2.2f); } const float r = zz.tick(), h = std::pow(u, 2.4f) * laut; dreh(p, hz(38 + 24 * u) * DT); dreh(q, hz(38.12f + 24 * u) * DT); const float to = .16f * (sinus(p) + sinus(q)) * u; wirkung.l[size_t(i)] += (f.bp(r) + to) * h; wirkung.r[size_t(i)] += (g.bp(r) + to) * h; wirkung.h[size_t(i)] += (f.bp(r)) * h * .2f; } }
static void fall(double takt, float laut) { const int a = tk(takt); float p = 0; for (int i = 0; i < int(SR * 3) && a + i < N; i++) { const float t = float(i) * DT; dreh(p, (34.f + 46.f * std::exp(-t / .45f)) * DT); const float x = sinus(p) * std::exp(-t / 1.0f) * laut * std::min(1.f, t / .004f); wirkung.l[size_t(a + i)] += x; wirkung.r[size_t(a + i)] += x; } }
static void becken(double takt, double beat, float laut, float lang, bool rueck) { const int a = tk(takt, beat), len = int(SR * lang); Svf f, g; f.set(6800, .5f); g.set(5200, .5f); for (int i = 0; i < len; i++) { const float t = float(i) * DT, h = rueck ? std::pow(float(i) / float(len), 3.f) : std::exp(-t / (lang * .28f)); const int j = a + (rueck ? i - len : i); if (j < 0 || j >= N) continue; wirkung.l[size_t(j)] += f.bp(zz.tick()) * h * laut; wirkung.r[size_t(j)] += g.bp(zz.tick()) * h * laut; wirkung.h[size_t(j)] += f.bp(zz.tick()) * h * laut * .3f; } }

struct Akk { int w; int d[3]; };      // Grundton (tief) und drei Toene darueber
static const Akk Dm{ 38, { 57, 62, 65 } }, F{ 41, { 57, 60, 65 } }, C{ 36, { 55, 60, 64 } }, G{ 43, { 55, 59, 62 } }, As{ 33, { 57, 62, 64 } }, Bb{ 34, { 58, 62, 65 } }, D{ 38, { 57, 62, 66 } }, Gd{ 38, { 59, 62, 67 } };

int main(int argc, char** argv) {
    // Schlagwerk aufnehmen
    auto klang = [](Klang k, float sek) { return nimm([k](Ton& t, int i) { if (i == 0) t.spiele(k, 0, 1); }, sek); };
    const Probe kiste = klang(Klang::Kiste, .6f), hammer = klang(Klang::Hammer, .8f), ratsche = klang(Klang::Ratsche, .4f), muenze = klang(Klang::Muenze, .8f), nadel = klang(Klang::Nadel, .3f);
    const Probe strichK = nimm([](Ton& t, int i) { t.kreide(i < 5 ? 1.0f : 0, 0, 1); }, .22f), strichL = nimm([](Ton& t, int i) { t.kreide(i < 34 ? .35f + .02f * float(i) : 0, 0, 1); }, .9f);
    static const Akk* A[TAKTE] = { &Dm,&Dm,&Dm, &Dm,&F,&C,&G, &Dm,&F, &Dm,&F,&C,&G,&As, &Dm,&F,&C,&G, &Dm,&F,&C,&G, &Bb,&C, &D, &D,&Gd,&D };
    // 0-3: graue Strasse. Ein Klavierton, die vier Toene aus dem Spiel, sonst fast nichts
    for (int t = 0; t < 3; t++) { n(t, 0, HARMONIUM, 38, .34f, 4); n(t, 0, HARMONIUM, 45, .22f, 4); }
    n(0, 1, KLAVIER, 74, .55f, 3); n(0, 3, KLAVIER, 81, .45f, 3); n(1, 1, KLAVIER, 83, .5f, 2); n(1, 2.5, KLAVIER, 81, .42f, 4); n(1, 3, SAITE, 50, .4f, 3);
    bumm(2, 0, .75f, 42, .9f); s(strichL, 2, 2, .5f, .9f, -.2f, .3f); n(2, 0, KLAVIER, 38, .8f, 4); n(2, 0, KLAVIER, 26 + 12, .5f, 4);
    // 3-7: Malen und Verkaufen. Die Kreide wird zum Takt
    for (int t = 3; t < 7; t++) { const Akk& a = *A[t]; for (int i = 0; i < 8; i++) { const bool ab = i % 2; s(strichK, t, i * .5, ab ? .22f : .36f, ab ? 1.25f : 1.f, ab ? .35f : -.3f, .08f); }
        for (int i = 0; i < 8; i++) { static const int M[8] = { 0, 2, 1, 2, 0, 2, 1, 2 }; n(t, i * .5, SAITE, a.d[M[i]] + (i == 6 ? 12 : 0), i % 4 ? .42f : .6f, .9); }
        if (t > 3) { n(t, 0, BASS, a.w, .7f, 2); n(t, 2.5, BASS, a.w, .55f, 1); s(kiste, t, 1, .34f, 1, .1f, .15f); s(kiste, t, 3, .38f, .92f, .1f, .15f); bumm(t, 0, .42f, 50, .3f); } }
    n(4, 0, DOSE, 81, .5f, 1); n(4, 1.5, DOSE, 84, .45f, 1); n(4, 2.5, DOSE, 81, .4f, 1); n(5, 0, DOSE, 79, .5f, 1); n(5, 1.5, DOSE, 76, .45f, 1); s(muenze, 6, 0, .30f, 1, .3f, .2f); s(muenze, 6, 1.5, .24f, 1.06f, .1f, .2f); n(6, 0, DOSE, 83, .5f, 1); n(6, 2, DOSE, 79, .45f, 2);
    // 7-8,5: Suppe. Alles geht zurueck
    n(7, 0, KLAVIER, 62, .55f, 4); n(7, 0, KLAVIER, 57, .4f, 4); n(7, 1.5, KLAVIER, 69, .5f, 2); n(7, 2.5, KLAVIER, 71, .5f, 1); n(7, 3, KLAVIER, 69, .45f, 3); for (int m : { 41, 57, 60, 65 }) n(7, 0, HARMONIUM, m == 41 ? 38 : m, .26f, 6); n(8, 0, KLAVIER, 65, .5f, 2); n(8, 1, KLAVIER, 60, .45f, 2);
    // 8,5-13: Der Streit um den Zaun. Es waechst
    for (int t = 8; t < 13; t++) { const Akk& a = *A[t]; const float g = float(t - 8) / 4.f; for (int i = t == 8 ? 8 : 0; i < 16; i++) { static const int M[8] = { 0, 1, 2, 1, 0, 1, 2, 1 }; if (t < 11 && i % 2) continue; n(t, i * .25, SAITE, a.d[M[i % 8]] + (i >= 8 && t > 10 ? 12 : 0), (i % 4 ? .34f : .5f) + .18f * g, .5); }
        if (t > 8) { n(t, 0, BASS, a.w, .7f, 3); for (int m : a.d) n(t, 0, HARMONIUM, m, .22f + .16f * g, 4); bumm(t, 0, .45f + .25f * g, 48, .4f); bumm(t, 2.5, .28f + .2f * g, 48, .3f); b(t, 0, a.w + 12, .20f + .28f * g, 3.8, .10f + .25f * g, 0, .5f); }
        for (int i = t == 8 ? 4 : 0; i < 8; i++) s(strichK, t, i * .5, .16f + .14f * g, i % 2 ? 1.2f : 1.f, i % 2 ? .4f : -.4f, .08f); }
    for (int i = 0; i < 16; i++) { s(strichK, 12, i * .25, .26f + .012f * float(i), 1.f + .02f * float(i), i % 2 ? .5f : -.5f, .06f); s(strichK, 11, 2 + i * .125, i < 16 ? .14f : 0, 1.1f, i % 2 ? .3f : -.3f, .05f); }
    for (int i = 0; i < 8; i++) fell(12, 2 + i * .25, .20f + .05f * float(i), 78 + 4.f * float(i % 4), i % 2 ? .35f : -.35f);
    anstieg(11.5, 13.95, .50f);
    // 13: "THERE HE IS". Luft anhalten
    for (int m : { 45, 57, 62, 64 }) { n(13, 0, HARMONIUM, m, .5f, 3.4); } bumm(13, 0, .8f, 44, .8f); n(13, 0, GLOCKE, 81, .5f, 3); n(13, 1, GLOCKE, 86, .45f, 3); b(13, 0, 45, .35f, 3.3, .22f, 0, .7f); b(13, 1, 57, .28f, 2.3, .28f, -.3f, .7f); b(13, 1, 64, .24f, 2.3, .28f, .3f, .7f);
    becken(14, 0, .55f, 1.5f, true); s(strichL, 13, 2.6, .55f, 1.1f, 0, .2f);
    // 14-24: Die Farbe kommt zurueck
    static const struct { double beat; int m; double lang; } ME[4][5] = { { {0,62,1.5},{1.5,69,1},{2.5,71,.5},{3,69,1},{0,0,0} }, { {0,69,1.5},{1.5,67,.5},{2,65,2},{0,0,0},{0,0,0} }, { {0,64,1.5},{1.5,67,1},{2.5,69,.5},{3,67,1},{0,0,0} }, { {0,71,2},{2,69,1},{3,67,1},{0,0,0},{0,0,0} } };
    for (int t = 14; t < 24; t++) { const Akk& a = *A[t]; const int r = (t - 14) % 4; const bool gross = t >= 18; const float g = gross ? 1.f : .85f;
        bumm(t, 0, 1.0f, 46, .6f); bumm(t, 1.5, .62f, 50, .35f); bumm(t, 2, .72f, 48, .4f); if (gross) bumm(t, 3.5, .5f, 52, .3f);
        for (int q : { 1, 3 }) { s(kiste, t, q, .62f, .82f, 0, .35f); s(hammer, t, q, .40f, .9f, .1f, .35f); fell(t, q, .42f, 118, 0); }
        for (int i = 0; i < 16; i++) s(strichK, t, i * .25, i % 4 == 0 ? .30f : i % 2 ? .13f : .20f, i % 2 ? 1.3f : 1.05f, i % 2 ? .55f : -.55f, .05f);
        if (gross) for (int i = 0; i < 8; i++) if (i % 2) s(i % 4 == 1 ? ratsche : nadel, t, i * .5, .2f, 1, i % 4 == 1 ? -.6f : .6f, .1f);
        if (r == 3 || t == 23) for (int i = 0; i < 6; i++) fell(t, 2.5 + i * .25, .34f + .06f * float(i), 150.f - 14.f * float(i), -.5f + .2f * float(i));
        n(t, 0, BASS, a.w, .9f, 1.4); n(t, 1.5, BASS, a.w, .75f, .5); n(t, 2, BASS, a.w, .85f, 1.4); n(t, 3.5, BASS, a.w + 12, .6f, .5);
        b(t, 0, a.w, .85f * g, 3.9, .34f, 0, .02f); b(t, 0, a.w + 12, .55f * g, 3.9, .45f, 0, .03f); const float o[3] = { -.55f, .05f, .55f }; for (int k = 0; k < 3; k++) { b(t, 0, a.d[k], .34f * g, 3.9, .42f, o[k], .04f); n(t, 0, HARMONIUM, a.d[k], .42f, 4); }
        for (int i = 0; i < 16; i++) { static const int M[8] = { 0, 1, 2, 1, 0, 2, 1, 2 }; n(t, i * .25, SAITE, a.d[M[i % 8]] + (i >= 8 ? 12 : 0), i % 4 ? .36f : .52f, .5); }
        if (t < 22) { for (auto& m : ME[r]) if (m.m) { b(t, m.beat, m.m, .62f, m.lang * .97, .62f, -.12f, .03f); n(t, m.beat, FLOETE, m.m + 12, .55f, m.lang); if (gross) { b(t, m.beat, m.m + 12, .34f, m.lang * .97, .7f, .2f, .03f); n(t, m.beat, GLOCKE, m.m + 12, .42f, 2); } } }
        else { const int h = t == 22 ? 0 : 2; for (int i = 0; i < 4; i++) { static const int L[4] = { 65, 70, 74, 77 }; b(t, i, L[i] + h, .6f, .9, .65f, 0, .02f); b(t, i, L[i] + h + 12 * (i < 3), .32f, .9, .7f, .25f, .02f); n(t, i, GLOCKE, L[i] + h + 12, .5f, 1.5); } for (int i = 0; i < 8; i++) if (t == 23) fell(t, i * .25, .3f + .03f * float(i), 95, i % 2 ? .4f : -.4f); } }
    fall(14, .75f); becken(14, 0, .42f, 3.f, false); becken(18, 0, .36f, 2.6f, false); becken(22, 0, .38f, 2.4f, false); anstieg(22, 23.98, .30f);
    // 24: Stille. Ein Schlag klingt nach, dann nur das Klavier
    bumm(24, 0, .85f, 40, 1.0f); n(24, 1, KLAVIER, 74, .5f, 2); n(24, 2, KLAVIER, 81, .45f, 2); becken(25, 0, .5f, 1.1f, true); s(strichL, 24, 2.7, .45f, 1.f, 0, .3f);
    // 25-28: Schluss in D-Dur
    fall(25, .8f); bumm(25, 0, 1.1f, 44, .9f); s(kiste, 25, 0, .6f, .7f, 0, .4f); s(hammer, 25, 0, .5f, .8f, 0, .4f); becken(25, 0, .5f, 3.4f, false);
    for (int t = 25; t < 28; t++) { const Akk& a = *A[t]; const double lang = t == 27 ? 2.6 : 3.95; const float g = t == 27 ? .8f : 1.f; b(t, 0, a.w, .85f * g, lang, .32f, 0, .02f); b(t, 0, a.w + 12, .5f * g, lang, .42f, 0, .02f); const float o[3] = { -.55f, 0, .55f }; for (int k = 0; k < 3; k++) { b(t, 0, a.d[k], .36f * g, lang, .42f, o[k], .03f); n(t, 0, HARMONIUM, a.d[k], .45f, lang); if (t < 27) for (int i = 0; i < 4; i++) n(t, i, SAITE, a.d[(k + i) % 3] + 12, .42f, 1); } n(t, 0, BASS, a.w, .9f, 4); if (t > 25) { bumm(t, 0, .8f, 46, .8f); becken(t, 0, .22f, 2, false); } }
    { static const double B[] = { 0, 1.5, 2.5, 3, 4, 5.5, 6, 7, 8 }; static const int M[] = { 62, 69, 71, 69, 71, 74, 71, 69, 74 }; static const double L[] = { 1.5, 1, .5, 1, 1.5, .5, 1, 1, 2.6 }; for (int i = 0; i < 9; i++) { b(25, B[i], M[i], .58f, L[i] * .97, .58f, -.1f, .03f); n(25, B[i], GLOCKE, M[i] + 12, .55f, 3); n(25, B[i], FLOETE, M[i] + 12, .5f, L[i]); } }

    // Orchester spielen lassen
    std::stable_sort(noten.begin(), noten.end(), [](const Note& x, const Note& y) { return x.t < y.t; }); Orchester o(99); Rampe st[INST_N]; for (auto& x : st) x.a = x.b = 1; size_t i = 0;
    for (int t = 0; t < N; t += BLOCK) { for (; i < noten.size() && noten[i].t < t + BLOCK; i++) { const Note& q = noten[i]; o.note(q.inst, q.midi, q.laut, q.sek, q.art, q.biege); } Bus u; o.block(st, u); for (int k = 0; k < BLOCK && t + k < N; k++) { orch.l[size_t(t + k)] = u.l[k]; orch.r[size_t(t + k)] = u.r[k]; orch.h[size_t(t + k)] = u.h[k]; } }
    // Mischen
    Spur* sp[] = { &orch, &blech, &trommel, &schlag, &wirkung }; static const char* NAME[] = { "Orchester", "Blaeser", "Trommel", "Schlagwerk", "Wirkung" }; float mg[5] = { 2.0f, .68f, .42f, .80f, .38f }; for (int k = 0; k < 5 && k + 2 < argc; k++) mg[k] = float(std::atof(argv[k + 2]));
    std::printf("%-11s", "Takt"); for (int t = 0; t < TAKTE; t++) std::printf("%4d", t); for (int k = 0; k < 5; k++) { std::printf("\n%-11s", NAME[k]); for (int t = 0; t < TAKTE; t++) { double e = 0; for (int q = t * TAKT; q < (t + 1) * TAKT; q++) e += double(sp[k]->l[size_t(q)]) * sp[k]->l[size_t(q)]; std::printf("%4.0f", 10 * std::log10(e / TAKT + 1e-9) + 20 * std::log10(mg[k])); } } std::puts("");
    std::vector<float> L(static_cast<size_t>(N)), R(static_cast<size_t>(N)); Hall hall; hall.setze(3.0f, 4300.f, .25f); float duck = 0;
    for (int t = 0; t < N; t += BLOCK) { float l[BLOCK]{}, r[BLOCK]{}, h[BLOCK]{}; for (int k = 0; k < BLOCK && t + k < N; k++) { const size_t j = size_t(t + k); duck = std::max(duck * .99988f, std::min(1.f, std::abs(trommel.l[j]) * 1.3f)); const float d = 1.f - .32f * duck; for (int m = 0; m < 5; m++) { const float g = mg[m] * (m < 2 ? d : 1.f); l[k] += sp[m]->l[j] * g; r[k] += sp[m]->r[j] * g; h[k] += sp[m]->h[j] * g * (m == 0 ? .9f : 1.f); } }
        hall.block(h, l, r); for (int k = 0; k < BLOCK && t + k < N; k++) { L[size_t(t + k)] = l[k]; R[size_t(t + k)] = r[k]; } }
    // Begrenzer mit 5 ms Vorschau, Decke -2 dB; davor sanft gerundet. Ganz am Ende ausblenden
    const float decke = .794f, vor = 1.15f; const int V = 240; std::vector<float> g(size_t(N), 1.f); for (int k = 0; k < N; k++) { L[size_t(k)] = weich(L[size_t(k)] * vor * .8f) / .8f; R[size_t(k)] = weich(R[size_t(k)] * vor * .8f) / .8f; const float m = std::max(std::abs(L[size_t(k)]), std::abs(R[size_t(k)])); if (m > decke) for (int q = std::max(0, k - V); q <= k; q++) g[size_t(q)] = std::min(g[size_t(q)], decke / m); }
    float a = 1; for (int k = 0; k < N; k++) { const float z = g[size_t(k)]; a = z < a ? a + (z - a) * .03f : a + (z - a) * .00012f; const float e = std::min(1.f, float(N - k) / (SR * 1.6f)); L[size_t(k)] = std::clamp(L[size_t(k)] * a * e, -decke * 1.03f, decke * 1.03f); R[size_t(k)] = std::clamp(R[size_t(k)] * a * e, -decke * 1.03f, decke * 1.03f); }
    FILE* f = std::fopen(argc > 1 ? argv[1] : "musik.f32", "wb"); if (!f) return 1; for (int k = 0; k < N; k++) { const float x[2] = { L[size_t(k)], R[size_t(k)] }; std::fwrite(x, 4, 2, f); } std::fclose(f); return 0;
}
