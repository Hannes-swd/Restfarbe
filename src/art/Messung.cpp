#include "art/Messung.h"

struct AugeBlick {      // einziger Zugang zu Papier und Pigment der Leinwand
    static const std::vector<uint8_t>& papier(const Leinwand& l) { return l.grund_; }
    static vec4 pigment(const Leinwand& l, size_t i) { const auto& p = l.lage_[i]; return { 1.f / std::max(p.r, 0.5f) - 0.28f, 1.f / std::max(p.g, 0.5f) - 0.28f, 1.f / std::max(p.b, 0.5f) - 0.28f, p.m }; }
};

static float linear(float v) { v = clamp01(v); return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
vec3 rgbZuLab(vec3 c) {
    float r = linear(c.r), g = linear(c.g), b = linear(c.b);
    auto f = [](float t) { return t > 0.008856f ? std::cbrt(t) : 7.787f * t + 16.f / 116.f; };
    float x = f((0.4124f * r + 0.3576f * g + 0.1805f * b) / 0.9505f), y = f(0.2126f * r + 0.7152f * g + 0.0722f * b), z = f((0.0193f * r + 0.1192f * g + 0.9505f * b) / 1.089f);
    return { 116.f * y - 16.f, 500.f * (x - y), 200.f * (y - z) };
}

std::array<float, 6> farbArt(vec3 lab) {
    // Mitten der Farbwoerter auf dem Lab-Farbkreis in Grad
    static const float MITTE[7] = { 33.f, 60.f, 90.f, 148.f, 283.f, 322.f, 393.f };
    std::array<float, 6> a{}; float w = std::atan2(lab.z, lab.y) * 180.f / PI; while (w < MITTE[0]) w += 360.f;
    for (int i = 0; i < 6; i++) if (w >= MITTE[i] && w < MITTE[i + 1]) { float t = smooth01(0.2f, 0.8f, (w - MITTE[i]) / (MITTE[i + 1] - MITTE[i])); a[size_t(i)] += 1.f - t; a[size_t((i + 1) % 6)] += t; }
    return a;
}

static float entropie(const float* p, int n) {      // 0 = alles gleich, 1 = ganz gemischt
    float s = 0, e = 0; for (int i = 0; i < n; i++) s += p[i]; if (s <= 0) return 0;
    for (int i = 0; i < n; i++) if (p[i] > 0) { float q = p[i] / s; e -= q * std::log(q); }
    return e / std::log(float(n));
}
static float wirksam(const float* p, int n) { return std::exp(entropie(p, n) * std::log(float(n))); }   // wie viele Sorten es gefuehlt sind

static std::vector<vec3> weich(const std::vector<vec3>& a, int w, int h, int r) {       // Kastenmittel, erst quer, dann hoch
    std::vector<vec3> b(a.size()), c(a.size());
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { vec3 s(0.f); int n = 0; for (int k = std::max(x - r, 0); k <= std::min(x + r, w - 1); k++) { s += a[size_t(y) * w + k]; n++; } b[size_t(y) * w + x] = s / float(n); }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { vec3 s(0.f); int n = 0; for (int k = std::max(y - r, 0); k <= std::min(y + r, h - 1); k++) { s += b[size_t(k) * w + x]; n++; } c[size_t(y) * w + x] = s / float(n); }
    return c;
}

// ---- Bild verkleinern ----
static void verkleinern(const Leinwand& l, Messung& m) {
    const int W = l.w(), H = l.h(); m.w = 160; m.h = std::max(1, int(160.f * float(H) / float(W) + 0.5f)); m.f.assign(size_t(m.w) * m.h, Feld{});
    struct Sum { vec3 rgb{ 0 }, pig{ 0 }; float deck = 0, n = 0, pn = 0; }; std::vector<Sum> s(m.f.size());
    std::vector<int> sx(static_cast<size_t>(W)); for (int x = 0; x < W; x++) sx[size_t(x)] = x * m.w / W;
    const uint8_t* px = l.rgba().data(); const uint8_t* gr = AugeBlick::papier(l).data();
    for (int y = 0; y < H; y++) {
        Sum* z = &s[size_t(y * m.h / H) * m.w];
        for (int x = 0; x < W; x++) {
            size_t i = size_t(y) * W + x; const uint8_t* p = px + i * 4; const uint8_t* g = gr + i * 4; Sum& q = z[sx[size_t(x)]];
            q.rgb += vec3(p[0], p[1], p[2]); q.n += 1.f;
            int d = std::max({ std::abs(p[0] - g[0]), std::abs(p[1] - g[1]), std::abs(p[2] - g[2]) }); if (d < 14) continue;     // Papier oder unsichtbar
            float c = std::min(float(d - 14) / 26.f, 1.f); vec4 f = AugeBlick::pigment(l, i);
            q.deck += c; q.pig += vec3(f) * c; q.pn += c;
        }
    }
    for (size_t i = 0; i < s.size(); i++) {
        Feld& f = m.f[i]; f.lab = rgbZuLab(s[i].rgb / (s[i].n * 255.f)); f.deck = s[i].deck / s[i].n; m.bedeckt += f.deck; m.mittelL += f.lab.x;
        if (s[i].pn > 0) { f.pig = rgbZuLab(s[i].pig / s[i].pn); f.bunt = std::sqrt(f.pig.y * f.pig.y + f.pig.z * f.pig.z); f.ton = farbArt(f.pig); }
    }
    m.bedeckt /= float(m.f.size()); m.mittelL /= float(m.f.size());
}

// ---- Farben und Helligkeit ----
static void messeFarben(const Leinwand& l, Messung& m) {
    const float N = float(m.f.size()); std::vector<float> L; L.reserve(m.f.size()); std::array<float, 8> stufen{};
    for (const Feld& f : m.f) {
        L.push_back(f.lab.x); stufen[size_t(std::clamp(int(f.lab.x / 12.5f), 0, 7))] += 1.f;
        float b = f.deck * clamp01((f.bunt - 13.f) / 24.f); m.bunteFlaeche += b / N;
        for (size_t k = 0; k < 6; k++) m.farbFlaeche[k] += b * f.ton[k] / N;
    }
    std::sort(L.begin(), L.end()); auto pr = [&](float q) { return L[size_t(q * float(L.size() - 1))]; };
    m.spanne = pr(0.98f) - pr(0.02f); float papierL = 0, linieL = 0, ln = 0, lp = 0; for (const Feld& f : m.f) { if (f.deck < 0.02f) { papierL += f.lab.x; lp += 1; } else { linieL += f.pig.x * f.deck; ln += f.deck; } }
    if (ln > 60.f && lp > N * 0.3f) m.spanne = std::max(m.spanne, 0.75f * std::abs(linieL / ln - papierL / lp));      // duenne Linien gehen beim Verkleinern sonst unter
    m.hellAufDunkel = pr(0.5f) - pr(0.02f) < pr(0.98f) - pr(0.5f);
    m.tonStufen = clamp01((wirksam(stufen.data(), 8) - 1.f) / 3.f);
    if (m.bunteFlaeche > 1e-4f) { for (size_t k = 0; k < 6; k++) m.farbAnteil[k] = m.farbFlaeche[k] / m.bunteFlaeche; m.tonVielfalt = wirksam(m.farbFlaeche.data(), 6); }
    m.warmFlaeche = m.farbFlaeche[0] + m.farbFlaeche[1] + m.farbFlaeche[2]; m.warmAnteil = m.farbAnteil[0] + m.farbAnteil[1] + m.farbAnteil[2];
    m.kaltFlaeche = 0.6f * m.farbFlaeche[3] + m.farbFlaeche[4] + 0.5f * m.farbFlaeche[5]; m.kaltAnteil = 0.6f * m.farbAnteil[3] + m.farbAnteil[4] + 0.5f * m.farbAnteil[5];
    // Welche benutzten Farben sieht man am Ende wirklich noch?
    std::vector<vec3> pal;
    auto dazu = [&](vec3 c) { vec3 q = rgbZuLab(c); for (vec3 p : pal) if (glm::length(p - q) < 11.f) return; if (pal.size() < 40) pal.push_back(q); };
    for (const StrichLog& s : l.log()) if (maltFarbe(s.werkzeug)) dazu(s.farbe);
    if (pal.empty()) for (const Farbton& f : farbtoene()) dazu(f.farbe);
    std::vector<float> menge(pal.size(), 0.f);
    for (const Feld& f : m.f) if (f.deck > 0.15f) { size_t b = 0; float bd = 1e9f; for (size_t k = 0; k < pal.size(); k++) { vec3 d = f.pig - pal[k]; d.x *= 0.7f; float q = glm::dot(d, d); if (q < bd) { bd = q; b = k; } } menge[b] += f.deck; }
    std::vector<float> wurzel; for (float v : menge) if (v > 6.f) { m.farben++; wurzel.push_back(std::sqrt(v)); }
    if (m.farben == 0 && m.bedeckt > 0.0012f) m.farben = 1;
    if (wurzel.size() > 1) { float n = wirksam(wurzel.data(), int(wurzel.size())); m.farbKlang = smooth01(1.f, 3.4f, n) * (1.f - 0.2f * smooth01(8.f, 12.f, n)); }
}

// ---- Struktur: Kanten, Ordnung, Formen ----
// Vektormedian 3x3: wirft Koernung raus und laesst Kanten scharf
static std::vector<vec4> entkoernen(const std::vector<vec4>& a, int w, int h) {
    std::vector<vec4> b = a;
    for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
        vec4 n[9]; int c = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec4 v = a[size_t(y + j) * w + x + i]; if (v.w >= 0) n[c++] = v; }
        size_t q = size_t(y) * w + x; if (c < 3 || a[q].w < 0) continue;
        float best = 1e30f; for (int i = 0; i < c; i++) { float s = 0; for (int j = 0; j < c; j++) s += glm::length(n[i] - n[j]); if (s < best) { best = s; b[q] = n[i]; } }
    }
    return b;
}

