// Prueft den Ton ohne Soundkarte: rendert nach vorschau/ton_*.wav und misst nach, was man nicht sehen kann.
// ton_probe            alles pruefen (unter einer Minute)
// ton_probe --bilder   zusaetzlich Klangbilder als PNG
// ton_probe --lang     nur ein Dauerlauf ueber 30 Minuten Spielzeit
#include "audio/Musik.h"
#include "audio/Ton.h"
#include <atomic>
#include <chrono>
#include <complex>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <future>
#include <mutex>
#include <new>
#include <thread>
#include <windows.h>

// ---------------------------------------------------------------- zaehlt Speicheranforderungen im Tonfaden
static thread_local bool wacht = false; static std::atomic<int> angefordert{ 0 };
void* operator new(size_t n) { if (wacht) ++angefordert; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

constexpr int SR = 48000, BILD = 800;            // 60 Bilder je Sekunde wie im Spiel
static int fehler = 0; static std::mutex mFehler; static bool bilder = false; static std::string ordner;
static void pruefe(bool ok, const char* form, ...) {
    char b[400]; va_list a; va_start(a, form); std::vsnprintf(b, sizeof b, form, a); va_end(a);
    std::lock_guard<std::mutex> l(mFehler); if (!ok) ++fehler; std::printf("  %s %s\n", ok ? "ok    " : "FEHLER", b);
}

// ---------------------------------------------------------------- Aufnahme und Messung
struct Aufnahme { std::string name; std::vector<float> x; int n() const { return int(x.size() / 2); } float m(int i) const { return 0.5f * (x[size_t(i) * 2] + x[size_t(i) * 2 + 1]); } };
using Regie = std::function<void(Ton&, int bild)>;
static Aufnahme nimm(const std::string& name, float sek, const Regie& f, float vorlauf = 0) {
    Ton t; Aufnahme a; a.name = name; int nb = int(sek * 60), vb = int(vorlauf * 60); a.x.resize(size_t(nb) * BILD * 2); std::vector<float> weg(BILD * 2);
    for (int b = -vb; b < nb; ++b) { f(t, b); wacht = true; t.render(b < 0 ? weg.data() : a.x.data() + size_t(b) * BILD * 2, BILD); wacht = false; }
    return a;
}
// Nur die Quelle: das immer gleiche Brummen der Stadt wird abgezogen
static Aufnahme rein(Aufnahme a, float vorlauf = 0) { Aufnahme s = nimm("", float(a.n()) / SR + 0.001f, [](Ton& t, int) { t.lautstaerke(1, 0, 1); }, vorlauf); for (size_t i = 0; i < std::min(a.x.size(), s.x.size()); ++i) a.x[i] -= s.x[i]; return a; }
static float db(double v) { return float(20.0 * std::log10(std::max(v, 1e-9))); }

static void schreibeWav(const Aufnahme& a) {               // lange Musik nur in Auszuegen, sonst wird der Ordner riesig
    const bool instr = a.name.rfind("instrument", 0) == 0; int von = 0, bis = std::min(a.n(), (instr ? 20 : a.name.rfind("musik_allein", 0) == 0 ? 32 : 60) * SR);
    if (instr) { while (von < a.n() - 20 * SR && std::fabs(a.m(von)) < 0.002f) ++von; bis = std::min(a.n(), von + 20 * SR); }
    std::string p = ordner + "/ton_" + a.name + ".wav"; FILE* f = std::fopen(p.c_str(), "wb"); if (!f) { pruefe(false, "kann %s nicht schreiben", p.c_str()); return; }
    std::vector<int16_t> s(size_t(bis - von) * 2); for (size_t i = 0; i < s.size(); ++i) s[i] = int16_t(std::lround(std::clamp(a.x[size_t(von) * 2 + i], -1.f, 1.f) * 32767.f));
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); }; uint32_t d = uint32_t(s.size() * 2);
    std::fwrite("RIFF", 1, 4, f); u32(36 + d); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(SR); u32(SR * 4); u16(4); u16(16); std::fwrite("data", 1, 4, f); u32(d); std::fwrite(s.data(), 2, s.size(), f); std::fclose(f);
}

