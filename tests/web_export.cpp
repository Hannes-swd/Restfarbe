// Schreibt Figuren, Dinge und die Handschrift als kleine Dateien fuer die Webseite.
// Aufruf: web_export <Zielordner>. Format siehe web: src/modell.js
#include "gfx/Schrift.h"
#include "people/Modell.h"
#include "world/Gegenstand_Modell.h"
#include <cstring>
#include <fstream>
#include <thread>

struct S { Stroke s; uint8_t satz = 0, teil = 255; };       // satz: 0 immer, 1.. nur bei diesem Gesicht. teil: bemalbares Teil
struct V { SolidVertex v; uint8_t teil = 255; };
struct Blatt { std::vector<S> s; std::vector<V> v; std::vector<float> knochen; int kn = 1, bilder = 0; std::string info; };

template <class T> static void hin(std::vector<uint8_t>& o, const std::vector<T>& a) { while (o.size() % 4) o.push_back(0); const uint8_t* p = reinterpret_cast<const uint8_t*>(a.data()); o.insert(o.end(), p, p + a.size() * sizeof(T)); }
static int8_t i8(float f) { return int8_t(std::lround(std::clamp(f, -1.f, 1.f) * 127.f)); }

#include <map>
#include <tuple>
// Der Koerper liegt nur unter den Strichen: ein grobes Raster reicht. Ergebnis: Ecken mit Index
static std::vector<uint32_t> raster(std::vector<V>& v, float zelle) {
    struct K { vec3 p{ 0 }, n{ 0 }, c{ 0 }; float a = 0; int z = 0; V v; }; std::map<std::tuple<int, int, int, int, int>, uint32_t> m; std::vector<K> k; std::vector<uint32_t> ix, aus; ix.reserve(v.size());
    for (V& q : v) { auto r = [&](float f) { return int(std::floor(f / zelle)); }; auto [it, neu] = m.try_emplace({ r(q.v.p.x), r(q.v.p.y), r(q.v.p.z), int(q.v.bone), int(q.teil) }, uint32_t(k.size())); if (neu) { k.emplace_back(); k.back().v = q; }
        K& e = k[it->second]; e.p += q.v.p; e.n += q.v.n; e.c += vec3(float(q.v.rgba & 255u), float((q.v.rgba >> 8) & 255u), float((q.v.rgba >> 16) & 255u)) / 255.f; e.a += float(q.v.rgba >> 24) / 255.f; e.z++; ix.push_back(it->second); }
    for (size_t i = 0; i + 2 < ix.size(); i += 3) if (ix[i] != ix[i + 1] && ix[i + 1] != ix[i + 2] && ix[i] != ix[i + 2]) for (int j = 0; j < 3; j++) aus.push_back(ix[i + size_t(j)]);
    v.clear(); for (K& e : k) { float z = 1.f / float(e.z); e.v.v.p = e.p * z; e.v.v.n = glm::length(e.n) > 1e-5f ? glm::normalize(e.n) : vec3(0, 1, 0); e.v.v.rgba = packRgba(e.c * z, e.a * z); v.push_back(e.v); } return aus;
}

