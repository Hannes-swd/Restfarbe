#include "art/Foto.h"
#include <algorithm>

const char* filterName(Filter f) { static const char* N[] = { "Ohne", "Schwarzweiß", "Umrisse", "Wenig Farben", "Warm", "Kalt", "Kräftig" }; return N[std::clamp(int(f), 0, int(Filter::ANZAHL) - 1)]; }

FotoBild zuschneiden(const FotoBild& b, vec4 r) {
    if (b.leer()) return b; FotoBild a; const int x0 = std::clamp(int(r.x * float(b.w) + .5f), 0, b.w - 2), y0 = std::clamp(int(r.y * float(b.h) + .5f), 0, b.h - 2);
    a.w = std::clamp(int(r.z * float(b.w) + .5f), 2, b.w - x0); a.h = std::clamp(int(r.w * float(b.h) + .5f), 2, b.h - y0); a.px.resize(size_t(a.w) * size_t(a.h) * 4);
    for (int y = 0; y < a.h; y++) std::copy_n(b.px.begin() + ptrdiff_t((size_t(y + y0) * size_t(b.w) + size_t(x0)) * 4), size_t(a.w) * 4, a.px.begin() + ptrdiff_t(size_t(y) * size_t(a.w) * 4));
    return a;
}

FotoBild verkleinern(const FotoBild& b, int gross) {
    const int lang = std::max(b.w, b.h); if (b.leer() || lang <= gross) return b;
    FotoBild a; a.w = std::max(2, int(int64_t(b.w) * gross / lang)); a.h = std::max(2, int(int64_t(b.h) * gross / lang)); a.px.resize(size_t(a.w) * size_t(a.h) * 4);
    for (int y = 0; y < a.h; y++) for (int x = 0; x < a.w; x++) {
        const int x0 = int(int64_t(x) * b.w / a.w), x1 = std::max(x0 + 1, int(int64_t(x + 1) * b.w / a.w)), y0 = int(int64_t(y) * b.h / a.h), y1 = std::max(y0 + 1, int(int64_t(y + 1) * b.h / a.h)); uint32_t s[4]{}, n = 0;
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++, n++) for (int k = 0; k < 4; k++) s[k] += b.px[(size_t(j) * size_t(b.w) + size_t(i)) * 4 + size_t(k)];
        for (int k = 0; k < 4; k++) a.px[(size_t(y) * size_t(a.w) + size_t(x)) * 4 + size_t(k)] = uint8_t(s[k] / n);
    }
    return a;
}

// Weichzeichnen mit laufender Summe, dreimal hintereinander sieht das aus wie eine Glocke
static void weich(std::vector<vec3>& f, int w, int h, int r) {
    if (r < 1) return; std::vector<vec3> t(f.size()); const float n = 1.f / float(2 * r + 1);
    for (int q = 0; q < 3; q++) {
        for (int y = 0; y < h; y++) { const vec3* z = &f[size_t(y) * size_t(w)]; vec3 s(0); for (int i = -r; i <= r; i++) s += z[std::clamp(i, 0, w - 1)]; for (int x = 0; x < w; x++) { t[size_t(y) * size_t(w) + size_t(x)] = s * n; s += z[std::min(x + r + 1, w - 1)] - z[std::max(x - r, 0)]; } }
        for (int x = 0; x < w; x++) { auto z = [&](int y) -> const vec3& { return t[size_t(std::clamp(y, 0, h - 1)) * size_t(w) + size_t(x)]; }; vec3 s(0); for (int i = -r; i <= r; i++) s += z(i); for (int y = 0; y < h; y++) { f[size_t(y) * size_t(w) + size_t(x)] = s * n; s += z(y + r + 1) - z(y - r); } }
    }
}

