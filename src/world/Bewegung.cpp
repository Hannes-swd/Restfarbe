// Alles, was sich bewegt: Feuer, Rauch, Dampf, Regen, Zug, Wasser, Waesche. Haengt nur von w.zeit ab.
#include "world/Szene.h"

namespace {
struct Pinsel {
    std::vector<Stroke>& s; std::vector<SolidVertex>& v;
    void strich(vec3 a, vec3 b, vec3 c, float w, vec3 n, vec3 col, float press, float seed, Kind k, int zone = 0, float glow = 0.f) { s.push_back(makeStroke(a, b, c, w, n, col, press, seed, k, zone, 0, glow)); }
    void gerade(vec3 a, vec3 c, float w, vec3 n, vec3 col, float press, float seed, Kind k, int zone = 0, float glow = 0.f) { strich(a, (a + c) * 0.5f, c, w, n, col, press, seed, k, zone, glow); }
    void viereck(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int zone, float deck = 0.f) { for (vec3 p : { a, b, c, a, c, d }) { SolidVertex q; q.p = p; q.n = n; q.rgba = packRgba(col, deck); q.zone = uint8_t(zone); v.push_back(q); } }
};
inline float fr(float x) { return x - std::floor(x); }

void feuer(Pinsel& p, vec3 m, float gr, float t) {
    for (int i = 0; i < 58; i++) {
        float h1 = hashF(uint32_t(i) * 13u + 1u), h2 = hashF(uint32_t(i) * 29u + 2u), h3 = hashF(uint32_t(i) * 41u + 3u), tk = fr(t * lerp(0.9f, 1.7f, h2) + h1);
        float rad = (h3 - 0.5f) * 2.f, br = 1.f - 0.75f * tk; float wind = std::sin(t * 2.1f + h1 * 6.f + tk * 4.f) * 0.10f * tk;
        vec3 a = m + vec3(rad * 0.25f * br + wind, tk * 0.62f, (h2 - 0.5f) * 0.3f) * gr, c = a + vec3(-rad * 0.12f + wind, 0.20f + 0.14f * h2, 0) * gr * (1.15f - 0.5f * tk);
        vec3 col = tk < 0.3f ? misch(hex(0xFFF2C0), hex(0xFFC84E), tk / 0.3f) : tk < 0.65f ? misch(hex(0xFFC84E), hex(0xF07A28), (tk - 0.3f) / 0.35f) : misch(hex(0xF07A28), hex(0xA02E2A), (tk - 0.65f) / 0.35f);
        p.strich(a, (a + c) * 0.5f + vec3((h1 - 0.5f) * 0.08f, 0, 0) * gr, c, lerp(0.11f, 0.05f, tk) * gr, { 0, 0, 1 }, col, 1.05f - 0.45f * tk, float(i) * 1.7f, Kind::Glow, 0, 1.f);
    }
    for (int i = 0; i < 9; i++) {      // Funken
        float h1 = hashF(uint32_t(i) * 57u + 4u), h2 = hashF(uint32_t(i) * 91u + 5u), tk = fr(t * lerp(0.28f, 0.5f, h2) + h1); vec3 q = m + vec3((h1 - 0.5f) * 0.3f + std::sin(tk * 7.f + h1 * 9.f) * 0.22f * tk + 0.35f * tk, 0.5f + tk * 2.3f, 0.1f);
        p.gerade(q, q + vec3(0.015f, 0.05f, 0), 0.028f, { 0, 0, 1 }, misch(hex(0xFFD070), hex(0xD04828), tk), 1.f - 0.6f * tk, float(i) + 200.f, Kind::Glow, 0, 1.f);
    }
}
// Rauch und Dampf: Ballen aus kurzen Boegen, die aufsteigen, groesser und duenner werden
void wolke(Pinsel& p, vec3 m, vec3 ri, float gr, float t, float tempo, int ballen, vec3 col, float druck, uint32_t seed, Kind k, float glow = 0.f) {
    for (int i = 0; i < ballen; i++) {
        uint32_t h = seed * 911u + uint32_t(i) * 37u; float a = fr(t * tempo + float(i) / float(ballen)), rad = gr * lerp(0.35f, 1.9f, a);
        vec3 q = m + ri * a + vec3(std::sin(a * 5.f + hashF(h) * 6.f + t * 0.3f) * gr * 0.5f * a, 0, 0); float dr = druck * smooth01(0.f, 0.10f, a) * (1.f - smooth01(0.35f, 1.f, a) * 0.85f);
        for (int j = 0; j < 7; j++) {
            float w = hashF(h + uint32_t(j) + 5u) * 6.28f + a * 1.2f, r0 = rad * lerp(0.15f, 0.85f, hashF(h + uint32_t(j) + 50u)); vec3 c = q + vec3(std::cos(w), std::sin(w) * 0.7f, 0) * r0, d = vec3(-std::sin(w), std::cos(w), 0) * rad * 0.42f; vec3 n = glm::normalize(vec3(std::cos(w) * 0.3f, std::sin(w), 0.5f));
            p.strich(c - d, c + vec3(std::cos(w), std::sin(w), 0) * rad * 0.22f, c + d, rad * 0.34f, n, col * lerp(0.80f, 1.15f, hashF(h + uint32_t(j) + 90u)), dr, hashF(h + uint32_t(j)) * 100.f, k, 0, glow);
        }
    }
}
}

