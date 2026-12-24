// Bausteine fuer Innenraeume: Waende mit Schnittkante, Tueren, Fenster, Moebel
#include "world/Raum_Bau.h"

namespace raum {
static vec3 heller(vec3 c, float k = 1.50f) { return glm::clamp(c * k + 0.03f, vec3(0), vec3(1)); }

Hatch strichel(float lang, float dick, float winkel, float deckung, float press, float streu) {
    Hatch h; h.lang = lang; h.dick = dick; h.winkel = winkel; h.dichte = 1.75f * deckung / std::max(1e-4f, lang * dick); h.press = press; h.streu = streu; h.krumm = 0.03f; return h;
}
void feld(Bau& b, const Flaeche& f, float x0, float y0, float x1, float y1, const Pigment& p, float lang, float dick, float winkel, const Loecher& l, float deckung, bool koerper) {
    if (koerper) b.koerper(f, x0, y0, x1, y1, l, heller(misch(p.main, p.second, p.mix * 0.5f)));
    b.schraffur(f, x0, y0, x1, y1, p, strichel(lang, dick, winkel, deckung), l);
    // Lange Striche passen nicht zwischen Loch und Rand: dort mit kurzen nachfuellen
    for (const Loch& q : l) { float a = std::max(x0, q.x0 - .06f), e = std::min(x1, q.x1 + .06f), o = q.oben(q.mitte()); if (e <= a) continue; for (int k = 0; k < 2; k++) { float u = k ? y0 : std::max(y0, o + .02f), v = k ? std::min(y1, q.y0 - .02f) : y1; if (v - u > .05f && v - u < lang * 2.2f) b.schraffur(f, a, u, e, v, p, strichel(std::min(lang, (v - u) * .9f), dick, winkel, deckung)); } }
}
void karo(Bau& b, float x0, float x1, float gr, const Pigment& a, const Pigment& c) {
    Flaeche f = Flaeche::boden(0.004f); int nx = int(std::ceil((x1 - x0) / gr)), nz = int(std::ceil((ZV - ZH) / gr));
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
        float x = x0 + gr * float(i), xe = std::min(x1, x + gr), y = -ZV + gr * float(j), ye = std::min(-ZH, y + gr); if (xe - x < 0.06f || ye - y < 0.05f) continue;
        const Pigment& p = (i + j) & 1 ? a : c; b.viereck(f.p(x, y), f.p(xe, y), f.p(xe, ye), f.p(x, ye), f.n, heller(p.main, 1.1f)); vec3 ton(b.r.range(0.88f, 1.08f)); const int n = 4;
        for (int k = 0; k < n; k++) { float q = lerp(y, ye, (float(k) + 0.5f) / n) + b.r.sym(0.01f); b.strich(f.p(x - 0.02f, q), f.p(xe + 0.02f, q + b.r.sym(0.02f)), (ye - y) / n * 1.5f, f.n, p.pick(b.r) * ton, 0.95f, Kind::Fill, 0.01f); }
    }
}
void dielen(Bau& b, float x0, float x1, float breite, const Pigment& p, vec3 fuge) {
    Flaeche f = Flaeche::boden(0.004f); b.platte(f, x0, -ZV, x1, -ZH, heller(p.main));
    for (float y = -ZV; y < -ZH - 0.02f; y += breite) {
        float x = x0 - b.r.f() * 1.6f; while (x < x1) {
            float e = x + b.r.range(1.5f, 2.6f), a = std::max(x, x0), c = std::min(e, x1); if (c - a > 0.1f) { vec3 ton = p.pick(b.r) * b.r.range(0.84f, 1.1f);
                for (int k = 0; k < 3; k++) for (float q = a; q < c; q += 0.75f) b.strich(f.p(q - 0.04f, y + breite * (0.2f + 0.3f * float(k))), f.p(std::min(c, q + 0.85f), y + breite * (0.2f + 0.3f * float(k)) + b.r.sym(0.01f)), breite * 0.46f, f.n, misch(ton, p.pick(b.r), 0.35f), 0.95f, Kind::Fill, 0.01f);
                b.strich(f.p(c, y), f.p(c, y + breite), 0.016f, f.n, fuge, 0.7f, Kind::Fill); }
            x = e;
        }
        b.linie(f.p(x0, y, 0.003f), f.p(x1, y, 0.003f), 0.014f, fuge, 0.6f, f.n);
    }
}
// Boden, Decke, Seitenwaende und vorn die Schnittflaeche wie bei einem aufgesaegten Haus. Rueckwand: nur der Koerper
void schale(Bau& b, const RaumInfo& i, float H, const Loecher& l, const Pigment& rueck, const Pigment& seite, const Pigment& decke, const Pigment& boden, const Pigment& schnitt) {
    const float L = i.x0 - WAND, R = i.x1 + WAND, T = 0.26f;
    b.koerper(Flaeche::front(ZH), L, 0, R, H, l, heller(misch(rueck.main, rueck.second, rueck.mix * 0.5f)));
    feld(b, linkeWand(L), -ZV, 0, -ZH, H, seite, 0.6f, 0.11f, 86); feld(b, rechteWand(R), ZH, 0, ZV, H, seite, 0.6f, 0.11f, 94);
    Flaeche d; d.o = { 0, H, 0 }; d.v = { 0, 0, -1 }; d.n = { 0, -1, 0 }; feld(b, d, L, -ZV, R, -ZH, decke, 0.9f, 0.13f, 0);
    b.platte(Flaeche::boden(0), L, -ZV, R, -ZH, heller(boden.main));
    // Ecken
    vec3 k = heller(schnitt.main, 1.15f); for (float x : { L, R }) b.linie({ x, 0, ZH + .02f }, { x, H, ZH + .02f }, .03f, seite.main * .62f, .8f);
    b.linie({ L, H, ZH + .02f }, { R, H, ZH + .02f }, .035f, decke.main * .62f, .8f); b.linie({ L, .01f, ZH + .02f }, { R, .01f, ZH + .02f }, .035f, boden.main * .5f, .8f);
    // Schnitt: Ziegel quer durchgesaegt, mit kraeftigem Rand
    Flaeche s = Flaeche::front(ZV); auto balken = [&](float x0, float y0, float x1, float y1, bool hoch) {
        b.platte(s, x0, y0, x1, y1, heller(schnitt.main)); float len = hoch ? y1 - y0 : x1 - x0, st = hoch ? 0.115f : 0.30f; int n = std::max(1, int(len / st));
        for (int a = 0; a < n; a++) for (int c = 0; c < (hoch ? 1 : 2); c++) {
            float t0 = float(a) / float(n) * len; if (hoch) { float y = y0 + t0 + st * .5f, v = (a & 1) ? .10f : 0.f; if (a & 1) { b.strich(s.p(x0 - .01f, y), s.p(x0 + .13f, y), .10f, s.n, schnitt.pick(b.r), .95f); b.strich(s.p(x0 + .13f, y), s.p(x1 + .01f, y), .10f, s.n, schnitt.pick(b.r), .95f); } else b.strich(s.p(x0 - .01f + v, y), s.p(x1 + .01f, y), .10f, s.n, schnitt.pick(b.r), .95f); }
            else { float x = x0 + t0 + (c ? .15f : 0.f), y = lerp(y0, y1, c ? .75f : .27f); b.strich(s.p(x, y), s.p(std::min(x1, x + .31f), y), (y1 - y0) * .5f, s.n, schnitt.pick(b.r), .95f); }
        } };
    balken(L - T, -T, L, H + T, true); balken(R, -T, R + T, H + T, true); balken(L, -T, R, 0, false); balken(L, H, R, H + T, false);
    b.zug({ s.p(L, 0, .02f), s.p(R, 0, .02f), s.p(R, H, .02f), s.p(L, H, .02f) }, .045f, k, .95f, { 0, 0, 1 }, true);
    b.zug({ s.p(L - T, -T, .02f), s.p(R + T, -T, .02f), s.p(R + T, H + T, .02f), s.p(L - T, H + T, .02f) }, .035f, k * .8f, .85f, { 0, 0, 1 }, true);
}

