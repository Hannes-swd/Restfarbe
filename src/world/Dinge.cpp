// Wiederkehrende Dinge: Laternen, Fenster, Tonnen, Zettel, Schrift. Und alles, was leuchtet.
#include "core/Sprache.h"
#include "world/Szene.h"

float Leuchte::staerke(float h, float zeit) const {
    auto rampe = [](float x, float a, float b) { return smooth01(a, a + 0.35f, x) * (1.f - smooth01(b - 0.35f, b, x)); };
    float e = aus <= an ? aus + 24.f : aus; float k = std::max(rampe(h, an, e), rampe(h + 24.f, an, e));
    if (an <= 0.f && aus >= 24.f) k = 1.f;
    if (k <= 0.f) return 0.f;
    if (blinken > 0.f) k *= std::fmod(zeit + float(seed % 7u) * 0.31f, blinken) < blinken * 0.5f ? 1.f : 0.06f;
    if (flackern > 1.f) { float n = noise1(zeit * 9.f, seed), g = noise1(zeit * 0.7f, seed + 5u); if (g > 0.55f && n < 0.45f) k *= 0.15f; }     // kaputte Roehre
    else if (flackern > 0.f) k *= 1.f - flackern * (0.55f * noise1(zeit * 6.f, seed) + 0.45f * noise1(zeit * 13.f, seed + 9u));
    return k;
}
Leuchte& Szene::leuchte(vec3 pos, float radius, vec3 col, float an, float aus, float flackern) {
    Leuchte l; l.pos = pos; l.radius = radius; l.col = col; l.an = an; l.aus = aus; l.flackern = flackern; l.seed = uint32_t(leuchten.size()) * 97u + 13u; l.first = int(schein.size());
    leuchten.push_back(l); return leuchten.back();
}
void Szene::glow(Rng& r, vec3 a, vec3 c, float w, vec3 col, float press, float krumm, float alpha, vec3 n, bool spiegel) {
    vec3 m = (a + c) * 0.5f + glm::cross(n, c - a) * r.sym(krumm);
    Stroke s = makeStroke(a, m, c, w, n, col, press, r.f() * 100.f, Kind::Glow, 0, 0, alpha); s.flags = spiegel ? 1 : 0;
    schein.push_back(s); if (!leuchten.empty()) leuchten.back().count = int(schein.size()) - leuchten.back().first;
}
// Bildplaetze 0 und 6 haengen dicht neben Laternen: dort keine Ringe zeichnen (Rand gross genug fuer die Verschiebung durch die Kamera)
static bool ueberBild(vec3 p) {
    return p.z > -3.2f && ((std::abs(p.x + 22.05f) < 0.95f && std::abs(p.y - 2.70f) < 0.80f) || (std::abs(p.x + 46.15f) < 0.75f && std::abs(p.y - 2.15f) < 0.72f));
}
void Szene::hof(Rng& r, vec3 m, float R, vec3 kern, vec3 rand, int n, float press, float unten) {
    // Ringe aus Boegen, innen dicht und hell, aussen gebrochen und dunkel
    float summe = 0; const int K = 5; const float ring[K] = { 0.25f, 0.42f, 0.60f, 0.79f, 1.0f }; for (float q : ring) summe += q + 0.25f;
    for (int k = 0; k < K; k++) {
        float t = float(k) / float(K - 1); int z = std::max(5, int(float(n) * (ring[k] + 0.25f) / summe * lerp(0.95f, 0.66f, t))); float w0 = r.range(0.f, 6.28f), st = 2.f * PI / float(z);
        for (int i = 0; i < z; i++) {
            if (r.chance(0.05f + 0.30f * t)) continue;
            float a = w0 + st * float(i), hw = st * r.range(0.34f, 0.50f), ra = R * ring[k] * r.range(0.96f, 1.05f); auto q = [&](float w, float f) { float y = std::sin(w) * ra * f; return m + vec3(std::cos(w) * ra * f, y < 0 ? y * unten : y * 0.92f, -0.05f); };
            vec3 p0 = q(a - hw, 0.94f), p1 = q(a + hw, 1.09f), pm = q(a, 1.02f / std::cos(hw)); if (ueberBild(p0) || ueberBild(p1) || ueberBild(pm)) continue; vec3 c = misch(kern, rand, clamp01(t * 1.2f + r.sym(0.12f))) * lerp(1.f, 0.60f, t);
            Stroke s = makeStroke(p0, pm, p1, R * lerp(0.075f, 0.060f, t) * r.range(0.8f, 1.25f), { 0, 0, 1 }, c, press * lerp(1.05f, 0.52f, t) * r.range(0.85f, 1.1f), r.f() * 100.f, Kind::Glow, 0, 0, 1.f); schein.push_back(s);
        }
    }
    if (!leuchten.empty()) leuchten.back().count = int(schein.size()) - leuchten.back().first;
}
void Szene::strahlen(Rng& r, vec3 m, float R, vec3 kern, vec3 rand, int n, float press) {
    for (int i = 0; i < n; i++) {
        float t = std::sqrt((float(i) + r.f()) / float(n)), w = r.range(0.f, 2.f * PI); vec3 d(std::cos(w), std::sin(w), 0), q = m + d * (R * lerp(0.2f, 0.85f, t)); q.z -= 0.05f;
        glow(r, q, q + d * (R * r.range(0.16f, 0.30f)), R * 0.055f * r.range(0.8f, 1.3f), misch(kern, rand, clamp01(t * 1.2f)) * lerp(1.f, 0.6f, t), press * lerp(1.f, 0.5f, t) * r.range(0.85f, 1.1f), 0.03f);
    }
}
void Szene::spiegel(Rng& r, vec3 fuss, float breite, float z1, vec3 col, int n, float press) {
    for (int i = 0; i < n; i++) {
        float t = (float(i) + r.f()) / float(n), z = lerp(fuss.z, z1, std::pow(t, 0.85f)), b = breite * lerp(0.6f, 1.35f, t) * r.range(0.35f, 1.f) * 0.5f, x = fuss.x + r.sym(breite * 0.24f), dz = r.sym(0.05f);
        glow(r, vec3(x - b, 0.012f, z + dz), vec3(x + b, 0.012f, z - dz), r.range(0.055f, 0.085f) * lerp(0.85f, 1.35f, t), col * r.range(0.72f, 1.12f) * lerp(1.f, 0.60f, t), press * lerp(1.12f, 0.62f, t) * r.range(0.8f, 1.1f), 0.02f, 0.92f, vec3(0, 0, 1), true);
    }
}