// Die Welt ist mit Kreide gemalt, ueberall sind kleine Kanten. Darum erst weich machen, dann nur den Grat der staerksten Kanten behalten.
std::vector<float> umrisse(const FotoBild& b) {
    const size_t n = size_t(b.w) * size_t(b.h); std::vector<float> aus(n, 0.f); if (b.leer()) return aus; const int w = b.w, h = b.h;
    std::vector<vec3> f(n); for (size_t i = 0; i < n; i++) { const vec3 c = glm::sqrt(vec3(b.px[i * 4], b.px[i * 4 + 1], b.px[i * 4 + 2]) / 255.f); const float l = glm::dot(c, vec3(.3f, .59f, .11f)); f[i] = vec3(l * 1.3f, (c.r - c.g) * .9f, (c.g - c.b) * .7f); }
    weich(f, w, h, std::max(1, int(float(std::max(w, h)) / 420.f + .5f)));
    std::vector<vec2> g(n, vec2(0)); std::vector<float> m(n, 0.f);
    for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
        const size_t i = size_t(y) * size_t(w) + size_t(x), o = i - size_t(w), u = i + size_t(w); const vec3 gx = (f[o + 1] - f[o - 1]) + (f[i + 1] - f[i - 1]) * 2.f + (f[u + 1] - f[u - 1]), gy = (f[u - 1] - f[o - 1]) + (f[u] - f[o]) * 2.f + (f[u + 1] - f[o + 1]);
        const float a = glm::dot(gx, gx), d = glm::dot(gy, gy), c = glm::dot(gx, gy), w2 = .5f * std::atan2(2 * c, a - d); g[i] = vec2(std::cos(w2), std::sin(w2)); m[i] = std::sqrt(std::max(0.f, .5f * (a + d + std::sqrt((a - d) * (a - d) + 4 * c * c))));
    }
    std::vector<float> s(m); auto rang = [&](float p) { auto q = s.begin() + ptrdiff_t(float(n - 1) * p); std::nth_element(s.begin(), q, s.end()); return *q; }; const float hoch = std::max(rang(.94f), .035f), tief = std::max(rang(.82f), .02f);
    std::vector<uint8_t> grat(n, 0); std::vector<size_t> stapel;
    for (int y = 2; y < h - 2; y++) for (int x = 2; x < w - 2; x++) {
        const size_t i = size_t(y) * size_t(w) + size_t(x); if (m[i] < tief) continue; const int dx = int(std::round(g[i].x)), dy = int(std::round(g[i].y)); const ptrdiff_t d = ptrdiff_t(dy) * w + dx;
        if (m[i] >= m[size_t(ptrdiff_t(i) + d)] && m[i] > m[size_t(ptrdiff_t(i) - d)]) grat[i] = 1;
    }
    // Zusammenhaengende Linien suchen: es bleibt nur, was irgendwo stark und lang genug ist
    const size_t lang = size_t(std::max(w, h)) / 28; std::vector<size_t> linie;
    for (size_t i = 0; i < n; i++) if (grat[i] == 1) {
        stapel.assign(1, i); grat[i] = 2; linie.clear(); size_t stark = 0;
        while (!stapel.empty()) { const size_t k = stapel.back(); stapel.pop_back(); linie.push_back(k); stark += m[k] >= hoch; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { const size_t q = size_t(ptrdiff_t(k) + ptrdiff_t(y) * w + x); if (grat[q] == 1) { grat[q] = 2; stapel.push_back(q); } } }
        if (linie.size() < lang || stark * 4 < linie.size()) continue;
        for (size_t k : linie) { const float v = .55f + .45f * smooth01(tief, hoch * 1.6f, m[k]); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { float& q = aus[size_t(ptrdiff_t(k) + ptrdiff_t(y) * w + x)]; q = std::max(q, v * (x && y ? .35f : x || y ? .65f : 1.f)); } }
    }
    return aus;
}

FotoBild linienBild(const FotoBild& b, vec3 c) {
    FotoBild a; if (b.leer()) return b; a.w = b.w; a.h = b.h; a.px.resize(b.px.size()); const auto u = umrisse(b); const glm::u8vec3 f(glm::clamp(c, vec3(0.f), vec3(1.f)) * 255.f);
    for (size_t i = 0; i < u.size(); i++) { a.px[i * 4] = f.r; a.px[i * 4 + 1] = f.g; a.px[i * 4 + 2] = f.b; a.px[i * 4 + 3] = uint8_t(clamp01(u[i]) * 255.f); } return a;
}

