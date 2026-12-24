// Farbe auf dreidimensionalen Sachen. Ein Strich, der nur halb getroffen ist, wird an der Pinselkante zerschnitten: so bleibt der Rand sauber.
#include "world/Topf.h"

static vec3 aufStrich(const Stroke& s, float t) { return glm::mix(glm::mix(s.a, s.b, t), glm::mix(s.b, s.c, t), t); }      // wie im Strichshader
static Stroke stueck(const Stroke& s, float t0, float t1) {
    Stroke n = s; n.a = aufStrich(s, t0); n.c = aufStrich(s, t1); n.b = aufStrich(s, (t0 + t1) * .5f) * 2.f - (n.a + n.c) * .5f; n.seed = s.seed + t0 * 7.3f; return n;
}
void Malgeo::fertig(const std::vector<TeilMarke>& marken) {
    auto nummer = [&](const TeilMarke& m) -> uint8_t { if (m.name.empty()) return ZU; for (size_t i = 0; i < namen.size(); i++) if (namen[i] == m.name) return uint8_t(i | (m.glanz ? GLANZ : 0)); namen.push_back(m.name); return uint8_t((namen.size() - 1) | (m.glanz ? GLANZ : 0)); };
    st.assign(g.strokes.size(), 0); std::vector<uint8_t> vt0(g.solids.size(), 0); if (marken.empty() || marken[0].striche || marken[0].ecken) namen.push_back("Alles");
    for (size_t i = 0; i < marken.size(); i++) { const uint8_t n = nummer(marken[i]); const size_t s1 = i + 1 < marken.size() ? marken[i + 1].striche : st.size(), v1 = i + 1 < marken.size() ? marken[i + 1].ecken : vt0.size(); for (size_t k = marken[i].striche; k < s1; k++) st[k] = n; for (size_t k = marken[i].ecken; k < v1; k++) vt0[k] = n; }
    // Breite Striche laengs teilen: je schmaler, desto feiner wird die Kante der Farbe
    { std::vector<Stroke> s; std::vector<uint8_t> t; for (size_t i = 0; i < g.strokes.size(); i++) { const Stroke& q = g.strokes[i]; const int n = Kind(q.kind) != Kind::Fill || st[i] == ZU || glm::length(q.c - q.a) < q.width ? 1 : std::clamp(int(std::ceil(q.width / .020f)), 1, 3); const vec3 quer = glm::cross(q.n, q.c - q.a); const float l = glm::length(quer); if (n == 1 || l < 1e-7f) { s.push_back(q); t.push_back(st[i]); continue; }
        for (int k = 0; k < n; k++) { Stroke f = q; const vec3 d = quer / l * (q.width * ((float(k) + .5f) / float(n) - .5f)); f.a += d; f.b += d; f.c += d; f.width = q.width * 1.45f / float(n); f.seed = q.seed + float(k) * 13.7f; s.push_back(f); t.push_back(st[i]); } } g.strokes = std::move(s); st = std::move(t); }
    // Grosse Dreiecke teilen, sonst verlaeuft die Farbe zwischen den Ecken
    std::vector<SolidVertex> fein; vt.clear(); auto mitte = [](const SolidVertex& a, const SolidVertex& b) { SolidVertex m = a; m.p = (a.p + b.p) * .5f; const vec3 n = a.n + b.n; m.n = glm::length(n) > 1e-6f ? glm::normalize(n) : a.n; return m; };
    std::function<void(const SolidVertex&, const SolidVertex&, const SolidVertex&, uint8_t, int)> teile = [&](const SolidVertex& a, const SolidVertex& b, const SolidVertex& c, uint8_t n, int tiefe) {
        const float x = glm::length(a.p - b.p), y = glm::length(b.p - c.p), z = glm::length(c.p - a.p), l = std::max({ x, y, z });
        if (l < .07f || tiefe > 9) { for (auto* p : { &a, &b, &c }) { fein.push_back(*p); vt.push_back(n); } return; }
        if (l == x) { auto m = mitte(a, b); teile(a, m, c, n, tiefe + 1); teile(m, b, c, n, tiefe + 1); } else if (l == y) { auto m = mitte(b, c); teile(a, b, m, n, tiefe + 1); teile(a, m, c, n, tiefe + 1); } else { auto m = mitte(c, a); teile(a, b, m, n, tiefe + 1); teile(m, b, c, n, tiefe + 1); }
    };
    for (size_t i = 0; i + 2 < g.solids.size(); i += 3) teile(g.solids[i], g.solids[i + 1], g.solids[i + 2], vt0[i], 0);
    g.solids = std::move(fein); so.clear(); vo.clear(); for (auto& s : g.strokes) so.push_back(s.rgba); for (auto& v : g.solids) vo.push_back(v.rgba); sm.assign(st.size(), 0);
}
bool Malgeo::nurStriche(int teil) const { for (uint8_t t : vt) if ((t & 63) == teil && t != ZU) return false; return true; }

