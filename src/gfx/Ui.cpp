#include "core/Sprache.h"
#include "gfx/Ui.h"
#include "gfx/Schrift.h"

namespace schrift_intern { void weich(const std::vector<vec2>& p, std::vector<vec2>& out); }   // in Schrift.cpp

namespace {
constexpr float ENTWURF_B = 1920.f, ENTWURF_H = 1080.f;
// Zufall haengt nur vom Ort ab: dieselbe Stelle sieht in jedem Bild gleich aus
uint32_t ort(vec2 a, vec2 b = vec2(0), uint32_t art = 0) {
    auto q = [](float v) { return uint32_t(int(std::floor(v * 0.5f + 0.5f))); };
    return hashU(q(a.x) * 73856093u ^ q(a.y) * 19349663u ^ q(b.x) * 83492791u ^ q(b.y) * 2971215073u ^ art * 40503u);
}
vec2 quer(vec2 d) { return { -d.y, d.x }; }
vec2 norm(vec2 d) { float l = glm::length(d); return l > 1e-5f ? d / l : vec2(1, 0); }
// Schrift wird im Verhaeltnis duenner, je groesser sie ist: dasselbe Stueck Kreide
float strichDicke(float size) { return size * 0.150f * std::pow(24.f / std::max(8.f, size), 0.24f); }
}

void Ui::beginn(int w, int h, const UiEingabe& e, float zeit) {
    steht_ = zeit == zeit_; list_.clear(); ein_ = e; zeit_ = zeit; clip_ = vec4(-1);
    fenster_ = vec2(float(std::max(1, w)), float(std::max(1, h)));
    s_ = std::min(fenster_.x / ENTWURF_B, fenster_.y / ENTWURF_H);
    off_ = vec2((fenster_.x - ENTWURF_B * s_) * 0.5f, (fenster_.y - ENTWURF_H * s_) * 0.5f);
    maus_ = (e.maus - off_) / s_;
    if (!heissGesehen_) heiss_ = 0;
    heissGesehen_ = false;
}

bool Ui::ueber(vec4 r) const {
    auto drin = [](vec2 p, vec4 q) { return p.x >= q.x && p.y >= q.y && p.x < q.x + q.z && p.y < q.y + q.w; };
    return drin(maus_, r) && (clip_.z <= 0 || drin(ein_.maus, clip_));
}

UiCmd& Ui::cmd(UiCmd::T t, unsigned tex) {
    if (t != UiCmd::Picture && !list_.cmds.empty()) {
        UiCmd& l = list_.cmds.back(); if (l.type == t && l.tex == tex && l.clip == clip_) return l;
    }
    UiCmd c; c.type = t; c.tex = tex; c.clip = clip_;
    c.first = int(t == UiCmd::Solid ? list_.solids.size() : list_.strokes.size());
    list_.cmds.push_back(c); return list_.cmds.back();
}

void Ui::ausschnitt(vec4 r) {
    if (r.z <= 0) { clip_ = vec4(-1); return; }
    vec2 a = glm::floor(px(vec2(r.x, r.y))), b = glm::ceil(px(vec2(r.x + r.z, r.y + std::max(0.f, r.w))));
    a = glm::clamp(a, vec2(0), fenster_); b = glm::clamp(b, vec2(0), fenster_);
    // Breite 0 hiesse fuer den Renderer "kein Ausschnitt": dann lieber einen Punkt ausserhalb nehmen
    clip_ = (b.x - a.x < 1.f || b.y - a.y < 1.f) ? vec4(-8, -8, 1, 1) : vec4(a, b - a);
}

void Ui::strich(vec2 a, vec2 b, vec2 c, float breite, vec3 farbe, float druck, Kind k) {
    vec2 A = px(a), B = px(b), C = px(c); UiCmd& u = cmd(UiCmd::Strokes);
    float w = k == Kind::Text ? breite * s_ : breite * s_ * 1.18f + 0.9f;      // raue Striche fressen am Rand etwas Breite
    float saat = float(ort(a, c, uint32_t(k)) % 991u);
    list_.strokes.push_back(makeStroke(vec3(A, 0), vec3(B, 0), vec3(C, 0), w, vec3(0, 0, 1), farbe, druck, saat, k)); u.count++;
}