void laterne(Szene& s, Bau& b, float x, float z, float h, float arm, bool kaputt, vec3 col) {
    int alt = b.zone; b.zone = 0;
    const Pigment eisen(0x4C5268, 0x6A5A6A, 0.3f, 0.12f); const vec3 rand = hex(0x98A0BC);
    b.rolle(vec3(x, 0, z), vec3(x, 0.55f, z), 0.115f, 0.085f, eisen, 60, 0.05f, rand);
    b.rolle(vec3(x, 0.55f, z), vec3(x, h, z), 0.055f, 0.040f, eisen, 70, 0.045f, rand, false, false);
    b.ring(vec3(x, 0.60f, z), vec3(1, 0, 0), vec3(0, 0, 1), 0.10f, 0.03f, rand); b.ring(vec3(x, 2.4f, z), vec3(1, 0, 0), vec3(0, 0, 1), 0.07f, 0.025f, rand);
    // geschwungener Arm und Schirm
    vec3 k(x + arm, h + 0.02f, z + 0.05f); float sg = arm < 0 ? -1.f : 1.f;
    b.bogen(vec3(x, h - 0.06f, z), vec3(x, h + 0.52f, z), vec3(x + arm * 0.62f, h + 0.42f, z), 0.07f, vec3(0, 0, 1), eisen.main * 1.2f, 0.95f);
    b.bogen(vec3(x + arm * 0.42f, h + 0.46f, z), vec3(x + arm, h + 0.44f, z), k + vec3(0, 0.18f, 0), 0.07f, vec3(0, 0, 1), eisen.main * 1.2f, 0.95f);
    b.bogen(vec3(x + sg * 0.03f, h - 0.55f, z), vec3(x + arm * 0.30f, h - 0.45f, z), vec3(x + arm * 0.45f, h + 0.38f, z), 0.035f, vec3(0, 0, 1), rand * 0.8f, 0.8f);
    b.rolle(k + vec3(0, 0.02f, 0), k + vec3(0, 0.20f, 0), 0.27f, 0.07f, eisen, 220, 0.045f, rand, true, true);
    b.linie(k + vec3(-0.27f, 0.02f, 0.05f), k + vec3(0.27f, 0.02f, 0.05f), 0.035f, rand);
    Leuchte& l = s.leuchte(k + vec3(0, -0.12f, 0.25f), 8.6f, col, 17.5f, 7.6f, kaputt ? 1.5f : 0.f); l.zug = 1.5f;
    vec3 kern = kaputt ? hex(0xFFE9B0) : misch(farbe::Lampe, vec3(1), 0.15f), rand2 = farbe::LampeRand;
    for (int i = 0; i < 9; i++) { float t = float(i) / 8.f - 0.5f; vec3 q = k + vec3(t * 0.40f, -0.02f, 0.10f); s.glow(b.r, q, q + vec3(t * 0.06f, -0.17f * (1.f - 2.2f * t * t), 0), 0.075f, kern, 1.05f); }
    s.hof(b.r, k + vec3(0, -0.10f, -0.05f), 1.45f, kern, rand2, 90, 0.80f, 1.15f);
    for (int i = 0; i < 16; i++) { float t = b.r.sym(0.62f); vec3 q = k + vec3(t * 0.9f, -0.45f - b.r.f() * 1.1f, -0.1f); vec3 d = glm::normalize(vec3(t * 0.75f, -1.f, 0)); s.glow(b.r, q, q + d * b.r.range(0.5f, 1.1f), 0.045f, misch(kern, rand2, 0.7f) * 0.62f, b.r.range(0.20f, 0.32f)); }   // Lichtkegel
    s.spiegel(b.r, vec3(k.x, 0, z + 0.4f), 0.75f, 4.6f, misch(kern, rand2, 0.62f), 30, 0.58f);
    b.zone = alt;
}