bool tupfe(Malgeo& m, const Tupfer& t) {
    const bool weg = t.f.x < 0, ganz = t.r <= 0; bool neu = false; auto dran = [&](uint8_t k) { return k != Malgeo::ZU && (t.teil < 0 || (k & 63) == t.teil); };
    auto farbe = [&](uint32_t alt, uint32_t urspruenglich, uint8_t teil, float z) {      // Glanz und Schatten bleiben, nur in der neuen Farbe
        if (weg) return urspruenglich; vec3 f = t.f * (.93f + .14f * hashF(uint32_t(std::abs(z) * 977.f) + 5u));
        if (teil & Malgeo::GLANZ) { const float h = float(urspruenglich & 255u) * .3f + float((urspruenglich >> 8) & 255u) * .5f + float((urspruenglich >> 16) & 255u) * .2f; f = h > 140.f ? glm::mix(t.f, vec3(1), .5f) : t.f * .6f; }
        return (packRgba(glm::clamp(f, vec3(0), vec3(1)), 0.f) & 0x00FFFFFFu) | (alt & 0xFF000000u);
    };
    const size_t n = m.g.strokes.size(); for (size_t i = 0; i < n; i++) {
        if (!dran(m.st[i])) continue; const Stroke s = m.g.strokes[i]; const uint32_t f = farbe(s.rgba, m.so[i], m.st[i], s.seed);
        float t0 = 0, t1 = 1; if (!ganz) {
            const float lang = glm::length(s.a - s.c); if (glm::length(aufStrich(s, .5f) - t.p) > t.r + lang) continue;
            t0 = 2; t1 = -1; for (int k = 0; k <= 12; k++) { const float q = float(k) / 12.f; if (glm::length(aufStrich(s, q) - t.p) < t.r) { t0 = std::min(t0, q); t1 = std::max(t1, q); } } if (t1 < 0) continue;
            t0 = std::max(0.f, t0 - .04f); t1 = std::min(1.f, t1 + .04f); const float klein = std::max(s.width * .75f, .012f) / std::max(lang, 1e-4f); if (t0 < klein) t0 = 0; if (1 - t1 < klein) t1 = 1; if (t1 - t0 < klein) continue;
        }
        const uint8_t gemalt = weg ? 0 : 1; if (m.sm[i] == gemalt && (s.rgba & 0xFFFFFFu) == (f & 0xFFFFFFu)) continue; neu = true;
        const uint32_t so = m.so[i]; const uint8_t st = m.st[i], sm = m.sm[i]; auto dazu = [&](const Stroke& q) { m.g.strokes.push_back(q); m.so.push_back(so); m.st.push_back(st); m.sm.push_back(sm); };
        if (t0 > 0) dazu(stueck(s, 0, std::min(1.f, t0 + .02f))); if (t1 < 1) dazu(stueck(s, std::max(0.f, t1 - .02f), 1));
        const float r = (t1 - t0) * .10f; Stroke q = t0 > 0 || t1 < 1 ? stueck(s, std::max(0.f, t0 - r), std::min(1.f, t1 + r)) : s; q.seed = s.seed; q.rgba = f; m.g.strokes[i] = q; m.sm[i] = gemalt;
    }
    for (size_t i = 0; i < m.g.solids.size(); i++) if (dran(m.vt[i])) { SolidVertex& v = m.g.solids[i]; if (ganz || glm::length(v.p - t.p) < t.r) { const uint32_t f = weg ? m.vo[i] : (packRgba(t.f * .86f, 0.f) & 0x00FFFFFFu) | (v.rgba & 0xFF000000u); neu |= f != v.rgba; v.rgba = f; } }
    return neu;
}
float Malgeo::anteil(std::vector<Tupfer>* farben) const {
    float da = 0, alle = 0; for (size_t i = 0; i < g.strokes.size(); i++) { if (st[i] == ZU) continue; const Stroke& s = g.strokes[i]; const float f = glm::length(s.a - s.c) * s.width; alle += f; if (!sm[i]) continue; da += f; if (!farben || (st[i] & GLANZ)) continue;
        const vec3 c = vec3(float(s.rgba & 255u), float((s.rgba >> 8) & 255u), float((s.rgba >> 16) & 255u)) / 255.f; Tupfer* q = nullptr; for (auto& k : *farben) if (glm::length(k.f / std::max(.01f, glm::length(k.f)) - c / std::max(.01f, glm::length(c))) < .14f && std::abs(glm::length(k.f) - glm::length(c)) < .30f) q = &k; if (q) q->r += f; else farben->push_back({ s.b, f, c }); }
    if (farben) { std::erase_if(*farben, [&](const Tupfer& q) { return q.r < da * .04f; }); for (auto& q : *farben) q.r = std::sqrt(q.r); }      // winzige Reste zaehlen nicht als Farbe
    return da / std::max(alle, 1e-6f);
}