// Dichte Punktfolge in lange Kreidestriche teilen. Raue Striche laufen an den Enden aus,
// darum ueberlappen sich die Teile; an Ecken wird neu angesetzt.
void Ui::zug(const std::vector<vec2>& p, float breite, vec3 farbe, float druck, Kind k) {
    size_t n = p.size(); if (n < 2) return;
    const bool rau = k != Kind::Text;
    std::vector<float> s(n, 0.f), w(n, 0.f);
    for (size_t i = 1; i < n; i++) s[i] = s[i - 1] + glm::distance(p[i - 1], p[i]);
    for (size_t i = 1; i + 1 < n; i++) w[i] = std::acos(glm::clamp(glm::dot(norm(p[i] - p[i - 1]), norm(p[i + 1] - p[i])), -1.f, 1.f));
    auto bei = [&](float d, size_t lo, size_t hi) {
        if (d <= s[lo]) return p[lo] - norm(p[lo + 1] - p[lo]) * (s[lo] - d);
        if (d >= s[hi]) return p[hi] + norm(p[hi] - p[hi - 1]) * (d - s[hi]);
        size_t i = size_t(std::upper_bound(s.begin() + std::ptrdiff_t(lo), s.begin() + std::ptrdiff_t(hi), d) - s.begin());
        float L = s[i] - s[i - 1]; return glm::mix(p[i - 1], p[i], L > 1e-6f ? (d - s[i - 1]) / L : 0.f);
    };
    // Ein Teil darf so lang sein, wie ein einziger Bogen die Linie noch trifft
    std::vector<float> schnitt; size_t lo = 0, hi = 0;
    auto teile = [&](auto& selbst, float a, float b, int tiefe) -> void {
        vec2 A = bei(a, lo, hi), M = bei((a + b) * 0.5f, lo, hi), C = bei(b, lo, hi), B = M * 2.f - (A + C) * 0.5f; float weg = 0;
        for (float t : { 0.25f, 0.75f }) {
            vec2 q = glm::mix(glm::mix(A, B, t), glm::mix(B, C, t), t); float e = 1e9f;
            for (int i = -4; i <= 4; i++) e = std::min(e, glm::distance(q, bei(a + (b - a) * (t + 0.03f * float(i)), lo, hi)));
            weg = std::max(weg, e);
        }
        bool eng = glm::distance(A, C) < 0.80f * (b - a);
        if (tiefe < 6 && (b - a > 420.f || eng || weg > 0.35f + breite * 0.09f)) { selbst(selbst, a, (a + b) * 0.5f, tiefe + 1); selbst(selbst, (a + b) * 0.5f, b, tiefe + 1); }
        else schnitt.push_back(b);
    };
    size_t lauf = 0;
    while (lauf + 1 < n) {
        size_t ende = lauf + 1; while (ende + 1 < n && w[ende] < 0.75f) ende++;       // bis zur naechsten Ecke
        lo = lauf; hi = ende; schnitt.assign(1, s[lauf]); teile(teile, s[lauf], s[ende], 0);
        for (size_t t = 0; t + 1 < schnitt.size(); t++) {
            float a = schnitt[t], b = schnitt[t + 1], L = b - a;
            if (rau) { a -= (t == 0 ? 0.04f : 0.16f) * L; b += (t + 2 == schnitt.size() ? 0.06f : 0.20f) * L; }
            vec2 A = bei(a, lauf, ende), M = bei((a + b) * 0.5f, lauf, ende), C = bei(b, lauf, ende);
            strich(A, M * 2.f - (A + C) * 0.5f, C, breite, farbe, druck, k);
        }
        lauf = ende;
    }
}

void Ui::flaeche(vec4 r, vec3 farbe) {
    vec2 a = px(vec2(r.x, r.y)), b = px(vec2(r.x + r.z, r.y + r.w)); UiCmd& u = cmd(UiCmd::Solid); uint32_t c = packRgba(farbe, 1.f);
    const vec2 q[6] = { a, { b.x, a.y }, b, a, b, { a.x, b.y } };
    for (vec2 p : q) { SolidVertex v{}; v.p = vec3(p, 0); v.n = vec3(0, 0, 1); v.rgba = c; list_.solids.push_back(v); }
    u.count += 6;
}