static void messeFormen(Messung& m) {
    const int w = m.w, h = m.h; const size_t N = m.f.size();
    std::vector<vec3> d(N); for (size_t i = 0; i < N; i++) d[i] = vec3(m.f[i].deck, 0, 0); d = weich(d, w, h, 1);
    // Verglichen wird das Pigment und wie dicht es liegt, nicht das koernige Bild. w < 0 heisst Papier.
    std::vector<vec4> a(N); for (size_t i = 0; i < N; i++) a[i] = d[i].x < 0.20f || m.f[i].deck < 0.04f ? vec4(0, 0, 0, -1) : vec4(m.f[i].pig.x * 0.8f, m.f[i].pig.y, m.f[i].pig.z, std::min(d[i].x, 0.9f) * 32.f);
    a = entkoernen(entkoernen(a, w, h), w, h);
    std::vector<vec3> rauh(N); for (size_t i = 0; i < N; i++) rauh[i] = vec3(std::abs(m.f[i].deck - d[i].x), 0, 0); rauh = weich(rauh, w, h, 2);   // Geflecht aus Linien ist rauh, eine Flaeche nicht
    std::vector<int> nr(N, -1), st, alle; std::vector<float> groessen; int id = 0, linien = 0; float fest = 0, loecher = 0, geformt = 0, bemalt = 0;
    for (const vec4& v : a) if (v.w >= 0) bemalt += 1;
    for (size_t i0 = 0; i0 < N; i0++) {
        if (nr[i0] >= 0) continue;
        const bool papier = a[i0].w < 0; vec4 sum = a[i0]; float n = 1; int innen = 0, rand = 0; float dicht = 0; nr[i0] = id; st.assign(1, int(i0)); alle.clear();
        while (!st.empty()) {
            int i = st.back(); st.pop_back(); alle.push_back(i); int x = i % w, y = i / w; if (x == 0 || y == 0 || x == w - 1 || y == h - 1) rand++;
            const int nb[4] = { x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, y > 0 ? i - w : -1, y < h - 1 ? i + w : -1 };
            for (int k : nb) {
                if (k < 0 || nr[size_t(k)] >= 0 || (a[size_t(k)].w < 0) != papier) continue;
                if (!papier && (glm::length(a[size_t(k)] - sum / n) > 24.f || glm::length(a[size_t(k)] - a[size_t(i)]) > 17.f)) continue;
                nr[size_t(k)] = id; sum += a[size_t(k)]; n += 1; st.push_back(k);
            }
        }
        for (int i : alle) { int x = i % w, y = i / w; if ((x == 0 || nr[size_t(i - 1)] == id) && (x == w - 1 || nr[size_t(i + 1)] == id) && (y == 0 || nr[size_t(i - w)] == id) && (y == h - 1 || nr[size_t(i + w)] == id)) { innen++; dicht += 1.f - smooth01(0.06f, 0.15f, rauh[size_t(i)].x); } }
        id++; float voll = float(innen) / n;
        if (n < 12) continue;
        if (papier) { if (rand == 0 && n >= 24) loecher += smooth01(15.f, 80.f, n); continue; }     // eingeschlossenes Papier: ein Fenster, ein Gesicht im Umriss
        m.formen++; groessen.push_back(n); float s = smooth01(8.f, 60.f, n) * smooth01(0.08f, 0.42f, voll); fest += s; if (s < 0.3f) linien++;
        if (n >= 40) geformt += dicht * smooth01(0.15f, 0.40f, voll);
    }
    m.fest = fest; m.linien = linien; m.loecher = loecher; m.ruhigeFlaeche = bemalt > 0 ? clamp01(geformt / bemalt * 1.25f) : 0;
    // Rangordnung: ein gutes Bild hat grosse und kleine Formen, Streusel sind alle gleich
    m.rang = 0.75f; if (groessen.size() >= 5) { std::sort(groessen.begin(), groessen.end()); m.rang = smooth01(0.8f, 3.2f, std::log(groessen.back() / groessen[groessen.size() / 2])); }
    m.formenWert = fest + 3.5f * (1.f - std::exp(-float(linien) / 9.f)) + 2.5f * (1.f - std::exp(-loecher / 4.f));
}

