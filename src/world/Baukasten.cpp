#include "world/Baukasten.h"

float Loch::oben(float x) const {
    float h = halb(), d = (x - mitte()) / std::max(h, 1e-4f); d = glm::clamp(d, -1.f, 1.f);
    if (bogen == 1) return y1 - h + h * std::sqrt(std::max(0.f, 1.f - d * d));
    if (bogen == 2) return y1 - (x1 - x0) * 0.14f * d * d;
    return y1;
}
bool Loch::spanne(float y, float& a, float& b) const {
    if (y < y0 || y > y1) return false;
    float h = halb(), k = h;
    if (bogen == 1 && y > y1 - h) { float t = y - (y1 - h); k = std::sqrt(std::max(0.f, h * h - t * t)); }
    else if (bogen == 2) { float st = (x1 - x0) * 0.14f; if (y > y1 - st) k = h * std::sqrt(clamp01((y1 - y) / st)); }
    a = mitte() - k; b = mitte() + k;
    return k > 0.01f;
}
bool Loch::drin(float x, float y, float rand) const {
    float a, b; return spanne(glm::clamp(y, y0, y1), a, b) && y > y0 - rand && y < y1 + rand && x > a - rand && x < b + rand;
}

void Bau::strich(vec3 a, vec3 c, float w, vec3 n, vec3 col, float press, Kind k, float krumm, float glow) {
    vec3 d = c - a, m = (a + c) * 0.5f;
    if (krumm > 0.f) m += glm::cross(n, d) * r.sym(krumm);
    g->strokes.push_back(makeStroke(a, m, c, w, n, col, press, r.f() * 100.f, k, zone, 0, glow));
}
void Bau::bogen(vec3 a, vec3 b, vec3 c, float w, vec3 n, vec3 col, float press, Kind k, float glow) {
    g->strokes.push_back(makeStroke(a, b, c, w, n, col, press, r.f() * 100.f, k, zone, 0, glow));
}

// Ein Umriss ist nie ganz gerade, schiesst ein wenig ueber die Ecke und wird manchmal nachgezogen
void Bau::linie(vec3 a, vec3 c, float w, vec3 col, float press, vec3 n) {
    vec3 d = c - a; float len = glm::length(d); if (len < 1e-3f) return;
    int teile = std::max(1, int(std::ceil(len / 2.4f)));
    vec3 e = d / len; float st = len / float(teile);
    for (int i = 0; i < teile; i++) {
        float ue = std::min(0.10f + 0.10f * st, 0.32f);
        vec3 p = a + e * (st * float(i) - ue * r.range(0.5f, 0.9f)), q = a + e * (st * float(i + 1) + ue * r.range(0.7f, 1.2f));
        float z = std::min(0.012f, len * 0.01f);
        strich(p + r.v3(z), q + r.v3(z), w * r.range(0.82f, 1.18f), n, col * r.range(0.9f, 1.08f), press * r.range(0.88f, 1.08f), Kind::Line, 0.006f);
        if (r.chance(0.22f)) strich(p + r.v3(w * 0.9f), q + r.v3(w * 0.9f) - e * (st * r.range(0.f, 0.4f)), w * 0.6f, n, col * 0.9f, press * 0.62f, Kind::Line, 0.01f);
    }
}
void Bau::zug(const std::vector<vec3>& p, float w, vec3 col, float press, vec3 n, bool zu) {
    for (size_t i = 0; i + 1 < p.size(); i++) linie(p[i], p[i + 1], w, col, press, n);
    if (zu && p.size() > 2) linie(p.back(), p.front(), w, col, press, n);
}
void Bau::ring(vec3 m, vec3 u, vec3 v, float radius, float w, vec3 col, float press, float a0, float a1, int teile, Kind k, float glow) {
    float bg = glm::radians(a1 - a0);
    if (teile <= 0) teile = std::max(3, int(std::abs(bg) * 1.3f));
    float st = bg / float(teile); vec3 n = glm::normalize(glm::cross(u, v));
    for (int i = 0; i < teile; i++) {
        float s0 = glm::radians(a0) + st * (float(i) - 0.16f), s1 = glm::radians(a0) + st * (float(i) + 1.2f), sm = (s0 + s1) * 0.5f;
        float rr = radius * r.range(0.985f, 1.015f), k2 = 1.f / std::cos((s1 - s0) * 0.5f);
        auto q = [&](float a, float ra) { return m + u * (std::cos(a) * ra) + v * (std::sin(a) * ra); };
        bogen(q(s0, rr), q(sm, rr * k2), q(s1, rr), w * r.range(0.85f, 1.15f), n, col * r.range(0.9f, 1.08f), press, k, glow);
    }
}
void Bau::kabel(vec3 a, vec3 b, float durchhang, float w, vec3 col, float press) {
    float len = glm::length(b - a); int teile = std::max(2, int(len / 2.6f));
    auto q = [&](float t) { return glm::mix(a, b, t) - vec3(0, 4.f * durchhang * t * (1.f - t), 0); };
    for (int i = 0; i < teile; i++) {
        float t0 = std::max(0.f, (float(i) - 0.14f) / float(teile)), t1 = std::min(1.f, (float(i) + 1.16f) / float(teile)), tm = (t0 + t1) * 0.5f;
        vec3 p0 = q(t0), p1 = q(t1); bogen(p0, q(tm) * 2.f - (p0 + p1) * 0.5f, p1, w * r.range(0.8f, 1.2f), vec3(0, 0, 1), col, press * r.range(0.85f, 1.1f));
    }
}