using Kx = std::complex<float>;
static void fft(std::vector<Kx>& a) {
    size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t l = 2; l <= n; l <<= 1) { std::vector<Kx> w(l / 2); for (size_t k = 0; k < l / 2; ++k) w[k] = std::polar(1.f, -6.2831853f * float(k) / float(l)); for (size_t i = 0; i < n; i += l) for (size_t k = 0; k < l / 2; ++k) { Kx u = a[i + k], v = a[i + k + l / 2] * w[k]; a[i + k] = u + v; a[i + k + l / 2] = u - v; } }
}
static std::vector<float> spektrum(const Aufnahme& a, int start, int n) {      // Betraege, Hann-Fenster
    std::vector<Kx> z(static_cast<size_t>(n)); for (int i = 0; i < n; ++i) { int k = start + i; float w = 0.5f - 0.5f * std::cos(6.2831853f * float(i) / float(n)); z[size_t(i)] = k >= 0 && k < a.n() ? a.m(k) * w : 0.f; }
    fft(z); std::vector<float> m(size_t(n) / 2); for (size_t i = 0; i < m.size(); ++i) m[i] = std::abs(z[i]) * 4.f / float(n); return m;
}
// Lautheit nach BS.1770 (ohne Schwellen) und das lauteste Stueck von 400 ms
struct Mess { float spitze = 0, rms = 0, laut = -99, lautMax = -99, gleich = 0, sprung = 0, schwer = 0; bool nan = false; };
static Mess miss(const Aufnahme& a) {
    Mess r; double e = 0, g[2] = {}, k = 0; std::vector<double> kum(size_t(a.n()) + 1, 0.0); double z1[2][2] = {}, z2[2][2] = {};
    for (int i = 0; i < a.n(); ++i) {
        double s = 0; for (int c = 0; c < 2; ++c) {
            float v = a.x[size_t(i) * 2 + size_t(c)]; if (!std::isfinite(v)) { r.nan = true; v = 0; } r.spitze = std::max(r.spitze, std::fabs(v)); e += double(v) * v; g[c] += v; if (i) r.sprung = std::max(r.sprung, std::fabs(v - a.x[size_t(i) * 2 + size_t(c) - 2]));
            double w = v - (-1.69065929318241 * z1[c][0] + 0.73248077421585 * z1[c][1]), y = 1.53512485958697 * w - 2.69169618940638 * z1[c][0] + 1.19839281085285 * z1[c][1]; z1[c][1] = z1[c][0]; z1[c][0] = w;
            double w2 = y - (-1.99004745483398 * z2[c][0] + 0.99007225036621 * z2[c][1]), y2 = w2 - 2.0 * z2[c][0] + z2[c][1]; z2[c][1] = z2[c][0]; z2[c][0] = w2; s += y2 * y2;
        }
        k += s; kum[size_t(i) + 1] = k;
    }
    int n = std::max(a.n(), 1); r.rms = db(std::sqrt(e / (2.0 * n))); r.gleich = float(std::max(std::fabs(g[0]), std::fabs(g[1])) / n); r.laut = float(-0.691 + 10 * std::log10(std::max(k / n, 1e-12)));
    const int f = std::min(19200, n); for (int i = 0; i + f <= n; i += 2400) r.lautMax = std::max(r.lautMax, float(-0.691 + 10 * std::log10(std::max((kum[size_t(i + f)] - kum[size_t(i)]) / f, 1e-12))));
    double o = 0, u = 0; for (int i = 0; i + 4096 <= a.n(); i += 4096) { auto s = spektrum(a, i, 4096); for (size_t b = 2; b < s.size(); ++b) { double p = double(s[b]) * s[b]; o += p * double(b) * SR / 4096.0; u += p; } } r.schwer = u > 0 ? float(o / u) : 0.f;
    return r;
}
// Knacken: ein einzelner Knick, der weit aus seiner Umgebung davor UND danach herausragt. Ein echter Anschlag klingt danach weiter und zaehlt nicht.
static float knacks(const Aufnahme& a, float* wann = nullptr) {
    float best = 0; const int F = 192; std::vector<float> k(size_t(a.n()), 0.f); std::vector<double> s(size_t(a.n()) + 1, 0.0);
    for (int c = 0; c < 2; ++c) {
        auto x = [&](int i) { return a.x[size_t(i) * 2 + size_t(c)]; };
        for (int i = 1; i + 1 < a.n(); ++i) k[size_t(i)] = std::fabs(x(i + 1) - 2 * x(i) + x(i - 1));
        for (int i = 0; i < a.n(); ++i) s[size_t(i) + 1] = s[size_t(i)] + k[size_t(i)];
        for (int i = F + 4; i + F + 4 < a.n(); ++i) if (k[size_t(i)] > 0.0008f) { double vor = (s[size_t(i - 3)] - s[size_t(i - 3 - F)]) / F, nach = (s[size_t(i + 4 + F)] - s[size_t(i + 4)]) / F; float r = float(k[size_t(i)] / (std::max(vor, nach) + 3e-5)); if (r > best) { best = r; if (wann) *wann = float(i) / SR; } }
    }
    return best;
}
static float sprungIn(const Aufnahme& a, float von, float bis) { float s = 0; for (int i = std::max(1, int(von * SR)); i < std::min(a.n(), int(bis * SR)); ++i) for (int c = 0; c < 2; ++c) s = std::max(s, std::fabs(a.x[size_t(i) * 2 + size_t(c)] - a.x[size_t(i) * 2 + size_t(c) - 2])); return s; }
// Grundton ueber normierte Autokorrelation
static float grundton(const Aufnahme& a, int start, int n, float lo, float hi, float* guete = nullptr) {
    int l0 = int(SR / hi), l1 = int(SR / lo); std::vector<float> k(size_t(l1) + 2, 0.f); float best = 0;
    for (int l = l0 - 1; l <= l1 + 1; ++l) { double c = 0, e0 = 1e-12, e1 = 1e-12; for (int i = 0; i < n; ++i) { if (start + i + l >= a.n()) break; float x = a.m(start + i), y = a.m(start + i + l); c += double(x) * y; e0 += double(x) * x; e1 += double(y) * y; } k[size_t(l)] = float(c / std::sqrt(e0 * e1)); if (l >= l0 && l <= l1) best = std::max(best, k[size_t(l)]); }
    if (guete) *guete = best; if (best < 0.3f) return 0;
    for (int l = l0; l <= l1; ++l) { float m = k[size_t(l)], p = k[size_t(l) - 1], q = k[size_t(l) + 1]; if (m > best * 0.9f && m >= p && m >= q) { float d = p - 2 * m + q; return float(SR) / (float(l) + (std::fabs(d) > 1e-9f ? 0.5f * (p - q) / d : 0.f)); } }
    return 0;
}
// Anteil der Klangenergie in Spektralspitzen, der auf den weissen Tasten liegt, und Energie je Tonklasse
struct Tonart { float anteil = 0, cent = 0, reibung = 0; float klasse[12]{}; };
static Tonart tonart(const Aufnahme& a) {
    Tonart t; double gut = 0, alle = 0, c = 0, reib = 0; const int N = 32768; struct Spitze { float midi, m; };
    for (int s = 0; s + N <= a.n(); s += N / 2) {
        auto m = spektrum(a, s, N); float spitze = 0; for (float v : m) spitze = std::max(spitze, v); if (spitze < 1e-5f) continue; std::vector<Spitze> sp;
        for (size_t b = size_t(60 * N / SR); b < size_t(2200 * N / SR); ++b) if (m[b] > m[b - 1] && m[b] > m[b + 1] && m[b] > spitze * 0.03f) {
            float nah = 0; for (int d = 6; d <= 14; ++d) nah += m[b - size_t(d)] + m[b + size_t(d)]; if (m[b] < nah / 18.f * 4.f) continue;       // nur deutliche Toene
            float la = std::log(m[b - 1] + 1e-12f), lb = std::log(m[b] + 1e-12f), lc = std::log(m[b + 1] + 1e-12f), f = (float(b) + 0.5f * (la - lc) / (la - 2 * lb + lc)) * float(SR) / float(N);
            float midi = 69.f + 12.f * std::log2(f / 440.f); int r = int(std::lround(midi)), k = r % 12; double e = double(m[b]) * m[b]; static constexpr bool W[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 };
            alle += e; if (W[k]) { gut += e; c += e * std::fabs(midi - float(r)) * 100.0; } t.klasse[k] += float(e); sp.push_back({ midi, m[b] });
        }
        for (size_t i = 1; i < sp.size(); ++i) { float d = sp[i].midi - sp[i - 1].midi; if (d > 0.5f && d < 1.5f) reib += double(std::min(sp[i].m, sp[i - 1].m)) * std::min(sp[i].m, sp[i - 1].m); }      // Halbtoene, die gleichzeitig nebeneinander liegen
    }
    t.anteil = alle > 0 ? float(gut / alle) : 0.f; t.reibung = alle > 0 ? float(reib / alle) : 0.f; t.cent = gut > 0 ? float(c / gut) : 0.f; for (float& v : t.klasse) v = alle > 0 ? float(v / alle) : 0.f; return t;
}