FotoBild filtern(const FotoBild& b, Filter art) {
    if (b.leer() || art == Filter::Ohne) return b; FotoBild a = b; const size_t n = size_t(b.w) * size_t(b.h); auto lies = [&](size_t i) { return vec3(b.px[i * 4], b.px[i * 4 + 1], b.px[i * 4 + 2]) / 255.f; }; auto setz = [&](size_t i, vec3 c) { c = glm::clamp(c, vec3(0.f), vec3(1.f)); for (int k = 0; k < 3; k++) a.px[i * 4 + size_t(k)] = uint8_t(c[k] * 255.f + .5f); };
    auto hell = [](vec3 c) { return glm::dot(c, vec3(.3f, .59f, .11f)); };
    // Helligkeit strecken, damit auch Nachtfotos zu gebrauchen sind
    std::vector<uint32_t> hist(256, 0); for (size_t i = 0; i < n; i++) hist[size_t(std::clamp(int(hell(lies(i)) * 255.f), 0, 255))]++; float lo = 0, hi = 1; { size_t s = 0; for (int i = 0; i < 256; i++) { s += hist[size_t(i)]; if (s < n / 50) lo = float(i) / 255.f; if (s < n - n / 50) hi = float(i + 1) / 255.f; } } const float sp = 1.f / std::max(.12f, hi - lo);
    if (art == Filter::Umrisse) { const auto u = umrisse(b); for (size_t i = 0; i < n; i++) setz(i, glm::mix(vec3(.93f, .90f, .83f), vec3(.10f, .09f, .13f), u[i])); return a; }
    if (art == Filter::WenigFarben) {      // sechs Toene aus dem Bild selbst, wie sechs Kreiden
        std::vector<vec3> f(n); for (size_t i = 0; i < n; i++) f[i] = lies(i); weich(f, b.w, b.h, std::max(1, std::max(b.w, b.h) / 300)); constexpr int K = 6; vec3 m[K]; const size_t schritt = std::max<size_t>(1, n / 20000);
        for (int k = 0; k < K; k++) { const float z = lo + (hi - lo) * (float(k) + .5f) / K; float best = 9; for (size_t i = 0; i < n; i += schritt) { const float d = std::abs(hell(f[i]) - z) - .25f * (glm::max(f[i].r, glm::max(f[i].g, f[i].b)) - glm::min(f[i].r, glm::min(f[i].g, f[i].b))) * float(k & 1); if (d < best) { best = d; m[k] = f[i]; } } }
        auto naechster = [&](vec3 c) { int w = 0; float best = 1e9f; for (int k = 0; k < K; k++) { const vec3 d = c - m[k]; const float q = glm::dot(d, d); if (q < best) { best = q; w = k; } } return w; };
        for (int r = 0; r < 12; r++) { vec3 s[K]{}; float z[K]{}; for (size_t i = 0; i < n; i += schritt) { const int k = naechster(f[i]); s[k] += f[i]; z[k] += 1; } for (int k = 0; k < K; k++) if (z[k] > 0) m[k] = s[k] / z[k]; }
        for (size_t i = 0; i < n; i++) { const vec3 c = m[naechster(f[i])]; setz(i, (c - lo) * glm::mix(1.f, sp, .5f) + lo * .5f); } return a;
    }
    for (size_t i = 0; i < n; i++) {
        vec3 c = lies(i); float l = hell(c);
        switch (art) {
        case Filter::Schwarzweiss: c = vec3((l - lo) * sp); break;
        case Filter::Warm: c = glm::mix(c, vec3(l), .15f) * vec3(1.18f, 1.02f, .78f) + vec3(.05f, .025f, 0); break;
        case Filter::Kalt: c = glm::mix(c, vec3(l), .20f) * vec3(.80f, .98f, 1.24f) + vec3(0, .012f, .05f); break;
        default: c = (c - lo) * glm::mix(1.f, sp, .75f); l = hell(c); c = l + (c - l) * 1.5f; break;
        }
        setz(i, c);
    }
    return a;
}
