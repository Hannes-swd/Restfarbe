#include "gfx/Schrift.h"
#include <array>
#include <cstdlib>
#include <string_view>
#include <unordered_map>

// Die Handschrift: jemand schreibt zuegig mit Kreide. Schmale Buchstaben, grosse Mittelhoehe,
// Querstriche steigen nach rechts an, z und 7 haben den deutschen Querstrich.
// Einheiten: Grossbuchstabe = 100, Mittelhoehe = 64, Grundlinie = 0, Unterlaenge = -34, y nach oben.
// "x,y x,y ..." = Punkte, durch die der Stift weich laeuft. '!' = Ecke, '|' = Stift abheben, '*' davor = Punkt.
namespace {

struct Eintrag { char32_t cp; const char* zug; };
const Eintrag ZEICHEN[] = {
    // Kleinbuchstaben
    { U'a', "41,53 27,64 10,54 3,30 10,6 22,1 34,13 41,36 | 44,64 43,20 47,4 55,3" },
    { U'b', "5,108 4,2 | 4,34 14,56 28,63 42,52 45,30 37,8 22,0 4,9" },
    { U'c', "41,52 27,64 10,54 3,31 11,8 26,0 42,9" },
    { U'd', "41,53 27,64 10,54 3,30 10,6 22,1 34,13 41,36 | 45,108 43,20 47,4 55,3" },
    { U'e', "5,32 42,37! 40,54 25,64 9,54 3,31 11,8 26,0 43,9" },
    { U'f', "40,102 30,109 19,98 17,75 16,0 | 2,62 34,66" },
    { U'g', "41,53 27,64 10,54 3,31 10,8 22,3 34,15 41,37 | 44,64 43,8 38,-19 23,-33 3,-24" },
    { U'h', "5,108 4,0 | 5,34 15,55 28,63 39,54 42,37 41,0" },
    { U'i', "5,63 5,0 | *5,86 7,91" },
    { U'j', "12,63 12,-10 5,-30 -10,-29 | *12,86 14,91" },
    { U'k', "5,108 4,0 | 39,62 6,27 | 16,37 43,0" },
    { U'l', "5,108 4,20 9,3 20,3" },
    { U'm', "5,63 5,0 | 5,34 13,55 24,63 33,54 36,37 35,0 | 36,34 44,55 55,63 65,54 68,37 67,0" },
    { U'n', "5,63 5,0 | 5,34 15,55 28,63 39,54 42,37 41,0" },
    { U'o', "28,64 10,55 3,31 10,7 25,0 40,9 46,33 38,57 21,64" },
    { U'p', "5,63 4,-34 | 5,36 14,56 28,63 42,52 45,30 37,8 23,0 5,9" },
    { U'q', "41,53 27,64 10,54 3,31 10,8 22,3 34,15 41,37 | 44,64 43,-34! 54,-24" },
    { U'r', "5,63 5,0 | 5,32 12,52 22,62 33,59" },
    { U's', "36,54 22,64 8,56 9,42 22,34 36,23 35,8 20,0 3,8" },
    { U't', "18,92 16,21 21,4 34,4 | 2,62 35,66" },
    { U'u', "4,63 4,24 9,5 20,0 32,9 42,32 | 43,63 42,18 46,4 54,3" },
    { U'v', "3,63 20,0! 38,64" },
    { U'w', "3,63 16,0! 31,50! 46,0! 61,64" },
    { U'x', "4,62 39,0 | 37,63 2,0" },
    { U'y', "4,63 21,9 | 40,64 21,9 8,-22 -6,-31" },
    { U'z', "4,61 38,63! 2,1! 41,3 | 9,31 34,34" },
    { U'ß', "4,-30 5,60 10,93 24,107 38,95 36,76 21,60! 40,51 47,29 38,6 20,1" },
    // Grossbuchstaben
    { U'A', "2,0 30,101! 56,0 | 11,31 49,35" },
    { U'B', "6,99 4,0 | 3,97 26,101 43,88 41,66 27,54 7,51! 37,49 53,33 50,13 32,1 3,0" },
    { U'C', "53,84 36,101 15,86 4,50 14,14 34,0 55,14" },
    { U'D', "6,99 5,0 | 2,97 28,98 50,79 57,49 47,17 26,1 3,0" },
    { U'E', "46,100 6,97! 4,1! 48,3 | 5,50 38,54" },
    { U'F', "47,100 6,97! 5,0 | 6,49 38,53" },
    { U'G', "53,85 36,101 15,87 4,50 13,14 32,0 50,9 55,41! 33,39" },
    { U'H', "6,100 4,0 | 52,101 51,0 | 5,49 52,53" },
    { U'I', "5,101 5,0" },
    { U'J', "14,98 35,100! 34,24 26,4 13,0 1,13" },
    { U'K', "6,100 4,0 | 50,101 6,42 | 17,53 54,0" },
    { U'L', "6,100 4,2! 44,4" },
    { U'M', "3,0 10,100! 36,30! 62,100! 70,0" },
    { U'N', "5,0 7,100! 50,1! 53,101" },
    { U'O', "35,101 13,90 3,50 13,11 33,0 54,11 63,51 53,90 27,101" },
    { U'P', "6,100 5,0 | 3,97 30,102 50,86 48,61 31,46 6,44" },
    { U'Q', "35,101 13,90 3,50 13,11 33,0 54,11 63,51 53,90 27,101 | 38,24 66,-8" },
    { U'R', "6,100 5,0 | 3,97 30,102 49,87 47,63 31,48 6,45 | 27,46 55,0" },
    { U'S', "48,86 30,101 10,90 10,68 28,53 48,38 50,14 28,0 4,13" },
    { U'T', "1,97 56,101 | 29,99 27,0" },
    { U'U', "5,100 5,34 13,8 29,0 45,9 52,36 53,101" },
    { U'V', "2,100 27,0! 54,101" },
    { U'W', "2,100 19,0! 40,72! 60,0! 80,101" },
    { U'X', "4,100 52,0 | 51,101 2,0" },
    { U'Y', "2,100 27,49 | 53,101 27,49! 26,0" },
    { U'Z', "5,97 51,100! 2,2! 54,4 | 12,48 43,53" },
    // Ziffern
    { U'0', "28,99 10,87 4,50 11,11 26,0 41,11 47,50 41,88 22,99" },
    { U'1', "3,70 25,99! 24,0" },
    { U'2', "6,78 17,97 33,97 42,78 33,52 3,2! 47,4" },
    { U'3', "7,88 24,100 41,86 36,62 17,53! 40,46 47,24 36,4 18,0 3,12" },
    { U'4', "30,99 4,34! 50,37 | 37,60 35,0" },
    { U'5', "43,99 12,96! 9,54! 28,60 45,45 44,17 26,0 4,9" },
    { U'6', "38,97 18,78 6,44 9,12 25,0 41,9 45,32 32,50 15,46 6,28" },
    { U'7', "5,96 46,98! 18,0 | 14,48 40,52" },
    { U'8', "41,86 27,100 12,90 13,70 27,55 44,35 41,9 25,0 8,9 8,33 24,52 39,68 41,86" },
    { U'9', "43,73 34,55 18,52 6,68 11,91 26,99 41,88 44,66 38,28 21,0" },
    // Satzzeichen
    { U'.', "*6,3 8,5" },
    { U',', "9,7 8,-5 2,-18" },
    { U':', "*6,3 8,5 | *7,46 9,48" },
    { U';', "9,7 8,-5 2,-18 | *8,46 10,48" },
    { U'!', "7,101 6,32 | *6,3 8,5" },
    { U'?', "3,82 14,99 32,98 41,80 33,60 21,47 20,30 | *19,3 21,5" },
    { U'\'', "5,105 4,80" },
    { U'"', "5,105 4,80 | 20,106 19,81" },
    { U'„', "8,8 7,-4 1,-17 | 24,8 23,-4 17,-17" },
    { U'“', "9,105 2,94 3,80 | 25,106 18,95 19,81" },
    { U'”', "6,105 7,94 1,80 | 22,106 23,95 17,81" },
    { U'‚', "8,8 7,-4 1,-17" },
    { U'‘', "9,105 2,94 3,80" },
    { U'’', "6,105 7,94 1,80" },
    { U'-', "3,36 28,39" },
    { U'–', "2,36 50,40" },
    { U'—', "2,36 84,41" },
    { U'…', "*6,3 8,5 | *28,3 30,5 | *50,3 52,5" },
    { U'(', "22,108 8,84 3,46 8,6 21,-18" },
    { U')', "2,108 16,84 20,46 15,6 2,-18" },
    { U'/', "2,-8 38,106" },
    { U'+', "4,38 46,41 | 25,61 24,18" },
    { U'=', "5,50 46,53 | 4,28 46,31" },
    { U'*', "18,103 17,66 | 2,92 33,77 | 33,94 2,75" },
    { U'%', "17,96 5,87 5,68 16,60 28,70 27,89 14,96 | 63,99 14,0 | 60,38 48,29 48,9 59,0 71,11 70,31 57,38" },
    { U'&', "60,0 17,62 11,84 24,100 38,86 30,62 9,40 4,18 19,0 39,8 56,40" },
    { U'€', "56,86 40,100 21,88 12,50 21,13 38,0 57,11 | 1,60 45,64 | 0,39 41,42" },
    { U'#', "19,94 10,4 | 43,96 34,5 | 2,63 53,67 | 0,31 50,35" },
    { U'<', "40,66 5,38! 41,9" },
    { U'>', "5,66 41,38! 4,9" },
    { U'°', "15,104 5,96 5,83 15,76 25,84 24,97 12,104" },
    { U'·', "*6,40 8,42" },
    // Zugaben fuer Namen und Zitate
    { U'»', "3,56 18,32! 3,8 | 22,56 37,32! 22,8" },
    { U'«', "18,56 3,32! 18,8 | 37,56 22,32! 37,8" },
    { U'×', "6,56 38,18 | 38,57 5,19" },
    { U'_', "0,-12 50,-10" },
    { U'[', "18,108 4,107! 4,-16! 18,-16" },
    { U']', "2,108 16,107! 16,-16! 2,-16" },
    { U'ł', "8,108 7,20 12,3 23,3 | 0,50 21,66" },
    { U'Ł', "10,100 8,2! 48,4 | 0,42 28,60" },
};
// Buchstabe mit Zeichen darueber
struct Aufsatz { char32_t cp, basis; const char* zug; };
#define UMLAUT_K(a, b) "*" a " | *" b
const Aufsatz AUFSATZ[] = {
    { U'ä', U'a', "*13,85 15,92 | *38,87 40,94" },
    { U'ö', U'o', "*12,85 14,92 | *37,87 39,94" },
    { U'ü', U'u', "*11,85 13,92 | *36,87 38,94" },
    { U'Ä', U'A', "*12,108 14,115 | *47,110 49,117" },
    { U'Ö', U'O', "*20,116 22,123 | *46,118 48,125" },
    { U'Ü', U'U', "*16,112 18,119 | *42,114 44,121" },
    { U'ń', U'n', "20,80 34,95" }, { U'ñ', U'n', "9,84 19,91 28,85 38,92" },
    { U'é', U'e', "19,80 33,95" }, { U'è', U'e', "31,79 15,94" }, { U'ê', U'e', "10,81 24,95! 38,82" },
    { U'á', U'a', "19,80 33,95" }, { U'à', U'a', "31,79 15,94" },
    { U'ó', U'o', "20,80 34,95" }, { U'ś', U's', "16,80 30,95" }, { U'ć', U'c', "18,80 32,95" }, { U'ź', U'z', "16,80 30,95" },
    { U'ż', U'z', "*21,85 23,91" }, { U'ę', U'e', "31,0 25,-12 31,-22 40,-20" }, { U'ą', U'a', "50,3 45,-10 50,-20 59,-18" },
};
#undef UMLAUT_K

struct Punkt { vec2 p{ 0 }; bool ecke = false; };
struct Zug { std::vector<Punkt> p; bool tupfen = false; };
constexpr int BAENDER = 30;            // Hoehenstreifen von -34 bis 116
constexpr float BAND0 = -34.f, BANDH = 5.f;
struct Glyphe { std::vector<Zug> z; bool klein = false, balken = false; float xmin = 0, xmax = 0, einzug = 0, luftL = 0, luftR = 0; std::array<float, BAENDER> links{}, rechts{}; };

void lies(const char* s, std::vector<Zug>& out) {
    out.emplace_back();
    while (*s) {
        if (*s == ' ') { s++; continue; }
        if (*s == '|') { out.emplace_back(); s++; continue; }
        if (*s == '*') { out.back().tupfen = true; s++; continue; }
        char* e = nullptr; Punkt q;
        q.p.x = std::strtof(s, &e); if (e == s || *e != ',') break;
        s = e + 1; q.p.y = std::strtof(s, &e); if (e == s) break;
        s = e; if (*s == '!') { q.ecke = true; s++; }
        out.back().p.push_back(q);
    }
}

vec2 norm(vec2 v) { float l = glm::length(v); return l > 1e-6f ? v / l : vec2(1, 0); }

// Ein Bogen zwischen zwei Punkten mit bekannten Richtungen; steile oder S-Boegen werden geteilt
template<class F> void bogen(vec2 a, vec2 ta, vec2 c, vec2 tc, F&& aus, int tiefe = 0) {
    vec2 d = c - a; float L = glm::length(d); if (L < 1e-5f) return;
    float w = std::acos(glm::clamp(glm::dot(ta, tc), -1.f, 1.f));
    float det = ta.x * tc.y - ta.y * tc.x;
    if (w < 0.03f && std::abs(ta.x * d.y - ta.y * d.x) < 0.03f * L) { aus(a, (a + c) * 0.5f, c); return; }
    if (std::abs(det) > 1e-4f && w < 1.75f) {
        float u = (d.x * tc.y - d.y * tc.x) / det, v = (ta.x * d.y - ta.y * d.x) / det;
        if (u > 0.08f * L && v > 0.08f * L && u < 1.6f * L && v < 1.6f * L) { aus(a, a + ta * u, c); return; }
    }
    if (tiefe >= 3) { aus(a, (a + c) * 0.5f, c); return; }
    float k = std::cos(w * 0.25f), T = L / std::max(0.4f, k * k);
    vec2 m = (a + c) * 0.5f + (ta - tc) * (T * 0.125f), tm = norm(d * 1.5f - (ta + tc) * (T * 0.25f));
    bogen(a, ta, m, tm, aus, tiefe + 1); bogen(m, tm, c, tc, aus, tiefe + 1);
}

// Weiche Linie durch alle Punkte, an Ecken wird neu angesetzt
template<class F> void ziehe(const std::vector<Punkt>& p, float krumm, F&& aus) {
    size_t i0 = 0, n = p.size();
    while (i0 + 1 < n) {
        size_t i1 = i0 + 1; while (i1 + 1 < n && !p[i1].ecke) i1++;
        size_t m = i1 - i0 + 1;
        if (m == 2) {
            vec2 d = p[i1].p - p[i0].p;
            aus(p[i0].p, (p[i0].p + p[i1].p) * 0.5f + vec2(-d.y, d.x) * krumm, p[i1].p);
        } else {
            std::vector<vec2> t(m);
            for (size_t i = 1; i + 1 < m; i++) {
                vec2 d1 = p[i0 + i].p - p[i0 + i - 1].p, d2 = p[i0 + i + 1].p - p[i0 + i].p;
                float l1 = glm::length(d1), l2 = glm::length(d2);
                t[i] = norm(norm(d1) * l2 + norm(d2) * l1);
            }
            vec2 a = norm(p[i0 + 1].p - p[i0].p), b = norm(p[i1].p - p[i1 - 1].p);
            t[0] = norm(a * (2.f * glm::dot(a, t[1])) - t[1]); t[m - 1] = norm(b * (2.f * glm::dot(b, t[m - 2])) - t[m - 2]);
            for (size_t i = 0; i + 1 < m; i++) bogen(p[i0 + i].p, t[i], p[i0 + i + 1].p, t[i + 1], aus);
        }
        i0 = i1;
    }
}

struct Tafel {
    std::vector<Glyphe> g; std::unordered_map<char32_t, int> index; std::vector<float> paar;
    static constexpr float LUECKE = 31.f, TIEF = 18.f, MINDEST = 16.f;

