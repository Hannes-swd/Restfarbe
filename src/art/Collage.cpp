#include "art/Collage.h"

FotoBild ausschneiden(const FotoBild& b, const std::vector<vec2>& rand) {
    if (b.leer() || rand.size() < 3) return {};
    std::vector<vec2> p; vec2 lo(1e9f), hi(-1e9f); for (vec2 q : rand) { q = glm::clamp(q, vec2(0), vec2(1)) * vec2(float(b.w), float(b.h)); p.push_back(q); lo = glm::min(lo, q); hi = glm::max(hi, q); }
    const int x0 = std::max(0, int(lo.x)), y0 = std::max(0, int(lo.y)), x1 = std::min(b.w, int(hi.x) + 1), y1 = std::min(b.h, int(hi.y) + 1); FotoBild r; r.w = x1 - x0; r.h = y1 - y0; if (r.w < 12 || r.h < 12) return {};
    r.px.assign(size_t(r.w) * size_t(r.h) * 4, 0); std::vector<uint8_t> in(size_t(r.w) * size_t(r.h), 0); size_t voll = 0;
    for (int y = 0; y < r.h; y++) {
        const float yy = float(y + y0) + .5f; std::vector<float> k; for (size_t i = 0; i < p.size(); i++) { const vec2 a = p[i], c = p[(i + 1) % p.size()]; if ((a.y <= yy) != (c.y <= yy)) k.push_back(a.x + (yy - a.y) / (c.y - a.y) * (c.x - a.x)); }
        std::sort(k.begin(), k.end()); for (size_t i = 0; i + 1 < k.size(); i += 2) for (int x = std::max(0, int(k[i] - float(x0) + .5f)); x < std::min(r.w, int(k[i + 1] - float(x0) + .5f)); x++) { in[size_t(y) * size_t(r.w) + size_t(x)] = 1; voll++; }
    }
    if (voll < 160) return {};
    auto da = [&](int x, int y) { return x >= 0 && y >= 0 && x < r.w && y < r.h && in[size_t(y) * size_t(r.w) + size_t(x)]; }; const int d = std::max(2, std::max(r.w, r.h) / 220);
    for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) if (da(x, y)) {      // am Schnitt sieht man das weisse Papier
        const size_t i = (size_t(y) * size_t(r.w) + size_t(x)) * 4, q = (size_t(y + y0) * size_t(b.w) + size_t(x + x0)) * 4; const bool kante = !da(x - d, y) || !da(x + d, y) || !da(x, y - d) || !da(x, y + d);
        for (size_t c = 0; c < 3; c++) r.px[i + c] = kante ? uint8_t((int(b.px[q + c]) + 3 * 238) / 4) : b.px[q + c]; r.px[i + 3] = 255;
    }
    return r;
}

const char* materialName(int i) { static const char* N[MATERIALIEN] = { "Zeitung", "Karierter Stoff", "Goldfolie", "Wellpappe", "Blumentapete", "Schwarzer Karton" }; return N[std::clamp(i, 0, MATERIALIEN - 1)]; }
const FotoBild& material(int nr) {
    static FotoBild M[MATERIALIEN]; nr = std::clamp(nr, 0, MATERIALIEN - 1); FotoBild& b = M[nr]; if (!b.leer()) return b;
    b.w = 560; b.h = 420; b.px.assign(size_t(b.w) * size_t(b.h) * 4, 255);
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
        const float fx = float(x), fy = float(y), n = noise2(fx / 2.2f, fy / 2.2f, 70u + uint32_t(nr)) - .5f, w = noise2(fx / 60, fy / 60, 80u + uint32_t(nr)) - .5f; vec3 c;
        if (nr == 0) {        // Spalten, Ueberschrift, unleserliche Woerter
            c = vec3(.84f, .80f, .69f) + w * .10f; const int sp = x / 140, lx = x % 140; const bool kopf = y < 74; const int zeile = kopf ? (y - 14) / 30 : (y - 84) / 11, ly = kopf ? (y - 14) % 30 : (y - 84) % 11;
            const float wort = hashF(uint32_t(kopf ? x / 26 : lx / 9 + sp * 97) * 31u + uint32_t(zeile) * 577u + (kopf ? 9u : 0u)); if ((kopf ? y > 14 && ly < 21 && x > 16 && x < 520 : y > 84 && lx > 10 && lx < 130 && ly < 6) && wort > .2f && hashF(uint32_t(x / (kopf ? 7 : 2)) * 13u + uint32_t(y / (kopf ? 9 : 2)) * 71u) > .28f) c *= .22f;
            if (sp == 2 && y > 150 && y < 290 && lx > 10 && lx < 130) { const float s = noise2(fx / 19, fy / 19, 5); c = vec3(s > .5f ? .30f : .62f) * vec3(1, .97f, .88f); }
        } else if (nr == 1) { const bool a = (x / 28) % 2, d = (y / 28) % 2; c = a && d ? vec3(.62f, .13f, .13f) : a || d ? vec3(.80f, .42f, .37f) : vec3(.93f, .88f, .79f); c *= .92f + .12f * float((x + y) % 4 < 2); if (x % 140 < 3) c = vec3(.95f, .78f, .25f); }
        else if (nr == 2) { const float k = noise2(fx / 26, fy / 20, 91), g = std::abs(k - .5f) * 2; c = glm::mix(vec3(.50f, .30f, .07f), vec3(1, .86f, .42f), clamp01(g * 1.7f + w)); if (g < .05f) c = vec3(1, .97f, .80f); }
        else if (nr == 3) c = vec3(.64f, .46f, .28f) * (.78f + .30f * (.5f + .5f * std::sin(fx * 2 * PI / 13))) + w * .08f;
        else if (nr == 4) { c = vec3(.40f, .33f, .52f) + w * .06f; const int gx = x / 70, gy = y / 70; const vec2 q = vec2(float(x % 70) - 35 + (gy % 2 ? 8.f : -8.f), float(y % 70) - 35); const float r = glm::length(q), a = std::atan2(q.y, q.x); if (r < 17 + 6 * std::cos(a * 5)) c = (gx + gy) % 2 ? vec3(.93f, .72f, .38f) : vec3(.90f, .55f, .60f); if (r < 6) c = vec3(.98f, .92f, .75f); if (std::abs(q.x + std::sin(fy / 11) * 4) < 2 && r > 23) c = vec3(.42f, .55f, .36f); }
        else c = vec3(.085f, .08f, .10f) + w * .03f;
        c += n * (nr == 2 ? .10f : .06f); const size_t i = (size_t(y) * size_t(b.w) + size_t(x)) * 4; for (int k = 0; k < 3; k++) b.px[i + size_t(k)] = uint8_t(clamp01(c[k]) * 255);
    }
    return b;
}
void schnipselFilter(Schnipsel& s, int f) { if (s.roh.leer()) s.roh = s.b; s.filter = f; s.b = f ? filtern(s.roh, Filter(f)) : s.roh; if (s.b.px.size() == s.roh.px.size()) for (size_t i = 3; i < s.b.px.size(); i += 4) s.b.px[i] = s.roh.px[i]; }