void fenster(Szene& s, Bau& b, const Flaeche& f, const Loch& l, const FensterStil& st) {
    const float t = st.tief; Rng& r = b.r;
    b.leibung(f, l, t, Pigment(0x9A8C94, 0x6A6488), 0.06f);
    // Glas: dunkel, mit ein paar schraegen Spiegelungen
    Flaeche g = f; g.o = f.o - f.n * t;
    b.koerper(g, l.x0, l.y0, l.x1, l.oben(l.mitte()), {}, vec3(0.10f, 0.12f, 0.20f));
    float w = l.x1 - l.x0, h = l.y1 - l.y0;
    Hatch hg; hg.dichte = 9; hg.lang = h * 0.5f; hg.dick = 0.09f; hg.winkel = 62; hg.streu = 4; hg.press = 0.52f;
    b.schraffur(g, l.x0 + 0.05f, l.y0 + 0.05f, l.x1 - 0.05f, l.y1 - (l.bogen ? w * 0.18f : 0.05f), Pigment(0x4A5A88, 0x6A7AA8, 0.3f, 0.15f), hg);
    if (st.scherben) for (int i = 0; i < 3; i++) { vec2 m(r.range(l.x0 + 0.2f, l.x1 - 0.2f), r.range(l.y0 + 0.3f, l.y1 - 0.3f)); for (int k = 0; k < 5; k++) { float a = r.range(0, 2 * PI); b.strich(g.p(m.x, m.y, 0.02f), g.p(m.x + std::cos(a) * 0.25f, m.y + std::sin(a) * 0.3f, 0.02f), 0.014f, f.n, hex(0xAEBBD8), 0.8f, Kind::Line, 0.08f); } }
    // Vorhaenge
    if (st.vorhang > 0) {
        Pigment stoff = st.vorhang == 1 ? Pigment(0xC9BBAE, 0x9A92AA, 0.3f) : st.vorhang == 2 ? Pigment(0xB06A58, 0x7E4A62, 0.3f) : Pigment(0x7C93A8, 0x5C6C96, 0.3f);
        for (int k = 0; k < 2; k++) for (int i = 0; i < 6; i++) { float x = k ? l.x1 - 0.04f - 0.045f * float(i) : l.x0 + 0.04f + 0.045f * float(i), sx = (k ? 1.f : -1.f) * 0.05f * float(i) * 0.5f; b.strich(g.p(x - sx * 0.4f, l.oben(l.mitte()) - 0.08f, 0.03f), g.p(x + sx, l.y0 + 0.08f + r.f() * 0.1f, 0.03f), 0.06f, f.n, stoff.pick(r) * (0.7f + 0.3f * float(i & 1)), 0.75f, Kind::Fill, 0.02f); }
    }
    // Rahmen und Kreuz
    vec3 ra = st.rahmen.main; float m = l.mitte(), kr = l.y0 + h * 0.66f, zt = 0.05f;
    auto li = [&](float x0, float y0, float x1, float y1, float d) { b.linie(g.p(x0, y0, zt), g.p(x1, y1, zt), d, ra * r.range(0.85f, 1.05f), 0.86f, f.n); };
    li(l.x0 + 0.03f, l.y0 + 0.03f, l.x0 + 0.03f, l.oben(l.x0 + 0.03f), 0.055f); li(l.x1 - 0.03f, l.y0 + 0.03f, l.x1 - 0.03f, l.oben(l.x1 - 0.03f), 0.055f); li(l.x0, l.y0 + 0.04f, l.x1, l.y0 + 0.04f, 0.055f);
    if (l.bogen) { for (int i = 0; i < 4; i++) { float a = lerp(l.x0, l.x1, float(i) / 4), c = lerp(l.x0, l.x1, float(i + 1) / 4); li(a, l.oben(a) - 0.03f, c, l.oben(c) - 0.03f, 0.05f); } } else li(l.x0, l.y1 - 0.03f, l.x1, l.y1 - 0.03f, 0.055f);
    if (st.kreuz) { li(m, l.y0, m, l.oben(m), 0.05f); li(l.x0, kr, l.x1, kr, 0.045f); }
    // Fensterbank
    vec3 q0 = f.p(l.x0 - 0.10f, l.y0 - 0.05f, 0.07f), q1 = f.p(l.x1 + 0.10f, l.y0 - 0.05f, 0.07f);
    b.viereck(q0 - f.v * 0.05f, q1 - f.v * 0.05f, q1 + f.v * 0.05f, q0 + f.v * 0.05f, f.n, farbe::Stein.main); b.viereck(q0 + f.v * 0.05f, q1 + f.v * 0.05f, q1 + f.v * 0.05f - f.n * (t + 0.07f), q0 + f.v * 0.05f - f.n * (t + 0.07f), f.v, farbe::Stein.main);
    b.linie(q0 + f.v * 0.03f, q1 + f.v * 0.03f, 0.07f, farbe::Stein.main, 0.85f, glm::normalize(f.n + f.v)); b.linie(q0 - f.v * 0.05f, q1 - f.v * 0.05f, 0.035f, farbe::SteinDunkel.main * 0.7f, 0.7f, f.n);
    if (st.an == st.aus) return;
    // von innen leuchtend: senkrechte Striche, oben heller, unten warm
    vec3 mitte = f.p(m, l.y0 + h * 0.5f, 0.9f); Leuchte& lu = s.leuchte(mitte, st.lampe, st.licht * 0.62f, st.an, st.aus); lu.zug = 0.7f;
    vec3 hell = glm::clamp(st.licht * 0.80f, vec3(0), vec3(1)), warm = hell * vec3(0.86f, 0.62f, 0.48f); int n = int(w * h * 60.f);
    for (int i = 0; i < n; i++) {
        float x = lerp(l.x0 + 0.07f, l.x1 - 0.07f, (float(i % 9) + r.f()) / 9.f), ob = l.oben(x) - 0.08f, y = r.range(l.y0 + 0.15f, ob), len = r.range(0.16f, 0.34f), k = (y - l.y0) / h;
        float rand = std::min(x - l.x0, l.x1 - x) / w; vec3 c = misch(warm, hell, clamp01(k * 0.9f + r.sym(0.25f))) * (st.vorhang && rand < 0.2f ? 0.55f : 1.f);
        s.glow(r, g.p(x, std::min(ob, y + len * 0.5f), 0.015f), g.p(x + r.sym(0.03f), std::max(l.y0 + 0.08f, y - len * 0.5f), 0.015f), 0.075f * r.range(0.8f, 1.3f), c, r.range(0.7f, 0.95f), 0.03f, 1.f, f.n);
    }
    // Lichtschein auf der Laibung und unter der Bank
    for (int i = 0; i < 10; i++) { float x = r.range(l.x0, l.x1); s.glow(r, f.p(x, l.y0 - 0.14f, 0.03f), f.p(x + r.sym(0.12f), l.y0 - 0.14f - r.range(0.15f, 0.5f), 0.03f), 0.05f, warm * 0.55f, r.range(0.22f, 0.4f), 0.03f, 0.8f, f.n); }
}