void tuer(Bau& b, float x, float ho, const Pigment& p, vec3 k, bool glas) {
    Flaeche f = Flaeche::front(ZH + .03f); const float h = .45f; feld(b, f, x - h, 0, x + h, ho, p, .6f, .07f, 89); f.o.z += .02f;
    auto kas = [&](float y0, float y1) { b.zug({ f.p(x - h + .12f, y0), f.p(x + h - .12f, y0), f.p(x + h - .12f, y1), f.p(x - h + .12f, y1) }, .022f, k * .85f, .85f, { 0, 0, 1 }, true); };
    kas(.18f, .85f); if (!glas) kas(1.05f, ho - .15f);
    else { feld(b, f, x - h + .13f, 1.08f, x + h - .13f, ho - .17f, Pigment(0x9FB4C0, 0xC8B890, .35f, .1f), .4f, .08f, 60); kas(1.08f, ho - .17f); b.linie(f.p(x, 1.1f, .02f), f.p(x, ho - .18f, .02f), .025f, k); }
    vec3 rk = misch(p.main, vec3(.9f, .82f, .7f), .55f); for (float s : { -1.f, 1.f }) { b.strich(f.p(x + s * (h + .04f), 0), f.p(x + s * (h + .04f), ho * .52f), .10f, f.n, rk, 1.f, Kind::Line); b.strich(f.p(x + s * (h + .04f), ho * .48f), f.p(x + s * (h + .04f), ho + .05f), .10f, f.n, rk * .94f, 1.f, Kind::Line); } b.strich(f.p(x - h - .09f, ho + .04f), f.p(x + h + .09f, ho + .05f), .10f, f.n, rk * 1.05f, 1.f, Kind::Line);
    klinke(b, f.p(x + h - .10f, .98f, .03f), .13f, Pigment(0xE8C468, 0xB8843E), 0);
}
void fensterrahmen(RaumSzene& s, Bau& b, const Loch& l, int nx, int ny, const Pigment& p, int art, float klar) {
    Flaeche f = Flaeche::front(ZH); b.leibung(f, l, .22f, p, .06f); Flaeche g = Flaeche::front(ZH - .16f); vec3 k = heller(p.main, 1.05f);
    b.zug({ g.p(l.x0 + .02f, l.y0 + .02f), g.p(l.x1 - .02f, l.y0 + .02f), g.p(l.x1 - .02f, l.oben(l.x1 - .02f) - .02f), g.p(l.x0 + .02f, l.oben(l.x0 + .02f) - .02f) }, .06f, k, .95f, { 0, 0, 1 }, !l.bogen);
    for (int i = 1; i < nx; i++) { float x = lerp(l.x0, l.x1, float(i) / float(nx)); b.linie(g.p(x, l.y0), g.p(x, l.oben(x)), nx > 3 ? .03f : .05f, k, .92f); }
    for (int i = 1; i < ny; i++) { float y = lerp(l.y0, l.y1, float(i) / float(ny)), a = l.x0, c = l.x1; l.spanne(y, a, c); b.linie(g.p(a, y), g.p(c, y), nx > 3 ? .03f : .045f, k, .92f); }
    Ausblick q; q.l = l; q.art = art; q.klar = klar; s.blicke.push_back(q);
}