    void profil(Glyphe& q) {
        q.links.fill(1e9f); q.rechts.fill(-1e9f); q.xmin = 1e9f; q.xmax = -1e9f;
        for (const Zug& z : q.z) ziehe(z.p, 0.f, [&](vec2 a, vec2 b, vec2 c) {
            for (int i = 0; i <= 24; i++) {
                float t = float(i) / 24.f; vec2 p = glm::mix(glm::mix(a, b, t), glm::mix(b, c, t), t);
                q.xmin = std::min(q.xmin, p.x); q.xmax = std::max(q.xmax, p.x);
                int k = glm::clamp(int((p.y - BAND0) / BANDH), 0, BAENDER - 1);
                q.links[size_t(k)] = std::min(q.links[size_t(k)], p.x); q.rechts[size_t(k)] = std::max(q.rechts[size_t(k)], p.x);
            }
        });
        // Unterlaengen, die nach links schwingen (j, y), duerfen unter den Wortabstand ragen
        float oben = q.xmax; for (int i = 7; i < BAENDER; i++) oben = std::min(oben, q.links[size_t(i)]);
        q.einzug = std::max(0.f, oben - q.xmin) * 0.85f;
        float gew = 0;     // wie offen die Seiten sind: nach r oder vor o wirkt derselbe Wortabstand groesser
        for (int i = 7; i < 20; i++) {
            size_t k = size_t(i); gew += 1.f; q.luftL += q.links[k] > 1e8f ? TIEF : std::min(TIEF, q.links[k] - oben); q.luftR += q.rechts[k] < -1e8f ? TIEF : std::min(TIEF, q.xmax - q.rechts[k]);
        }
        gew = q.klein ? 1e9f : gew; q.luftL /= gew; q.luftR /= gew;     // nach Punkt und Komma voller Abstand
    }
    void neu(char32_t cp, Glyphe&& q) { profil(q); index[cp] = int(g.size()); g.push_back(std::move(q)); }