void tonne(Bau& b, vec3 p, float R, float h, const Pigment& pig) {
    b.rolle(p, p + vec3(0, h, 0), R, R, pig, 150, 0.055f, pig.main * 1.15f + 0.08f, true, true);
    for (float k : { 0.04f, 0.35f, 0.66f, 0.97f }) b.ring(p + vec3(0, h * k, 0), vec3(1, 0, 0), vec3(0, 0, 1), R * 1.03f, 0.032f, pig.main * 1.2f + 0.10f, 0.85f, 0, 180);
    b.ring(p + vec3(0, h, 0), vec3(1, 0, 0), vec3(0, 0, 1), R, 0.028f, pig.main + 0.12f);
}
void muelltonne(Bau& b, vec3 p, float yaw, const Pigment& pig) {
    Hatch h; h.dichte = 95; h.lang = 0.32f; h.dick = 0.05f; h.winkel = 86; h.streu = 5; vec3 k = pig.main * 1.1f + 0.10f;
    b.kiste(p + vec3(0, 0.56f, 0), vec3(0.29f, 0.48f, 0.30f), yaw, pig, h, k, 0.028f);
    h.winkel = 5; b.kiste(p + vec3(0, 1.08f, 0), vec3(0.33f, 0.05f, 0.35f), yaw + b.r.sym(4), pig, h, k, 0.028f, b.r.sym(4.f));
    for (float s : { -0.2f, 0.2f }) b.rolle(p + vec3(s - 0.03f, 0.09f, 0.22f), p + vec3(s + 0.03f, 0.09f, 0.22f), 0.09f, 0.09f, Pigment(0x3A3848), 200, 0.03f, vec3(0.45f));
}
void reifen(Bau& b, vec3 m, float R, float d, vec3 achse) {
    Sdf s; s.torus(vec3(0), R - d, d, 0); mat4 M = glm::translate(mat4(1), m); vec3 a = glm::normalize(achse), k = glm::cross(vec3(0, 1, 0), a);
    if (glm::length(k) > 0.01f) M = M * glm::rotate(mat4(1), std::acos(glm::clamp(a.y, -1.f, 1.f)), glm::normalize(k));
    b.form(s, { Pigment(0x4A4858, 0x3A3A5A, 0.3f, 0.15f) }, d * 0.55f, 420, 0.13f, 0.035f, M);
    vec3 u = vec3(M * vec4(1, 0, 0, 0)), v = vec3(M * vec4(0, 0, 1, 0)); vec3 n = a.z < 0 ? -a : a;
    b.ring(m + n * d * 0.7f, u, v, R - 0.01f, 0.025f, hex(0x9A97AE)); b.ring(m + n * d * 0.7f, u, v, R - 2 * d + 0.015f, 0.022f, hex(0x7C7A94));
}

