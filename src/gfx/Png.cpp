#include "gfx/Png.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>
// Eigener kleiner PNG-Schreiber: unkomprimiert, dafuer ohne Bibliothek
static uint32_t crc(const uint8_t* d, size_t n, uint32_t c) {
    static const std::array<uint32_t, 256> T = [] { std::array<uint32_t, 256> t{}; for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = (k & 1) ? 0xEDB88320u ^ (k >> 1) : k >> 1; t[i] = k; } return t; }();
    for (size_t i = 0; i < n; i++) c = T[(c ^ d[i]) & 255] ^ (c >> 8);
    return c;
}
bool writePng(const std::string& path, int w, int h, const uint8_t* rgba) {
    std::vector<uint8_t> raw; raw.reserve((size_t(w) * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) for (int k = 0; k < 3; k++) raw.push_back(rgba[(size_t(y) * w + x) * 4 + k]); }
    std::vector<uint8_t> z{ 0x78, 0x01 };
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw.size(); i += 65535) {
        size_t n = std::min<size_t>(65535, raw.size() - i);
        z.push_back(i + n >= raw.size()); z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8)); z.push_back(uint8_t(~n)); z.push_back(uint8_t(~n >> 8));
        z.insert(z.end(), raw.begin() + ptrdiff_t(i), raw.begin() + ptrdiff_t(i + n));
    }
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    uint32_t ad = (b << 16) | a; for (int s = 24; s >= 0; s -= 8) z.push_back(uint8_t(ad >> s));
    FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return false;
    const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; std::fwrite(sig, 1, 8, f);
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) {
        std::vector<uint8_t> c(t, t + 4); c.insert(c.end(), d.begin(), d.end());
        uint32_t n = uint32_t(d.size()), k = ~crc(c.data(), c.size(), 0xffffffffu);
        uint8_t l[4] = { uint8_t(n >> 24), uint8_t(n >> 16), uint8_t(n >> 8), uint8_t(n) }, e[4] = { uint8_t(k >> 24), uint8_t(k >> 16), uint8_t(k >> 8), uint8_t(k) };
        std::fwrite(l, 1, 4, f); std::fwrite(c.data(), 1, c.size(), f); std::fwrite(e, 1, 4, f);
    };
    auto be = [](uint32_t v) { return std::vector<uint8_t>{ uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v) }; };
    std::vector<uint8_t> ih = be(uint32_t(w)), hh = be(uint32_t(h)); ih.insert(ih.end(), hh.begin(), hh.end()); for (int v : { 8, 2, 0, 0, 0 }) ih.push_back(uint8_t(v));
    chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", {});
    std::fclose(f); return true;
}