void Viertel::dynamisch(float camX, const WeltZustand& w, std::vector<Stroke>& s, std::vector<SolidVertex>& v) {
    if (!d_) return;
    WeltDaten& d = *d_; Pinsel p{ s, v }; const float t = w.zeit; Stimmung st = stimmung(w.stunde, w.regen);
    auto nah = [&](float x, float z, float rand) { return std::abs(x - camX) < (15.5f - z) * d.blick + rand; };

    if (nah(-52.1f, -2.3f, 1.5f)) { feuer(p, { -52.1f, 0.84f, -2.35f }, 1.15f, t); wolke(p, { -52.0f, 1.9f, -2.5f }, { 0.9f, 2.6f, -0.6f }, 0.34f, t, 0.11f, 7, hex(0x6A6274), 0.42f, 3, Kind::Fill); }
    for (size_t i = 0; i < d.kamine.size(); i++) { const Kamin& k = d.kamine[i]; if (nah(k.p.x, k.p.z, 10.f)) wolke(p, k.p, vec3(5.5f, 5.0f, 0) * k.kraft, k.r * 1.3f, t, 0.035f, 10, misch(st.nebel * 1.5f, vec3(0.62f, 0.58f, 0.66f), 0.35f), 0.62f, uint32_t(i) + 20u, Kind::Sky); }
    for (size_t i = 0; i < d.dampf.size(); i++) { const Dampf& k = d.dampf[i]; if (nah(k.p.x, k.p.z, 3.f)) wolke(p, k.p, k.richtung, 0.26f * k.kraft, t, 0.23f, 9, hex(0xC4CEE4), 0.66f, uint32_t(i) + 60u, Kind::Fill); }

    // Bullaugen: Wasser und Waesche drehen sich, blaues Licht
    float nacht = 1.f - smooth01(0.22f, 0.5f, st.ambOben.x) * 0.45f;
    for (const Bullauge& b : d.bullaugen) {
        if (!nah(b.m.x, b.m.z, 0.5f)) continue; float an = noise1(t * 0.02f + float(b.seed) * 3.1f, b.seed) > 0.24f ? 1.f : 0.35f, dreh = t * lerp(1.6f, 3.4f, hashF(b.seed)) * (hashF(b.seed + 3u) > 0.5f ? 1.f : -1.f) * (an > 0.5f ? 1.f : 0.f); const float R = b.r;
        for (int i = 0; i < 15; i++) { float h = hashF(b.seed * 77u + uint32_t(i)), a = float(i) * 2.399f + dreh * (0.8f + 0.3f * h), ra = R * std::sqrt((float(i) + 0.6f) / 15.f) * 0.82f, dw = 0.55f / (0.5f + ra / R); auto q = [&](float w0, float k) { return b.m + vec3(std::cos(w0) * ra * k, std::sin(w0) * ra * k, 0.02f + 0.004f * float(i % 3)); };
            vec3 c = i % 5 == 0 ? hex(0xEAF4FF) : i % 4 == 1 ? misch(hex(0xD86A8A), hex(0xE8C860), hashF(b.seed + 9u)) : misch(hex(0x2E7CE8), hex(0x64C8F4), h); p.strich(q(a - dw, 1), q(a, 1.f / std::cos(dw)), q(a + dw, 1), R * 0.26f, { 0, 0, 1 }, c * lerp(0.35f, 1.f, an * nacht), 0.92f, h * 90.f + float(i), Kind::Glow, 0, 1.f); }
    }

    // Waesche schaukelt an der Leine
    for (const Waesche& l : d.waesche) {
        if (!nah((l.a.x + l.b.x) * 0.5f, l.a.z, 4.f)) continue; float len = glm::length(l.b - l.a), x = 0.25f; Rng r(l.seed); auto seil = [&](float u) { return glm::mix(l.a, l.b, u) - vec3(0, 4.f * l.hang * u * (1.f - u), 0); }; const Pigment st4[6] = { Pigment(0xD8D4DC, 0xA8B0D0, .3f), Pigment(0xC85A50, 0x8E3C50, .3f), Pigment(0xD8D4DC, 0xB8A8B8, .3f), Pigment(0x5A7AB8, 0x4A5A9A, .3f), Pigment(0xD8B45A, 0xB8843E, .3f), Pigment(0x6E9A84, 0x4E7A88, .3f) };
        while (x < len - 0.4f) {
            int art = r.i(4); float b = art == 0 ? r.range(0.9f, 1.25f) : art == 1 ? 0.62f : art == 2 ? 0.46f : 0.22f, h = art == 0 ? r.range(1.0f, 1.3f) : art == 1 ? 0.72f : art == 2 ? 0.95f : 0.36f; if (x + b > len - 0.15f) break; const Pigment& pg = st4[r.i(6)]; uint32_t sd = r.next();
            float u0 = x / len, u1 = (x + b) / len, sw = (std::sin(t * 0.9f + float(sd % 63u) * 0.1f) + 0.5f * std::sin(t * 2.1f + float(sd % 17u))) * 0.10f + 0.05f; auto q = [&](float a, float c) { vec3 o = seil(lerp(u0, u1, a)); float wl = std::sin(a * 5.f + t * 1.3f + float(sd % 9u)) * 0.04f * c; return o + vec3(sw * c * c * h, -h * c + 0.02f, wl + sw * 0.6f * c); };
            auto drin = [&](float a, float c) { if (art == 1) return c < 0.35f || (a > 0.2f && a < 0.8f); if (art == 2) return c < 0.25f || a < 0.44f || a > 0.56f; return true; };
            const int N = 4; for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { float a0 = float(i) / N, a1 = float(i + 1) / N, c0 = float(j) / N, c1 = float(j + 1) / N; if (drin((a0 + a1) * 0.5f, (c0 + c1) * 0.5f)) p.viereck(q(a0, c1), q(a1, c1), q(a1, c0), q(a0, c0), { 0, 0, 1 }, pg.main, l.zone); }
            Rng f(sd); int n = std::max(8, int(b * h * 62.f)); for (int i = 0; i < n; i++) { float a = (float(i % 7) + f.f()) / 7.f, c0 = f.range(0.f, 0.7f), c1 = std::min(1.f, c0 + f.range(0.25f, 0.5f)); vec3 col = pg.pick(f) * lerp(0.75f, 1.12f, 0.5f + 0.5f * std::sin(a * 9.f + t * 1.3f)); if (drin(a, (c0 + c1) * 0.5f)) p.strich(q(a, c0), q(a, (c0 + c1) * 0.5f), q(a, c1), 0.075f, { sw, 0.1f, 1 }, col, 0.88f, f.f() * 90.f, Kind::Fill, l.zone); }
            p.gerade(q(0, 1), q(1, 1), 0.03f, { 0, 0, 1 }, pg.main * 0.9f + 0.1f, 0.8f, 3.f, Kind::Line, l.zone); if (art == 0) { p.gerade(q(0, 0), q(0, 1), 0.026f, { 0, 0, 1 }, pg.main * 0.9f + 0.1f, 0.8f, 5.f, Kind::Line, l.zone); p.gerade(q(1, 0), q(1, 1), 0.026f, { 0, 0, 1 }, pg.main * 0.9f + 0.1f, 0.8f, 6.f, Kind::Line, l.zone); }
            for (float a : { 0.08f, 0.92f }) p.gerade(q(a, 0) + vec3(0, 0.05f, 0.02f), q(a, 0) - vec3(0, 0.06f, -0.02f), 0.03f, { 0, 0, 1 }, hex(0xE8C890), 0.95f, 7.f, Kind::Line, 0);
            x += b + r.range(0.08f, 0.35f);
        }
        const int T = 5; for (int i = 0; i < T; i++) { float u0 = std::max(0.f, (float(i) - .15f) / T), u1 = std::min(1.f, (float(i) + 1.15f) / T); vec3 a = seil(u0), c = seil(u1); p.strich(a, seil((u0 + u1) * 0.5f) * 2.f - (a + c) * 0.5f, c, 0.022f, { 0, 0, 1 }, hex(0xB8BCD4), 0.8f, float(i) + 11.f, Kind::Line, l.zone); }
    }

    // Zug: vier Wagen, w.zugX ist die Spitze, sie faehrt nach rechts
    if (w.zugX > -900.f) for (int k = 0; k < 4; k++) {
        const float WL = 12.4f; float x1 = w.zugX - float(k) * (WL + 0.6f), x0 = x1 - WL, zm = gleisZ((x0 + x1) * 0.5f); if (!nah((x0 + x1) * 0.5f, zm, WL * 0.5f + 1.f)) continue;
        auto q = [&](float a, float y, float z = 0.f) { float x = lerp(x0, x1, a); return vec3(x, gleisY(x) + 0.55f + y + 0.02f * std::sin(t * 9.f + x), gleisZ(x) + 1.35f + z); }; vec3 n(0, 0, 1), rumpf = hex(0x7A3A48), dach = hex(0x5A5A78);
        const int N = 6; for (int i = 0; i < N; i++) { float a = float(i) / N, b = float(i + 1) / N; p.viereck(q(a, 0), q(b, 0), q(b, 2.5f), q(a, 2.5f), n, rumpf, 0); p.viereck(q(a, 2.5f), q(b, 2.5f), q(b, 2.8f, -1.2f), q(a, 2.8f, -1.2f), { 0, 1, 0 }, dach, 0); }
        for (int i = 0; i < 54; i++) { Rng r(uint32_t(i) + 40u); float a = r.f() * 0.86f, b = std::min(1.f, a + r.range(0.08f, 0.2f)), y = r.chance(0.65f) ? r.range(0.1f, 1.0f) : r.range(2.05f, 2.45f); p.gerade(q(a, y, .02f), q(b, y, .02f), 0.17f, n, Pigment(0xA04858, 0x6E4470, .35f, .14f).pick(r), 0.86f, r.f() * 90.f, Kind::Fill); }
        for (int i = 0; i < 8; i++) { float a = float(i) / 8.f; p.gerade(q(a, 2.62f, .05f), q(a + 0.14f, 2.62f, .05f), 0.20f, { 0, 0.7f, 0.7f }, hex(0x8084A8), 0.85f, float(i), Kind::Line); p.gerade(q(a, 1.06f, .04f), q(a + 0.14f, 1.06f, .04f), 0.09f, n, hex(0xE0C070), 0.85f, float(i) + 9.f, Kind::Line); p.gerade(q(a, -0.02f, .04f), q(a + 0.14f, -0.02f, .04f), 0.10f, n, hex(0x9A90A8), 0.8f, float(i) + 19.f, Kind::Line); }
        for (int i = 0; i < 8; i++) { float a = 0.045f + 0.119f * float(i), b = a + 0.078f; bool aus = hashF(uint32_t(k * 8 + i)) < 0.14f; for (int j = 0; j < 6; j++) { float y = 1.24f + 0.13f * float(j); p.gerade(q(a, y, .06f), q(b, y + 0.02f, .06f), 0.16f, n, (aus ? hex(0x5A5484) : misch(hex(0xF4A848), hex(0xFFE8A8), float(j) / 5.f)), 0.95f, float(i * 7 + j), Kind::Glow, 0, 1.f); }
            if (!aus && hashF(uint32_t(k * 31 + i * 3)) > 0.45f) { float m = lerp(a, b, 0.25f + 0.5f * hashF(uint32_t(i + k * 5))); p.gerade(q(m, 1.22f, .10f), q(m, 1.62f, .10f), 0.26f, n, hex(0x3A2438), 1.05f, float(i), Kind::Glow, 0, 1.f); p.gerade(q(m - .003f, 1.72f, .10f), q(m + .003f, 1.84f, .10f), 0.20f, n, hex(0x3A2438), 1.05f, float(i) + 2.f, Kind::Glow, 0, 1.f); } }
        for (float a : { 0.12f, 0.2f, 0.8f, 0.88f }) { vec3 m = q(a, -0.22f, .02f); for (int i = 0; i < 5; i++) { float w0 = 6.28f * float(i) / 5.f + x1 * 2.f; p.strich(m + vec3(std::cos(w0), std::sin(w0), 0) * 0.34f, m + vec3(std::cos(w0 + .75f), std::sin(w0 + .75f), 0) * 0.44f, m + vec3(std::cos(w0 + 1.5f), std::sin(w0 + 1.5f), 0) * 0.34f, 0.09f, n, hex(0x8A8AA8), 0.85f, float(i), Kind::Line); } }
        if (k == 0) for (int i = 0; i < 16; i++) { Rng r(uint32_t(i) + 5u); vec3 m = q(1.f, 0.75f, 0.1f); float y = r.sym(1.f); p.gerade(m, m + vec3(r.range(2.f, 5.5f), y, 0), 0.10f, n, hex(0xFFE8B0), r.range(0.20f, 0.42f), r.f() * 90.f, Kind::Glow, 0, 1.f); }
    }

    // Regen: lange duenne Striche, auf dem Boden kleine Kronen und Ringe
    if (w.schnee) {         // Schnee: weiche Tupfer, am Boden bleibt er in kurzen Strichen liegen
        const float halb = 19.f * d.blick + 1.5f, feld = halb * 2.f; const vec3 c = misch(vec3(.90f, .94f, 1.f), st.rand, .2f); auto um = [&](float x) { return camX - halb + fr((x - camX) / feld) * feld; };
        for (int i = 0; i < int(900.f * w.regen); i++) { uint32_t h = uint32_t(i) * 1973u; float z = lerp(-3.f, 5.5f, hashF(h + 2u)), tk = t * lerp(.10f, .19f, hashF(h + 3u)) + hashF(h + 1u) * 7.f, y = 8.5f * (1.f - fr(tk)), x = um(hashF(h + uint32_t(int(std::floor(tk))) * 31u) * feld + .5f * std::sin(t * .8f + float(i))), g = lerp(.03f, .08f, hashF(h + 5u)); p.gerade({ x - g, y, z }, { x + g, y + g * .4f, z }, g * 1.3f, { 0, .2f, 1 }, c * 1.35f, .9f, float(i), Kind::Line); }
        for (int i = 0; i < 620; i++) { uint32_t h = uint32_t(i) * 811u + 5000u; float x = um(hashF(h) * feld), z = lerp(-2.9f, 3.2f, hashF(h + 1u)), l = lerp(.10f, .42f, hashF(h + 2u)); if (x > 57.f && z < -2.f) continue; p.gerade({ x - l, .02f, z }, { x + l, .025f, z + .04f }, lerp(.05f, .12f, hashF(h + 3u)), { 0, 1, 0 }, c * .95f, .8f, float(i), Kind::Line); }
    } else if (w.regen > 0.02f) {
        const float halb = 19.f * d.blick + 1.5f; int n = int(1300.f * w.regen); const float feld = halb * 2.f; vec3 col = misch(vec3(0.62f, 0.70f, 0.92f), st.rand, 0.25f);
        for (int i = 0; i < n; i++) {
            uint32_t h = uint32_t(i) * 1973u; float h1 = hashF(h + 1u), h2 = hashF(h + 2u), h3 = hashF(h + 3u), z = lerp(-3.0f, 5.5f, h2), tk = t * lerp(1.15f, 1.55f, h3) + h1 * 7.f, ph = fr(tk), run = std::floor(tk);
            float x = hashF(h + uint32_t(int(run)) * 31u + 4u) * feld; x = camX - halb + fr((x - camX) / feld) * feld;       // Feld haengt an der Welt, nicht an der Kamera
            float y = 8.5f * (1.f - ph); vec3 ri(-0.12f, -1.f, 0), a(x + 0.12f * y, y, z); float l = lerp(0.45f, 1.05f, h3); if (y > 0.1f) p.gerade(a, a + ri * std::min(l, y), 0.024f, { 0, 0.2f, 1 }, col * 1.45f, 0.80f * lerp(0.7f, 1.f, w.regen), h1 * 90.f, Kind::Line);
        }
        int m = int(260.f * w.regen); for (int i = 0; i < m; i++) {
            uint32_t h = uint32_t(i) * 733u + 90001u; float tk = t * 1.9f + hashF(h) * 5.f, ph = fr(tk); uint32_t lauf = uint32_t(int(std::floor(tk))); float x = hashF(h + lauf * 17u) * feld, z = lerp(-3.0f, 5.5f, hashF(h + lauf * 23u + 1u)); x = camX - halb + fr((x - camX) / feld) * feld;
            float ra = lerp(0.03f, 0.22f, ph), dr = 0.85f * (1.f - ph); vec3 q(x, 0.02f, z); p.strich(q + vec3(-ra, 0, 0), q + vec3(0, 0, ra * 1.6f), q + vec3(ra, 0, 0), 0.022f, { 0, 1, 0 }, col * 1.5f, dr, float(i), Kind::Line); if (ph < 0.45f) for (float sx : { -1.f, 1.f }) p.gerade(q, q + vec3(sx * lerp(0.02f, 0.05f, hashF(h + 7u)), lerp(0.03f, 0.09f, hashF(h + 8u)) * (1.f - ph), 0), 0.018f, { 0, 0, 1 }, col * 1.6f, 1.f, float(i) + sx, Kind::Line);
        }
    }
    // Kanal: Glitzern in waagrechten Strichen, Lichter der anderen Seite ziehen Bahnen
    if (camX > 40.f) {
        int i0 = int((camX - 28.f) / 0.5f), i1 = int((camX + 28.f) / 0.5f);
        for (int i = i0; i <= i1; i++) for (int j = 0; j < 9; j++) {
            uint32_t h = uint32_t(i + 4000) * 97u + uint32_t(j) * 5171u; float x = (float(i) + hashF(h)) * 0.5f, z = lerp(-6.2f, -21.5f, (float(j) + hashF(h + 1u)) / 9.f); if (x < 57.5f) continue; float an = std::sin(t * lerp(0.5f, 1.5f, hashF(h + 2u)) + hashF(h + 3u) * 6.28f); if (an < 0.2f) continue;
            float l = lerp(0.25f, 0.9f, hashF(h + 4u)) * (0.5f + an * 0.6f); x += std::sin(t * 0.25f + float(j)) * 0.3f; vec3 c = misch(st.rand, st.mitte, hashF(h + 5u)); c = misch(c, vec3(0.75f, 0.85f, 0.95f), 0.25f * hashF(h + 6u)) * 1.25f;
            p.gerade({ x - l, -0.54f, z }, { x + l, -0.54f, z }, 0.055f, { 0, 0, 1 }, c, 0.70f * an, hashF(h) * 90.f, Kind::Sky);
        }
    }
}
