#include "core/Sprache.h"
#include "world/Gegenstand.h"
#include "world/Gegenstand_Modell.h"

Umriss kreis(vec2 m, float rx, float ry, int n, float a0, float a1) {
    Umriss u; bool voll = std::abs(a1 - a0) > 359.f; int k = voll ? n : n + 1;
    for (int i = 0; i < k; i++) { float a = glm::radians(lerp(a0, a1, float(i) / float(n))); u.push_back(m + vec2(std::cos(a) * rx, std::sin(a) * ry)); }
    return u;
}
Umriss eck(float x0, float y0, float x1, float y1, float ru) {
    if (ru <= 0.f) return { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };
    Umriss u; vec2 m[4] = { { x1 - ru, y0 + ru }, { x1 - ru, y1 - ru }, { x0 + ru, y1 - ru }, { x0 + ru, y0 + ru } };
    for (int i = 0; i < 4; i++) for (vec2 p : kreis(m[i], ru, ru, 4, -90.f + 90.f * float(i), 90.f * float(i))) u.push_back(p);
    return u;
}
static vec3 kurve(const Weg& w, float s, bool zu) {        // weiche Kurve durch alle Punkte, s in Punktnummern
    int n = int(w.size()); auto q = [&](int i) { return zu ? w[size_t(((i % n) + n) % n)] : w[size_t(std::clamp(i, 0, n - 1))]; };
    int i = int(std::floor(s)); if (!zu) i = std::clamp(i, 0, std::max(0, n - 2)); float x = s - float(i);
    vec3 a = q(i - 1), c = q(i), d = q(i + 1), e = q(i + 2);
    return 0.5f * (2.f * c + (d - a) * x + (2.f * a - 5.f * c + 4.f * d - e) * x * x + (3.f * c - a - 3.f * d + e) * x * x * x);
}
static Weg dicht(const Weg& w, bool zu, bool glatt, float schritt) {     // gleichmaessig verteilte Punkte
    Weg roh; int n = int(w.size()), st = zu ? n : n - 1, k = glatt ? 8 : 1; for (int i = 0; i < st; i++) for (int j = 0; j < k; j++) { float s = float(i) + float(j) / float(k); roh.push_back(glatt ? kurve(w, s, zu) : w[size_t(i)]); }
    roh.push_back(zu ? roh.front() : w.back());
    float len = 0; for (size_t i = 0; i + 1 < roh.size(); i++) len += glm::distance(roh[i], roh[i + 1]);
    int m = std::max(2, int(std::ceil(len / schritt))); Weg out; size_t i = 0; float bis = 0;
    for (int j = 0; j <= m; j++) { float ziel = len * float(j) / float(m); while (i + 2 < roh.size() && bis + glm::distance(roh[i], roh[i + 1]) < ziel) { bis += glm::distance(roh[i], roh[i + 1]); i++; } float d = glm::distance(roh[i], roh[i + 1]); out.push_back(glm::mix(roh[i], roh[i + 1], d > 1e-6f ? clamp01((ziel - bis) / d) : 0.f)); }
    return out;
}