static vec2 zuBild(const Schnipsel& s, vec2 p) { const float c = std::cos(s.dreh), n = std::sin(s.dreh); vec2 d = (p - s.m) / s.gross; d = { d.x * c + d.y * n, -d.x * n + d.y * c }; if (s.spiegel) d.x = -d.x; return d + vec2(float(s.b.w), float(s.b.h)) * .5f; }
void ecken(const Schnipsel& s, vec2 e[4]) { const float c = std::cos(s.dreh), n = std::sin(s.dreh); const vec2 h = vec2(float(s.b.w), float(s.b.h)) * .5f * s.gross; for (int i = 0; i < 4; i++) { const vec2 d(i == 0 || i == 3 ? -h.x : h.x, i < 2 ? -h.y : h.y); e[i] = s.m + vec2(d.x * c - d.y * n, d.x * n + d.y * c); } }
bool trifft(const Schnipsel& s, vec2 p) { const vec2 q = zuBild(s, p); const int x = int(std::floor(q.x)), y = int(std::floor(q.y)); return x >= 0 && y >= 0 && x < s.b.w && y < s.b.h && s.b.px[(size_t(y) * size_t(s.b.w) + size_t(x)) * 4 + 3] > 100; }

void legeAuf(FotoBild& t, const Schnipsel& s, bool schatten) {
    if (s.b.leer() || t.leer()) return; vec2 e[4], lo(1e9f), hi(-1e9f); ecken(s, e); for (vec2 q : e) { lo = glm::min(lo, q); hi = glm::max(hi, q); }
    const int x0 = std::clamp(int(lo.x) - 2, 0, t.w), y0 = std::clamp(int(lo.y) - 2, 0, t.h), x1 = std::clamp(int(hi.x) + 9, 0, t.w), y1 = std::clamp(int(hi.y) + 9, 0, t.h);
    const int stufen = s.gross < .8f ? 2 : 1;      // kleiner gemacht: mehrere Proben, sonst flimmert es
    auto probe = [&](vec2 p, vec3& c) { const vec2 q = zuBild(s, p) - .5f; const int x = int(std::floor(q.x)), y = int(std::floor(q.y)); const vec2 f = q - vec2(float(x), float(y)); float a = 0; c = vec3(0); for (int k = 0; k < 4; k++) { const int xx = x + k % 2, yy = y + k / 2; if (xx < 0 || yy < 0 || xx >= s.b.w || yy >= s.b.h) continue; const uint8_t* z = &s.b.px[(size_t(yy) * size_t(s.b.w) + size_t(xx)) * 4]; const float g = (k % 2 ? f.x : 1 - f.x) * (k / 2 ? f.y : 1 - f.y) * float(z[3]) / 255.f; a += g; c += vec3(z[0], z[1], z[2]) * (g / 255.f); } return a; };
    auto drauf = [&](uint8_t* z, vec3 c, float a) { const float b = float(z[3]) / 255.f, g = a + b * (1 - a); if (g <= 0) return; for (int k = 0; k < 3; k++) z[k] = uint8_t(clamp01((c[k] * a + float(z[k]) / 255.f * b * (1 - a)) / g) * 255 + .5f); z[3] = uint8_t(clamp01(g) * 255 + .5f); };
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        uint8_t* z = &t.px[(size_t(y) * size_t(t.w) + size_t(x)) * 4]; vec3 c(0), q; float a = 0; for (int j = 0; j < stufen; j++) for (int i = 0; i < stufen; i++) { a += probe({ float(x) + (float(i) + .5f) / float(stufen), float(y) + (float(j) + .5f) / float(stufen) }, q); c += q; } const float n = float(stufen * stufen); a /= n; c /= n;
        if (schatten && a < .99f) { const float h = std::max(probe({ float(x) - 3.f, float(y) - 3.5f }, q), .5f * probe({ float(x) - 5.5f, float(y) - 6.5f }, q)); if (h > .02f) drauf(z, vec3(.04f, .03f, .05f), h * .42f); }
        if (a > .01f) drauf(z, c / a, clamp01(a));
    }
}