    // Abstand nach Augenmass: gleiche Flaeche zwischen den Buchstaben, nie dichter als MINDEST
    float abstand(const Glyphe& a, const Glyphe& b) const {
        float sum = 0, gew = 0, eng = 1e9f;
        for (int i = 0; i < BAENDER; i++) {
            float y = BAND0 + (float(i) + 0.5f) * BANDH, w = y < 0 ? 0.22f : (y < 66 ? 1.f : 0.32f);
            size_t k = size_t(i);
            float ra = a.rechts[k] < -1e8f ? TIEF : std::min(TIEF, a.xmax - a.rechts[k]);
            float lb = b.links[k] > 1e8f ? TIEF : std::min(TIEF, b.links[k] - b.xmin);
            sum += w * std::min(ra + lb, TIEF * 1.45f); gew += w;
            for (int j = std::max(0, i - 2); j <= std::min(BAENDER - 1, i + 2); j++) {
                size_t l = size_t(j); if (a.rechts[k] < -1e8f || b.links[l] > 1e8f) continue;
                eng = std::min(eng, (a.xmax - a.rechts[k]) + (b.links[l] - b.xmin) + std::abs(float(i - j)) * 2.f);
            }
        }
        float d = LUECKE - sum / gew;
        if (eng < 1e8f) d = std::max(d, MINDEST + (a.klein || b.klein ? 6.f : (a.balken || b.balken ? -5.f : 0.f)) - eng);   // Punkte brauchen Luft, Querbalken duerfen nah heran
        return glm::clamp(d, -14.f, 31.f);
    }