static void schreibe(const std::string& pfad, Blatt& b, float zelle) {
    std::vector<uint32_t> index = raster(b.v, zelle);
    float m = 0.01f; auto g = [&](vec3 p) { m = std::max({ m, std::abs(p.x), std::abs(p.y), std::abs(p.z) }); };
    for (auto& q : b.s) { g(q.s.a); g(q.s.b); g(q.s.c); } for (auto& q : b.v) g(q.v.p);
    auto i16 = [&](float f) { return int16_t(std::lround(f / m * 32767.f)); };
    std::vector<int16_t> A, B, C, P; std::vector<uint16_t> W; std::vector<int8_t> N, NV; std::vector<uint8_t> F, M, FV, MV;
    for (auto& q : b.s) {
        const Stroke& s = q.s; for (int i = 0; i < 3; i++) { A.push_back(i16(s.a[i])); B.push_back(i16(s.b[i])); C.push_back(i16(s.c[i])); } A.push_back(0); B.push_back(0); C.push_back(0);
        W.push_back(uint16_t(std::clamp(s.width / m * 65535.f, 0.f, 65535.f))); W.push_back(uint16_t(std::fmod(std::abs(s.seed), 100.f) * 655.f)); vec3 n = glm::length(s.n) > 1e-6f ? glm::normalize(s.n) : vec3(0, 0, 1);
        N.push_back(i8(n.x)); N.push_back(i8(n.y)); N.push_back(i8(n.z)); N.push_back(int8_t(std::lround(std::clamp(s.press, 0.f, 2.f) * 63.f)));
        for (int i = 0; i < 4; i++) F.push_back(uint8_t(s.rgba >> (8 * i))); M.push_back(s.bone); M.push_back(s.kind); M.push_back(q.satz); M.push_back(q.teil);
    }
    for (auto& q : b.v) { for (int i = 0; i < 3; i++) { P.push_back(i16(q.v.p[i])); } P.push_back(0); NV.push_back(i8(q.v.n.x)); NV.push_back(i8(q.v.n.y)); NV.push_back(i8(q.v.n.z)); NV.push_back(0); for (int i = 0; i < 4; i++) FV.push_back(uint8_t(q.v.rgba >> (8 * i))); MV.push_back(q.v.bone); MV.push_back(q.teil); MV.push_back(0); MV.push_back(0); }
    std::string kopf = "{\"m\":" + std::to_string(m) + ",\"striche\":" + std::to_string(b.s.size()) + ",\"ecken\":" + std::to_string(b.v.size()) + ",\"index\":" + std::to_string(index.size()) + ",\"knochen\":" + std::to_string(b.kn) + ",\"bilder\":" + std::to_string(b.bilder) + b.info + "}";
    while (kopf.size() % 4) kopf += ' ';
    std::vector<uint8_t> o; uint32_t l = uint32_t(kopf.size()); o.resize(4); std::memcpy(o.data(), &l, 4); o.insert(o.end(), kopf.begin(), kopf.end());
    hin(o, A); hin(o, B); hin(o, C); hin(o, W); hin(o, N); hin(o, F); hin(o, M); hin(o, P); hin(o, NV); hin(o, FV); hin(o, MV); hin(o, index); hin(o, b.knochen);
    std::ofstream(pfad, std::ios::binary).write(reinterpret_cast<const char*>(o.data()), std::streamsize(o.size()));
    logLine(pfad + ": " + std::to_string(b.s.size()) + " Striche, " + std::to_string(b.v.size()) + " Ecken, " + std::to_string(o.size() / 1024) + " KB");
}