void Modell::haut(const std::function<vec3(float, float)>& P0, int nu, int nv, const Pigment& p, bool laengsV, bool rund, const Ton& ton) {
    float vz = glm::determinant(mat3(T)) < 0.f ? -1.f : 1.f;
    auto P = [&](float u, float v) { return t(P0(u, v)); };
    auto N = [&](float u, float v) { const float e = 0.004f; u = rund ? u : glm::clamp(u, e, 1.f - e); v = glm::clamp(v, 2.f * e, 1.f - 2.f * e); vec3 n = glm::cross(P(u + e, v) - P(u - e, v), P(u, v + e) - P(u, v - e)) * vz; float l = glm::length(n); return l > 1e-12f ? n / l : vec3(0, 0, 1); };
    for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) {
        float u0 = float(i) / float(nu), u1 = float(i + 1) / float(nu), v0 = float(j) / float(nv), v1 = float(j + 1) / float(nv), um = (u0 + u1) * 0.5f, vm = (v0 + v1) * 0.5f;
        b.viereck(P(u0, v0), P(u1, v0), P(u1, v1), P(u0, v1), N(um, vm), ton ? ton(um, vm, p.main) : p.main);
    }
    auto Q = [&](float s, float q) { return laengsV ? P(q, s) : P(s, q); };
    auto lang = [&](float fest, bool quer) { float l = 0; vec3 a = quer ? Q(fest, 0) : Q(0, fest); for (int i = 1; i <= 12; i++) { float x = float(i) / 12.f; vec3 c = quer ? Q(fest, x) : Q(x, fest); l += glm::distance(a, c); a = c; } return l; };
    float lq = std::max({ lang(0.04f, true), lang(0.5f, true), lang(0.96f, true) }); if (lq < 1e-4f) return;
    bool querRund = rund && laengsV, strichRund = rund && !laengsV;
    float w = std::min(W, std::max(lq * (querRund ? 0.34f : 1.15f), 0.016f)); int reihen = std::max(1, int(std::ceil(lq / (w * 0.50f)))); float rand = querRund ? 0.f : std::min(0.5f, w * 0.36f / lq);
    for (int i = 0; i < reihen; i++) {
        float q = lerp(rand, 1.f - rand, (float(i) + r.f()) / float(reihen)), ls = lang(q, false); if (ls < 1e-4f) continue;
        int k = std::max(1, int(std::ceil(ls / (L * 0.62f)))); if (strichRund) k = std::max(k, 7);
        for (int j = 0; j < k; j++) {
            float s = (float(j) + r.f()) / float(k), h = std::min(L * r.range(0.42f, 0.64f) / ls, strichRund ? 0.105f : 1.f), s0 = s - h, s1 = s + h;
            if (!strichRund) { if (s0 < 0.f) { s1 = std::min(1.f, s1 - s0 * 0.8f); s0 = 0.f; } if (s1 > 1.f) { s0 = std::max(0.f, s0 - (s1 - 1.f) * 0.8f); s1 = 1.f; } }
            float sm = (s0 + s1) * 0.5f; vec3 a = Q(s0, q), c = Q(s1, q), m = Q(sm, q) * 2.f - (a + c) * 0.5f; vec3 f = p.pick(r); if (ton) f = laengsV ? ton(q, sm, f) : ton(sm, q, f);
            b.bogen(a, m, c, w * r.range(0.85f, 1.25f), laengsV ? N(q, sm) : N(sm, q), f, druck * r.range(0.90f, 1.10f), Kind::Fill);
        }
    }
}
void Modell::dreh(const Umriss& pr, const Pigment& p, bool laengs, const Ton& ton) {
    float ges = 0; for (size_t i = 0; i + 1 < pr.size(); i++) ges += glm::distance(pr[i], pr[i + 1]);
    float bis = 0;
    for (size_t i = 0; i + 1 < pr.size(); i++) {
        vec2 A = pr[i], C = pr[i + 1]; float l = glm::distance(A, C); float v0 = bis / ges, v1 = (bis + l) / ges; bis += l; Ton tt; if (ton) tt = [&ton, v0, v1](float u, float v, vec3 c) { return ton(u - std::floor(u), lerp(v0, v1, v), c); };
        haut([A, C](float u, float v) { float a = u * 2.f * PI, R = lerp(A.x, C.x, v); return vec3(std::sin(a) * R, lerp(A.y, C.y, v), std::cos(a) * R); }, 30, std::max(1, int(l / 0.25f)), p, laengs, true, tt);
    }
}
void Modell::rohr(const Weg& w0, float r0, float r1, const Pigment& p, bool zu, bool glatt, const Ton& ton) {
    float rm = std::max(r0, r1); Weg w = dicht(w0, zu, glatt, std::max(0.03f, std::min(0.12f, rm * 1.2f))); size_t n = w.size(); std::vector<vec3> N(n), B(n);
    auto tang = [&](size_t i) { vec3 d = zu ? w[(i + 1) % (n - 1)] - w[(i + n - 2) % (n - 1)] : w[std::min(i + 1, n - 1)] - w[i ? i - 1 : 0]; float l = glm::length(d); return l > 1e-7f ? d / l : vec3(0, 1, 0); };
    vec3 t0 = tang(0), a = glm::normalize(glm::cross(t0, std::abs(t0.y) > 0.9f ? vec3(0, 0, 1) : vec3(0, 1, 0)));
    for (size_t i = 0; i < n; i++) { vec3 d = tang(i); a = glm::normalize(a - d * glm::dot(a, d)); N[i] = a; B[i] = glm::cross(d, a); }
    if (zu) { N[n - 1] = N[0]; B[n - 1] = B[0]; }
    auto P = [&](float u, float v) { float x = clamp01(v) * float(n - 1); size_t i = std::min(size_t(x), n - 2); float f = x - float(i), R = lerp(r0, r1, clamp01(v)), k = u * 2.f * PI; return glm::mix(w[i], w[i + 1], f) + (glm::mix(N[i], N[i + 1], f) * std::cos(k) + glm::mix(B[i], B[i + 1], f) * std::sin(k)) * R; };
    float aw = W; W = std::min(W, rm * 0.95f); haut(P, 10, int(n) - 1, p, true, true, ton); W = aw;
    if (zu) return;
    for (int e = 0; e < 2; e++) { float R = e ? r1 : r0; if (R < 0.012f) continue; vec3 m = e ? w[n - 1] : w[0], x = e ? N[n - 1] : N[0], y = e ? B[n - 1] : B[0]; if (!e) y = -y; Ton tt; if (ton) tt = [&ton, e](float, float, vec3 c) { return ton(0.5f, float(e), c); };
        vec3 d = glm::cross(x, y); haut([=](float u, float v) { float k = u * 2.f * PI, h = v * PI * 0.5f; return m + (x * std::cos(k) + y * std::sin(k)) * (R * std::cos(h)) + d * (R * 0.35f * std::sin(h)); }, 10, 2, p, false, true, tt); }
}
void Modell::kugel(vec3 m, vec3 ra, const Pigment& p, const Ton& ton) {
    haut([m, ra](float u, float v) { float a = u * 2.f * PI, h = (v - 0.5f) * PI; return m + ra * vec3(std::sin(a) * std::cos(h), std::sin(h), std::cos(a) * std::cos(h)); }, 18, 10, p, false, true, ton);
}
void Modell::viereck(vec3 a, vec3 bb, vec3 c, vec3 d, const Pigment& p, bool laengsV, const Ton& ton) {
    float lu = glm::distance(a, bb), lv = glm::distance(a, d); haut([=](float u, float v) { return glm::mix(glm::mix(a, bb, u), glm::mix(d, c, u), v); }, std::max(1, int(lu / 0.3f)), std::max(1, int(lv / 0.3f)), p, laengsV, false, ton);
}
void Modell::quader(vec3 m, vec3 h, const Pigment& p, vec3 ka, float kb, bool lY) {
    auto e = [&](float x, float y, float z) { return m + h * vec3(x, y, z); };
    viereck(e(-1, -1, 1), e(1, -1, 1), e(1, 1, 1), e(-1, 1, 1), p, lY); viereck(e(1, -1, -1), e(-1, -1, -1), e(-1, 1, -1), e(1, 1, -1), p, lY);
    viereck(e(1, -1, 1), e(1, -1, -1), e(1, 1, -1), e(1, 1, 1), p, lY); viereck(e(-1, -1, -1), e(-1, -1, 1), e(-1, 1, 1), e(-1, 1, -1), p, lY);
    viereck(e(-1, 1, 1), e(1, 1, 1), e(1, 1, -1), e(-1, 1, -1), p); viereck(e(-1, -1, -1), e(1, -1, -1), e(1, -1, 1), e(-1, -1, 1), p);
    if (ka == vec3(0)) return;
    for (int i = 0; i < 4; i++) { float s = i & 1 ? 1.f : -1.f, q = i & 2 ? 1.f : -1.f; linie({ e(-1, s, q), e(1, s, q) }, kb, ka * (s > 0 ? 1.f : 0.8f), false, false, tn(vec3(0, s, q))); linie({ e(s, -1, q), e(s, 1, q) }, kb, ka * 0.92f, false, false, tn(vec3(s, 0, q))); linie({ e(s, q, -1), e(s, q, 1) }, kb, ka * (q > 0 ? 0.95f : 0.8f), false, false, tn(vec3(s, q, 0))); }
}
void Modell::platte(const Umriss& rd, float z0, float z1, const Pigment& p, float wi, const std::vector<Umriss>& lo, const Ton& ton) {
    float cw = std::cos(glm::radians(wi)), sw = std::sin(glm::radians(wi)); std::vector<Umriss> alle{ rd }; for (auto& l : lo) alle.push_back(l);
    for (size_t i = 0; i < alle.size(); i++) { float f = 0; auto& u = alle[i]; for (size_t k = 0; k < u.size(); k++) { vec2 a = u[k], c = u[(k + 1) % u.size()]; f += a.x * c.y - a.y * c.x; } if ((f > 0.f) != (i == 0)) std::reverse(u.begin(), u.end()); }
    auto zurueck = [&](float x, float y) { return vec2(x * cw - y * sw, x * sw + y * cw); };
    auto schnitt = [&](float y, bool dreh) { std::vector<float> x; for (auto& u : alle) for (size_t k = 0; k < u.size(); k++) { vec2 a = u[k], c = u[(k + 1) % u.size()]; if (dreh) { a = vec2(a.x * cw + a.y * sw, a.y * cw - a.x * sw); c = vec2(c.x * cw + c.y * sw, c.y * cw - c.x * sw); } if ((a.y <= y) != (c.y <= y)) x.push_back(a.x + (c.x - a.x) * (y - a.y) / (c.y - a.y)); } std::sort(x.begin(), x.end()); return x; };
    float lo0 = 1e9f, hi0 = -1e9f, lo1 = 1e9f, hi1 = -1e9f; for (vec2 a : rd) { lo0 = std::min(lo0, a.y); hi0 = std::max(hi0, a.y); float y = a.y * cw - a.x * sw; lo1 = std::min(lo1, y); hi1 = std::max(hi1, y); }
    // Koerper in Streifen
    std::vector<float> ys; for (auto& u : alle) for (vec2 a : u) ys.push_back(a.y); int st = std::max(2, int((hi0 - lo0) / 0.05f)); for (int i = 0; i <= st; i++) ys.push_back(lerp(lo0, hi0, float(i) / float(st))); std::sort(ys.begin(), ys.end());
    vec3 nv = tn(vec3(0, 0, 1));
    for (size_t i = 0; i + 1 < ys.size(); i++) {
        float y0 = ys[i], y1 = ys[i + 1]; if (y1 - y0 < 1e-5f) continue; float e = (y1 - y0) * 0.002f; auto A = schnitt(y0 + e, false), C = schnitt(y1 - e, false); if (A.size() != C.size()) C = A = schnitt((y0 + y1) * 0.5f, false);
        for (size_t k = 0; k + 1 < A.size(); k += 2) { int n = verzug ? std::max(1, int((A[k + 1] - A[k]) / 0.12f)) : (ton ? std::max(1, int((A[k + 1] - A[k]) / 0.2f)) : 1); for (int j = 0; j < n; j++) { float f0 = float(j) / float(n), f1 = float(j + 1) / float(n); float a0 = lerp(A[k], A[k + 1], f0), a1 = lerp(A[k], A[k + 1], f1), c0 = lerp(C[k], C[k + 1], f0), c1 = lerp(C[k], C[k + 1], f1); vec3 col = ton ? ton((a0 + a1) * 0.5f, (y0 + y1) * 0.5f, p.main) : p.main;
            b.viereck(t({ a0, y0, z1 }), t({ a1, y0, z1 }), t({ c1, y1, z1 }), t({ c0, y1, z1 }), nv, col); b.viereck(t({ a0, y0, z0 }), t({ a1, y0, z0 }), t({ c1, y1, z0 }), t({ c0, y1, z0 }), -nv, p.main); } }
    }
    int reihen = std::max(2, int(std::ceil((hi1 - lo1) / (W * 0.50f))));
    for (int s = 0; s < 2; s++) for (int i = 0; i < reihen; i++) {
        float y = lerp(lo1, hi1, (float(i) + r.f()) / float(reihen)); auto X = schnitt(y, true);
        for (size_t k = 0; k + 1 < X.size(); k += 2) {
            float x0 = X[k] + W * 0.12f, x1 = X[k + 1] - W * 0.12f, l = x1 - x0; if (l < 0.012f) continue; int n = std::max(1, int(std::ceil(l / (L * 0.62f))));
            for (int j = 0; j < n; j++) {
                float m = x0 + l * (float(j) + r.f()) / float(n), h = L * r.range(0.42f, 0.64f), a = m - h, c = m + h; if (a < x0) { c = std::min(x1, c + (x0 - a) * 0.8f); a = x0; } if (c > x1) { a = std::max(x0, a - (c - x1) * 0.8f); c = x1; }
                m = (a + c) * 0.5f; vec2 q = zurueck(m, y); vec3 f = p.pick(r); if (ton && !s) f = ton(q.x, q.y, f); float z = s ? z0 : z1; vec3 pa = t(vec3(zurueck(a, y), z)), pc = t(vec3(zurueck(c, y), z)), pm = t(vec3(q, z)) * 2.f - (pa + pc) * 0.5f;
                b.bogen(pa, pm, pc, std::min(W, l * 1.2f) * r.range(0.85f, 1.25f), s ? -nv : nv, f, druck * r.range(0.9f, 1.1f), Kind::Fill);
            }
        }
    }
    for (auto& u : alle) for (size_t k = 0; k < u.size(); k++) { vec2 a = u[k], c = u[(k + 1) % u.size()]; if (glm::distance(a, c) < 1e-4f) continue; size_t von = g.strokes.size(); haut([=](float x, float v) { return vec3(glm::mix(a, c, x), lerp(z0, z1, v)); }, 1, 1, p); for (size_t i = von; i < g.strokes.size(); i++) g.strokes[i].flags = SCHMALSEITE; }
}
void Modell::linie(const Weg& w0, float dick, vec3 col, bool zu, bool glatt, vec3 n, float press, Kind k, float glow) {
    if (!glatt) { size_t m = w0.size(); for (size_t i = 0; i + (zu ? 0 : 1) < m; i++) linie({ w0[i], w0[(i + 1) % m] }, dick, col, false, true, n, press, k, glow); return; }
    float len = 0; for (size_t i = 0; i + 1 < w0.size(); i++) len += glm::distance(w0[i], w0[i + 1]); Weg w = dicht(w0, zu, w0.size() > 2, w0.size() > 2 ? glm::clamp(len / 18.f, 0.045f, 0.16f) : 0.16f); size_t m = w.size() - 1; vec3 nn = tn(n);
    for (size_t i = 0; i < m; i += 2) {      // je zwei Schritte ein Strich, mit Ueberlappung
        size_t e = std::min(i + 2, m); vec3 a = t(w[i]), c = t(w[e]), mi = e - i == 2 ? t(w[i + 1]) : (a + c) * 0.5f, d = (c - a) * 0.14f; vec3 b0 = mi * 2.f - (a + c) * 0.5f;
        float z = dick * 0.05f; b.bogen(a - d + r.v3(z), b0, c + d + r.v3(z), dick * r.range(0.88f, 1.14f), nn, col * r.range(0.94f, 1.06f), press * r.range(0.94f, 1.1f), k, glow);
    }
}
void Modell::linie2(const Umriss& w, float z, float dick, vec3 col, bool zu, bool glatt) { linie(raum(w, z), dick, col, zu, glatt); }
void Modell::punkt(vec3 m, float R, vec3 col, vec3 n, Kind k, float glow) {
    n = glm::normalize(n); vec3 u = glm::normalize(glm::cross(std::abs(n.y) > 0.8f ? vec3(0, 0, 1) : vec3(0, 1, 0), n)), v = glm::cross(n, u); int z = std::max(3, int(R / 0.022f)); z = std::min(z, 7);
    for (int i = 0; i < z; i++) { float y = (float(i) + 0.5f) / float(z) * 2.f - 1.f, h = std::sqrt(1.f - y * y * 0.85f) * R * 1.12f; vec3 q = m + v * (y * R * 0.85f); b.strich(t(q - u * h), t(q + u * h), R * 2.6f / float(z), tn(n), col * r.range(0.94f, 1.06f), 1.1f, k, 0.02f, glow); }
}
void Modell::text(const std::string& de, vec3 mi, float size, vec3 col, float dicke, vec3 re, vec3 ob) {
    const std::string s = trFest(de);
    vec3 n = glm::normalize(glm::cross(re, ob)); vec3 p = mi - re * (schrift::breite(s, size) * 0.5f) - ob * (size * 0.5f) + n * 0.022f; float k = glm::length(vec3(T[0])); size_t von = g.strokes.size();
    schrift::wand(s, p, re, ob, size, col, (dicke > 0.f ? dicke : std::max(0.016f, size * 0.15f)) * k, 1.15f, Kind::Text, 0, g.strokes);
    for (size_t i = von; i < g.strokes.size(); i++) { Stroke& q = g.strokes[i]; q.a = t(q.a); q.b = t(q.b); q.c = t(q.c); q.n = tn(n); }      // Schrift macht jede Woelbung mit
}
void Modell::dampf(vec3 p, float h, float st) {
    for (int i = 0; i < 3; i++) { Weg w; float x = (float(i) - 1.f) * 0.24f, ph = r.f() * 6.f; for (int k = 0; k < 6; k++) { float q = float(k) / 5.f; w.push_back(p + vec3(x + std::sin(ph + q * 5.f) * 0.075f, h * q * (i == 1 ? 1.f : 0.75f), 0.f)); } linie(w, 0.085f, hex(0xCCC8D8), false, true, vec3(0, 0, 1), st, Kind::Sky); }
}