void Ui::papier(vec4 r, vec3 farbe, uint32_t seed, float riss, float kippen) {
    Rng z(seed * 7919u + 13u); vec2 m(r.x + r.z * 0.5f, r.y + r.w * 0.5f); float w = glm::radians(kippen), co = std::cos(w), si = std::sin(w);
    auto dreh = [&](vec2 p) { p -= m; return m + vec2(p.x * co - p.y * si, p.x * si + p.y * co); };
    // Rand entlanglaufen: grosse Wellen, feine Zacken, ab und zu ein tieferer Riss
    const vec2 ecke[4] = { { r.x, r.y }, { r.x + r.z, r.y }, { r.x + r.z, r.y + r.w }, { r.x, r.y + r.w } };
    std::vector<vec2> innen, aussen;
    for (uint32_t k = 0; k < 4; k++) {
        vec2 a = ecke[k], b = ecke[(k + 1) % 4], d = norm(b - a), hinein(-d.y, d.x); float L = glm::distance(a, b);
        int n = std::max(3, int(L / 7.f)); float tief = z.range(0.15f, 0.85f), art = seed * 3.1f + float(k) * 17.f;
        for (int i = 0; i < n; i++) {
            float t = (float(i) + z.range(-0.3f, 0.3f)) / float(n), x = t * L, rund = std::min(1.f, std::min(t, 1.f - t) * L / (riss * 1.5f + 1.f));
            float grob = noise1(x / 90.f + art, seed), mittel = noise1(x / 24.f + art, seed + 5u), fein = z.f();
            float tiefe = riss * (grob * 0.75f + mittel * 0.45f + fein * 0.22f - 0.35f) + (1.f - rund) * riss * 0.45f;
            float kerbe = std::abs(t - tief) * L / (riss * 1.1f + 1.f); if (kerbe < 1.f && L > 120.f) tiefe += riss * 0.6f * (1.f - kerbe);
            float faser = 1.f + riss * (0.10f + 0.55f * noise1(x / 38.f + art * 2.f, seed + 9u) * noise1(x / 9.f, seed + 11u));
            vec2 p = a + d * x + hinein * tiefe;
            aussen.push_back(dreh(p)); innen.push_back(dreh(p + hinein * faser + d * z.sym(1.f)));
        }
    }
    size_t n = innen.size(); vec3 hell = glm::clamp(farbe * 1.35f + vec3(0.075f, 0.070f, 0.062f), vec3(0), vec3(1));
    {
        UiCmd& u = cmd(UiCmd::Solid); uint32_t cf = packRgba(farbe, 1.f), ch = packRgba(hell, 1.f); vec2 M = px(m);
        auto ecke3 = [&](vec2 p, uint32_t c) { SolidVertex v{}; v.p = vec3(p, 0); v.n = vec3(0, 0, 1); v.rgba = c; list_.solids.push_back(v); u.count++; };
        for (size_t i = 0; i < n; i++) {
            size_t j = (i + 1) % n; vec2 a = px(aussen[i]), b = px(aussen[j]), c = px(innen[i]), d = px(innen[j]);
            ecke3(a, ch); ecke3(b, ch); ecke3(d, ch); ecke3(a, ch); ecke3(d, ch); ecke3(c, ch);
            ecke3(M, cf); ecke3(c, cf); ecke3(d, cf);
        }
    }
    // Feine Striche auf der Risskante: die Flaeche selbst hat keine Kantenglaettung
    float b = 2.1f / s_;
    for (size_t i = 0; i < n; i++) { vec2 a = aussen[i], c = aussen[(i + 1) % n]; strich(a, (a + c) * 0.5f, c, b, hell, 0.9f, Kind::Text); }
}