    Tafel() {
        Glyphe kasten; lies("4,4 5,58! 38,60! 39,3! 4,4", kasten.z); neu(0, std::move(kasten));
        for (const Eintrag& e : ZEICHEN) { Glyphe q; lies(e.zug, q.z); q.klein = std::u32string_view(U".,:;!?'\"„“”‚‘’…·").find(e.cp) != std::u32string_view::npos; q.balken = e.cp == U't' || e.cp == U'f'; neu(e.cp, std::move(q)); }
        for (const Aufsatz& e : AUFSATZ) {
            Glyphe q; q.z = g[size_t(index[e.basis])].z; lies(e.zug, q.z); neu(e.cp, std::move(q));
        }
        size_t n = g.size(); paar.resize(n * n);
        for (size_t i = 0; i < n; i++) for (size_t j = 0; j < n; j++) paar[i * n + j] = abstand(g[i], g[j]);
    }
    int finde(char32_t c) const { auto it = index.find(c); return it == index.end() ? 0 : it->second; }
    float zwischen(int a, int b) const { return paar[size_t(a) * g.size() + size_t(b)]; }
};
const Tafel& tafel() { static const Tafel t; return t; }

char32_t liesUtf8(const std::string& s, size_t& i) {
    auto b = [&](size_t k) { return k < s.size() ? uint32_t(uint8_t(s[k])) : 0u; };
    uint32_t c = b(i++); if (c < 0x80) return c;
    int n = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : 0)); if (n == 0) return 0xFFFD;
    uint32_t v = c & (0x3Fu >> n);
    for (int k = 0; k < n; k++) { uint32_t d = b(i); if ((d & 0xC0) != 0x80) return 0xFFFD; v = (v << 6) | (d & 0x3F); i++; }
    return v;
}