void kasten(Bau& b, vec3 m, vec3 h, const Pigment& p, float winkel, float yaw, vec3 kante) {
    float gr = std::max(h.x, h.y) * 2.f, kl = std::min(h.x, h.y) * 2.f; bool quer = std::abs(winkel) < 45.f; float lang = glm::clamp((quer ? h.x : h.y) * 1.5f, .06f, .7f), dick = glm::clamp((quer ? h.y : h.x) * .55f, .016f, .085f); (void)gr;
    if (kante.x < 0) kante = heller(p.main, 1.3f); b.kiste(m, h, yaw, p, strichel(lang, dick, winkel, 1.8f), kante, 0.f);
    const float kb = glm::clamp(kl * .10f, .010f, .026f), a = glm::radians(yaw); const vec3 X(std::cos(a), 0, -std::sin(a)), Z(std::sin(a), 0, std::cos(a)); auto e = [&](float x, float y, float z) { return m + X * (x * h.x) + vec3(0, y * h.y, 0) + Z * (z * h.z); };
    auto li = [&](vec3 q, vec3 r, float w, float hell) { vec3 d = r - q; float len = glm::length(d); if (len < .02f) return; d *= std::min(.035f, len * .03f) / len; int n = std::max(1, int(std::ceil(len / 2.2f))); for (int i = 0; i < n; i++) b.strich(glm::mix(q - d, r + d, float(i) / float(n)), glm::mix(q - d, r + d, std::min(1.f, (float(i) + 1.05f) / float(n))), w * b.r.range(.85f, 1.15f), { 0, 0, 1 }, kante * hell, .95f, Kind::Line, .004f); };
    li(e(-1, 1, 1), e(1, 1, 1), kb, 1.f); li(e(-1, -1, 1), e(-1, 1, 1), kb, 1.f); li(e(1, -1, 1), e(1, 1, 1), kb, .85f); li(e(-1, -1, 1), e(1, -1, 1), kb, .7f); li(e(-1, 1, 1), e(-1, 1, -1), kb * .8f, .85f); li(e(1, 1, 1), e(1, 1, -1), kb * .8f, .85f); li(e(-1, 1, -1), e(1, 1, -1), kb * .8f, .8f);
}
void dose(Bau& b, vec3 p, float r, float h, const Pigment& pig, float r1) {
    if (r1 < 0) r1 = r; float d = glm::clamp(r * .5f, .012f, .09f), l = std::min(h, .42f); b.rolle(p, p + vec3(0, h, 0), r, r1, pig, 3.4f / (std::max(.05f, l) * d), d, vec3(0), false, true); vec3 k = heller(pig.main, 1.3f); b.ring(p + vec3(0, h, 0), { 1, 0, 0 }, { 0, 0, 1 }, r1, glm::clamp(r * .16f, .008f, .03f), k, 1.f, 0, 360, r > .1f ? 10 : 6); b.strich(p + vec3(-r * .55f, h * .12f, r * .86f), p + vec3(-r1 * .55f, h * .88f, r1 * .86f), glm::clamp(r * .20f, .006f, .035f), { 0, 0, 1 }, k, .9f, Kind::Line, 0);
}
void flasche(Bau& b, vec3 p, float h, const Pigment& pig) { float r = h * .14f; dose(b, p, r, h * .62f, pig); b.rolle(p + vec3(0, h * .62f, 0), p + vec3(0, h, 0), r * .8f, r * .35f, pig, 900, .014f, vec3(0)); b.strich(p + vec3(-r * .45f, h * .1f, r), p + vec3(-r * .45f, h * .5f, r), .012f, { 0, 0, 1 }, heller(pig.main, 1.7f), .9f, Kind::Line, 0); }
void tasse(Bau& b, vec3 p, const Pigment& pig) { dose(b, p, .038f, .085f, pig, .044f); b.ring(p + vec3(.055f, .045f, 0), { 1, 0, 0 }, { 0, 1, 0 }, .024f, .012f, heller(pig.main), .95f, -90, 90); b.ring(p + vec3(0, .086f, 0), { 1, 0, 0 }, { 0, 0, 1 }, .036f, .012f, hex(0x4A2E28), 1.f); }
void buecher(Bau& b, float x0, float x1, float y, float z, float h, const std::vector<uint32_t>& fa, float dick) {
    float x = x0; while (x + dick * 1.2f < x1) {
        float d = dick * b.r.range(.8f, 1.2f), hh = h * b.r.range(.86f, 1.f); Pigment p(fa[size_t(b.r.i(int(fa.size())))], 0x4A3E58, .12f, .1f); vec3 a(x + d * .5f, y, z);
        b.viereck(a + vec3(-d * .5f, 0, -.01f), a + vec3(d * .5f, 0, -.01f), a + vec3(d * .5f, hh, -.01f), a + vec3(-d * .5f, hh, -.01f), { 0, 0, 1 }, p.main); b.strich(a, a + vec3(0, hh, 0), d * 1.15f, { 0, 0, 1 }, p.pick(b.r), 1.f, Kind::Fill, 0.f);
        b.strich(a + vec3(0, hh * .55f, .012f), a + vec3(0, hh * .82f, .012f), d * .6f, { 0, 0, 1 }, hex(0xEDE4D0), .95f, Kind::Fill, 0.f); b.strich(a + vec3(d * .5f, 0, .01f), a + vec3(d * .5f, hh, .01f), .010f, { 0, 0, 1 }, p.main * .45f, .8f, Kind::Fill, 0); x += d * 1.04f;
    }
}
void tisch(Bau& b, vec3 m, vec3 h, const Pigment& p, float pl) {
    for (float sx : { -1.f, 1.f }) for (float sz : { -1.f, 1.f }) kasten(b, m + vec3(sx * (h.x - .06f), (h.y - pl) * .5f, sz * (h.z - .06f)), { .032f, (h.y - pl) * .5f, .032f }, p, 90);
    kasten(b, m + vec3(0, h.y - pl * 2.f - .05f, 0), { h.x - .05f, .05f, h.z - .05f }, p, 0); kasten(b, m + vec3(0, h.y - pl, 0), { h.x, pl, h.z }, p, 0);
}
void stuhl(Bau& b, vec3 m, float yaw, const Pigment& p) {
    mat4 M = stelle(m, yaw); auto q = [&](float x, float y, float z) { return vec3(M * vec4(x, y, z, 1)); }; vec3 k = heller(p.main, 1.2f);
    for (float x : { -.19f, .19f }) { b.rolle(q(x, 0, .18f), q(x, .44f, .18f), .02f, .02f, p, 900, .02f, k, false, false); b.rolle(q(x, 0, -.18f), q(x * .95f, .92f, -.23f), .02f, .018f, p, 900, .02f, k, false, false); }
    kasten(b, q(0, .455f, 0), { .22f, .022f, .21f }, p, 0, yaw); for (float y : { .62f, .74f, .87f }) b.brett(q(-.2f, y, -.21f), q(.2f, y, -.21f), .07f, glm::normalize(vec3(M * vec4(0, 0, 1, 0))), p, k); b.linie(q(-.19f, .2f, .18f), q(.19f, .2f, .18f), .018f, k);
}
void rahmen(Bau& b, float x, float y, float w, float h, const Pigment& holz, vec3 grund, float z) {
    Flaeche f = Flaeche::front(z + .03f); b.platte(f, x - w * .5f, y - h * .5f, x + w * .5f, y + h * .5f, grund); f.o.z += .015f; vec3 k = holz.main;
    for (float s : { -.5f, .5f }) { b.strich(f.p(x - w * .5f - .02f, y + h * s), f.p(x + w * .5f + .02f, y + h * s), .05f, f.n, k * (s > 0 ? 1.15f : .85f), 1.05f, Kind::Line, 0); b.strich(f.p(x + w * s, y - h * .5f - .02f), f.p(x + w * s, y + h * .5f + .02f), .05f, f.n, k * (s > 0 ? .85f : 1.05f), 1.05f, Kind::Line, 0); }
}
void schein(RaumSzene& s, Rng& r, vec3 m, float R, vec3 hell, vec3 rand) {
    for (int k = 0; k < 2; k++) for (int i = 0, n = k ? 13 : 9; i < n; i++) { float a = -PI * (.10f + .80f * (float(i) + .5f + r.sym(.15f)) / float(n)), q = R * (k ? .74f : .38f) * r.range(.94f, 1.06f); vec3 d(std::cos(a), std::sin(a), 0), p = m + d * q; s.glow(r, p, p + d * (R * (k ? .15f : .22f)), R * (k ? .055f : .075f), misch(hell, rand, k ? .75f : .25f), k ? .75f : .95f, .02f); }
}
void haengelampe(RaumSzene& s, Bau& b, vec3 p, float decke, float R, const Pigment& schirm, vec3 li, float weite, float hofR, float flackern) {
    int alt = b.zone; b.zone = 0; b.linie(p + vec3(0, R * .8f, 0), { p.x, decke, p.z }, .018f, hex(0x5A4A50), .9f);
    b.rolle(p, p + vec3(0, R * .8f, 0), R, R * .25f, schirm, 2.f / (.25f * R * .3f), R * .3f, heller(schirm.main), true, true);
    Leuchte& l = s.leuchte({ p.x, p.y - .15f, p.z + 1.5f }, weite, li, 0, 24, flackern); l.zug = 1.6f; vec3 hell = misch(farbe::Lampe, glm::clamp(li / std::max(li.x, li.z), vec3(0), vec3(1)), .5f);
    for (int i = 0; i < 9; i++) { float t = float(i) / 8.f - .5f; s.glow(b.r, p + vec3(t * R * 1.5f, .02f, .05f), p + vec3(t * R * 1.7f, -.12f * (1.f - 2.4f * t * t), .05f), R * .28f, misch(hell, vec3(1), .35f), 1.1f); }
    if (hofR > 0) schein(s, b.r, p + vec3(0, -.06f, .04f), hofR, hell, misch(hell, farbe::LampeRand, .7f));
    b.zone = alt;
}
void klinke(Bau& b, vec3 m, float g, const Pigment& p, int art) {
    vec3 c = p.pick(b.r), h = heller(c, 1.45f), n(0, 0, 1); float s = art & 1 ? -1.f : 1.f;
    if (art % 5 == 4) { b.ring(m, { 1, 0, 0 }, { 0, 1, 0 }, g * .20f, g * .30f, c, 1.1f, 0, 360, 3, Kind::Fill); b.strich(m + vec3(-g * .12f, g * .1f, .01f), m + vec3(g * .02f, g * .16f, .01f), g * .12f, n, h, 1.f, Kind::Line, 0); return; }      // Knauf
    b.strich(m + vec3(0, g * .55f, 0), m + vec3(0, -g * .75f, 0), g * .30f, n, c * .8f, 1.05f, Kind::Line, 0); b.strich(m + vec3(0, -g * .42f, .01f), m + vec3(0, -g * .58f, .01f), g * .10f, n, hex(0x2A2028), 1.f, Kind::Line, 0);
    float bi = art % 5 == 1 ? g * .35f : art % 5 == 2 ? -g * .22f : 0.f; b.bogen(m + vec3(0, g * .2f, .02f), m + vec3(-s * g * .55f, g * .24f + bi, .02f), m + vec3(-s * g * 1.05f, g * .14f, .02f), g * .24f, n, c, 1.15f, Kind::Line); b.strich(m + vec3(-s * g * .15f, g * .26f, .03f), m + vec3(-s * g * .8f, g * .22f + bi * .3f, .03f), g * .07f, n, h, 1.f, Kind::Line, 0);
}
void sofa(Bau& b, vec3 m, float w, const Pigment& p, const Pigment& ki) {
    Sdf s; s.box({ 0, .24f, 0 }, { w, .15f, .38f }, .06f, 0, .03f); s.box({ 0, .58f, -.28f }, { w, .30f, .13f }, .10f, 0, .05f); for (float x : { -1.f, 1.f }) s.box({ x * (w - .02f), .40f, .02f }, { .12f, .24f, .38f }, .10f, 0, .04f);
    int n = std::max(2, int(w * 1.7f)); for (int i = 0; i < n; i++) s.box({ lerp(-w + .14f, w - .14f, (float(i) + .5f) / float(n)), .43f, .06f }, { (w - .14f) / float(n) - .008f, .075f, .32f }, .06f, 0, .008f);
    b.form(s, { p }, .045f, 520, .17f, .045f, stelle(m)); vec3 k = heller(p.main, 1.35f);
    for (int i = 0; i <= n; i++) { float x = lerp(-w + .14f, w - .14f, float(i) / float(n)); b.linie(m + vec3(x, .37f, .40f), m + vec3(x, .50f, .39f), .018f, p.main * .45f); if (i < n) b.linie(m + vec3(x + .05f, .51f, .36f), m + vec3(x + 2 * (w - .14f) / float(n) - .05f, .51f, .36f), .016f, k, .7f); }
    b.linie(m + vec3(-w + .1f, .88f, -.24f), m + vec3(w - .1f, .88f, -.24f), .022f, k, .8f); for (float x : { -w + .08f, w - .08f }) b.linie(m + vec3(x, 0, .3f), m + vec3(x, .1f, .3f), .05f, hex(0x5A4038));
    Sdf q; q.box({ 0, 0, 0 }, { .19f, .15f, .06f }, .07f, 0, .03f); b.form(q, { ki }, .03f, 900, .10f, .03f, glm::rotate(stelle(m + vec3(w * .55f, .66f, -.04f), -12), glm::radians(-14.f), vec3(1, 0, 0)));
}
void fahrrad(Bau& b, vec3 m, vec3 c, float g) {
    vec3 X(1, 0, 0), Y(0, 1, 0), gr = hex(0x8A8698); auto q = [&](float x, float y, float z = 0.f) { return m + vec3(x, y, z) * g; };
    for (float x : { 0.f, .98f }) { b.ring(q(x, .33f), X, Y, .32f * g, .04f * g, hex(0x4A4450), 1.f, 0, 360, 12); b.ring(q(x, .33f, .01f), X, Y, .28f * g, .014f, gr, .9f, 0, 360, 10); for (int i = 0; i < 9; i++) { float a = PI * float(i) / 4.5f; b.strich(q(x, .33f), q(x + std::cos(a) * .28f, .33f + std::sin(a) * .28f), .008f, { 0, 0, 1 }, gr, .75f, Kind::Line, 0); } }
    for (auto& e : { std::pair(vec2(0, .33f), vec2(.42f, .33f)), std::pair(vec2(0, .33f), vec2(.29f, .80f)), std::pair(vec2(.42f, .33f), vec2(.27f, .86f)), std::pair(vec2(.29f, .78f), vec2(.86f, .84f)), std::pair(vec2(.42f, .33f), vec2(.88f, .78f)), std::pair(vec2(.84f, .95f), vec2(.98f, .33f)) }) b.strich(q(e.first.x, e.first.y, .02f), q(e.second.x, e.second.y, .02f), .036f * g, { 0, 0, 1 }, c * b.r.range(.9f, 1.1f), 1.1f, Kind::Line, 0);
    b.strich(q(.72f, 1.0f, .03f), q(.92f, .96f, .03f), .035f * g, { 0, 0, 1 }, hex(0xC8C4D0), 1.f, Kind::Line, .1f); b.strich(q(.16f, .90f, .03f), q(.40f, .89f, .03f), .075f * g, { 0, 0, 1 }, hex(0x6A3E34), 1.1f, Kind::Line, 0); b.ring(q(.42f, .33f, .03f), X, Y, .08f * g, .022f, hex(0xD8B860), 1.f);
}
void teppich(Bau& b, float x0, float x1, float z0, float z1, const std::vector<uint32_t>& fa) {
    Flaeche f = Flaeche::boden(.012f); b.platte(f, x0, -z1, x1, -z0, hex(fa[0])); int n = std::max(4, int((x1 - x0) / .11f));
    for (int i = 0; i < n; i++) { float x = lerp(x0, x1, (float(i) + .5f) / float(n)); vec3 c = Pigment(fa[size_t(i / 2) % fa.size()]).pick(b.r); for (int k = 0; k < 3; k++) { float a = lerp(-z1, -z0, float(k) / 3.f), e = lerp(-z1, -z0, float(k + 1) / 3.f); b.strich(f.p(x, a - .03f), f.p(x + b.r.sym(.02f), e + .03f), .13f, f.n, c, .98f, Kind::Fill, .02f); } }
    for (float x : { x0, x1 }) for (float y = -z1 + .03f; y < -z0; y += .07f) b.strich(f.p(x, y), f.p(x + (x == x0 ? -.09f : .09f), y + b.r.sym(.02f)), .016f, f.n, hex(0xE8DCC0), .9f, Kind::Fill);
}
void lichterkette(RaumSzene& s, Bau& b, vec3 a, vec3 c, float hang, int n) {
    b.kabel(a, c, hang, .014f, hex(0x4A5A48), .9f); const uint32_t f[5] = { 0xFFD27A, 0xFF8A5A, 0xFFE6A8, 0xF06A5A, 0xFFC060 }; if (s.leuchten.empty()) return;
    for (int i = 0; i < n; i++) { float t = (float(i) + .5f) / float(n); vec3 q = glm::mix(a, c, t) - vec3(0, 4.f * hang * t * (1.f - t) + .05f, -.02f), h = hex(f[i % 5]); s.glow(b.r, q + vec3(0, .035f, 0), q - vec3(0, .04f, 0), .06f, h, 1.15f, 0); for (int k = 0; k < 5; k++) { float w = 6.28f * (float(k) + b.r.f() * .5f) / 5.f; vec3 d(std::cos(w), std::sin(w), 0); s.glow(b.r, q + d * .085f, q + d * .15f, .018f, h * .8f, .6f, 0); } }
}

