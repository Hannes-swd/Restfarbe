#include "art/Papier.h"
#include <mutex>
#include <thread>

static const PapierInfo PAPIERE[int(Papier::ANZAHL)] = {
    { "karton",     "Karton vom Hof",    800, 600, hex(0x8A6E4E),    0, 0.85f },
    { "packpapier", "Packpapier",        960, 640, hex(0xB08A5C),  150, 0.45f },
    { "schwarz",    "Schwarzes Papier",  900, 676, hex(0x1D1B22),  350, 0.60f },
    { "weiss",      "Zeichenpapier",     960, 720, hex(0xEDE8DC),  600, 0.55f },
    { "leinen",     "Leinwand",         1200, 800, hex(0xD9CCB0), 1200, 0.95f },
    { "platte",     "Große Platte",     1500, 1000, hex(0xA89E8C), 1800, 0.40f },
};
const PapierInfo& papierInfo(Papier p) { int i = int(p); return PAPIERE[i < 0 || i >= int(Papier::ANZAHL) ? 0 : i]; }

const std::vector<Farbton>& farbtoene() {
    static const std::vector<Farbton> T = {
        { "kesselruss",   "Kesselruß",         hex(0x17151B), 200 },
        { "kalkweiss",    "Kalkweiß",          hex(0xF2EDDF), 200 },
        { "rostbraun",    "Rostbraun Kran 2",  hex(0x8E4520), 300 },
        { "werkrot",      "Werkrot",           hex(0xC92A1E), 500 },
        { "orange",       "Schmelzorange",     hex(0xF07A1A), 450 },
        { "schwefelgelb", "Schwefelgelb",      hex(0xF5CF23), 500 },
        { "kanalgruen",   "Kanalgrün",         hex(0x2E8A48), 500 },
        { "tuerkis",      "Kupferdachtürkis",  hex(0x22A79C), 650 },
        { "nachtblau",    "Nachtblau",         hex(0x23409E), 650 },
        { "violett9",     "Violett 9",         hex(0x7A35A8), 900 },
        { "hautrosa",     "Hautrosa Montag",   hex(0xE8A189), 400 },
        { "betongrau",    "Betongrau",         hex(0x86868A), 250 },
    };
    return T;
}
int farbtonIndex(const std::string& id) {
    const auto& t = farbtoene();
    for (size_t i = 0; i < t.size(); i++) if (id == t[i].id) return int(i);
    return -1;
}

float papierRelief(Papier p) {
    switch (p) {
    case Papier::Karton: return 0.085f;
    case Papier::Packpapier: return 0.05f;
    case Papier::Schwarz: return 0.22f;
    case Papier::Weiss: return 0.055f;
    default: return 0.13f;
    }
}

// Faser: Rauschen, das in eine Richtung lang gezogen ist und leicht schlingert
static float faser(float x, float y, float winkel, float lang, float duenn, uint32_t s) {
    float c = std::cos(winkel), n = std::sin(winkel);
    float u = x * c + y * n, v = -x * n + y * c;
    v += noise2(x * 0.03f, y * 0.03f, s + 5) * 9.f;
    return noise2(u / lang, v / duenn, s);
}