void Ui::linie(vec2 a, vec2 b, float breite, vec3 farbe, float druck, float krumm) {
    float L = glm::distance(a, b); if (L < 0.5f) return;
    Rng z(ort(a, b, 1)); vec2 d = (b - a) / L, q = quer(d); float bauch = z.sym(krumm * 0.5f) * L; uint32_t s = z.next();
    int n = std::max(4, int(L / 60.f)); std::vector<vec2> p, g;
    for (int i = 0; i <= n; i++) {
        float t = float(i) / float(n), wackel = (noise1(t * L / 170.f, s) - 0.5f) * std::min(L * krumm, 5.f);
        p.push_back(a + d * (t * L) + q * (bauch * 4.f * t * (1.f - t) * 0.5f + wackel * std::min(1.f, 6.f * std::min(t, 1.f - t) + 0.2f)));
    }
    schrift_intern::weich(p, g); zug(g, breite, farbe, druck);
}

void Ui::kurve(const std::vector<vec2>& p, float breite, vec3 farbe, float druck, bool zu) {
    if (p.size() < 2) return;
    std::vector<vec2> q = p, g;
    if (zu && p.size() > 2) {   // ueber den Anfang hinaus weiterziehen, dann nur die eigentliche Runde nehmen
        q.insert(q.begin(), p.back()); q.push_back(p[0]); q.push_back(p[1]); std::vector<vec2> r; schrift_intern::weich(q, r);
        auto nah = [&](vec2 v, bool vorn) {
            size_t am = 0; float e = 1e9f;
            for (size_t i = 0; i < r.size(); i++) { size_t k = vorn ? i : r.size() - 1 - i; float f = glm::distance(r[k], v); if (f < e - 1e-3f) { e = f; am = k; } if (e < 1e-3f) break; }
            return am;
        };
        size_t i0 = nah(p[0], true), i1 = nah(p[0], false);
        if (i1 > i0) g.assign(r.begin() + std::ptrdiff_t(i0), r.begin() + std::ptrdiff_t(i1) + 1);
        else g = r;
    } else schrift_intern::weich(q, g);
    zug(g, breite, farbe, druck);
}

void Ui::kreis(vec2 m, float r, float breite, vec3 farbe, float druck) {
    if (r <= 0) return;
    Rng z(ort(m, vec2(r, 0), 2)); float start = z.range(-2.3f, -1.1f), um = 2.f * PI + z.range(0.18f, 0.42f), eng = z.range(0.03f, 0.07f), ei = z.range(0.015f, 0.04f), eiW = z.range(0.f, PI);
    if (z.chance(0.5f)) eng = -eng;
    int n = glm::clamp(int(r * 0.6f), 26, 90); std::vector<vec2> g; uint32_t s = z.next();
    for (int i = 0; i <= n; i++) {
        float t = float(i) / float(n), w = start + um * t;
        float k = r * (1.f + eng * (0.5f - t) + ei * std::cos(2.f * (w - eiW)) + (noise1(t * 7.f, s) - 0.5f) * 0.025f);
        g.push_back(m + vec2(std::cos(w), std::sin(w)) * k);
    }
    zug(g, breite, farbe, druck);
}

void Ui::scheibe(vec2 m, float r, vec3 farbe, float druck) {
    if (r <= 0) return;
    if (r < 5.f) { strich(m - vec2(r * 0.12f, 0), m, m + vec2(r * 0.12f, 0), r * 2.f, farbe, druck, Kind::Text); return; }
    Rng z(ort(m, vec2(r, 0), 3)); float b = std::max(3.f, r * 0.42f), w = -0.75f + z.sym(0.25f), ab = b * 0.50f; vec2 d(std::cos(w), std::sin(w)), q = quer(d);
    int n = std::max(2, int(std::ceil(2.f * r / ab)));
    for (int i = 0; i < n; i++) {
        float y = -r + (float(i) + 0.5f) * 2.f * r / float(n); y *= 0.88f; float h = std::sqrt(std::max(0.f, r * r - y * y)) * z.range(1.02f, 1.13f); if (h < b * 0.4f) h = b * 0.4f;
        vec2 a = m + q * y - d * h, c = m + q * y + d * h; if (i & 1) std::swap(a, c);
        strich(a, (a + c) * 0.5f + q * z.sym(b * 0.15f), c, b, farbe, druck);
    }
    std::vector<vec2> g; float st = z.range(0.f, 6.f);   // Rand nachziehen, damit die Form stimmt
    for (int i = 0; i <= 28; i++) { float t = st + (2.f * PI + 0.25f) * float(i) / 28.f; g.push_back(m + vec2(std::cos(t), std::sin(t)) * (r - b * 0.22f)); }
    zug(g, b * 0.55f, farbe, druck);
}

