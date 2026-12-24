// Was sich in den Raeumen bewegt: Blick aus dem Fenster, Dampf, Trommeln, Funken, Feuer, Uhren, Waesche, Regen im Hof
#include "world/Raum_Bau.h"

namespace {
struct Pinsel {
    std::vector<Stroke>& s; std::vector<SolidVertex>& v;
    void strich(vec3 a, vec3 b, vec3 c, float w, vec3 n, vec3 col, float press, float seed, Kind k, int zone = 0, float glow = 0.f) { s.push_back(makeStroke(a, b, c, w, n, col, press, seed, k, zone, 0, glow)); }
    void gerade(vec3 a, vec3 c, float w, vec3 col, float press, float seed, Kind k, float glow = 0.f, vec3 n = vec3(0, 0, 1), int zone = 0) { strich(a, (a + c) * .5f, c, w, n, col, press, seed, k, zone, glow); }
    void viereck(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int zone, float deck = 0.f) { for (vec3 p : { a, b, c, a, c, d }) { SolidVertex q; q.p = p; q.n = n; q.rgba = packRgba(col, deck); q.zone = uint8_t(zone); v.push_back(q); } }
};
inline float fr(float x) { return x - std::floor(x); }

void flammen(Pinsel& p, vec3 m, float gr, float t, int n) {
    for (int i = 0; i < n; i++) {
        float h1 = hashF(uint32_t(i) * 13u + 1u), h2 = hashF(uint32_t(i) * 29u + 2u), h3 = hashF(uint32_t(i) * 41u + 3u), tk = fr(t * lerp(.9f, 1.7f, h2) + h1), rad = (h3 - .5f) * 2.f, wind = std::sin(t * 2.1f + h1 * 6.f + tk * 4.f) * .10f * tk;
        vec3 a = m + vec3(rad * .25f * (1.f - .75f * tk) + wind, tk * .62f, (h2 - .5f) * .3f) * gr, c = a + vec3(-rad * .12f + wind, .20f + .14f * h2, 0) * gr * (1.15f - .5f * tk);
        vec3 col = tk < .3f ? misch(hex(0xFFF2C0), hex(0xFFC84E), tk / .3f) : tk < .65f ? misch(hex(0xFFC84E), hex(0xF07A28), (tk - .3f) / .35f) : misch(hex(0xF07A28), hex(0xA02E2A), (tk - .65f) / .35f);
        p.strich(a, (a + c) * .5f + vec3((h1 - .5f) * .08f, 0, 0) * gr, c, lerp(.11f, .05f, tk) * gr, { 0, 0, 1 }, col, 1.05f - .45f * tk, float(i) * 1.7f, Kind::Glow, 0, 1.f);
    }
}
void wolke(Pinsel& p, vec3 m, vec3 ri, float gr, float t, float tempo, int ballen, vec3 col, float druck, uint32_t seed) {
    for (int i = 0; i < ballen; i++) {
        uint32_t h = seed * 911u + uint32_t(i) * 37u; float a = fr(t * tempo + float(i) / float(ballen)), rad = gr * lerp(.35f, 1.9f, a), dr = druck * smooth01(0.f, .1f, a) * (1.f - smooth01(.35f, 1.f, a) * .85f);
        vec3 q = m + ri * a + vec3(std::sin(a * 5.f + hashF(h) * 6.f + t * .3f) * gr * .5f * a, 0, 0);
        for (int j = 0; j < 5; j++) { float w = hashF(h + uint32_t(j) + 5u) * 6.28f + a * 1.2f, r0 = rad * lerp(.15f, .85f, hashF(h + uint32_t(j) + 50u)); vec3 c = q + vec3(std::cos(w), std::sin(w) * .7f, 0) * r0, d = vec3(-std::sin(w), std::cos(w), 0) * rad * .42f; p.strich(c - d, c + vec3(std::cos(w), std::sin(w), 0) * rad * .22f, c + d, rad * .30f, glm::normalize(vec3(std::cos(w) * .3f, std::sin(w), .7f)), col * lerp(.8f, 1.15f, hashF(h + uint32_t(j) + 90u)), dr, hashF(h + uint32_t(j)) * 100.f, Kind::Fill); }
    }
}

// Blick nach draussen: Himmel in der Farbe der Stunde, davor Umrisse je nach Ort. Nur ein Stueck groesser als das Loch, den Rest deckt die Wand zu
void ausblick(Pinsel& p, const Ausblick& u, const Stimmung& st, const RaumZustand& w, uint32_t seed) {
    const float z = u.z - .55f, x0 = u.l.x0 - .35f, x1 = u.l.x1 + .35f, y0 = u.l.y0 - .3f, y1 = u.l.y1 + .3f, B = x1 - x0, H = y1 - y0, nacht = 1.f - smooth01(.28f, .5f, st.ambOben.x); Rng r(seed * 97u + 11u); vec3 n(0, 0, 1);
    auto himmel = [&](float k) { return k < .5f ? misch(st.rand, st.mitte, k * 2.f) : misch(st.mitte, st.zenit, k * 2.f - 1.f); };
    for (int i = 0; i < 4; i++) p.viereck({ x0, y0 + H * float(i) / 4.f, z - .1f }, { x1, y0 + H * float(i) / 4.f, z - .1f }, { x1, y0 + H * float(i + 1) / 4.f, z - .1f }, { x0, y0 + H * float(i + 1) / 4.f, z - .1f }, n, himmel((float(i) + .5f) / 4.f) * .82f, 0, 1.f);
    int nz = std::max(6, int(H / .085f)); for (int j = 0; j < nz; j++) for (int i = 0, m = std::max(1, int(B / .6f)); i < m; i++) { float k = (float(j) + r.f()) / float(nz), a = x0 + B * (float(i) + r.sym(.3f)) / float(m); vec3 c = himmel(k) * r.range(.88f, 1.12f); p.gerade({ a, y0 + H * k, z }, { a + .8f, y0 + H * k + .03f, z }, .12f, c, .92f, r.f() * 90.f, Kind::Sky); }
    vec3 fern = misch(st.nebel, hex(0x2A2440), .45f), nah = misch(st.nebel, hex(0x241C30), .68f); auto block = [&](float a, float c, float h, float dz, vec3 col) {
        p.viereck({ a, y0, z + dz }, { c, y0, z + dz }, { c, y0 + h, z + dz }, { a, y0 + h, z + dz }, n, col * .9f, 0, 1.f); for (float y = y0 + .05f; y < y0 + h; y += .085f) p.gerade({ a, y, z + dz + .01f }, { c, y + .01f, z + dz + .01f }, .10f, col * r.range(.9f, 1.25f), .85f, r.f() * 90.f, Kind::Sky); };
    auto fensterchen = [&](float x, float y, float g, float dz) { bool an = nacht > .4f && r.chance(.55f); vec3 c = an ? misch(hex(0xFFC468), hex(0xF08A48), r.f()) : misch(nah, vec3(.6f, .68f, .8f), .25f); for (int k = 0; k < 2; k++) p.gerade({ x + g * .32f * float(k), y, z + dz }, { x + g * .32f * float(k), y + g, z + dz }, g * .42f, c, .95f, r.f() * 90.f, Kind::Sky); };
    if (u.art == 0) { float a = x0; while (a < x1) { float c = a + r.range(.55f, .85f), h = H * r.range(.52f, .72f); block(a, c, h, .04f, misch(nah, hex(0x8A4A48), .28f)); for (float y = y0 + .38f; y < y0 + h - .22f; y += .32f) for (float x = a + .10f; x < c - .16f; x += .23f) fensterchen(x, y, .14f, .07f); a = c; } float lx = lerp(x0, x1, .72f); p.gerade({ lx, y0, z + .1f }, { lx, y0 + H * .62f, z + .1f }, .03f, nah * .7f, 1.f, 1.f, Kind::Sky); p.gerade({ lx - .16f, y0 + H * .63f, z + .1f }, { lx, y0 + H * .62f, z + .1f }, .03f, nah * .7f, 1.f, 2.f, Kind::Sky); if (nacht > .3f) for (int i = 0; i < 9; i++) { float q = 6.28f * float(i) / 9.f; vec3 m(lx - .17f, y0 + H * .60f, z + .11f), d(std::cos(q), std::sin(q), 0); p.gerade(m, m + d * .04f, .05f, hex(0xFFE2A0), 1.f, float(i), Kind::Sky); p.gerade(m + d * .10f, m + d * .16f, .03f, hex(0xE89A4A), .7f, float(i) + 9.f, Kind::Sky); } }
    if (u.art == 2) { block(x0, x1, H * .24f, .04f, misch(nah, hex(0xA0683A), .35f)); float kx = lerp(x0, x1, .36f), top = y0 + H * .80f; for (float d : { -.05f, .05f }) p.gerade({ kx + d, y0, z + .07f }, { kx + d, top, z + .07f }, .025f, misch(nah, hex(0xC89A3A), .5f), 1.f, d, Kind::Sky); p.gerade({ kx - .25f, top - .08f, z + .07f }, { x1, top + .06f, z + .07f }, .045f, misch(nah, hex(0xC89A3A), .5f), 1.f, 3.f, Kind::Sky); p.gerade({ kx + .5f, top, z + .07f }, { kx + .5f + .03f * std::sin(w.zeit * .6f), y0 + H * .45f, z + .07f }, .014f, nah * .7f, 1.f, 4.f, Kind::Sky); for (int i = 0; i < 26; i++) { float x = r.range(x0, x1), y = y0 + r.range(.05f, H * .3f); p.gerade({ x, y, z + .06f }, { x + r.sym(.25f), y + r.range(.02f, .16f), z + .06f }, .035f, misch(nah, Pigment(0xB8643A, 0x6A6A84, .4f).pick(r), .5f), .9f, r.f() * 90.f, Kind::Sky); } }
    if (u.art == 3) { block(x0, x1, H * .34f, .03f, fern); for (int i = 0; i < int(B / .5f) + 1; i++) { float a = x0 + .5f * float(i); for (int k = 0; k < 6; k++) { float q = float(k) / 6.f; p.gerade({ a + .5f * q, y0 + H * .34f, z + .05f }, { a + .5f * q, y0 + H * (.34f + .15f * (1.f - q)), z + .05f }, .10f, fern * .92f, .95f, float(i * 7 + k), Kind::Sky); } } for (float q : { .22f, .7f }) { float x = lerp(x0, x1, q); for (int k = 0; k < 3; k++) p.gerade({ x + .045f * float(k), y0, z + .08f }, { x + .04f * float(k), y0 + H * (q < .5f ? .86f : .7f), z + .08f }, .055f, nah * (.9f + .12f * float(k)), 1.f, float(k), Kind::Sky); } fensterchen(lerp(x0, x1, .45f), y0 + H * .16f, .13f, .07f); }
    if (u.art == 4) { block(x0, x1, H * .5f, .03f, fern); for (int i = 0; i < 14; i++) { float x = r.range(x0, x1), l = r.range(.1f, .4f), y = y0 + r.range(.0f, H * .3f); p.gerade({ x - l + .05f * std::sin(w.zeit * .6f + float(i)), y, z + .06f }, { x + l, y, z + .06f }, .03f, misch(st.rand, st.mitte, r.f()), .8f, float(i), Kind::Sky); } }
    if (nacht > .6f && u.art != 0) for (int i = 0; i < int(B * H * 2.2f); i++) { vec3 q(r.range(x0, x1), y0 + H * r.range(.5f, 1.f), z + .02f); p.gerade(q, q + vec3(.03f, .005f, 0), .03f, hex(0xE4E8FF), (nacht - .5f) * 2.f * (1.f - w.regen), float(i), Kind::Sky); }
    if (w.schnee) { for (int i = 0; i < int(B * H * 9.f * w.regen); i++) { float y = y1 - fr(w.zeit * .16f + r.f()) * H, x = r.range(x0, x1); p.gerade({ x - .02f, y, z + .15f }, { x + .02f, y + .01f, z + .15f }, .04f, hex(0xE8EEF8), .9f, float(i), Kind::Sky); } } else if (w.regen > .05f) for (int i = 0; i < int(B * H * 14.f * w.regen); i++) { float ph = fr(w.zeit * 1.6f + r.f()), x = r.range(x0, x1), y = y1 - ph * H; p.gerade({ x + .03f, y, z + .15f }, { x, y - .16f, z + .15f }, .014f, hex(0xA8B8E0), .8f, float(i), Kind::Sky); }
    // Schmutz auf dem Glas
    if (u.klar < .8f) { vec3 d = misch(vec3(.46f, .42f, .44f) * lerp(1.f, .42f, nacht), hex(0x8A6A60), .3f); int m = int(B * H * 26.f * (1.f - u.klar)); for (int i = 0; i < m; i++) { vec3 q(r.range(x0, x1), r.range(y0, y1), u.z - .25f); float g = r.range(.15f, .4f), a = r.range(.2f, 1.4f); p.strich(q, q + vec3(std::cos(a), std::sin(a), 0) * g * .5f + vec3(.05f, 0, 0), q + vec3(std::cos(a), std::sin(a), 0) * g, .11f, n, d * r.range(.75f, 1.2f), .8f, r.f() * 90.f, Kind::Sky); } }
}

void uhr(Pinsel& p, const Uhr& u, float stunde) {
    float h = u.fest >= 0 ? u.fest : stunde; vec3 n(0, 0, 1); auto z = [&](float dreh, float len, float d, vec3 c) { float a = PI * .5f - dreh * 2.f * PI; vec3 r(std::cos(a), std::sin(a), 0); p.gerade(u.m - r * u.r * .12f + vec3(0, 0, .03f), u.m + r * u.r * len + vec3(0, 0, .03f), d, c, 1.1f, dreh, Kind::Line); };
    z(fr(h / 12.f), .52f, u.r * .15f, hex(0x2A2030)); z(fr(h), .80f, u.r * .10f, hex(0x2A2030));
}
void waesche(Pinsel& p, const Waesche& l, float t, bool draussen) {
    float len = glm::length(l.b - l.a), x = .2f, wind = draussen ? 1.f : .28f; Rng r(l.seed); auto seil = [&](float u) { return glm::mix(l.a, l.b, u) - vec3(0, 4.f * l.hang * u * (1.f - u), 0); };
    const Pigment st4[7] = { Pigment(0xF0E8E0, 0xB8B8D8, .3f), Pigment(0xD05A4C, 0x9A4054, .3f), Pigment(0xE0D8DC, 0xC8A8B0, .3f), Pigment(0x5A80C8, 0x4A5AA0, .3f), Pigment(0xE8BE58, 0xC88A40, .3f), Pigment(0x74A88C, 0x4E8088, .3f), Pigment(0xD89AB0, 0xB0709A, .3f) };
    while (x < len - .35f) {
        int art = r.i(4); float b = art == 0 ? r.range(.7f, 1.0f) : art == 1 ? .62f : art == 2 ? .46f : .20f, h = art == 0 ? r.range(.85f, 1.1f) : art == 1 ? .70f : art == 2 ? .90f : .34f; if (x + b > len - .1f) break; const Pigment& pg = st4[r.i(7)]; uint32_t sd = r.next();
        float u0 = x / len, u1 = (x + b) / len, sw = ((std::sin(t * .9f + float(sd % 63u) * .1f) + .5f * std::sin(t * 2.1f + float(sd % 17u))) * .10f + .04f) * wind; auto q = [&](float a, float c) { return seil(lerp(u0, u1, a)) + vec3(sw * c * c * h, -h * c + .02f, std::sin(a * 5.f + t * 1.3f * wind + float(sd % 9u)) * .04f * c + sw * .6f * c); };
        auto drin = [&](float a, float c) { if (art == 1) return c < .35f || (a > .2f && a < .8f); if (art == 2) return c < .25f || a < .44f || a > .56f; return true; };
        const int N = 5; for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { float a0 = float(i) / N, a1 = float(i + 1) / N, c0 = float(j) / N, c1 = float(j + 1) / N; if (drin((a0 + a1) * .5f, (c0 + c1) * .5f)) p.viereck(q(a0, c1), q(a1, c1), q(a1, c0), q(a0, c0), { 0, 0, 1 }, glm::clamp(pg.main * 1.25f, vec3(0), vec3(1)), l.zone); }
        Rng f(sd); int n = std::max(10, int(b * h * 85.f)); for (int i = 0; i < n; i++) { float a = (float(i % 9) + f.f()) / 9.f, c0 = f.range(0.f, .7f), c1 = std::min(1.f, c0 + f.range(.25f, .5f)); vec3 col = pg.pick(f) * lerp(.80f, 1.12f, .5f + .5f * std::sin(a * 9.f + t * 1.3f * wind)); if (drin(a, (c0 + c1) * .5f)) p.strich(q(a, c0), q(a, (c0 + c1) * .5f), q(a, c1), .075f, { sw, .1f, 1 }, col, .95f, f.f() * 90.f, Kind::Fill, l.zone); }
        for (float a : { .08f, .92f }) p.gerade(q(a, 0) + vec3(0, .05f, .02f), q(a, 0) - vec3(0, .06f, -.02f), .03f, hex(0xE8C890), .95f, 7.f, Kind::Line);
        x += b + r.range(.05f, .22f);
    }
    for (int i = 0; i < 5; i++) { float u0 = std::max(0.f, (float(i) - .15f) / 5.f), u1 = std::min(1.f, (float(i) + 1.15f) / 5.f); vec3 a = seil(u0), c = seil(u1); p.strich(a, seil((u0 + u1) * .5f) * 2.f - (a + c) * .5f, c, .020f, { 0, 0, 1 }, hex(0xC8C4D4), .85f, float(i) + 11.f, Kind::Line, l.zone); }
}
// Hof: Himmel als Kreidefleck, der nach aussen ausfranst, und der Mond
void hofHimmel(Pinsel& p, const RaumInfo& in, const RaumZustand& w, const Stimmung& st) {
    const float z = -6.2f, m0 = (in.x0 + in.x1) * .5f, halb = 7.9f, unten = 1.7f, oben = 10.4f; Rng r(77); vec3 n(0, 0, 1);
    auto farbe = [&](float k) { return k < .45f ? misch(st.rand, st.mitte, k / .45f) : misch(st.mitte, st.zenit, (k - .45f) / .55f); };
    for (int j = 0; j < 12; j++) { float a = lerp(1.7f, 8.3f, float(j) / 12.f), c = lerp(1.7f, 8.3f, float(j + 1) / 12.f); p.viereck({ in.x0 + 3.6f, a, z - .1f }, { in.x0 + 12.6f, a, z - .1f }, { in.x0 + 12.6f, c, z - .1f }, { in.x0 + 3.6f, c, z - .1f }, n, farbe(((a + c) * .5f - unten) / (oben - unten)) * .92f, 0, 1.f); }
    for (int j = 0; j < 46; j++) for (int i = 0; i < 13; i++) {
        float k = (float(j) + r.f()) / 46.f, x = m0 + halb * 2.f * ((float(i) + r.f()) / 13.f - .5f), y = lerp(unten, oben, k), l = r.range(.7f, 1.5f), rand = std::max(std::abs(x - m0) / halb, k * .98f), dr = st.druck * 1.22f * (1.f - smooth01(.80f, 1.02f, rand + r.sym(.05f))); if (dr < .08f) { r.f(); continue; }
        x = glm::clamp(x, m0 - halb + l, m0 + halb - l); vec3 c = farbe(k); float wo = noise2(x * .22f + w.zeit * .01f, y * .6f, 9u); c = misch(c, st.rand * 1.1f, smooth01(.55f, .8f, wo) * .4f) * r.range(.9f, 1.1f); p.gerade({ x - l, y - .05f, z }, { x + l, y + .08f, z }, r.range(.22f, .32f), c, dr, float(i * 50 + j), Kind::Sky);
    }
    if (st.sterne > .05f) for (int i = 0; i < 34; i++) { vec3 q(m0 + r.sym(6.5f), r.range(4.f, 9.6f), z + .1f); p.gerade(q, q + vec3(.05f, .01f, 0), .05f, hex(0xE4E8FF), st.sterne * (.7f + .3f * std::sin(w.zeit * .9f + float(i))), float(i), Kind::Sky); }
    float h = w.stunde < 6.f ? w.stunde + 24.f : w.stunde, mk = smooth01(18.6f, 20.4f, h) * (1.f - smooth01(29.f, 30.f, h)) * (1.f - .85f * w.regen); if (mk < .25f) return; const float klar = mk;
    float bahn = clamp01((h - 18.5f) / 8.f); vec3 m(m0 + lerp(-1.3f, 1.4f, bahn), 5.6f + .5f * std::sin(bahn * PI), z + .3f), hell = misch(st.mitte, misch(hex(0xF6E2B0), hex(0xEEF0FF), smooth01(.1f, .6f, bahn)), klar); mk = 1.f; const float R = .47f;
    for (int i = 0; i < 40; i++) { float y = lerp(-.94f, .94f, (float(i % 14) + .5f) / 14.f), k = std::sqrt(1.f - y * y); int sch = i / 14; vec3 c = sch == 2 ? misch(hell, st.zenit, .5f) : hell; float a = sch == 2 ? k * .55f : -k, e = sch == 1 ? k * .6f : k; p.gerade(m + vec3(a, y - .05f, .02f * float(sch)) * R, m + vec3(e, y + .07f, .02f * float(sch)) * R, R * .2f, c, mk, float(i) * 3.f, Kind::Sky); }
    for (int i = 0; i < 22; i++) { float a = 6.283f * float(i) / 22.f + r.sym(.03f), ra = R * 1.5f, dw = .13f; auto q = [&](float v, float k) { return m + vec3(std::cos(v), std::sin(v), -.1f) * ra * k; }; p.strich(q(a - dw, 1), q(a, 1.012f), q(a + dw, 1), R * .13f, n, misch(hell, st.mitte, i < 22 ? .45f : .7f), mk * (i < 22 ? .6f : .4f), float(i), Kind::Sky); }
}
void stadtHimmel(Pinsel& p, const RaumInfo& in, const RaumZustand& w, const Stimmung& st) {      // weit und offen
    const float z = -13.f, x0 = in.x0 - 7.f, x1 = in.x1 + 7.f; Rng r(79); auto farbe = [&](float k) { return k < .4f ? misch(st.rand, st.mitte, k / .4f) : misch(st.mitte, st.zenit, (k - .4f) / .6f); };
    for (int j = 0; j < 10; j++) p.viereck({ x0, 1.4f * float(j), z }, { x1, 1.4f * float(j), z }, { x1, 1.4f * float(j + 1), z }, { x0, 1.4f * float(j + 1), z }, { 0, 0, 1 }, farbe(float(j) / 10.f) * .95f, 0, 1.f);
    for (int j = 0; j < 40; j++) for (int i = 0; i < 26; i++) { const float k = (float(j) + r.f()) / 40.f, x = lerp(x0, x1, (float(i) + r.f()) / 26.f), y = k * 13.f, l = r.range(1.1f, 2.2f); vec3 c = farbe(k); const float wo = noise2(x * .15f + w.zeit * .012f, y * .5f, 19u); c = misch(c, st.rand * 1.12f, smooth01(.52f, .78f, wo) * .6f) * r.range(.94f, 1.06f); p.gerade({ x - l, y - .05f, z + .1f }, { x + l, y + .08f, z + .1f }, r.range(.36f, .50f), c, st.druck * 1.15f, float(i * 50 + j), Kind::Sky); }
}
}