constexpr float RAUM = 54.f;
// Laeuft durch die Zeile und meldet jede Glyphe mit ihrem linken Rand; gibt die Breite zurueck
template<class F> float laufe(const std::string& s, F&& melde) {
    const Tafel& T = tafel(); float x = 0; int vor = -1; uint32_t nr = 0; char32_t vorCp = 0;
    for (size_t i = 0; i < s.size(); nr++) {
        char32_t c = liesUtf8(s, i);
        if (c == U'\n' || c == U'\r') continue;
        if (c == U' ' || c == 0xA0 || c == U'\t' || c == 0x202F) { x += (c == 0x202F ? RAUM * 0.5f : RAUM) - (vor >= 0 ? T.g[size_t(vor)].luftR * 0.45f : 0.f); vor = -1; vorCp = c; continue; }
        int k = T.finde(c); const Glyphe& g = T.g[size_t(k)];
        if (vor >= 0) x += T.zwischen(vor, k); else if (x > 0) x -= g.einzug + std::max(0.f, g.luftL) * 0.45f;
        melde(g, x, hashU(nr * 2654435761u ^ uint32_t(c) * 40503u ^ uint32_t(vorCp) * 7919u));
        x += g.xmax - g.xmin; vor = k; vorCp = c;
    }
    return x;
}