void Bau::dreieck(vec3 a, vec3 b, vec3 c, vec3 n, vec3 col, float deck) {
    for (vec3 p : { a, b, c }) { SolidVertex s; s.p = p; s.n = n; s.rgba = packRgba(col, deck); s.zone = uint8_t(zone); g->solids.push_back(s); }
}
void Bau::viereck(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, float deck) { dreieck(a, b, c, n, col, deck); dreieck(a, c, d, n, col, deck); }
void Bau::platte(const Flaeche& f, float x0, float y0, float x1, float y1, vec3 col, float deck) {
    // grosse Platten teilen: das Licht wird nur an den Ecken gerechnet
    int nx = std::max(1, int(std::ceil(std::abs(x1 - x0) / 1.6f))), ny = std::max(1, int(std::ceil(std::abs(y1 - y0) / 1.6f)));
    for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) {
        float a = lerp(x0, x1, float(i) / float(nx)), b = lerp(x0, x1, float(i + 1) / float(nx)), c = lerp(y0, y1, float(j) / float(ny)), d = lerp(y0, y1, float(j + 1) / float(ny));
        viereck(f.p(a, c), f.p(b, c), f.p(b, d), f.p(a, d), f.n, col, deck);
    }
}
void Bau::koerper(const Flaeche& f, float x0, float y0, float x1, float y1, const Loecher& l, vec3 col) {
    std::vector<float> xs{ x0, x1 };
    for (float x = x0 + 1.5f; x < x1 - 0.2f; x += 1.5f) xs.push_back(x);
    for (const Loch& h : l) { int n = h.bogen ? 16 : 1; for (int i = 0; i <= n; i++) xs.push_back(glm::clamp(lerp(h.x0, h.x1, float(i) / float(n)), x0, x1)); }
    std::sort(xs.begin(), xs.end());
    for (size_t i = 0; i + 1 < xs.size(); i++) {
        float a = xs[i], b = xs[i + 1]; if (b - a < 1e-4f) continue;
        float m = (a + b) * 0.5f;
        std::vector<const Loch*> hier; for (const Loch& h : l) if (m > h.x0 && m < h.x1) hier.push_back(&h);
        std::sort(hier.begin(), hier.end(), [](const Loch* p, const Loch* q) { return p->y0 < q->y0; });
        float ya = y0, yb = y0;
        auto stueck = [&](float ta, float tb) {
            if (ta - ya < 1e-3f && tb - yb < 1e-3f) return;
            int n = std::max(1, int(std::ceil(std::max(ta - ya, tb - yb) / 1.6f)));
            for (int k = 0; k < n; k++) { float s = float(k) / float(n), t = float(k + 1) / float(n); viereck(f.p(a, lerp(ya, ta, s)), f.p(b, lerp(yb, tb, s)), f.p(b, lerp(yb, tb, t)), f.p(a, lerp(ya, ta, t)), f.n, col); }
        };
        for (const Loch* h : hier) { stueck(std::max(h->y0, y0), std::max(h->y0, y0)); ya = h->oben(a); yb = h->oben(b); }
        stueck(y1, y1);
    }
}