// ---------------------------------------------------------------- Klangbild als PNG (unkomprimiert)
static void schreibePng(const std::string& p, int w, int h, const std::vector<uint8_t>& rgb) {
    static const std::vector<uint32_t> T = [] { std::vector<uint32_t> t(256); for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; } return t; }();
    std::vector<uint8_t> roh; for (int y = 0; y < h; ++y) { roh.push_back(0); roh.insert(roh.end(), rgb.begin() + y * w * 3, rgb.begin() + (y + 1) * w * 3); }
    std::vector<uint8_t> z{ 0x78, 1 }; uint32_t a = 1, b = 0; for (uint8_t v : roh) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (size_t i = 0; i < roh.size(); i += 65535) { size_t n = std::min<size_t>(65535, roh.size() - i); z.push_back(i + n >= roh.size()); for (size_t v : { n, ~n }) { z.push_back(uint8_t(v)); z.push_back(uint8_t(v >> 8)); } z.insert(z.end(), roh.begin() + std::ptrdiff_t(i), roh.begin() + std::ptrdiff_t(i + n)); }
    for (uint32_t v : { b >> 8, b, a >> 8, a }) z.push_back(uint8_t(v));
    FILE* f = std::fopen(p.c_str(), "wb"); if (!f) return; std::fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    auto teil = [&](const char* n, const std::vector<uint8_t>& d) { std::vector<uint8_t> t(n, n + 4); t.insert(t.end(), d.begin(), d.end()); uint32_t c = ~0u; for (uint8_t v : t) c = T[(c ^ v) & 255] ^ (c >> 8); c = ~c; uint32_t l = uint32_t(d.size()); uint8_t k[4] = { uint8_t(l >> 24), uint8_t(l >> 16), uint8_t(l >> 8), uint8_t(l) }; std::fwrite(k, 1, 4, f); std::fwrite(t.data(), 1, t.size(), f); uint8_t e[4] = { uint8_t(c >> 24), uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c) }; std::fwrite(e, 1, 4, f); };
    std::vector<uint8_t> ih; for (int v : { w, h }) for (int s = 24; s >= 0; s -= 8) ih.push_back(uint8_t(v >> s)); for (int v : { 8, 2, 0, 0, 0 }) ih.push_back(uint8_t(v)); teil("IHDR", ih); teil("IDAT", z); teil("IEND", {}); std::fclose(f);
}
constexpr int KW = 500, KH = 176, KU = 28; static std::vector<std::pair<std::string, std::vector<uint8_t>>> kacheln;
static void klangbild(const Aufnahme& a) {                // oben Spektrum 40 Hz..16 kHz logarithmisch, unten Wellenform
    const int W = KW, H = KH, U = KU, N = 4096; const bool nah = a.name.rfind("stimme", 0) == 0; const int laenge = nah ? std::min(a.n(), SR * 3 / 2) : a.n(), M = nah ? 1024 : N; std::vector<uint8_t> px(size_t(W * (H + U)) * 3, 8);
    for (int x = 0; x < W; ++x) {
        int mitte = int(int64_t(x) * laenge / W); auto m = spektrum(a, mitte - M / 2, M);
        for (int y = 0; y < H; ++y) { float f = 40.f * std::pow(400.f, 1.f - float(y) / float(H)), b = f * float(M) / float(SR); size_t i = std::min(size_t(b), m.size() - 2); float v = lerp(m[i], m[i + 1], b - float(i)), d = clamp01((db(v) + 96.f) / 76.f); uint8_t* p = &px[size_t(y * W + x) * 3]; p[0] = uint8_t(255 * clamp01(d * 1.7f - 0.35f)); p[1] = uint8_t(255 * clamp01(d * d * 1.05f)); p[2] = uint8_t(255 * clamp01(d < 0.5f ? d * 1.1f : 0.55f - (d - 0.5f) * 0.6f)); }
        for (int k = 1; k <= 8; ++k) { int y = int((1.f - std::log(float(k == 8 ? 10000 : 50 << k) / 40.f) / std::log(400.f)) * H); if (y > 0 && y < H && x % 8 < 2) { uint8_t* p = &px[size_t(y * W + x) * 3]; p[0] = p[1] = p[2] = 120; } }     // 100 200 400 .. 6400 10000 Hz
        float s = 0; for (int i = mitte; i < int(int64_t(x + 1) * laenge / W); ++i) s = std::max(s, std::fabs(a.m(i))); int h = int(clamp01(s * 1.2f) * U); for (int y = 0; y < h; ++y) { uint8_t* p = &px[size_t((H + U - 1 - y) * W + x) * 3]; p[0] = 230; p[1] = 190; p[2] = 120; }
    }
    std::lock_guard<std::mutex> l(mFehler); kacheln.push_back({ a.name, std::move(px) });
}
// Zwei Spalten, sechs Zeilen je Blatt; die Reihenfolge steht in der Ausgabe
static void blaetter() {
    const int KA = KH + KU + 6, W = KW * 2 + 6;
    for (size_t b = 0; b * 10 < kacheln.size(); ++b) {
        std::vector<uint8_t> px(size_t(W * KA * 5) * 3, 60); std::printf("  Blatt %d:", int(b));
        for (size_t k = b * 10; k < std::min(kacheln.size(), b * 10 + 10); ++k) { size_t s = k % 10; std::printf(" %s", kacheln[k].first.c_str()); for (size_t y = 0; y < size_t(KH + KU); ++y) std::memcpy(&px[((s / 2 * size_t(KA) + y) * size_t(W) + (s % 2) * size_t(KW + 6)) * 3], &kacheln[k].second[y * size_t(KW) * 3], size_t(KW) * 3); }
        std::printf("\n"); schreibePng(ordner + "/ton_blatt" + std::to_string(b) + ".png", W, KA * 5, px);
    }
}