static void figur(const std::string& ziel, const char* name, Wer w, Tun tun, Miene miene, float duenn) {
    Entwurf e; entwirf(e, w); if (w == Wer::Hund) entwirfHund(e); Blatt b; b.kn = e.s.n + 1; const int kopf = w == Wer::Hund ? int(HKopf) : int(Kopf); const uint8_t fest = uint8_t(e.s.n);
    // Kleidung: Leib 0 ist der alte Mantel, der Kopf ohne Hut
    std::vector<const Huelle*> H; if (!e.leib.empty()) H.push_back(&e.leib[0]); if (!e.kopf.empty()) H.push_back(&e.kopf[0]);
    Rng r(5);
    for (auto* h : H) {
        for (Stroke s : h->geo.strokes) { if (s.kind == 0 && !r.chance(duenn)) continue; if (s.kind == 0) s.width *= 1.f + (1.f - duenn) * .55f; b.s.push_back({ s }); } for (auto& v : h->geo.solids) b.v.push_back({ v });
        for (size_t i = 0; i < h->kanten.size(); i++) { const Kante& k = h->kanten[i]; if (!r.chance(duenn)) continue; Stroke s = makeStroke(k.p, vec3(k.len, 0, 0), vec3(0), k.breite, k.n, k.farbe, e.umrissDruck, float((i * 37u) % 997u) * .1f, Kind(6), 0, k.bone); b.s.push_back({ s }); }
    }
    const vec3 blick = glm::normalize(vec3(0, .07f, 1)); auto haltung = [&](float t, Tun tu, Miene mi, float sp, Haltung& h, Ausdruck& a, FigurZustand& z) { z = FigurZustand(); z.zeit = t; z.tun = tu; z.miene = mi; z.sprechen = sp; a = ausdruck(e, z); if (tu == Tun::Reden) a.v[Ausdruck::Rede] = 1.f; if (w == Wer::Hund) stelleHund(e, z, a, h); else stelle(e, z, a, h); };
    auto mat = [&](const Haltung& h, int i) { return glm::translate(mat4(1), h.P[i]) * mat4(h.W[i]) * glm::translate(mat4(1), -e.s.p[i]); };
    // Gesichter: 1 = wie im Leben, 2 = Augen zu, 3 = Mund offen. Alles in die Lage des Kopfknochens zurueckgerechnet
    for (int satz = 1; satz <= 3; satz++) {
        Haltung h; Ausdruck a; FigurZustand z; haltung(2.7f, satz == 3 ? Tun::Reden : Tun::Stehen, miene, satz == 3 ? .9f : 0.f, h, a, z); if (satz != 2) { a.v[Ausdruck::Auf] = std::max(a[Ausdruck::Auf], .9f); } else a.v[Ausdruck::Auf] = 0.f; a.v[Ausdruck::BlickX] = a.v[Ausdruck::BlickY] = 0;
        mat4 K = mat(h, kopf); std::vector<Stroke> dyn; vec3 bl = glm::normalize(mat3(K) * vec3(0, 0, 1)); if (w == Wer::Hund) gesichtHund(e, z, a, K, bl, dyn); else gesicht(e, z, a, K, bl, dyn);
        mat4 I = glm::inverse(K); for (Stroke s : dyn) { s.a = vec3(I * vec4(s.a, 1)); s.b = vec3(I * vec4(s.b, 1)); s.c = vec3(I * vec4(s.c, 1)); s.n = mat3(I) * s.n; s.bone = uint8_t(kopf); b.s.push_back({ s, uint8_t(satz) }); }
    }
    // Schatten unter den Fuessen
    { float g = e.m.groesse / 1.7f, ax = .36f * g, az = .30f * g; if (w == Wer::Hund) { ax = .16f; az = .34f; } else if (e.m.rock) ax = std::max(ax, e.m.rockR * 1.6f); for (int i = 0; i < 13; i++) { float v = lerp(-.95f, .95f, float(i) / 12.f), q = std::sqrt(1 - v * v), l = ax * q * r.range(.85f, 1.15f), sg = i & 1 ? 1.f : -1.f; vec3 m(r.sym(.03f), .012f, v * az); b.s.push_back({ makeStroke(m + vec3(-l * sg, 0, .012f), m, m + vec3(l * sg, 0, -.012f), .060f * std::max(.7f, g), { 0, 1, 0 }, hex(0x07060B), 1.05f * q + .25f, r.f() * 90.f, Kind::Fill, 0, fest) }); } }
    // Bewegung: erst ruhig stehen (32 Bilder), dann die eigene Geste (32 Bilder), je 10 pro Sekunde
    Tun T[2] = { Tun::Stehen, tun }; b.bilder = 64;
    for (int f = 0; f < 64; f++) { Haltung h; Ausdruck a; FigurZustand z; haltung(2.f + float(f % 32) * .1f, T[f / 32], miene, 0, h, a, z); for (int i = 0; i <= e.s.n; i++) { mat4 M = i < e.s.n ? mat(h, i) : mat4(1); for (int zl = 0; zl < 3; zl++) for (int sp = 0; sp < 4; sp++) b.knochen.push_back(M[sp][zl]); } }
    auto wichtig = [](const S& q) { return q.satz || q.s.kind != 0; }; auto gr = std::stable_partition(b.s.begin(), b.s.end(), wichtig); int fw = int(gr - b.s.begin()); for (size_t i = b.s.size() - 1; i > size_t(fw); i--) std::swap(b.s[i], b.s[size_t(fw) + size_t(r.f() * float(i - size_t(fw) + 1)) % (i - size_t(fw) + 1)]);
    vec3 kf = Figuren::kreide(w); char inf[240]; std::snprintf(inf, sizeof inf, ",\"wichtig\":%d,\"groesse\":%.3f,\"farbe\":[%.3f,%.3f,%.3f],\"kopf\":[%.3f,%.3f,%.3f]", fw, e.m.groesse, kf.x, kf.y, kf.z, e.m.kopf.x, e.m.kopf.y, e.m.kopf.z); b.info = inf;
    schreibe(ziel + "/" + name + ".bin", b, .013f);
}