void Bau::ziegel(const Flaeche& f, float x0, float y0, float x1, float y1, const Loecher& l, const Pigment& p, const ZiegelStil& s) {
    uint32_t sd = r.next() & 1023u;
    int reihen = int(std::ceil((y1 - y0) / s.hoch));
    const vec3 bleich(0.80f, 0.72f, 0.70f), kohle(0.26f, 0.20f, 0.29f);
    for (int j = 0; j < reihen; j++) {
        float y = y0 + (float(j) + 0.5f) * s.hoch; if (y > y1) break;
        float ver = (j & 1) ? 0.5f : 0.f; ver += r.sym(0.05f);
        int k0 = int(std::floor(x0 / s.lang)) - 1, k1 = int(std::ceil(x1 / s.lang)) + 1;
        for (int k = k0; k <= k1; k++) {
            float a = (float(k) + ver) * s.lang, b = a + s.lang; if (b < x0 || a > x1) continue;
            a = std::max(a, x0); b = std::min(b, x1);
            bool weg = false;
            for (const Loch& h : l) { float ha, hb; if (!h.spanne(y, ha, hb)) continue; if (a >= ha && b <= hb) { weg = true; break; } if (a < ha && b > ha) b = std::min(b, ha); else if (b > hb && a < hb) a = std::max(a, hb); }
            if (weg || b - a < 0.07f) continue;
            float mx = (a + b) * 0.5f;
            float gross = noise2(mx * 0.42f, y * 0.55f, sd), klein = noise2(mx * 1.5f, y * 1.9f, sd + 7u);
            float loch = noise2(mx * 0.8f, y * 1.2f, sd + 31u) * 0.65f + klein * 0.35f;
            if (loch < s.luecken * 0.62f || r.chance(s.fehlt)) { if (!r.chance(0.10f)) continue; }
            vec3 c = p.pick(r) * lerp(0.74f, 1.20f, gross);
            if (klein > 0.72f && r.chance(0.5f)) c = misch(c, p.second, 0.6f);
            if (r.chance(s.blass * (0.4f + 2.2f * std::max(0.f, gross - 0.45f)))) c = misch(c, bleich, r.range(0.25f, 0.6f));
            else if (r.chance(0.07f)) c = misch(c, kohle, r.range(0.4f, 0.8f));
            c *= 1.f - s.russ * smooth01(1.5f, 0.f, y - y0) * r.range(0.6f, 1.f);
            if (s.ton) c = s.ton(mx, y, c);
            float nei = r.sym(0.012f), z = r.chance(0.05f) ? 0.035f : 0.f, dl = 0.022f;   // ein paar Steine stehen vor
            float druck = s.press * r.range(0.78f, 1.10f) * lerp(0.84f, 1.06f, loch);
            strich(f.p(a - dl + 0.012f, y + nei, z), f.p(b + dl, y - nei, z), s.dick * r.range(0.88f, 1.12f), f.n, c, druck, Kind::Fill, 0.018f);
        }
    }
}
void Bau::schraffur(const Flaeche& f, float x0, float y0, float x1, float y1, const Pigment& p, const Hatch& h, const Loecher& l) {
    float fl = (x1 - x0) * (y1 - y0); if (fl <= 0.f) return;
    float n = fl * h.dichte; int anz = int(n) + (r.chance(n - std::floor(n)) ? 1 : 0); if (!anz) return;
    // Raster mit Streuung, damit keine Nester und keine Loecher entstehen
    float sx = std::sqrt((x1 - x0) / (y1 - y0) * float(anz)); int nx = std::max(1, int(sx + 0.5f)), ny = std::max(1, (anz + nx - 1) / nx);
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
        float x = x0 + (x1 - x0) * (float(i) + r.range(0.05f, 0.95f)) / float(nx), y = y0 + (y1 - y0) * (float(j) + r.range(0.05f, 0.95f)) / float(ny);
        float w = glm::radians(h.winkel + r.sym(h.streu)), hl = h.lang * r.range(0.35f, 0.65f); vec2 d(std::cos(w), std::sin(w));
        float a = hl, b = hl;                        // beide Enden bleiben in der Flaeche
        auto kappe = [&](float q, float dq, float lo, float hi, float& aa, float& bb) {
            if (std::abs(dq) < 1e-4f) return;
            float t0 = (lo - q) / dq, t1 = (hi - q) / dq; if (t0 > t1) std::swap(t0, t1);
            aa = std::min(aa, -t0 + 0.02f); bb = std::min(bb, t1 + 0.02f);
        };
        kappe(x, d.x, x0, x1, a, b); kappe(y, d.y, y0, y1, a, b);
        if (a + b < h.lang * 0.18f) continue;
        vec2 q0 = vec2(x, y) - d * a, q1 = vec2(x, y) + d * b; bool weg = false;
        for (const Loch& o : l) if (o.drin(x, y) || o.drin(q0.x, q0.y) || o.drin(q1.x, q1.y)) { weg = true; break; }
        if (weg) continue;
        strich(f.p(q0.x, q0.y), f.p(q1.x, q1.y), h.dick * r.range(0.75f, 1.25f), f.n, p.pick(r), h.press * r.range(0.75f, 1.12f), h.art, h.krumm);
    }
}
void Bau::wand(const Flaeche& f, float x0, float y0, float x1, float y1, const Loecher& l, const Pigment& p, const ZiegelStil& s) {
    koerper(f, x0, y0, x1, y1, l, p.main); ziegel(f, x0, y0, x1, y1, l, p, s);
}
void Bau::leibung(const Flaeche& f, const Loch& h, float t, const Pigment& p, float dick) {
    // linke und rechte Wange
    float yo = h.oben(h.x0);
    for (int s = 0; s < 2; s++) {
        float x = s ? h.x1 : h.x0; Flaeche w; w.o = f.p(x, 0); w.u = -f.n; w.v = f.v; w.n = s ? -f.u : f.u;
        platte(w, 0, h.y0, t, yo, p.main); Hatch hh; hh.dichte = 0.75f / (std::max(0.12f, t * 0.8f) * dick); hh.lang = std::max(0.12f, t * 1.1f); hh.dick = dick; hh.winkel = 0; hh.streu = 5; hh.press = 0.85f;
        schraffur(w, 0, h.y0, t, yo, p, hh);
    }
    int n = h.bogen ? std::max(8, int((h.x1 - h.x0) * 5.f)) : 1;
    for (int i = 0; i < n; i++) {
        float a = lerp(h.x0, h.x1, float(i) / float(n)), b = lerp(h.x0, h.x1, float(i + 1) / float(n));
        if (h.bogen == 1) { a = h.mitte() - h.halb() * std::cos(PI * float(i) / float(n)); b = h.mitte() - h.halb() * std::cos(PI * float(i + 1) / float(n)); }
        vec3 A = f.p(a, h.oben(a)), B = f.p(b, h.oben(b)); vec3 e = B - A; float el = glm::length(e); e /= el; vec3 nn = glm::normalize(glm::cross(f.n, e)); if (glm::dot(nn, f.v) > 0) nn = -nn;
        viereck(A, B, B - f.n * t, A - f.n * t, nn, p.main);
        Flaeche w; w.o = A; w.u = e; w.v = -f.n; w.n = nn; Hatch hh; hh.lang = 0.42f; hh.dick = dick; hh.dichte = 0.85f / (hh.lang * dick) * 1.1f; hh.winkel = h.bogen ? 90.f : 0.f; hh.streu = 5; hh.press = 0.85f;
        schraffur(w, 0, 0, el, t, p, hh);
    }
}
void Bau::sturz(const Flaeche& f, const Loch& h, float ho, const Pigment& p, float dick) {
    if (h.bogen == 1) {
        float R = h.halb(), len = PI * R; int n = int(len / (dick * 1.15f)); vec2 m(h.mitte(), h.y1 - R);
        for (int i = 0; i <= n; i++) { float a = PI * float(i) / float(n); vec2 d(std::cos(a), std::sin(a)); if (r.chance(0.05f)) continue; vec2 q0 = m + d * (R + 0.01f), q1 = m + d * (R + ho * r.range(0.9f, 1.05f)); strich(f.p(q0.x, q0.y, 0.02f), f.p(q1.x, q1.y, 0.02f), dick * r.range(0.9f, 1.15f), f.n, p.pick(r), 0.92f * r.range(0.8f, 1.08f)); }
        return;
    }
    int n = int((h.x1 - h.x0 + 0.24f) / (dick * 1.12f));
    for (int i = 0; i <= n; i++) {
        float x = lerp(h.x0 - 0.12f, h.x1 + 0.12f, float(i) / float(n)), y = h.oben(glm::clamp(x, h.x0, h.x1)), k = (x - h.mitte()) * 0.12f; if (r.chance(0.04f)) continue;
        strich(f.p(x, y + 0.01f, 0.02f), f.p(x + k, y + ho * r.range(0.92f, 1.05f), 0.02f), dick * r.range(0.9f, 1.15f), f.n, p.pick(r), 0.92f * r.range(0.8f, 1.08f));
    }
}