// Kleine, feste Abweichungen: jeder Buchstabe steht ein bisschen anders, zappelt aber nicht
template<class F> void schreibe(const std::string& s, F&& strich) {
    laufe(s, [&](const Glyphe& g, float x, uint32_t h) {
        Rng r(h); float hoch = r.sym(1.5f) + (noise1(x * 0.006f, 77u) - 0.5f) * 4.f, mass = 1.f + r.sym(0.022f);
        float schraeg = 0.055f + r.sym(0.022f), dreh = r.sym(0.018f), krumm = r.sym(0.012f);
        vec2 mitte((g.xmin + g.xmax) * 0.5f, 32.f);
        std::vector<Punkt> p; int teil = 0;
        for (const Zug& z : g.z) {
            p = z.p; vec2 ruck(r.sym(0.9f), r.sym(0.9f));
            for (Punkt& q : p) {
                vec2 v = q.p; v += ruck; if (!z.tupfen) v += vec2(r.sym(0.9f), r.sym(0.9f));
                v = mitte + (v - mitte) * mass; v.x += schraeg * v.y - dreh * v.y; v.y += dreh * (v.x - mitte.x) + hoch;
                q.p = vec2(v.x - g.xmin + x, v.y);
            }
            float dick = (z.tupfen ? 1.22f : 1.f) * (1.f + r.sym(0.05f));
            size_t anzahl = 0; ziehe(p, krumm, [&](vec2, vec2, vec2) { anzahl++; });
            size_t i = 0;
            ziehe(p, krumm, [&](vec2 a, vec2 b, vec2 c) {
                strich(a, b, c, dick, float((h >> 8) % 977u) + float(teil++) * 1.37f, i == 0, i + 1 == anzahl); i++;
            });
        }
    });
}

