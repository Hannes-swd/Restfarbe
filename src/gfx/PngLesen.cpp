// Eigener PNG-Leser, damit auch Fotos gehen, die in einem Malprogramm bearbeitet wurden. Kaputte Dateien geben einfach false.
#include "gfx/Png.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
namespace {
struct Kaputt : std::runtime_error { Kaputt() : std::runtime_error("png") {} };
struct Strom {
    const std::vector<uint8_t>& d; size_t p = 2; uint32_t puffer = 0; int voll = 0;
    int bits(int n) { uint32_t v = puffer; while (voll < n) { if (p >= d.size()) throw Kaputt(); v |= uint32_t(d[p++]) << voll; voll += 8; } puffer = v >> n; voll -= n; return int(v & ((1u << n) - 1u)); }
};
struct Baum { uint16_t zahl[16]{}, zeichen[320]{};
    void bauen(const uint8_t* l, int n) { std::fill_n(zahl, 16, uint16_t(0)); for (int i = 0; i < n; i++) zahl[l[i]]++; zahl[0] = 0; int rest = 1; for (int i = 1; i < 16; i++) { rest = rest * 2 - zahl[i]; if (rest < 0) throw Kaputt(); } uint16_t ab[17]{}; for (int i = 1; i < 16; i++) ab[i + 1] = uint16_t(ab[i] + zahl[i]); for (int i = 0; i < n; i++) if (l[i]) zeichen[ab[l[i]]++] = uint16_t(i); }
    int lies(Strom& s) const { int code = 0, erst = 0, ab = 0; for (int i = 1; i < 16; i++) { code |= s.bits(1); const int z = zahl[i]; if (code - z < erst) return zeichen[ab + code - erst]; ab += z; erst = (erst + z) << 1; code <<= 1; } throw Kaputt(); } };

void auspacken(const std::vector<uint8_t>& ein, std::vector<uint8_t>& aus, size_t soll) {
    static const uint16_t LB[] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, LE[] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const uint16_t DB[] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 }, DE[] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    if (ein.size() < 6) throw Kaputt(); Strom s{ ein }; aus.reserve(soll); bool ende = false;
    while (!ende) {
        ende = s.bits(1) != 0; const int art = s.bits(2);
        if (art == 0) { s.puffer = 0; s.voll = 0; if (s.p + 4 > ein.size()) throw Kaputt(); const size_t n = size_t(ein[s.p]) | size_t(ein[s.p + 1]) << 8; s.p += 4; if (s.p + n > ein.size() || aus.size() + n > soll) throw Kaputt(); aus.insert(aus.end(), ein.begin() + ptrdiff_t(s.p), ein.begin() + ptrdiff_t(s.p + n)); s.p += n; continue; }
        if (art == 3) throw Kaputt(); Baum L, D; uint8_t l[320]{};
        if (art == 1) { for (int i = 0; i < 288; i++) l[i] = uint8_t(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8); L.bauen(l, 288); std::fill_n(l, 30, uint8_t(5)); D.bauen(l, 30); }
        else {
            static const uint8_t R[] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 }; const int nl = s.bits(5) + 257, nd = s.bits(5) + 1, nc = s.bits(4) + 4; if (nl > 286 || nd > 30) throw Kaputt();
            for (int i = 0; i < nc; i++) l[R[i]] = uint8_t(s.bits(3)); Baum C; C.bauen(l, 19); std::fill_n(l, 320, uint8_t(0));
            for (int i = 0; i < nl + nd;) { const int z = C.lies(s); if (z < 16) { l[i++] = uint8_t(z); continue; } if (z == 16 && i == 0) throw Kaputt(); const uint8_t v = z == 16 ? l[i - 1] : uint8_t(0); int n = z == 16 ? 3 + s.bits(2) : z == 17 ? 3 + s.bits(3) : 11 + s.bits(7); if (i + n > nl + nd) throw Kaputt(); while (n--) l[i++] = v; }
            L.bauen(l, nl); D.bauen(l + nl, nd);
        }
        for (;;) { int z = L.lies(s); if (z == 256) break; if (aus.size() >= soll) throw Kaputt(); if (z < 256) { aus.push_back(uint8_t(z)); continue; } z -= 257; if (z > 28) throw Kaputt(); const int n = LB[z] + s.bits(LE[z]), y = D.lies(s); if (y > 29) throw Kaputt(); const size_t weg = size_t(DB[y] + s.bits(DE[y])); if (weg > aus.size() || aus.size() + size_t(n) > soll) throw Kaputt(); for (int i = 0; i < n; i++) aus.push_back(aus[aus.size() - weg]); }
    }
}
}