void Bau::kiste(vec3 m, vec3 h, float yaw, const Pigment& p, const Hatch& ha, vec3 kante, float kb, float kipp) {
    mat4 M = glm::rotate(glm::rotate(glm::translate(mat4(1), m), glm::radians(yaw), vec3(0, 1, 0)), glm::radians(kipp), vec3(0, 0, 1));
    vec3 X = vec3(M[0]), Y = vec3(M[1]), Z = vec3(M[2]);
    struct S { vec3 u, v, n; float a, b, c; } seiten[] = { { X, Y, Z, h.x, h.y, h.z }, { X, -Z, Y, h.x, h.z, h.y }, { Z, Y, -X, h.z, h.y, h.x }, { -Z, Y, X, h.z, h.y, h.x }, { -X, Y, -Z, h.x, h.y, h.z } };
    int i = 0;
    for (const S& s : seiten) {
        Flaeche f; f.u = s.u; f.v = s.v; f.n = s.n; f.o = m + s.n * s.c;
        platte(f, -s.a, -s.b, s.a, s.b, p.main);
        if (i == 4) break;                       // Rueckseite sieht man nie
        Hatch k = ha; if (i == 1) k.winkel = ha.winkel * 0.3f;
        schraffur(f, -s.a, -s.b, s.a, s.b, p, k); i++;
    }
    if (kb <= 0.f) return;
    auto e = [&](float x, float y, float z) { return m + X * (x * h.x) + Y * (y * h.y) + Z * (z * h.z); };
    linie(e(-1, 1, 1), e(1, 1, 1), kb, kante); linie(e(-1, -1, 1), e(-1, 1, 1), kb, kante); linie(e(1, -1, 1), e(1, 1, 1), kb, kante * 0.85f); linie(e(-1, -1, 1), e(1, -1, 1), kb, kante * 0.7f);
    linie(e(-1, 1, 1), e(-1, 1, -1), kb * 0.8f, kante * 0.85f); linie(e(1, 1, 1), e(1, 1, -1), kb * 0.8f, kante * 0.85f); linie(e(-1, 1, -1), e(1, 1, -1), kb * 0.8f, kante * 0.8f);
}