// ------------------------------------------------------------- Bildplaetze: in den Raeumen bleibt genau hier die Wand frei
const std::vector<Platz>& plaetze(Raum r) {
    static const std::vector<Platz> kein, p[] = {
        { { 2.22f, 1.98f, .78f, .72f }, { 7.18f, 1.95f, .74f, .72f }, { 8.02f, 1.95f, .74f, .72f } },                // Kueche
        { { 3.0f, 2.00f, 1.0f, .80f }, { 4.95f, 2.00f, 1.0f, .80f }, { 6.9f, 2.00f, 1.0f, .80f } },                  // Waschraum
        { { 2.35f, 1.85f, .92f, .82f }, { 5.0f, 2.12f, .92f, .82f }, { 9.35f, 2.05f, .92f, .82f } },                 // Werkstatt
        { { 5.92f, 1.95f, .70f, .72f }, { 6.74f, 1.95f, .70f, .72f }, { 7.56f, 1.95f, .70f, .72f } },                // Pforte
        { { 5.1f, 2.0f, 1.02f, 1.0f }, { 6.3f, 2.0f, 1.02f, 1.0f }, { 7.5f, 2.0f, 1.02f, 1.0f }, { 8.7f, 2.0f, 1.02f, 1.0f }, { 12.1f, 2.0f, 1.02f, 1.0f }, { 13.3f, 2.0f, 1.02f, 1.0f }, { 14.5f, 2.0f, 1.02f, 1.0f }, { 15.7f, 2.0f, 1.02f, 1.0f } },     // Halle
        { { 2.55f, 1.80f, .86f, .78f }, { 3.6f, 1.80f, .86f, .78f }, { 4.65f, 1.80f, .86f, .78f } },                 // Halle 9
        { { 1.98f, 1.72f, .82f, .80f }, { 2.92f, 1.80f, .82f, .80f }, { 3.86f, 1.88f, .82f, .80f }, { 8.14f, 1.88f, .82f, .80f }, { 9.08f, 1.80f, .82f, .80f }, { 10.02f, 1.72f, .82f, .80f } },
        { { 7.85f, 1.80f, 1.25f, 1.05f }, { 11.55f, 1.80f, 1.25f, 1.05f }, { 27.95f, 1.82f, .85f, .80f }, { 35.0f, 1.75f, 1.2f, 1.1f } },
        { { 2.55f, 2.05f, 1.0f, .95f }, { 4.0f, 2.05f, 1.0f, .95f }, { 5.45f, 2.05f, 1.0f, .95f }, { 8.35f, 2.05f, 1.0f, .95f } },      // Kaufhaus
        { { 6.55f, 1.85f, .80f, .74f }, { 7.75f, 2.05f, .80f, .60f } } };      // Innenstadt: Schaufenster, Kopierladen, Kunsthaus     // Atelier
    switch (r) { case Raum::Stadt: return p[7]; case Raum::Kaufhaus: return p[8]; case Raum::Kopierladen: return p[9]; case Raum::Kueche: return p[0]; case Raum::Waschraum: return p[1]; case Raum::Werkstatt: return p[2]; case Raum::Pforte: return p[3]; case Raum::Halle: return p[4]; case Raum::Halle9: return p[5]; case Raum::Atelier: return p[6]; default: return kein; }
}
void naegel(Bau& b, Raum r) { float x0 = raumInfo(r).x0; for (const Platz& p : plaetze(r)) { vec3 q(x0 + p.x, p.y + .12f, ZH + .03f); b.strich(q, q + vec3(.004f, .03f, .02f), .022f, { 0, 0, 1 }, hex(0xE8C880), 1.f, Kind::Line, 0); } }
}
