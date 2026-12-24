#include "world/Topf.h"

void Topf::neu() { hoch = .72f; loch = 0; farbe.clear(); for (int i = 0; i < RI; i++) for (int a = 0; a < WI; a++) { const float y = float(i) / float(RI - 1); r[i][a] = .40f * std::sqrt(std::max(.10f, 1.f - std::pow(std::abs(y * 2.f - .85f) / 1.2f, 2.f))) * (1.f + .05f * std::sin(float(a) * .8f + y * 4.f)); } }
float Topf::volumen() const { float v = 0; for (auto& q : r) for (float f : q) v += f * f; return v * hoch; }
float Topf::radius(float y) const { const float k = clamp01(y) * float(RI - 1); const int i = std::min(RI - 2, int(k)); float s = 0; for (int a = 0; a < WI; a++) s += lerp(r[i][a], r[i + 1][a], k - float(i)); return s / float(WI); }
float Topf::breit() const { float m = 0; for (int i = 0; i < RI; i++) m = std::max(m, radius(float(i) / float(RI - 1))); return m * 2.f; }
void Topf::druck(float y, float ziel, float winkel, float kraft) {
    const float vor = volumen(); ziel = std::clamp(ziel, .10f, .95f);
    for (int i = 0; i < RI; i++) { const float d = (float(i) / float(RI - 1) - y) / .11f, w = std::exp(-d * d) * kraft; if (w < .002f) continue; for (int a = 0; a < WI; a++) { float k = w; if (winkel >= 0) { float q = std::abs(float(a) / float(WI) * 2 * PI - winkel); q = std::min(q, 2 * PI - q) / .34f; k *= std::exp(-q * q); } r[i][a] += (ziel - r[i][a]) * clamp01(k); } }
    hoch = std::clamp(hoch * vor / std::max(.001f, volumen()), .16f, 1.30f);
}
void Topf::bohre(float dt) { loch = std::min(.90f, loch + dt * .42f); }
void Topf::glatt(float k) {
    float n[RI][WI]; for (int i = 0; i < RI; i++) for (int a = 0; a < WI; a++) { const float u = r[std::max(0, i - 1)][a], o = r[std::min(RI - 1, i + 1)][a], l = r[i][(a + WI - 1) % WI], q = r[i][(a + 1) % WI]; n[i][a] = lerp(r[i][a], (u + o + l + q) * .25f, clamp01(k)); } std::memcpy(r, n, sizeof r);
}
float Topf::krumm() const { float s = 0; for (int i = 0; i < RI; i++) for (int a = 0; a < WI; a++) s += std::abs(r[i][a] - r[i][(a + 1) % WI]) + .5f * std::abs(r[i][a] * 2.f - r[std::max(0, i - 1)][a] - r[std::min(RI - 1, i + 1)][a]); return s / float(RI * WI); }
vec3 Topf::punkt(float y, float w) const {
    const float k = clamp01(y) * float(RI - 1), q = w / (2 * PI) * float(WI); const int i = std::min(RI - 2, int(k)), a = (int(std::floor(q)) % WI + WI) % WI, a2 = (a + 1) % WI; const float t = q - std::floor(q), f = k - float(i);
    const float R = lerp(lerp(r[i][a], r[i][a2], t), lerp(r[i + 1][a], r[i + 1][a2], t), f); return { std::cos(w) * R, clamp01(y) * hoch, std::sin(w) * R };
}
void Topf::geo(Geo& aus) const { Malgeo m = roh(); for (auto& q : farbe) tupfe(m, q); aus.append(m.g); }
Malgeo Topf::roh() const {
    Malgeo aus; Geo& g = aus.g; std::vector<TeilMarke> marken{ { "Außen" } };
    const int H = 38, W = 54; Rng q(uint32_t(id) * 31u + 9u); const Pigment ton(0xCE8052, 0xB06646, .35f, .10f), innen(0x8A5240, 0x744238, .35f, .10f);
    auto dreieck = [&](vec3 a, vec3 b, vec3 c, vec3 n, vec3 f) { for (vec3 p : { a, b, c }) { SolidVertex s; s.p = p - n * .012f; s.n = n; s.rgba = packRgba(f, 1.f); g.solids.push_back(s); } };
    auto norm = [&](float y, float w) { const vec3 u = punkt(std::min(1.f, y + .03f), w) - punkt(std::max(0.f, y - .03f), w), v = punkt(y, w + .06f) - punkt(y, w - .06f); vec3 n = glm::cross(u, v); const float l = glm::length(n); n = l > 1e-7f ? n / l : vec3(0, 1, 0); const vec3 p = punkt(y, w); return n.x * p.x + n.z * p.z < 0 ? -n : n; };
    for (int i = 0; i < H; i++) for (int a = 0; a < W; a++) {
        const float y0 = float(i) / float(H), y1 = float(i + 1) / float(H), w0 = float(a) / float(W) * 2 * PI, w1 = float(a + 1) / float(W) * 2 * PI, ym = (y0 + y1) * .5f, wm = (w0 + w1) * .5f; const vec3 n = norm(ym, wm), f = ton.pick(q) * (.90f + .10f * std::sin(ym * 60.f));
        const vec3 A = punkt(y0, w0), B = punkt(y0, w1), C = punkt(y1, w1), D = punkt(y1, w0); dreieck(A, B, C, n, f * .8f); dreieck(A, C, D, n, f * .8f);
        const float l = .75f; g.strokes.push_back(makeStroke(punkt(ym, wm - (w1 - w0) * l), punkt(ym, wm), punkt(ym, wm + (w1 - w0) * l), hoch / float(H) * 1.75f, n, f, 1.05f, q.f() * 90.f, Kind::Fill));
    }
    marken.push_back({ "Rand", false, g.strokes.size(), g.solids.size() });
    // Rand und Hoehlung. Ohne Loch ist oben einfach ein Deckel
    const bool auf = loch > .03f; const vec3 hoehe(0, hoch, 0); const float tief = loch * hoch * .92f;
    for (int a = 0; a < W; a++) {
        marken.push_back({ "Rand", false, g.strokes.size(), g.solids.size() }); const float w0 = float(a) / float(W) * 2 * PI, w1 = float(a + 1) / float(W) * 2 * PI; const vec3 A = punkt(1, w0), B = punkt(1, w1), m = (A + B) * .5f, k(.80f, 1, .80f), O(0, 1, 0);
        const int ringe = auf ? 1 : 6; for (int j = 0; j < ringe; j++) { const float s0 = auf ? 1.f : 1.f - float(j) / 6.f, s1 = auf ? .80f : 1.f - float(j + 1) / 6.f; const vec3 q0(s0, 1, s0), q1(s1, 1, s1); const vec3 f = ton.pick(q) * 1.08f; dreieck(A * q0, B * q0, B * q1, O, f * .85f); dreieck(A * q0, B * q1, A * q1, O, f * .85f); const vec3 c((s0 + s1) * .5f, 1, (s0 + s1) * .5f); g.strokes.push_back(makeStroke(A * c, m * c + O * .003f, B * c, std::max(.02f, glm::length(vec2(A.x, A.z)) * (s0 - s1)) * 1.25f, O, f, 1.f, q.f() * 90.f, Kind::Fill)); }
        if (!auf) continue; marken.push_back({ "Innen", false, g.strokes.size(), g.solids.size() }); const vec3 n = -glm::normalize(vec3(m.x, 0, m.z));
        for (int j = 0; j < 7; j++) { const float t0 = float(j) / 7.f, t1 = float(j + 1) / 7.f; auto in = [&](vec3 p, float t) { const float y = hoch - tief * t; const float R = radius(y / hoch) / std::max(.01f, radius(1)); const float z = .80f * std::min(1.15f, R) * (1.f - .35f * t * t); return vec3(p.x * z, y, p.z * z); }; const vec3 f = innen.pick(q) * (1.f - .45f * t0); dreieck(in(A, t0), in(B, t0), in(B, t1), n, f * .85f); dreieck(in(A, t0), in(B, t1), in(A, t1), n, f * .85f); g.strokes.push_back(makeStroke(in(A, (t0 + t1) * .5f), in(m, (t0 + t1) * .5f), in(B, (t0 + t1) * .5f), tief / 7.f * 1.25f, n, f, 1.f, q.f() * 90.f, Kind::Fill)); if (j == 6) { dreieck(in(A, 1), in(B, 1), vec3(0, hoch - tief, 0), O, f * .7f); g.strokes.push_back(makeStroke(in(m, 1), in(m, 1) * vec3(.5f, 1, .5f), vec3(0, hoch - tief, 0), .06f, O, f * .8f, 1.f, q.f() * 90.f, Kind::Fill)); } }
    }
    (void)hoehe; aus.fertig(marken); return aus;
}