void Bau::rolle(vec3 a, vec3 b, float r0, float r1, const Pigment& p, float dichte, float dick, vec3 kante, bool quer, bool deckel) {
    vec3 d = b - a; float len = glm::length(d); d /= len;
    vec3 u = glm::normalize(glm::cross(d, std::abs(d.z) > 0.9f ? vec3(0, 1, 0) : vec3(0, 0, 1))), v = glm::cross(d, u);
    const int N = 14;
    auto q = [&](float t, float w) { float R = lerp(r0, r1, t); return a + d * (len * t) + (u * std::cos(w) + v * std::sin(w)) * R; };
    auto nn = [&](float w) { return u * std::cos(w) + v * std::sin(w); };
    int stuecke = std::max(1, int(len / 1.6f));
    for (int i = 0; i < N; i++) for (int k = 0; k < stuecke; k++) {
        float w0 = 2 * PI * float(i) / N, w1 = 2 * PI * float(i + 1) / N, t0 = float(k) / float(stuecke), t1 = float(k + 1) / float(stuecke);
        viereck(q(t0, w0), q(t0, w1), q(t1, w1), q(t1, w0), nn((w0 + w1) * 0.5f), p.main);
    }
    if (deckel) for (int i = 0; i < N; i++) { float w0 = 2 * PI * float(i) / N, w1 = 2 * PI * float(i + 1) / N; dreieck(b, q(1, w0), q(1, w1), d, p.main); dreieck(a, q(0, w0), q(0, w1), -d, p.main); }
    float rm = (r0 + r1) * 0.5f; int n = int(2 * PI * rm * len * dichte);
    for (int i = 0; i < n; i++) {
        float w = r.range(0, 2 * PI), t = r.f(); vec3 no = nn(w); if (no.z < -0.35f && std::abs(d.z) < 0.7f) continue;
        if (quer) { float dw = r.range(0.35f, 0.7f); vec3 A = q(t, w - dw), C = q(t, w + dw), M = q(t, w) * 2.f - (A + C) * 0.5f; bogen(A, M, C, dick * r.range(0.8f, 1.2f), no, p.pick(r), 0.82f * r.range(0.8f, 1.1f), Kind::Fill); }
        else { float l = std::min(1.f, r.range(0.25f, 0.6f) / len); float t0 = std::max(0.f, t - l * 0.5f), t1 = std::min(1.f, t + l * 0.5f); strich(q(t0, w), q(t1, w), dick * r.range(0.8f, 1.2f), no, p.pick(r), 0.82f * r.range(0.8f, 1.1f), Kind::Fill, 0.02f); }
    }
    if (deckel && std::abs(d.y) > 0.5f) for (int i = 0, m2 = std::max(3, int(PI * r1 * r1 * dichte)); i < m2; i++) { float x = r.sym(r1 * 0.7f), z = r.sym(r1 * 0.7f); vec3 c = b + u * x + v * z; strich(c - u * r1 * 0.3f, c + u * r1 * 0.3f, dick, d, p.pick(r), 0.8f); }
    if (luma(kante) <= 0.f) return;
    // Umriss: die beiden Kanten, die man von vorn sieht
    vec3 blick(0, 0, 1), s = glm::cross(d, blick); float sl = glm::length(s);
    if (sl > 0.2f) { s /= sl; float kb = std::min(0.035f, rm * 0.35f + 0.008f); linie(a + s * r0, b + s * r1, kb, kante); linie(a - s * r0, b - s * r1, kb, kante * 0.8f); }
    if (std::abs(d.y) > 0.5f && deckel) ring(b, u, v, r1, 0.028f, kante);
}
void Bau::rohr(const std::vector<vec3>& p, float R, const Pigment& pig, vec3 li, bool flansch) {
    for (size_t i = 0; i + 1 < p.size(); i++) {
        rolle(p[i], p[i + 1], R, R, pig, 0.9f / (0.4f * R * 0.7f), R * 0.7f, li * 0.62f, false, false);
        vec3 d = glm::normalize(p[i + 1] - p[i]), up = std::abs(d.y) > 0.7f ? vec3(-0.6f, 0, 0.75f) : vec3(0, 0.72f, 0.66f);
        linie(p[i] + up * R, p[i + 1] + up * R, R * 0.30f, li, 0.6f, up);     // Glanzlicht
        if (i) { Sdf k; k.ball(p[i], vec3(R * 1.12f), 0); form(k, { pig }, R * 0.42f, 0.8f / (R * R * 0.55f), R * 1.1f, R * 0.5f); }
        if (!flansch) continue;
        float len = glm::length(p[i + 1] - p[i]); int n = int(len / 2.2f);
        for (int k = 1; k <= n; k++) { vec3 m = p[i] + d * (len * (float(k) - 0.4f) / float(n + 0.2f)); rolle(m - d * 0.05f, m + d * 0.05f, R * 1.32f, R * 1.32f, pig, 1.2f / (R * 0.4f * 0.3f), R * 0.38f, li * 0.8f, true, true); }
    }
}
void Bau::brett(vec3 a, vec3 b, float br, vec3 n, const Pigment& p, vec3 kante) {
    vec3 d = glm::normalize(b - a), q = glm::normalize(glm::cross(n, d)) * (br * 0.5f), t = n * 0.025f; float len = glm::length(b - a);
    viereck(a - q + t, b - q + t, b + q + t, a + q + t, n, p.main);
    Flaeche f; f.o = a + t; f.u = d; f.v = glm::normalize(q); f.n = n; Hatch h; h.lang = std::min(1.1f, len * 0.7f); h.dick = br * 0.42f; h.dichte = 1.6f / (h.lang * h.dick); h.winkel = 0; h.streu = 2; h.press = 0.85f;
    schraffur(f, 0, -br * 0.46f, len, br * 0.46f, p, h);
    linie(a + q + t, b + q + t, 0.022f, kante, 0.75f, n); linie(a - q + t, b - q + t, 0.022f, kante * 0.6f, 0.7f, n);
}
void Bau::knaeuel(vec3 m, vec3 ra, const Pigment& p, int anz, float lang, float dick, float press) {
    for (int i = 0; i < anz; i++) {
        vec3 d = r.v3(1.f); float l = glm::length(d); if (l > 1.f || l < 0.05f) { i--; continue; }
        vec3 q = m + d * ra, n = glm::normalize(d / ra + vec3(0, 0.2f, 0.7f)), t = glm::normalize(glm::cross(n, vec3(0.3f, 0.2f, 1.f)) + r.v3(0.9f));
        strich(q - t * lang * r.range(0.3f, 0.6f), q + t * lang * r.range(0.3f, 0.6f), dick * r.range(0.7f, 1.3f), n, p.pick(r), press * r.range(0.8f, 1.1f), Kind::Fill, 0.2f);
    }
}
void Bau::form(const Sdf& s, const std::vector<Pigment>& m, float zelle, float dichte, float lang, float dick, const mat4& platz, std::function<vec3(vec3, vec3)> dir) {
    ScatterStyle st; st.density = dichte; st.len = lang; st.width = dick; st.dir = std::move(dir); st.press = 0.86f;
    buildSdf(s, m, zelle, st, 0, zone, r.next() & 0xffffu, *g, platz);
}