void schrift3d(Bau& b, const std::string& de, vec3 pos, float size, vec3 col, float dicke, float druck, Kind k, vec3 re, vec3 ob) {
    const std::string t = trFest(de);
#if RF_SCHRIFT
    float w = schrift::breite(t, size); size_t n0 = b.g->strokes.size();
    schrift::wand(t, pos - re * (w * 0.5f), re, ob, size, col, dicke, druck, k, b.zone, b.g->strokes);
    for (size_t i = n0; i < b.g->strokes.size(); i++) b.g->strokes[i].seed += b.r.f() * 20.f;
#else
    // Platzhalter, bis Schrift.cpp da ist: Zickzack
    float w = float(t.size()) * size * 0.7f; int n = int(t.size()) * 2;
    for (int i = 0; i < n; i++) { float x = -w * 0.5f + w * float(i) / float(n); b.strich(pos + re * x + ob * (i & 1 ? size : 0.f), pos + re * (x + w / float(n)) + ob * (i & 1 ? 0.f : size), dicke, glm::normalize(glm::cross(re, ob)), col, druck, k == Kind::Text ? Kind::Line : k); }
#endif
}

void zettel(Bau& b, const Flaeche& f, float x, float y, float w, float h, const Pigment& p, int art) {
    Flaeche g = f; float a = b.r.sym(0.05f); g.o = f.p(x, y, 0.025f); g.u = f.u * std::cos(a) + f.v * std::sin(a); g.v = f.v * std::cos(a) - f.u * std::sin(a);
    b.platte(g, 0, 0, w, h, p.main); g.o += f.n * 0.008f;
    Hatch hh; hh.lang = w * 0.8f; hh.dick = 0.06f; hh.dichte = 1.7f / (hh.lang * hh.dick); hh.winkel = art % 2 ? 80.f : 8.f; hh.streu = 6; b.schraffur(g, 0, 0, w, h, p, hh);
    vec3 dk(0.20f, 0.16f, 0.26f), n = f.n; g.o += f.n * 0.02f;
    auto li = [&](float x0, float y0, float x1, float y1, float d, vec3 c) { b.strich(g.p(x0 * w, y0 * h), g.p(x1 * w, y1 * h), d, n, c, 0.9f, Kind::Fill, 0.03f); };
    if (art == 0) { li(.1f, .82f, .9f, .84f, .07f, dk); li(.15f, .70f, .8f, .70f, .05f, dk); for (int i = 0; i < 4; i++) li(.12f, .5f - .1f * float(i), b.r.range(.6f, .9f), .5f - .1f * float(i), .02f, dk); }
    else if (art == 1) { b.ring(g.p(w * .5f, h * .58f), f.u, f.v, w * .27f, .05f, hex(0xE8C24A), .95f, 0, 360, 0, Kind::Fill); b.ring(g.p(w * .5f, h * .58f), f.u, f.v, w * .13f, .06f, hex(0xD8553C), .95f, 0, 360, 0, Kind::Fill); li(.12f, .14f, .88f, .16f, .07f, dk); }
    else if (art == 2) { for (int i = 0; i < 5; i++) li(.1f + .19f * float(i), .3f, .16f + .18f * float(i), .92f, .06f, Pigment(0xD8553C, 0x3F64B8, .5f, .1f).pick(b.r)); li(.1f, .15f, .7f, .15f, .06f, dk); }
    else if (art != 5) { li(.2f, .3f, .5f, .8f, .05f, dk); li(.5f, .8f, .8f, .3f, .05f, dk); li(.32f, .5f, .7f, .5f, .04f, dk); li(.1f, .12f, .9f, .12f, .03f, dk); }
    if (b.r.chance(0.5f)) b.linie(g.p(0, h), g.p(w, h), 0.018f, p.main * 0.9f + 0.1f, 0.7f, n);
    b.linie(g.p(w, 0), g.p(w, h), 0.018f, p.main * 0.8f, 0.7f, n);
}

float gleisZ(float x) { return lerp(-5.4f, -26.f, smooth01(-39.f, -17.f, x)) - 46.f * smooth01(78.f, 128.f, x); }
float gleisY(float x) { return lerp(4.5f, 7.6f, smooth01(-39.f, -17.f, x)); }