static void messeStruktur(Messung& m) {
    const int w = m.w, h = m.h; const size_t N = m.f.size(); std::vector<vec3> a(N); for (size_t i = 0; i < N; i++) a[i] = m.f[i].lab;
    auto glatt = weich(a, w, h, 1), fein = weich(a, w, h, 3), grob = weich(a, w, h, 6); vec3 mittel(0.f); for (vec3 v : a) mittel += v / float(N);
    float sAll = 0, sFein = 0, sGrob = 0;
    for (size_t i = 0; i < N; i++) { vec3 d = glatt[i] - mittel, e = glatt[i] - fein[i], g = grob[i] - mittel; sAll += glm::dot(d, d); sFein += glm::dot(e, e); sGrob += glm::dot(g, g); }
    m.unruhe = std::sqrt(sFein / float(N)); m.tief = clamp01(sGrob / (sAll + float(N) * 6.f));

    // Kanten und ihre Richtung, dazu wie einig sich Nachbarn ueber die Richtung sind
    std::vector<vec3> t(N, vec3(0.f)); std::vector<float> kante(N, 0.f); std::array<float, 8> ri{}; float nk = 0;
    for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
        size_t i = size_t(y) * w + x; vec3 dx = (glatt[i + 1] - glatt[i - 1]) * 0.5f, dy = (glatt[i + w] - glatt[i - w]) * 0.5f;
        t[i] = { glm::dot(dx, dx), glm::dot(dy, dy), glm::dot(dx, dy) }; kante[i] = std::sqrt(t[i].x + t[i].y);
        if (kante[i] > 5.f) { nk += 1; float w2 = 0.5f * std::atan2(2.f * t[i].z, t[i].x - t[i].y); ri[size_t(std::clamp(int((w2 / PI + 0.5f) * 8.f), 0, 7))] += kante[i]; }
    }
    m.kantenAnteil = nk / float(N); m.richtungen = entropie(ri.data(), 8);
    auto tw = weich(t, w, h, 2); float zs = 0, zn = 0;
    for (size_t i = 0; i < N; i++) if (kante[i] > 5.f) { float s = tw[i].x + tw[i].y, d = std::sqrt((tw[i].x - tw[i].y) * (tw[i].x - tw[i].y) + 4.f * tw[i].z * tw[i].z); zs += kante[i] * d / std::max(s, 1e-4f); zn += kante[i]; }
    m.zusammenhang = zn > 0 ? zs / zn : 0;
    m.ordnung = nk < 12 ? 0.25f : clamp01(0.42f * smooth01(0.50f, 0.85f, m.zusammenhang) + 0.40f * m.ruhigeFlaeche + 0.18f * smooth01(0.10f, 0.60f, m.tief));

    // Spiegeln an der Mitte. Der Zeilenmittelwert geht vorher weg, sonst waere jeder Horizont symmetrisch.
    float best = 0; fein = weich(a, w, h, 2);
    std::vector<vec3> v(N); float sv = 0;
    for (int y = 0; y < h; y++) { vec3 z(0.f); for (int x = 0; x < w; x++) z += fein[size_t(y) * w + x] / float(w); for (int x = 0; x < w; x++) { size_t i = size_t(y) * w + x; v[i] = fein[i] - z; sv += glm::dot(v[i], v[i]); } }
    if (sv > float(N) * 9.f) for (int s = -6; s <= 6; s++) {
        float p = 0, q = 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int k = w - 1 - x + s; if (k < 0 || k >= w) continue; const vec3 &A = v[size_t(y) * w + x], &B = v[size_t(y) * w + k]; p += glm::dot(A, B); q += 0.5f * (glm::dot(A, A) + glm::dot(B, B)); }
        best = std::max(best, p / std::max(q, 1.f));
    }
    m.spiegel = smooth01(0.40f, 0.90f, best) * smooth01(0.4f, 2.f, m.formenWert);
}