static void sache(const std::string& ziel, const char* id) {
    int d = dingIndex(id); const DingPlan& pl = dingPlaene()[size_t(d)]; Modell m(uint32_t(d) * 101u + 7u); m.farbe = std::string(id) == "kreide" ? hex(0xFF9E3E) : vec3(1); pl.bau(m);
    for (SolidVertex& s : m.g.solids) { vec3 c = vec3(float(s.rgba & 255u), float((s.rgba >> 8) & 255u), float((s.rgba >> 16) & 255u)) / 255.f; s.rgba = packRgba(c * .86f * (.86f + .14f * s.n.y), .95f); }
    Blatt b; vec3 lo(1e9f), hi(-1e9f); auto dr = [&](vec3 p) { return vec3(m.schau * vec4(p, 1)); }; for (auto& s : m.g.strokes) { lo = glm::min(lo, dr(s.a)); hi = glm::max(hi, dr(s.a)); } for (auto& s : m.g.solids) { lo = glm::min(lo, dr(s.p)); hi = glm::max(hi, dr(s.p)); } vec3 mi = (lo + hi) * .5f;
    std::string nam; auto teil = [&](size_t i, bool strich) { int t = 255; for (size_t k = 0; k < m.marken.size(); k++) if (i >= (strich ? m.marken[k].striche : m.marken[k].ecken)) t = m.marken[k].name.empty() ? 255 : int(k); return uint8_t(t); };
    for (auto& q : m.marken) nam += (nam.empty() ? "\"" : ",\"") + q.name + "\"";
    for (size_t i = 0; i < m.g.strokes.size(); i++) { Stroke s = m.g.strokes[i]; s.a = dr(s.a) - mi; s.b = dr(s.b) - mi; s.c = dr(s.c) - mi; s.n = mat3(m.schau) * s.n; s.bone = 0; b.s.push_back({ s, 0, teil(i, true) }); }
    for (size_t i = 0; i < m.g.solids.size(); i++) { SolidVertex s = m.g.solids[i]; s.p = dr(s.p) - mi; s.n = mat3(m.schau) * s.n; s.bone = 0; b.v.push_back({ s, teil(i, false) }); }
    vec3 g = hi - lo; char inf[120]; std::snprintf(inf, sizeof inf, ",\"mass\":[%.3f,%.3f,%.3f],\"teile\":[", g.x, g.y, g.z); b.info = std::string(inf) + nam + "]"; schreibe(ziel + "/" + id + ".bin", b, .022f);
}

int main(int n, char** a) {
    std::string z = n > 1 ? a[1] : "."; std::vector<std::thread> f;
    struct P { const char* n; Wer w; Tun t; Miene m; }; const P leute[] = { { "ich", Wer::Ich, Tun::Zeichnen, Miene::Neutral }, { "brzoska", Wer::Brzoska, Tun::Winken, Miene::Froh }, { "juri", Wer::Juri, Tun::Winken, Miene::Froh }, { "tomek", Wer::Tomek, Tun::Winken, Miene::Froh }, { "sandmann", Wer::Sandmann, Tun::Betrachten, Miene::Skeptisch }, { "nilay", Wer::Nilay, Tun::Winken, Miene::Froh }, { "kiki", Wer::Kiki, Tun::Winken, Miene::Froh }, { "adomeit", Wer::Adomeit, Tun::Winken, Miene::Neutral }, { "wuttke", Wer::Wuttke, Tun::Betrachten, Miene::Skeptisch }, { "hund", Wer::Hund, Tun::Stehen, Miene::Froh } };
    for (const P& p : leute) f.emplace_back([=] { figur(z, p.n, p.w, p.t, p.m, .62f); });
    for (auto& t : f) t.join();
    for (const char* s : { "fahrrad", "suppe", "kreide", "kamera", "spraydose", "kanne" }) sache(z, s);
    // Handschrift: jeder Buchstabe als Kurven (a b c) mit Vorschub
    const char* zeichen = "abcdefghijklmnopqrstuvwxyzßäöüABCDEFGHIJKLMNOPQRSTUVWXYZÄÖÜ0123456789.,:;!?'\"„“”‚‘’-–…()/+=*%&€#°»«×łŁńśćźżó"; std::ofstream o(z + "/schrift.json"); o << "{"; bool erst = true;
    for (const char* p = zeichen; *p;) { int l = (*p & 0x80) == 0 ? 1 : (*p & 0xE0) == 0xC0 ? 2 : 3; std::string c(p, size_t(l)); p += l; std::vector<Stroke> s; schrift::strichZeile(c, { 0, 0 }, 100.f, vec3(1), 11.f, 1.f, s); float br = schrift::breite("n" + c + "n", 100.f) - schrift::breite("nn", 100.f);
        o << (erst ? "" : ",") << "\n\"" << (c == "\"" || c == "\\" ? "\\" : "") << c << "\":{\"b\":" << br << ",\"z\":["; erst = false; for (size_t i = 0; i < s.size(); i++) o << (i ? "," : "") << "[" << s[i].a.x << "," << s[i].a.y << "," << s[i].b.x << "," << s[i].b.y << "," << s[i].c.x << "," << s[i].c.y << "," << s[i].width << "]"; o << "]}"; }
    o << "\n}\n"; return 0;
}