bool readPng(const std::string& path, int& w, int& h, std::vector<uint8_t>& rgba) {
    try {
        std::ifstream f(path, std::ios::binary); if (!f) return false; std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {}); static const uint8_t SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; if (d.size() < 45 || !std::equal(SIG, SIG + 8, d.begin())) return false;
        auto be = [&](size_t i) { return uint32_t(d[i]) << 24 | uint32_t(d[i + 1]) << 16 | uint32_t(d[i + 2]) << 8 | uint32_t(d[i + 3]); }; std::vector<uint8_t> z, pal, tr; int tief = 0, art = 0;
        for (size_t p = 8; p + 12 <= d.size();) {
            const size_t n = be(p); if (n > d.size() || p + 12 + n > d.size()) return false; const std::string t(d.begin() + ptrdiff_t(p + 4), d.begin() + ptrdiff_t(p + 8)); const auto a = d.begin() + ptrdiff_t(p + 8);
            if (t == "IHDR") { if (n < 13) return false; w = int(be(p + 8)); h = int(be(p + 12)); tief = d[p + 16]; art = d[p + 17]; if (d[p + 20]) return false; } else if (t == "PLTE") pal.assign(a, a + ptrdiff_t(n)); else if (t == "tRNS") tr.assign(a, a + ptrdiff_t(n)); else if (t == "IDAT") z.insert(z.end(), a, a + ptrdiff_t(n)); else if (t == "IEND") break; p += 12 + n;
        }
        const int k = art == 2 ? 3 : art == 4 ? 2 : art == 6 ? 4 : art == 0 || art == 3 ? 1 : 0; if (!k || w < 2 || h < 2 || w > 8192 || h > 8192 || (tief != 8 && !(tief == 16 && art != 3) && !(tief < 8 && tief > 0 && k == 1))) return false;
        const size_t zeile = (size_t(w) * size_t(k * tief) + 7) / 8, bpp = size_t(std::max(1, k * tief / 8)); std::vector<uint8_t> r; auspacken(z, r, (zeile + 1) * size_t(h)); if (r.size() < (zeile + 1) * size_t(h)) return false;
        for (int y = 0; y < h; y++) { uint8_t* c = &r[size_t(y) * (zeile + 1) + 1]; const uint8_t* o = y ? c - zeile - 1 : nullptr; const int fi = c[-1]; if (fi > 4) return false;
            for (size_t i = 0; i < zeile; i++) { const int A = i >= bpp ? c[i - bpp] : 0, B = o ? o[i] : 0, C = o && i >= bpp ? o[i - bpp] : 0; int v = 0; if (fi == 1) v = A; else if (fi == 2) v = B; else if (fi == 3) v = (A + B) / 2; else if (fi == 4) { const int q = A + B - C, pa = std::abs(q - A), pb = std::abs(q - B), pc = std::abs(q - C); v = pa <= pb && pa <= pc ? A : pb <= pc ? B : C; } c[i] = uint8_t(c[i] + v); } }
        rgba.assign(size_t(w) * size_t(h) * 4, 255);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const uint8_t* c = &r[size_t(y) * (zeile + 1) + 1]; uint8_t v[4]{ 0, 0, 0, 255 }; auto wert = [&](int i) { if (tief >= 8) return int(c[(size_t(x) * size_t(k) + size_t(i)) * size_t(tief / 8)]); const int q = x * tief; return (c[q / 8] >> (8 - tief - q % 8)) & ((1 << tief) - 1); };
            if (art == 3) { const size_t i = size_t(wert(0)); if (i * 3 + 2 >= pal.size()) return false; for (size_t j = 0; j < 3; j++) v[j] = pal[i * 3 + j]; if (i < tr.size()) v[3] = tr[i]; }
            else if (k <= 2) { const int g = tief < 8 ? wert(0) * 255 / ((1 << tief) - 1) : wert(0); v[0] = v[1] = v[2] = uint8_t(g); if (k == 2) v[3] = uint8_t(wert(1)); } else for (int j = 0; j < k; j++) v[j] = uint8_t(wert(j));
            uint8_t* a = &rgba[(size_t(y) * size_t(w) + size_t(x)) * 4]; for (int j = 0; j < 3; j++) a[j] = uint8_t((v[j] * v[3] + 255 * (255 - v[3])) / 255);      // Durchsichtiges liegt auf weissem Papier
        }
        return true;
    } catch (const std::exception&) { return false; }
}