void Ui::schraffur(vec4 r, vec3 farbe, float winkel, float abstand, float breite, float druck) {
    if (r.z <= 0 || r.w <= 0) return;
    float w = glm::radians(winkel); vec2 d(std::cos(w), std::sin(w)), q = quer(d), m(r.x + r.z * 0.5f, r.y + r.w * 0.5f), h(r.z * 0.5f, r.w * 0.5f);
    float reich = std::abs(q.x) * h.x + std::abs(q.y) * h.y; abstand = std::max(1.f, abstand); Rng z(ort(vec2(r.x, r.y), vec2(r.z, r.w), 4)); int nr = 0;
    for (float o = -reich + abstand * 0.5f; o < reich; o += abstand * z.range(0.82f, 1.18f), nr++) {
        vec2 p = m + q * o; float t0 = -1e9f, t1 = 1e9f;                    // Gerade am Rechteck abschneiden
        for (int k = 0; k < 2; k++) {
            float dk = k ? d.y : d.x, pk = k ? p.y - m.y : p.x - m.x, hk = k ? h.y : h.x;
            if (std::abs(dk) < 1e-4f) { if (std::abs(pk) > hk) t1 = -1e9f; continue; }
            float a = (-hk - pk) / dk, b = (hk - pk) / dk; if (a > b) std::swap(a, b); t0 = std::max(t0, a); t1 = std::min(t1, b);
        }
        if (t1 - t0 < breite) continue;
        float u = std::min(6.f, (t1 - t0) * 0.06f); vec2 a = p + d * (t0 + z.sym(u)), c = p + d * (t1 + z.sym(u)); if (nr & 1) std::swap(a, c);
        strich(a, (a + c) * 0.5f + q * z.sym(abstand * 0.2f), c, breite * z.range(0.88f, 1.12f), farbe, druck * z.range(0.9f, 1.05f));
    }
}

void Ui::rahmen(vec4 r, float breite, vec3 farbe, float druck) {
    Rng z(ort(vec2(r.x, r.y), vec2(r.z, r.w), 5)); const vec2 e[4] = { { r.x, r.y }, { r.x + r.z, r.y }, { r.x + r.z, r.y + r.w }, { r.x, r.y + r.w } };
    for (int k = 0; k < 4; k++) {   // Seiten schiessen mal ueber die Ecke hinaus, mal bleiben sie kurz davor stehen
        vec2 a = e[k], b = e[(k + 1) % 4], d = norm(b - a), q = quer(d);
        linie(a - d * z.range(-3.f, 9.f) + q * z.sym(2.5f), b + d * z.range(-3.f, 11.f) + q * z.sym(2.5f), breite, farbe, druck, 0.012f);
    }
}

float Ui::textBreite(const std::string& de, float size) const { const std::string s = tr(de); return schrift::breite(s, size); }

float Ui::text(vec2 pos, const std::string& de, float size, vec3 farbe, Links aus, float druck) {
    const std::string s = tr(de);
    float b = schrift::breite(s, size); if (aus == Links::Mitte) pos.x -= b * 0.5f; else if (aus == Links::Rechts) pos.x -= b;
    UiCmd& u = cmd(UiCmd::Strokes); size_t vor = list_.strokes.size();
    schrift::strichZeile(s, px(pos), size * s_, farbe, std::max(2.75f, strichDicke(size) * s_ * fett_), druck * lerp(0.95f, 0.70f, smooth01(22.f, 46.f, size)), list_.strokes);
    u.count += int(list_.strokes.size() - vor); return b;
}