// ---- Aufteilung ----
static void messeAufbau(Messung& m) {
    const int w = m.w, h = m.h; vec3 mittel(0.f); for (const Feld& f : m.f) mittel += f.lab / float(m.f.size());
    std::array<float, 12> voll{}, los{}; vec2 sd(0.f), sm(0.f); float nd = 0, nm = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const Feld& f = m.f[size_t(y) * w + x]; size_t b = size_t(y * 3 / h) * 4 + size_t(x * 4 / w); vec2 p((float(x) + 0.5f) / float(w), (float(y) + 0.5f) / float(h));
        voll[b] += f.deck; sd += p * f.deck; nd += f.deck; float g = f.deck * (0.3f + glm::length(f.lab - mittel) / 40.f); sm += p * g; nm += g;
        if (x > 0) los[b] += std::min(glm::length(f.lab - m.f[size_t(y) * w + x - 1].lab), 30.f);
        if (y > 0) los[b] += std::min(glm::length(f.lab - m.f[size_t(y - 1) * w + x].lab), 30.f);
    }
    if (nd < 1.f) return;
    std::vector<vec3> a(m.f.size()); for (size_t i = 0; i < a.size(); i++) a[i] = m.f[i].lab;
    a = weich(a, w, h, 3); size_t b = 0;
    for (size_t i = 0; i < a.size(); i++) { float s = glm::length(a[i] - mittel) * m.f[i].deck; if (s > m.blickStark) { m.blickStark = s; b = i; } }
    m.blickX = std::min(int(b) % w * 3 / w, 2); m.blickY = std::min(int(b) / w * 3 / h, 2); float best = 1e9f;
    for (size_t k = 0; k < farbtoene().size(); k++) if (float s = glm::length(rgbZuLab(farbtoene()[k].farbe) - m.f[b].pig); s < best) { best = s; m.blickFarbe = int(k); }
    float gleich = 0; for (const Feld& f : m.f) if (glm::length(f.pig - m.f[b].pig) < 22.f) gleich += f.deck;
    m.blickAnteil = gleich / nd;
    const float je = float(w * h) / 12.f; float belegt = 0, mi = 0, var = 0;
    for (float v : voll) if (v / je > 0.05f) belegt += 1.f / 12.f;
    for (float v : los) mi += v / 12.f;
    for (float v : los) var += (v - mi) * (v - mi) / 12.f;
    vec2 c = sm / nm - 0.5f, d = sd / nd; float gewicht = 1.f - smooth01(0.12f, 0.34f, glm::length(c)), rhythmus = smooth01(0.12f, 0.55f, std::sqrt(var) / std::max(mi, 1e-3f));
    m.aufbau = clamp01(0.28f * smooth01(0.15f, 0.70f, belegt) + 0.24f * gewicht + 0.22f * rhythmus + 0.26f * m.rang);
    m.schief = std::max(std::abs(d.x - 0.5f), std::abs(d.y - 0.5f)) * 2.f; m.ortX = d.x < 0.4f ? 0 : d.x > 0.6f ? 2 : 1; m.ortY = d.y < 0.4f ? 0 : d.y > 0.6f ? 2 : 1;
}