// Rechenzeit dieses Fadens, unabhaengig davon, was der PC sonst gerade tut
static double fadenzeit() { FILETIME a, b, k, u; GetThreadTimes(GetCurrentThread(), &a, &b, &k, &u); auto z = [](FILETIME f) { return double((uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime) * 1e-7; }; return z(k) + z(u); }

// ---------------------------------------------------------------- Pruefungen
static Mess fertig(const Aufnahme& a, float grenze = 1000.f) {               // grenze: erlaubter Knick, 1000 = Schlag- und Tropfgeraeusche duerfen
    schreibeWav(a); if (bilder) klangbild(a); Mess m = miss(a); float wo = 0, kn = knacks(a, &wo);
    std::lock_guard<std::mutex> l(mFehler); bool ok = !m.nan && m.spitze < 1.f && m.gleich < 0.0015f && kn < grenze; if (!ok) ++fehler;
    std::printf("  %s %-22s Spitze %5.1f dB  Mittel %6.1f  Lautheit %6.1f  lauteste 0,4 s %6.1f  Schwerpunkt %5.0f Hz  Gleichanteil %.5f  Knick %4.1f bei %.2f s%s\n", ok ? "ok    " : "FEHLER", a.name.c_str(), db(m.spitze), m.rms, m.laut, m.lautMax, m.schwer, m.gleich, kn, wo, m.nan ? "  NaN!" : "");
    return m;
}
static const char* KLANG[] = { "auswahl", "bestaetigen", "blaettern", "muenze", "muenzeweg", "tuer", "automat", "bellen", "zug", "faden", "farbe", "schreck", "verlust", "freude", "sprung", "miau", "schnurren", "schnuppern", "flattern", "kraehe", "donner", "bahn", "kamera", "ratsche", "wischen", "nadel", "kiste", "giessen", "reissen", "hammer", "funk", "matsch", "kapitel" };
static const char* WER[] = { "ich", "brzoska", "tomek", "wuttke", "kiki", "adomeit", "sandmann", "nilay", "juri" };
static const char* INSTR[] = { "dose", "harmonium", "saite", "metall", "bass", "besen", "floete", "klavier", "glocke" };
static const char* TONN[] = { "C", "Cis", "D", "Dis", "E", "F", "Fis", "G", "Gis", "A", "Ais", "B" };
// Eine halbe Stunde Spielzeit mit wechselnder Lage: bleibt alles endlich, begrenzt und etwa gleich laut?
static int langlauf() {
    Ton t; Rng r(9); Umgebung u; std::vector<float> x(BILD * 2); double e = 0; float spitze = 0; bool nan = false;
    for (int b = 0; b < 60 * 1800; ++b) {
        if (b % 600 == 0) { u.stunde = 7 + float(b / 600 % 72) * 0.25f; u.regen = r.chance(0.3f) ? r.f() : 0.f; u.feuer = r.f(); u.waesche = r.f(); u.kanal = r.f(); u.schrott = r.f(); u.bogen = r.f(); u.spannung = r.chance(0.2f) ? r.f() : 0.f; u.atelier = r.chance(0.3f); if (b % 9000 == 0) u.freund[b / 9000 % 8] = 1; }
        t.umgebung(u); t.kreide(u.atelier ? r.f() : 0.f, r.i(5), r.f()); if (b % 7 == 0 && b % 900 < 300) t.murmeln(b / 900 % 9, r.f()); if (r.chance(0.01f)) t.spiele(Klang(r.i(int(Klang::ANZAHL)))); if (b % 25 == 0) t.schritt(r.sym(1), false, Boden(r.i(4)));
        t.render(x.data(), BILD); for (float v : x) { if (!std::isfinite(v)) nan = true; spitze = std::max(spitze, std::fabs(v)); e += double(v) * v; }
        if (b % 10800 == 10799) { std::printf("  Minute %2d: Mittel %.1f dB, Spitze %.3f%s\n", (b + 1) / 3600, db(std::sqrt(e / (10800.0 * BILD * 2))), spitze, nan ? " NaN" : ""); e = 0; spitze = 0; }
    }
    return nan ? 1 : 0;
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) { if (!std::strcmp(argv[i], "--bilder")) bilder = true; if (!std::strcmp(argv[i], "--lang")) return langlauf(); }
    ordner = std::string(RF_QUELLE) + "/vorschau"; std::filesystem::create_directories(ordner);
    auto t0 = std::chrono::steady_clock::now(); auto seit = [&](auto s) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - s).count(); };
    using Lauf = std::future<Aufnahme>; auto los = [](auto f) { return std::async(std::launch::async, f); };

    std::printf("Musik\n");
    {
        static const float ST[4] = { 8, 14, 19, 23 }; static const char* TZ[4] = { "morgen", "tag", "abend", "nacht" }; std::vector<Lauf> allein, alle;
        for (int p = 0; p < 4; ++p) for (int v = 0; v < 2; ++v) (v ? alle : allein).push_back(los([=] {
            return nimm(std::string(v ? "musik_alle_" : "musik_allein_") + TZ[p], v ? 110.f : 60.f, [=](Ton& t, int b) { if (b) return; Umgebung u; u.stunde = ST[p]; if (v) for (float& f : u.freund) f = 1; t.umgebung(u); t.lautstaerke(1, 1, 0); }); }));
        for (int p = 0; p < 4; ++p) for (int v = 0; v < 2; ++v) {
            Aufnahme a = (v ? alle : allein)[size_t(p)].get(); Mess m = fertig(a, 20); Tonart k = tonart(a);
            char h[200] = ""; int o[12]; for (int i = 0; i < 12; ++i) o[i] = i; std::sort(o, o + 12, [&](int x, int y) { return k.klasse[x] > k.klasse[y]; }); for (int i = 0; i < 7; ++i) std::snprintf(h + std::strlen(h), 40, " %s %.0f%%", TONN[o[i]], k.klasse[o[i]] * 100);
            pruefe(k.anteil > (v ? 0.94f : 0.97f) && k.cent < 12 && k.reibung < 0.03f, "Tonart: %.1f%% der Toene auf der Leiter, %.1f Cent daneben, Halbton-Reibung %.1f%%, staerkste%s", k.anteil * 100, k.cent, k.reibung * 100, h);
            pruefe(m.laut > (v ? -30.f : -38.f) && m.laut < (v ? -18.f : -24.f), "Lautheit im Rahmen");
        }
        { Aufnahme h = nimm("", 4.f, [](Ton& t, int b) { if (!b) t.lautstaerke(1, 1, 0); }); int i = 2 * SR; while (i < h.n() && std::fabs(h.m(i)) < 0.012f) ++i; std::fill(h.x.begin() + i * 2, h.x.end(), 0.f); pruefe(i < h.n() && knacks(h) > 20, "Gegenprobe: ein hart abgeschnittener Ton faellt auf (Knick %.0f)", knacks(h)); }
        // Das Motiv: Stufen 1 5 6 5 am Anfang des ersten Abschnitts, abends in D dorisch
        std::vector<Lauf> einzeln;
        for (int i = 0; i < 9; ++i) einzeln.push_back(los([=] { constexpr int BLOCK = tn::BLOCK; auto mu = std::make_unique<tn::Musik>(5u); mu->solo = 1u << i; Umgebung u; u.stunde = 19; for (float& f : u.freund) f = 1; Aufnahme a; a.name = std::string("instrument_") + INSTR[i]; int n = 100 * SR / BLOCK; a.x.resize(size_t(n) * BLOCK * 2); tn::Bus b; for (int k = 0; k < n; ++k) { b.leer(); mu->block(u, 0, b); for (int s = 0; s < BLOCK; ++s) { a.x[size_t(k * BLOCK + s) * 2] = b.l[s]; a.x[size_t(k * BLOCK + s) * 2 + 1] = b.r[s]; } } return a; }));
        std::vector<Aufnahme> in; for (auto& f : einzeln) in.push_back(f.get());
        for (int i = 0; i < 9; ++i) { fertig(in[size_t(i)], 20); if (i == 3 || i == 5) continue; Tonart k = tonart(in[size_t(i)]); pruefe(k.anteil > 0.95f && k.cent < 15, "%s: %.1f%% auf der Leiter, %.1f Cent", INSTR[i], k.anteil * 100, k.cent); }
        const float beat = 60.f / 62.f; const float wann[4] = { 0, 1.5f, 2.f, 3.f }; const int soll[4] = { 62, 69, 71, 69 }; char txt[120] = ""; bool gut = true;
        for (int i = 0; i < 4; ++i) { float f = grundton(in[0], int((1.6f + wann[i] * beat + 0.11f) * SR), 6000, 180, 700); float midi = f > 0 ? 69 + 12 * std::log2(f / 440.f) : 0; gut = gut && std::fabs(midi - float(soll[i])) < 0.35f; std::snprintf(txt + std::strlen(txt), 30, " %.2f(%d)", midi, soll[i]); }
        pruefe(gut, "Motiv D A B A gehoert:%s", txt);
    }

    std::printf("Stimmen\n");
    {
        std::vector<Lauf> l; static const float TAKT[9] = { .10f, .115f, .125f, .135f, .095f, .13f, .115f, .08f, .10f };
        for (int w = 0; w < 9; ++w) l.push_back(los([=] { float naechste = 0.2f; int k = 0; return rein(nimm(std::string("stimme_") + WER[w], 5.f, [=](Ton& t, int b) mutable { if (!b) t.lautstaerke(1, 0, 1); float z = float(b) / 60.f; if (z >= naechste) { ++k; t.murmeln(w, k % 7 == 3 ? 1.f : 0.f); naechste += TAKT[w] * (k % 13 == 0 ? 5.f : 1.f); } })); }));
        struct S { float f0, schwer, laut, klar; }; std::vector<S> s;
        for (int w = 0; w < 9; ++w) {
            Aufnahme a = l[size_t(w)].get(); Mess m = fertig(a, 12); std::vector<float> f, kl; double oben = 0, unten = 1e-12;
            for (int i = 9600; i + 6000 < a.n(); i += 1200) { float g, x = grundton(a, i, 1600, 55, 480, &g); if (x > 0) kl.push_back(g); if (x > 0 && g > 0.6f) f.push_back(x); }
            for (int i = 9600; i + 4096 < a.n(); i += 4096) { auto sp = spektrum(a, i, 4096); for (size_t b = 26; b < 700; ++b) { double p = sp[b]; oben += p * double(b) * SR / 4096; unten += p; } }      // ab 300 Hz nach Betrag: der Mundraum, nicht der Grundton
            std::sort(f.begin(), f.end()); std::sort(kl.begin(), kl.end()); float med = f.empty() ? 0 : f[f.size() / 2]; s.push_back({ med, float(oben / unten), m.lautMax, kl.empty() ? 0.f : kl[kl.size() / 2] });
            pruefe(f.size() > 20, "Grundton %.0f Hz (%.0f..%.0f), Mundraum %.0f Hz, Klarheit %.2f, %d Messungen", med, f.empty() ? 0 : f[f.size() / 10], f.empty() ? 0 : f[f.size() * 9 / 10], s.back().schwer, s.back().klar, int(f.size()));
        }
        float eng = 99; int e1 = 0, e2 = 0; for (int a = 0; a < 9; ++a) for (int b = a + 1; b < 9; ++b) { float d = std::hypot(12 * std::log2(s[size_t(a)].f0 / s[size_t(b)].f0), 12 * std::log2(s[size_t(a)].schwer / s[size_t(b)].schwer)); if (d < eng) { eng = d; e1 = a; e2 = b; } }
        pruefe(eng > 2.f, "aehnlichstes Paar %s/%s: Abstand %.1f Halbtoene in Grundton und Schwerpunkt", WER[e1], WER[e2], eng);
    }

    std::printf("Umgebung (an bei 1 s, aus bei 9 s)\n");
    {
        static const char* N[8] = { "regen", "feuer", "waesche", "kanal", "schrott", "bogen", "nacht", "morgen" }; std::vector<Lauf> l;
        for (int i = 0; i < 8; ++i) l.push_back(los([=] { return nimm(std::string("ort_") + N[i], i == 2 ? 30.f : i >= 6 ? 16.f : 12.f, [=](Ton& t, int b) { Umgebung u; u.stunde = i == 6 ? 23.5f : i == 7 ? 7.5f : 13; const bool an = b >= 60 && (b < 540 || i == 2); if (!b) t.lautstaerke(1, 0, 1); if (an) { if (i == 0) u.regen = 1; if (i == 1) u.feuer = 1; if (i == 2) u.waesche = 1; if (i == 3) u.kanal = 1; if (i == 4) u.schrott = 1; if (i == 5) u.bogen = 1; } t.umgebung(u); }); }));
        for (int i = 0; i < 8; ++i) { Aufnahme a = l[size_t(i)].get(); Mess m = fertig(a, i ? 20.f : 1000.f); pruefe(m.lautMax > -50 && m.lautMax < -22, "Lautheit im Rahmen (Hintergrund)"); if (i < 6 && i != 2) { float mitte = sprungIn(a, 3, 8.8f), rand = std::max(sprungIn(a, 0.95f, 1.6f), sprungIn(a, 8.95f, 11.f)); pruefe(rand <= mitte * 1.05f + 0.002f, "Ein- und Ausblenden: groesster Sprung %.4f, mittendrin %.4f", rand, mitte); } }
    }

    std::printf("Raeume, Wetter, Laune\n");
    {
        struct R { const char* n; std::function<void(Umgebung&)> f; float von, bis; }; static const R RR[] = {
            { "kueche", [](Umgebung& u) { u.innen = 1; u.uhr = 1; u.feuer = .3f; }, -58, -26 }, { "pforte", [](Umgebung& u) { u.innen = 1; u.radio = 1; u.uhr = .5f; }, -58, -26 }, { "laden", [](Umgebung& u) { u.innen = 1; u.naeh = 1; }, -58, -24 },
            { "stadt", [](Umgebung& u) { u.stadt = 1; u.menge = .55f; }, -52, -26 }, { "wind", [](Umgebung& u) { u.schnee = 1; }, -52, -24 }, { "trist", [](Umgebung& u) { u.laune = -1; }, -52, -24 }, { "nachtruhe", [](Umgebung& u) { u.stunde = 23; }, -56, -26 }, { "regen_drinnen", [](Umgebung& u) { u.regen = 1; u.innen = 1; }, -54, -26 } };
        std::vector<Lauf> l; for (auto& r : RR) l.push_back(los([&r] { return nimm(std::string("raum_") + r.n, 24.f, [&r](Ton& t, int b) { if (!b) t.lautstaerke(1, 0, 1); Umgebung u; u.stunde = 13; if (b >= 60) r.f(u); t.umgebung(u); }); }));
        for (size_t i = 0; i < l.size(); ++i) { Aufnahme a = l[i].get(); Mess m = fertig(a, 1000.f); pruefe(m.lautMax > RR[i].von && m.lautMax < RR[i].bis, "Lautheit im Rahmen"); }
        struct M { const char* n; std::function<void(Umgebung&)> f; }; static const M MM[] = { { "stadt", [](Umgebung& u) { u.stadt = 1; } }, { "wut", [](Umgebung& u) { u.laune = -1; for (float& f : u.freund) f = .3f; } }, { "froh", [](Umgebung& u) { u.laune = 1; for (float& f : u.freund) f = 1; } }, { "winter", [](Umgebung& u) { u.schnee = 1; for (float& f : u.freund) f = 1; } }, { "fest", [](Umgebung& u) { u.fest = 1; u.stunde = 20; for (float& f : u.freund) f = 1; } } };
        std::vector<Lauf> q; for (auto& r : MM) q.push_back(los([&r] { return nimm(std::string("musik_") + r.n, 90.f, [&r](Ton& t, int b) { if (b) return; Umgebung u; u.stunde = 14; r.f(u); t.umgebung(u); t.lautstaerke(1, 1, 0); }); }));
        float laut[5]{}, hell[5]{}; for (size_t i = 0; i < q.size(); ++i) { Aufnahme a = q[i].get(); Mess m = fertig(a, 20); Tonart k = tonart(a); laut[i] = m.laut; hell[i] = m.schwer; pruefe(k.anteil > .94f && k.cent < 12 && k.reibung < .03f && m.laut > -34 && m.laut < -17, "%.1f%% auf der Leiter, Reibung %.1f%%", k.anteil * 100, k.reibung * 100); }
        pruefe(hell[1] < hell[2] && laut[4] > laut[1] + 2, "Wut klingt dunkler als Freude (%.0f / %.0f Hz), das Fest ist voller (%.1f / %.1f)", hell[1], hell[2], laut[4], laut[1]);
    }

    std::printf("Klaenge\n");
    {
        std::vector<Lauf> l; for (int k = 0; k < int(Klang::ANZAHL); ++k) l.push_back(los([=] { return rein(nimm(std::string("klang_") + KLANG[k], k == 8 ? 11.f : k == 32 ? 9.f : k == 10 || k == 20 || k == 21 ? 7.5f : k >= 9 && k < 15 ? 5.5f : 3.8f, [=](Ton& t, int b) { if (!b) t.lautstaerke(1, 0, 1); if (b == 6) t.spiele(Klang(k)); }, 1.f), 1.f); }));
        for (int k = 0; k < int(Klang::ANZAHL); ++k) { Aufnahme a = l[size_t(k)].get(); Mess m = fertig(a); pruefe(m.lautMax > (k == 0 ? -55 : -46) && m.lautMax < -17, "Lautheit im Rahmen"); float ende = sprungIn(a, float(a.n()) / SR - 0.4f, 99); pruefe(ende < 0.004f, "Ausklang: groesster Sprung am Ende %.5f", ende); }
        static const char* BO[4] = { "pflaster", "nass", "schnee", "holz" }; for (int v = 0; v < 8; ++v) { const bool r = v & 1; const Boden bo = Boden(v / 2); fertig(rein(nimm(std::string("schritt_") + BO[v / 2] + (r ? "_rennen" : ""), 5.f, [=](Ton& t, int b) { if (!b) t.lautstaerke(1, 0, 1); if (b % (r ? 17 : 32) == 5) t.schritt(-0.4f + 0.8f * float(b) / 300.f, r, bo); }, 1.f), 1.f)); }
    }

    std::printf("Kreide (Tempo steigt, faellt, einzelne Striche)\n");
    {
        static const char* N[6] = { "oelkreide", "kohle", "pinsel", "finger", "radierer", "feder" };
        for (int w = 0; w < 6; ++w) {
            Aufnahme a = rein(nimm(std::string("kreide_") + N[w], 12.f, [=](Ton& t, int b) { if (!b) t.lautstaerke(1, 0, 1); float z = float(b) / 60.f, v = z < 1 ? 0 : z < 5 ? (z - 1) / 4 : z < 7 ? 1.f - (z - 5) / 2 : z < 11 ? std::fabs(std::sin((z - 7) * 5.f)) * (std::fmod(z, 1.f) < 0.75f ? 0.7f : 0.f) : 0; t.kreide(v, w, 0.35f + 0.4f * std::fabs(std::sin(z * 0.7f))); }, 1.f), 1.f);
            Mess m = fertig(a, 20); auto teil = [&](float von, float bis) { Aufnahme q; q.x.assign(a.x.begin() + int(von * SR) * 2, a.x.begin() + int(bis * SR) * 2); return miss(q); }; Mess langsam = teil(1.6f, 2.6f), schnell = teil(4.2f, 5.2f);
            pruefe(m.lautMax < -21 && schnell.laut > langsam.laut + 3 && schnell.schwer > langsam.schwer, "langsam %.1f / %.0f Hz, schnell %.1f / %.0f Hz", langsam.laut, langsam.schwer, schnell.laut, schnell.schwer);
        }
        Aufnahme a = rein(nimm("kreide_verstummt", 2.f, [](Ton& t, int b) { if (!b) t.lautstaerke(1, 0, 1); if (b < 60) t.kreide(0.8f, 0, 0.8f); })); Aufnahme r; r.x.assign(a.x.begin() + int(1.7f * SR) * 2, a.x.end()); pruefe(miss(r).laut < -45, "ohne Meldung vom Spiel still nach 0,7 s: %.1f", miss(r).laut);
    }

    std::printf("Gefahr, Atelier, neue Freundschaft\n");
    {
        fertig(nimm("musik_gefahr", 40.f, [](Ton& t, int b) { Umgebung u; u.stunde = 22; for (int i = 0; i < 4; ++i) u.freund[i] = 1; u.spannung = clamp01((float(b) / 60.f - 12.f) / 4.f) * (b > 1800 ? 0.f : 1.f); t.umgebung(u); }));
        Mess a = miss(nimm("", 40.f, [](Ton& t, int b) { if (b) return; Umgebung u; u.stunde = 15; u.freund[0] = u.freund[4] = 1; t.umgebung(u); t.lautstaerke(1, 1, 0); }, 5)), at = fertig(nimm("musik_atelier", 40.f, [](Ton& t, int b) { if (b >= -299) return; Umgebung u; u.stunde = 15; u.freund[0] = u.freund[4] = 1; u.atelier = true; t.umgebung(u); t.lautstaerke(1, 1, 0); }, 5));
        pruefe(at.laut < a.laut - 3, "Atelier ist ruhiger: %.1f statt %.1f", at.laut, a.laut);
        fertig(nimm("musik_neuer_freund", 60.f, [](Ton& t, int b) { Umgebung u; u.stunde = 19; u.freund[1] = clamp01((float(b) / 60.f - 14.f) / 2.f); t.umgebung(u); if (b == 14 * 60) t.spiele(Klang::Faden); if (b == 0) t.lautstaerke(1, 1, 1); }));
    }

    std::printf("Alles zusammen\n");
    {
        auto voll = [](Ton& t, int b) {
            Umgebung u; u.stunde = 8 + float(b) / 60.f * 0.05f; u.regen = 0.7f; u.feuer = u.waesche = u.kanal = u.schrott = u.bogen = 0.7f; u.spannung = 0.4f; for (float& f : u.freund) f = 1; t.umgebung(u); t.kreide(0.6f, b / 200 % 5, 0.7f);
            if (b % 20 == 0) t.schritt(0, true, b % 40 ? Boden::Stein : Boden::Nass); if (b % 6 == 0) t.murmeln(b / 60 % 9, 0.2f); if (b % 30 == 0) t.spiele(Klang(b / 30 % int(Klang::ANZAHL)));
        };
        fertig(nimm("alles", 20.f, voll));
        double ts = fadenzeit(); nimm("", 60.f, voll); double s = fadenzeit() - ts; pruefe(s / 60.0 < 0.05, "Rechenzeit unter Volllast: %.2f%% eines Kerns (60 s in %.2f s)", s / 60.0 * 100, s);
        ts = fadenzeit(); nimm("", 60.f, [](Ton& t, int b) { Umgebung u; u.stunde = 20; u.feuer = 0.5f; for (float& f : u.freund) f = 1; t.umgebung(u); if (b % 30 == 0) t.schritt(0, false, Boden::Stein); }); s = fadenzeit() - ts; pruefe(s / 60.0 < 0.03, "Rechenzeit im normalen Spiel: %.2f%%", s / 60.0 * 100);
        Aufnahme st = nimm("sturm", 4.f, [](Ton& t, int b) { for (int i = 0; i < 12; ++i) { t.spiele(Klang((b * 7 + i) % int(Klang::ANZAHL)), 0, 1.5f); t.schritt(0, true, Boden::Nass); t.murmeln((b + i) % 9, 1); } }); Mess m = fertig(st); pruefe(m.spitze <= 0.901f, "Ueberlast: Begrenzer haelt bei %.3f", m.spitze);
        Aufnahme r = nimm("regler", 6.f, [](Ton& t, int b) { Umgebung u; u.stunde = 19; u.freund[0] = 1; u.regen = 0.6f; t.umgebung(u); float v = b / 60 % 2 ? 0.f : 1.f; t.lautstaerke(v, 1, 1); }); float mitte = 0, rand = 0; for (int i = 1; i < 6; ++i) { rand = std::max(rand, sprungIn(r, float(i) - 0.01f, float(i) + 0.12f)); mitte = std::max(mitte, sprungIn(r, float(i) + 0.3f, float(i) + 0.95f)); } pruefe(rand < mitte * 1.3f + 0.002f, "Lautstaerke springt nicht: %.4f gegen %.4f", rand, mitte);
        // gleiche Mischung, egal in welchen Stuecken abgeholt wird
        { Ton a, b; std::vector<float> x(9600), y(9600); a.spiele(Klang::Tuer); b.spiele(Klang::Tuer); a.render(x.data(), 4800); for (int i = 0, k = 0; i < 4800; k = (k * 7 + 13) % 211) { int n = std::min(k + 1, 4800 - i); b.render(y.data() + i * 2, n); i += n; } pruefe(x == y, "Stueckelung aendert nichts"); }
        // zwei Faeden: Spiel meldet, Tonfaden rechnet
        { Ton t; std::atomic<bool> halt{ false }; std::atomic<bool> gut{ true }; std::thread f([&] { std::vector<float> x(960); while (!halt) { t.render(x.data(), 480); for (float v : x) if (!(std::fabs(v) < 1.f)) gut = false; } }); for (int i = 0; i < 200000; ++i) { t.schritt(0, false, Boden::Nass); t.murmeln(i % 9, 0); t.spiele(Klang(i % int(Klang::ANZAHL))); Umgebung u; u.regen = float(i % 100) / 100; t.umgebung(u); t.kreide(0.5f, i % 5, 1); } halt = true; f.join(); pruefe(gut, "zwei Faeden gleichzeitig"); }
        pruefe(angefordert == 0, "Speicheranforderungen im Tonfaden: %d", angefordert.load());
    }
    if (bilder) blaetter();
    std::printf("  Laufzeit %.1f s\n", seit(t0));
    std::printf(fehler ? "\n%d FEHLER\n" : "\nalles in Ordnung\n", fehler);
    return fehler ? 1 : 0;
}