void raum::bewege(const RaumSzene& s, const RaumInfo& in, const RaumZustand& w, const Stimmung& st, std::vector<Stroke>& out, std::vector<SolidVertex>& v) {
    Pinsel p{ out, v }; const float t = w.zeit; const bool haupt = !s.pfuetzen.empty();      // nur das Grundstueck des Hofs hat Pfuetzen
    for (size_t i = 0; i < s.blicke.size(); i++) ausblick(p, s.blicke[i], st, w, uint32_t(i) + uint32_t(in.x0));
    for (const Uhr& u : s.uhren) uhr(p, u, w.stunde);
    for (size_t i = 0; i < s.dampf.size(); i++) wolke(p, s.dampf[i].p, s.dampf[i].richtung, .13f * s.dampf[i].kraft, t, .26f, 8, hex(0xE4DCE0), .7f, uint32_t(i) + 60u);
    for (const Waesche& l : s.waesche) waesche(p, l, t, in.draussen);
    for (const Feuer& f : s.feuer) if (!f.nurTonne || w.feuer) {
        flammen(p, f.m, f.gr, t, f.gr > .6f ? 56 : 20); if (f.gr > .6f) { wolke(p, f.m + vec3(0, 1.f, -.1f), { .4f, 1.9f, -.4f }, .28f, t, .12f, 6, hex(0x6A6274), .45f, 3u);
            for (int i = 0; i < 9; i++) { float h1 = hashF(uint32_t(i) * 57u + 4u), tk = fr(t * lerp(.28f, .5f, hashF(uint32_t(i) * 91u + 5u)) + h1); vec3 q = f.m + vec3((h1 - .5f) * .3f + std::sin(tk * 7.f + h1 * 9.f) * .22f * tk, .5f + tk * 2.2f, .1f); p.gerade(q, q + vec3(.015f, .05f, 0), .028f, misch(hex(0xFFD070), hex(0xD04828), tk), 1.f - .6f * tk, float(i), Kind::Glow, 1.f); }
            for (int i = 0; i < 26; i++) { float a = hashF(uint32_t(i) * 7u) * 6.28f, ra = .45f + 1.1f * hashF(uint32_t(i) * 11u), fl = noise1(t * 5.f + float(i), 4u); vec3 q(f.m.x + std::cos(a) * ra, .02f, f.m.z + .5f + std::abs(std::sin(a)) * ra * .9f); p.gerade(q - vec3(.12f, 0, 0), q + vec3(.12f, 0, 0), .06f, hex(0xE88A38), .30f + .25f * fl, float(i), Kind::Glow, .8f, { 0, 1, 0 }); } } }
    // Trommeln: Waesche und Schaum hinter dem Bullauge
    for (const Bullauge& b : s.bullaugen) {
        const float R = b.r; float lauf = noise1(t * .02f + float(b.seed) * 3.1f, b.seed) > .22f ? 1.f : 0.f, dreh = t * lerp(1.8f, 3.6f, hashF(b.seed)) * (b.seed & 1u ? 1.f : -1.f) * lauf; const vec3 stoff[4] = { hex(0xE86A7A), hex(0xF0C858), hex(0x74C8A0), hex(0xE0A0D0) };
        for (int i = 0; i < 22; i++) { float h = hashF(b.seed * 77u + uint32_t(i)), a = float(i) * 2.399f + dreh * (.8f + .3f * h), ra = R * std::sqrt((float(i) + .6f) / 22.f) * .88f, dw = .60f / (.5f + ra / R); auto q = [&](float w0, float k) { return b.m + vec3(std::cos(w0) * ra * k, std::sin(w0) * ra * k, .02f + .004f * float(i % 3)); };
            vec3 c = i % 5 == 0 ? hex(0xF4FAFF) : i % 4 == 1 ? stoff[(b.seed + uint32_t(i) / 8u) & 3u] : misch(hex(0x2E7CE8), hex(0x64C8F4), h); p.strich(q(a - dw, 1), q(a, 1.f / std::cos(dw)), q(a + dw, 1), R * .27f, { 0, 0, 1 }, c * (lauf > 0 ? 1.f : .7f), 1.f, h * 90.f + float(i), Kind::Glow, 0, .9f); }
    }
    // Schleifbock: Funkenregen in Stoessen
    for (const Funken& f : s.funken) if (noise1(t * 1.1f, 3u) > .42f) for (int i = 0; i < 46; i++) {
        float h1 = hashF(uint32_t(i) * 19u + 1u), h2 = hashF(uint32_t(i) * 23u + 2u), h3 = hashF(uint32_t(i) * 31u + 3u), tk = fr(t * lerp(1.6f, 2.8f, h1) + h2); vec3 ve(lerp(1.3f, 2.6f, h2), lerp(-.3f, 1.5f, h3), lerp(-.2f, .9f, h1)); auto q = [&](float a) { vec3 c = f.m + ve * a * .55f - vec3(0, 2.1f * a * a, 0); c.y = std::max(.03f, c.y); return c; };
        p.gerade(q(tk), q(std::min(1.f, tk + .09f)), .020f, misch(hex(0xFFF4C8), hex(0xF08030), tk), 1.1f - .6f * tk, float(i), Kind::Glow, 1.f); }
    for (const Tropfen& d : s.tropfen) { float ph = fr(t * .55f + d.oben.x), y = d.oben.y - std::max(0.f, ph - .45f) * std::max(0.f, ph - .45f) * 20.f; if (y > d.unten) p.gerade({ d.oben.x, y + .05f, d.oben.z }, { d.oben.x, y, d.oben.z }, .025f, hex(0xB8D0F0), 1.f, 1.f, Kind::Line); else { float ra = lerp(.03f, .15f, fr(ph * 2.f)); vec3 q(d.oben.x, d.unten, d.oben.z); p.strich(q - vec3(ra, 0, 0), q + vec3(0, 0, ra), q + vec3(ra, 0, 0), .014f, { 0, 1, 0 }, hex(0xB8D0F0), .8f, 2.f, Kind::Line); } }

    // Halle: schraege Lichtbahnen aus dem Oberlicht, Staub tanzt darin
    if (raumVonX(in.x0) == Raum::Halle && !s.blicke.empty()) {
        float tag = smooth01(.26f, .56f, st.ambOben.x); vec3 c = misch(misch(hex(0x7A90E0), st.zenit, .3f), misch(st.rand, vec3(1.f, .92f, .76f), .6f), tag); Rng r(5);
        const float ab[4] = { 5.9f, 8.0f, 11.3f, 12.9f }; const vec3 boden(.42f, .36f, .42f); const float kraft = w.halle >= 1 && tag < .35f ? 0.f : lerp(.30f, .52f, tag) * (1.f - .6f * w.regen);
        // nur die hellen Flecken am Boden: Bahnen durch die Luft wuerden die Bilder verdecken
        if (kraft > 0.f) for (int j = 0; j < 4; j++) {
            for (int i = 0; i < 16; i++) { float w0 = (float(i) + .5f) / 16.f * 2.f - 1.f, h = .85f * std::sqrt(1.f - w0 * w0); vec3 m(in.x0 + ab[j] + 2.3f + .12f * w0, .02f, -1.75f + .38f * w0); p.gerade(m - vec3(h, 0, 0), m + vec3(h, 0, 0), .065f, misch(boden, c, kraft * r.range(.8f, 1.1f)), 1.1f, r.f() * 90.f, Kind::Glow, 1.f, { 0, 1, 0 }); }
        }
        for (int i = 0; i < 40; i++) { float a = r.f(), k = fr(r.f() + t * .012f), x = in.x0 + lerp(5.6f, 13.6f, a) + k * 2.2f + .2f * std::sin(t * .4f + float(i)), y = lerp(4.4f, 2.8f, k); p.gerade({ x, y, -.9f }, { x + .02f, y + .01f, -.9f }, .024f, c * 1.2f, .8f, float(i), Kind::Glow, .9f); }
    }
    if (!haupt) return;
    // ===== Hof
    if (raumVonX(in.x0) == Raum::Stadt) stadtHimmel(p, in, w, st); else hofHimmel(p, in, w, st); const float nass = std::max(.25f, w.regen);
    for (const Pfuetze& f : s.pfuetzen) { int n = int(f.rx * f.rz * 90.f); Rng r(uint32_t(f.x * 10.f)); for (int i = 0; i < n; i++) { float a = r.f() * 6.28f, q = std::sqrt(r.f()); vec3 m(f.x + std::cos(a) * q * f.rx, .015f, f.z + std::sin(a) * q * f.rz); float l = r.range(.08f, .26f) + .02f * std::sin(t + float(i)); vec3 c = misch(st.mitte, st.rand, r.f()) * 1.1f; if (i % 5 == 0) c = misch(c, hex(0xF0B060), .7f * (1.f - smooth01(.3f, .5f, st.ambOben.x))); p.gerade(m - vec3(l, 0, 0), m + vec3(l, 0, 0), .05f, c, .55f + .5f * nass, float(i), Kind::Glow, .75f, { 0, 1, 0 }); } }
    if (w.schnee) {
        const float B = in.x1 - in.x0 + .6f; const vec3 c = misch(vec3(.90f, .94f, 1.f), st.rand, .2f);
        for (int i = 0; i < int(420.f * w.regen); i++) { uint32_t h = uint32_t(i) * 1973u; float tk = t * lerp(.10f, .19f, hashF(h + 3u)) + hashF(h + 1u) * 7.f, y = 7.4f * (1.f - fr(tk)), x = in.x0 - .3f + B * hashF(h + uint32_t(int(std::floor(tk))) * 31u) + .3f * std::sin(t * .8f + float(i)), z = lerp(-2.7f, 1.45f, hashF(h + 2u)), g = lerp(.025f, .06f, hashF(h + 5u)); p.gerade({ x - g, y, z }, { x + g, y + g * .4f, z }, g * 1.3f, c * 1.35f, .9f * smooth01(7.4f, 6.4f, y), float(i), Kind::Line); }
        for (int i = 0; i < 260; i++) { uint32_t h = uint32_t(i) * 811u + 5000u; float x = in.x0 - .3f + B * hashF(h), z = lerp(-2.7f, 1.45f, hashF(h + 1u)), l = lerp(.08f, .34f, hashF(h + 2u)); p.gerade({ x - l, .025f, z }, { x + l, .03f, z + .03f }, lerp(.05f, .11f, hashF(h + 3u)), c * .95f, .8f, float(i), Kind::Line, 0.f, { 0, 1, 0 }); }
    } else if (w.regen > .02f) {
        const float B = in.x1 - in.x0 + .6f; vec3 c = misch(vec3(.62f, .70f, .92f), st.rand, .25f); int n = int(720.f * w.regen);
        for (int i = 0; i < n; i++) { uint32_t h = uint32_t(i) * 1973u; float h3 = hashF(h + 3u), tk = t * lerp(1.15f, 1.55f, h3) + hashF(h + 1u) * 7.f, ph = fr(tk), x = in.x0 - .3f + B * hashF(h + uint32_t(int(std::floor(tk))) * 31u + 4u), z = lerp(-2.7f, 1.45f, hashF(h + 2u)), y = 7.4f * (1.f - ph), l = lerp(.4f, .9f, h3); if (y > .1f) p.gerade({ x, y, z }, vec3(x, y, z) + vec3(-.1f, -1.f, 0) * std::min(l, y), .022f, c * 1.4f, .8f * lerp(.7f, 1.f, w.regen) * smooth01(7.4f, 6.2f, y), float(i), Kind::Line); }
        for (int i = 0; i < int(130.f * w.regen); i++) { uint32_t h = uint32_t(i) * 733u + 90001u; float tk = t * 1.9f + hashF(h) * 5.f, ph = fr(tk); uint32_t k = uint32_t(int(std::floor(tk))); vec3 q(in.x0 - .3f + B * hashF(h + k * 17u), .02f, lerp(-2.7f, 1.45f, hashF(h + k * 23u + 1u))); float ra = lerp(.03f, .2f, ph); p.strich(q - vec3(ra, 0, 0), q + vec3(0, 0, ra * 1.6f), q + vec3(ra, 0, 0), .020f, { 0, 1, 0 }, c * 1.4f, .85f * (1.f - ph), float(i), Kind::Line); }
    }
}