// ---- Arbeitsweise aus dem Protokoll der Striche ----
static void messeArbeit(const Leinwand& l, Messung& m) {
    if (l.log().empty()) return;
    const float diag = std::sqrt(float(l.w()) * l.w() + float(l.h()) * l.h()), flaeche = float(l.w()) * l.h();
    float hek = 0, kri = 0, eil = 0, ges = 0; std::array<float, 5> lang{}, dick{}; std::array<float, 6> zeug{}; std::array<float, 6> richt{}; std::vector<vec3> pal; std::vector<float> palN;
    for (const StrichLog& s : l.log()) {
        const bool malt = maltFarbe(s.werkzeug);
        // Zeit zaehlt nur so weit, wie der Stift dabei auch gewandert ist
        m.arbeit += std::min(s.dauer, s.laenge / 30.f + 0.25f); m.weg += s.laenge; m.kehren += s.kehren;
        if (s.laenge < diag * 0.12f) m.kurze++;
        vec2 g = s.hi - s.lo; float kasten = (g.x + 2.f * s.radius) * (g.y + 2.f * s.radius), v = s.dauer > 0.02f ? s.laenge / s.dauer : 4000.f, h = 0;
        if (malt) {
            float dicht = s.laenge * 2.f * s.radius / std::max(kasten, 1.f);      // unter 1 bleiben Loecher: es ist keine gefuellte Flaeche
            float viel = smooth01(2.f, 8.f, float(s.kehren));
            float wirr = viel * smooth01(0.07f, 0.30f, kasten / flaeche) * (1.f - smooth01(0.70f, 1.25f, dicht)) * smooth01(250.f, 800.f, v) * smooth01(1.5f, 5.f, s.laenge / diag);
            float eile = viel * smooth01(1500.f, 3200.f, v); h = std::max(wirr, 0.7f * eile);
            hek += h * s.laenge; kri += wirr * s.laenge; eil += eile * s.laenge; ges += s.laenge;
        }
        if (malt && s.laenge > 6.f) m.ruhigeStriche += 1.f - h;
        m.striche += (malt ? 1.f : 0.6f) * (1.f - 0.7f * h) * smooth01(0.f, 12.f, s.laenge + s.radius * 2.f);
        lang[size_t(s.laenge < diag * 0.03f ? 0 : s.laenge < diag * 0.09f ? 1 : s.laenge < diag * 0.24f ? 2 : s.laenge < diag * 0.7f ? 3 : 4)] += 1;
        zeug[size_t(std::min(std::max(s.werkzeug, 0), 5))] += 1; dick[size_t(s.radius < 4 ? 0 : s.radius < 8 ? 1 : s.radius < 14 ? 2 : s.radius < 24 ? 3 : 4)] += 1;
        vec2 e = s.bis - s.von; if (glm::length(e) > 6.f) { float w = std::atan2(e.y, e.x) / PI; w -= std::floor(w); richt[size_t(std::clamp(int(w * 6.f), 0, 5))] += 1; }
        if (malt) { vec3 c = rgbZuLab(s.farbe); size_t k = 0; for (; k < pal.size(); k++) if (glm::length(pal[k] - c) < 11.f) break; if (k == pal.size()) { pal.push_back(c); palN.push_back(0); } palN[k] += 1; }
    }
    m.arbeit = std::min(m.arbeit, l.aktivSekunden());
    if (ges > 0) { m.hektik = hek / ges; m.wirr = kri / ges; m.eile = eil / ges; }
    float fv = palN.size() > 1 ? clamp01((wirksam(palN.data(), int(palN.size())) - 1.f) / 3.5f) : 0.f, zv = clamp01((wirksam(zeug.data(), 6) - 1.f) / 1.2f);
    m.vielfalt = clamp01((0.30f * entropie(lang.data(), 5) + 0.22f * entropie(richt.data(), 6) + 0.16f * entropie(dick.data(), 5) + 0.20f * fv + 0.12f * zv) * 1.35f) * clamp01(float(l.log().size()) / 10.f);
}

Messung messe(const Leinwand& l) {
    Messung m; if (l.rgba().empty()) return m;
    verkleinern(l, m); messeFarben(l, m); messeFormen(m); messeStruktur(m); messeAufbau(m); messeArbeit(l, m);
    // Kreuz und quer ohne Flaechen ist Chaos; schnell gefuellte Flaechen sind es nur, wenn auch das Bild wirr aussieht
    m.chaos = clamp01(m.wirr * (1.f - 0.55f * smooth01(0.35f, 0.75f, m.ruhigeFlaeche)) + 0.7f * m.eile * (1.f - smooth01(0.20f, 0.55f, m.ordnung)));
    m.chaos *= 1.f - 0.6f * smooth01(5.f, 18.f, m.ruhigeStriche);        // neben viel sorgfaeltiger Arbeit stoert ein wilder Himmel nicht
    m.formenWert *= 1.f - 0.8f * m.chaos;
    return m;
}