// Raue Kreide laeuft an den Enden aus: Teilstuecke muessen sich ueberlappen, sonst reisst der Buchstabe
void dehne(vec2& a, vec2& b, vec2& c, bool anfang, bool ende, float rand) {
    float t0 = anfang ? -0.08f * rand : -0.20f, t1 = ende ? 1.f + 0.12f * rand : 1.28f;
    vec2 A = glm::mix(glm::mix(a, b, t0), glm::mix(b, c, t0), t0), C = glm::mix(glm::mix(a, b, t1), glm::mix(b, c, t1), t1);
    b = A + (glm::mix(b, c, t0) - glm::mix(a, b, t0)) * (t1 - t0); a = A; c = C;
}
} // namespace

float schrift::breite(const std::string& s, float size) { return laufe(s, [](const Glyphe&, float, uint32_t) {}) * size * 0.01f; }

void schrift::strichZeile(const std::string& s, vec2 pos, float size, vec3 farbe, float dicke, float druck, std::vector<Stroke>& out) {
    float m = size * 0.01f; if (dicke <= 0) dicke = size * 0.115f; const float rau = smooth01(6.f, 12.f, dicke);
    schreibe(s, [&](vec2 a, vec2 b, vec2 c, float d, float seed, bool anfang, bool ende) {
        auto w = [&](vec2 p) { return vec3(pos.x + p.x * m, pos.y - p.y * m, 0); };
        // Grosse Schrift bekommt einen rauen Kreiderand um einen etwas schmaleren festen Kern
        out.push_back(makeStroke(w(a), w(b), w(c), dicke * d * (1.f - 0.18f * rau), vec3(0, 0, 1), farbe, druck * (1.f - 0.12f * rau), seed, Kind::Text));
        if (rau > 0.f) { dehne(a, b, c, anfang, ende, 0.f); out.push_back(makeStroke(w(a), w(b), w(c), dicke * d * 1.24f, vec3(0, 0, 1), farbe, druck * rau, seed + 3.f, Kind::Ui)); }
    });
}

void schrift::wand(const std::string& s, vec3 pos, vec3 rechts, vec3 oben, float size, vec3 farbe, float dicke, float druck, Kind kind, int zone, std::vector<Stroke>& out) {
    float m = size * 0.01f; if (dicke <= 0) dicke = size * 0.115f;
    vec3 n = glm::normalize(glm::cross(rechts, oben)); float ort = std::floor(hashF(uint32_t(int(pos.x * 100.f)) * 31u + uint32_t(int(pos.y * 100.f))) * 400.f);
    bool rund = kind == Kind::Text;
    schreibe(s, [&](vec2 a, vec2 b, vec2 c, float d, float seed, bool anfang, bool ende) {
        if (!rund) { dehne(a, b, c, anfang, ende, 1.f); d *= 1.3f; }
        auto w = [&](vec2 p) { return pos + rechts * (p.x * m) + oben * (p.y * m); };
        out.push_back(makeStroke(w(a), w(b), w(c), dicke * d, n, farbe, druck, seed + ort, kind, zone, 0, kind == Kind::Glow ? 1.f : 0.f));
    });
}

// Nur fuer Ui.cpp und Symbole.cpp: dieselben weichen Kurven als dichte Punktfolge
namespace schrift_intern {
    static void dicht(const std::vector<Punkt>& p, std::vector<vec2>& out) {
        if (p.empty()) return;
        out.push_back(p[0].p);
        ziehe(p, 0.f, [&](vec2 a, vec2 b, vec2 c) {
            float w = std::acos(glm::clamp(glm::dot(norm(b - a), norm(c - b)), -1.f, 1.f)); int n = 1 + int(w * 7.f);
            for (int i = 1; i <= n; i++) { float t = float(i) / float(n); out.push_back(glm::mix(glm::mix(a, b, t), glm::mix(b, c, t), t)); }
        });
    }
    void weich(const std::vector<vec2>& p, std::vector<vec2>& out) {
        std::vector<Punkt> q; for (vec2 v : p) if (q.empty() || glm::distance(q.back().p, v) > 1e-4f) { Punkt k; k.p = v; q.push_back(k); }
        dicht(q, out);
    }
    void zuege(const char* s, std::vector<std::vector<vec2>>& out) {
        std::vector<Zug> z; lies(s, z);
        for (const Zug& k : z) { out.emplace_back(); dicht(k.p, out.back()); }
    }
}