std::vector<std::string> Ui::umbruch(const std::string& de, float size, float breite) const {
    const std::string s = tr(de);
    std::vector<std::string> zeilen; size_t i = 0;
    while (true) {
        size_t e = s.find('\n', i); std::string abs = s.substr(i, e == std::string::npos ? std::string::npos : e - i), z; size_t k = 0;
        while (k < abs.size()) {
            size_t f = abs.find(' ', k); if (f == std::string::npos) f = abs.size();
            std::string wort = abs.substr(k, f - k); k = f + 1; if (wort.empty() || wort == "\r") continue;
            float wb = schrift::breite(wort, size);
            if (!z.empty()) {
                std::string mit = z + ' ' + wort; if (schrift::breite(mit, size) <= breite) { z = std::move(mit); continue; }
                zeilen.push_back(z); z.clear();
            }
            while (wb > breite && wort.size() > 1) {              // ein Wort, das allein zu lang ist
                size_t n = 0; while (n < wort.size()) { size_t m = n + 1; while (m < wort.size() && (uint8_t(wort[m]) & 0xC0) == 0x80) m++; if (n > 0 && schrift::breite(wort.substr(0, m), size) > breite) break; n = m; }
                if (n >= wort.size()) break;
                zeilen.push_back(wort.substr(0, n)); wort = wort.substr(n); wb = schrift::breite(wort, size);
            }
            z = wort;
        }
        zeilen.push_back(z); if (e == std::string::npos) break; i = e + 1;
    }
    for (auto& z : zeilen) trFertig(z);
    return zeilen;
}

float Ui::absatz(vec2 pos, const std::string& s, float size, float breite, vec3 farbe, float zeile) {
    auto z = umbruch(s, size, breite); float h = size * zeile;
    for (size_t i = 0; i < z.size(); i++) if (!z[i].empty()) text(pos + vec2(0, h * float(i)), z[i], size, farbe);
    return h * float(z.size());
}

bool Ui::knopf(vec4 r, const std::string& de, float size, vec3 farbe, Links aus, bool aktiv) {
    const std::string s = tr(de);
    bool drauf = aktiv && ueber(r); float b = schrift::breite(s, size), x = r.x;
    if (aus == Links::Mitte) x = r.x + (r.z - b) * 0.5f; else if (aus == Links::Rechts) x = r.x + r.z - b;
    float y = r.y + r.w * 0.5f + size * 0.46f;
    if (drauf) {
        uint32_t id = ort(vec2(r.x, r.y), vec2(r.z, r.w), 6); if (id != heiss_) { heiss_ = id; heissSeit_ = zeit_; } heissGesehen_ = true;
        float t = steht_ ? 1.f : clamp01(0.45f + (zeit_ - heissSeit_) / 0.16f), uy = y + size * 0.44f; Rng z(id);
        vec2 a(x - size * 0.12f, uy + z.sym(size * 0.05f)), c(x + b + size * 0.22f, uy - size * 0.07f);
        linie(a, a + (c - a) * t, std::max(3.2f, size * 0.17f), farbe, 0.95f, 0.02f);
        if (t >= 1.f) linie(vec2(x + b * z.range(0.35f, 0.55f), uy + size * 0.15f), vec2(x + b * 0.98f, uy + size * 0.06f), std::max(2.4f, size * 0.10f), farbe, 0.75f, 0.02f);
        fett_ = 1.16f; text(vec2(x, y), s, size, glm::min(farbe * 1.12f + 0.04f, vec3(1)), Links::Links, 1.f); fett_ = 1.f;
    } else text(vec2(x, y), s, size, aktiv ? farbe * 0.92f : farbe * 0.42f, Links::Links, aktiv ? 0.9f : 0.6f);
    return drauf && ein_.geklickt;
}

void Ui::bildFrei(unsigned tex, const vec2 e[4], float alpha) { UiCmd& u = cmd(UiCmd::Picture, tex); u.frei = true; for (int i = 0; i < 4; i++) u.ecke[i] = px(e[i]); u.alpha = alpha; u.count = 1; }
void Ui::bild(unsigned tex, vec4 r, float alpha) {
    vec2 a = px(vec2(r.x, r.y)); UiCmd& u = cmd(UiCmd::Picture, tex); u.rect = vec4(a, r.z * s_, r.w * s_); u.alpha = alpha; u.count = 1;
}