static void zelle(Papier p, float x, float y, float& korn, vec3& ton) {
    vec3 f = papierInfo(p).farbe;
    float fein = noise2(x / 1.3f, y / 1.3f, 11), mitte = noise2(x / 3.7f, y / 3.7f, 12), wolke = noise2(x / 90.f, y / 90.f, 13) * 0.6f + noise2(x / 31.f, y / 31.f, 14) * 0.4f;
    switch (p) {
    case Papier::Karton: {      // graubraune Pappe, die Wellen darunter druecken durch
        float f1 = faser(x, y, 0.35f, 17.f, 1.5f, 21), f2 = faser(x, y, 1.9f, 14.f, 1.4f, 22);
        float welle = std::sin(x * (2.f * PI / 15.f) + noise2(x / 60.f, y / 140.f, 23) * 1.6f);
        korn = fein * 0.40f + mitte * 0.34f + f1 * 0.26f + f2 * 0.24f + welle * 0.05f;
        float fleck = smooth01(0.80f, 0.90f, noise2(x / 2.1f, y / 2.1f, 24)), hell = smooth01(0.84f, 0.93f, faser(x, y, 0.9f, 9.f, 1.2f, 25));
        ton = f * (0.87f + wolke * 0.22f + welle * 0.030f + (f1 - 0.5f) * 0.16f);
        ton = glm::mix(ton, f * 0.55f, fleck * 0.45f); ton = glm::mix(ton, vec3(0.78f, 0.70f, 0.58f), hell * 0.30f);
        float knick = std::abs(x * 0.18f + y - 640.f + noise1(x / 55.f, 26) * 3.f);     // eine alte Knickfalte
        ton *= 1.f - 0.16f * smooth01(2.6f, 0.4f, knick); ton += vec3(0.07f, 0.06f, 0.05f) * smooth01(3.f, 0.f, std::abs(knick - 4.f));
        break;
    }
    case Papier::Packpapier: {  // glatter, feine Rippen quer, lange Fasern
        float rippe = std::sin(y * (2.f * PI / 4.2f) + noise2(x / 160.f, y / 160.f, 31) * 1.2f);
        float f1 = faser(x, y, 0.06f, 16.f, 1.3f, 32), f2 = faser(x, y, 1.1f, 11.f, 1.2f, 34);
        korn = fein * 0.42f + mitte * 0.20f + rippe * 0.09f + f1 * 0.24f + f2 * 0.18f;
        float strohig = smooth01(0.84f, 0.95f, faser(x, y, 0.25f, 15.f, 1.1f, 33)), dunkel = smooth01(0.86f, 0.96f, faser(x, y, 2.2f, 10.f, 1.1f, 35));
        ton = f * (0.93f + wolke * 0.10f + rippe * 0.016f + (f1 - 0.5f) * 0.07f);
        ton = glm::mix(ton, vec3(0.83f, 0.69f, 0.49f), strohig * 0.40f); ton = glm::mix(ton, f * 0.62f, dunkel * 0.40f);
        break;
    }
    case Papier::Schwarz: {     // Samt: ganz feines Korn, ein paar helle Fusseln
        korn = fein * 0.55f + noise2(x / 2.2f, y / 2.2f, 41) * 0.45f + mitte * 0.18f;
        float fussel = smooth01(0.93f, 0.985f, faser(x, y, 0.7f + noise2(x / 70.f, y / 70.f, 42) * 5.f, 12.f, 1.2f, 43));
        ton = f * (0.86f + wolke * 0.24f + (fein - 0.5f) * 0.20f) + vec3(0.11f, 0.11f, 0.12f) * fussel;
        break;
    }
    case Papier::Weiss: {       // Aquarellkorn: runde Buckel
        float buckel = noise2(x / 3.7f, y / 3.7f, 51), b2 = noise2(x / 1.9f + 9.f, y / 1.9f, 52);
        korn = buckel * 0.46f + b2 * 0.46f + fein * 0.26f;
        ton = f * (0.975f + wolke * 0.035f + (buckel - 0.5f) * 0.018f);
        break;
    }
    default: {                  // Leinen: Faeden gehen abwechselnd drueber und drunter
        const float T = 4.4f;
        float xx = x + (noise2(x / 40.f, y / 25.f, 61) - 0.5f) * 3.2f, yy = y + (noise2(x / 25.f, y / 40.f, 62) - 0.5f) * 3.2f;
        float gx = xx / T, gy = yy / T; int ix = int(std::floor(gx)), iy = int(std::floor(gy));
        float dx = gx - float(ix) - 0.5f, dy = gy - float(iy) - 0.5f;
        float dickX = 0.75f + 0.5f * hashF(uint32_t(ix) * 911u + 3u), dickY = 0.75f + 0.5f * hashF(uint32_t(iy) * 733u + 7u);
        bool quer = ((ix + iy) & 1) != 0;
        float ueber = quer ? (1.f - 4.f * dy * dy / dickY) * (1.f - 1.7f * dx * dx) : (1.f - 4.f * dx * dx / dickX) * (1.f - 1.7f * dy * dy);
        korn = std::max(ueber, -0.2f) * 0.72f + fein * 0.26f + mitte * 0.10f;
        float faden = quer ? noise2(x / 14.f, float(iy) * 3.1f, 63) : noise2(float(ix) * 3.1f, y / 14.f, 64);
        float noppe = smooth01(0.90f, 0.97f, faden);
        ton = f * (0.84f + 0.15f * clamp01(ueber) + (faden - 0.5f) * 0.10f + wolke * 0.05f) * (1.f - noppe * 0.10f);
        break;
    }
    }
}

const Bogen& papierBogen(Papier p) {
    static Bogen B[int(Papier::ANZAHL)]; static std::once_flag F[int(Papier::ANZAHL)];
    int i = std::clamp(int(p), 0, int(Papier::ANZAHL) - 1);
    std::call_once(F[i], [i] {
        Bogen& b = B[i]; const PapierInfo& in = PAPIERE[i];
        b.w = in.w + 128; b.h = in.h + 128; b.korn.resize(size_t(b.w) * b.h); b.ton.resize(b.korn.size());
        int n = std::clamp(int(std::thread::hardware_concurrency()), 1, 12);
        std::vector<std::thread> t;
        for (int k = 0; k < n; k++) t.emplace_back([&b, i, k, n] {
            for (int y = b.h * k / n; y < b.h * (k + 1) / n; y++) for (int x = 0; x < b.w; x++) {
                size_t q = size_t(y) * b.w + x; zelle(Papier(i), float(x), float(y), b.korn[q], b.ton[q]);
            }
        });
        for (auto& x : t) x.join();
        // Korn gleichmaessig verteilen, damit Druck auf jedem Papier dasselbe bedeutet
        auto [lo, hi] = std::minmax_element(b.korn.begin(), b.korn.end());
        float a = *lo, s = 2047.f / std::max(*hi - *lo, 1e-6f);
        std::vector<float> cdf(2049, 0.f);
        for (float v : b.korn) cdf[size_t((v - a) * s) + 1] += 1.f;
        for (size_t k = 1; k < cdf.size(); k++) cdf[k] += cdf[k - 1];
        for (float& v : cdf) v /= float(b.korn.size());
        for (float& v : b.korn) { float u = (v - a) * s; size_t k = std::min(size_t(u), size_t(2047)); v = lerp(cdf[k], cdf[k + 1], u - float(k)); }
    });
    return B[i];
}

int bogenStelle(const Bogen& b, uint32_t s, int x, int y, int w, int h) {
    int ox = int(s & 3u) * 42, oy = int((s >> 2) & 3u) * 42;
    if (s & 16u) x = w - 1 - x;
    if (s & 32u) y = h - 1 - y;
    return (y + oy) * b.w + x + ox;
}
