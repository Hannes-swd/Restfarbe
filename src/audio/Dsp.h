#pragma once
// Bausteine der Klangsynthese. Nichts hier fordert Speicher an oder sperrt.
#include "core/Basis.h"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

namespace tn {
constexpr float SR = 48000.f, DT = 1.f / SR;
constexpr int BLOCK = 64;                       // Steuerwerte aendern sich hoechstens alle 1,3 ms
constexpr float BDT = float(BLOCK) * DT;

// Ein Mischweg: links, rechts und der Anteil, der in den Hall geht
struct Bus {
    float l[BLOCK]{}, r[BLOCK]{}, h[BLOCK]{};
    void leer() { std::memset(this, 0, sizeof *this); }
};

struct SinTab { float t[4098]; SinTab() { for (int i = 0; i < 4098; ++i) t[i] = float(std::sin(double(i) * 6.283185307179586 / 4096.0)); } };
inline const SinTab SINTAB;
// Phase in Umdrehungen, muss >= 0 sein
inline float sinus(float p) {
    float x = (p - float(int(p))) * 4096.f; int i = int(x); float f = x - float(i);
    return SINTAB.t[i] + (SINTAB.t[i + 1] - SINTAB.t[i]) * f;
}
inline void dreh(float& p, float inc) { p += inc; if (p >= 1.f) p -= float(int(p)); }
inline float expS(float x) {                    // schnelles exp fuer x <= 0, Fehler unter 0,01 %
    if (x < -60.f) return 0.f;
    float p = x * 1.44269504f, fl = std::floor(p), f = p - fl;
    float m = 1.f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
    return m * std::bit_cast<float>(uint32_t(int(fl) + 127) << 23);
}
inline float hz(float midi) { return 440.f * std::pow(2.f, (midi - 69.f) / 12.f); }
inline float weich(float x) { return x / std::sqrt(1.f + x * x); }        // sanfte Saettigung
inline float fenster(float x) { return x <= 0.f || x >= 1.f ? 0.f : 0.5f - 0.5f * sinus(x + 0.25f); }   // Huegel 0..1..0
inline float zerfall(float sek) { return std::exp(-6.9078f / (std::max(sek, 1e-4f) * SR)); }            // Faktor je Wert, sek = Zeit bis -60 dB

struct Pan { float l, r; };
inline Pan pan(float p) { p = p < -1.f ? -1.f : (p > 1.f ? 1.f : p); float w = (p + 1.f) * 0.125f; return { sinus(w + 0.25f), sinus(w) }; }

// Wert, der weich zum Ziel laeuft und im Block linear verbunden wird
struct Rampe {
    float a = 0, b = 0;
    void weiter(float ziel, float tau) { a = b; b = ziel + (b - ziel) * std::exp(-BDT / tau); if (std::fabs(b - ziel) < 1e-6f) b = ziel; }
    float bei(int i) const { return a + (b - a) * (float(i + 1) / float(BLOCK)); }
    bool still() const { return a < 1e-5f && b < 1e-5f; }
};

struct Rauschen {
    uint32_t s;
    explicit Rauschen(uint32_t seed = 1) : s(hashU(seed + 77u) | 1u) {}
    uint32_t bits() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float tick() { return float(int32_t(bits())) * (1.f / 2147483648.f); }  // -1..1
    float f() { return float(bits() >> 8) * (1.f / 16777216.f); }          // 0..1
    float r(float a, float b) { return a + (b - a) * f(); }
    float um(float w) { return 1.f + w * tick(); }                         // zufaelliger Faktor um 1
    bool chance(float p) { return f() < p; }
    int i(int n) { return int(bits() % uint32_t(n)); }
};
struct Rosa {                                   // Rauschen mit -3 dB je Oktave (nach Kellet)
    float a = 0, b = 0, c = 0;
    float tick(float w) { a = 0.99765f * a + w * 0.0990460f; b = 0.96300f * b + w * 0.2965164f; c = 0.57000f * c + w * 1.0526913f; return (a + b + c + w * 0.1848f) * 0.22f; }
};

struct Tief {                                   // Tiefpass 6 dB
    float y = 0, a = 1;
    void set(float f) { a = 1.f - std::exp(-2.f * PI * std::min(f, 22000.f) / SR); }
    float tick(float x) { y += a * (x - y); return y; }
};
struct Hoch {                                   // Hochpass 6 dB, nimmt auch Gleichanteil weg
    float y = 0, a = 0.002f;
    void set(float f) { a = 1.f - std::exp(-2.f * PI * f / SR); }
    float tick(float x) { y += a * (x - y); return x - y; }
};
struct Svf {                                    // stabiler Zustandsfilter, darf im Lauf verstellt werden
    float i1 = 0, i2 = 0, a1 = 1, a2 = 0, a3 = 0, k = 1;
    void set(float f, float q) {
        float g = std::tan(PI * std::clamp(f, 10.f, 21000.f) / SR); k = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick(float x, float& lp, float& bp) {
        float v3 = x - i2, v1 = a1 * i1 + a2 * v3, v2 = i2 + a2 * i1 + a3 * v3;
        i1 = 2.f * v1 - i1; i2 = 2.f * v2 - i2; lp = v2; bp = v1 * k;      // bp: Spitze = 1
    }
    float bp(float x) { float l, b; tick(x, l, b); return b; }
    float lp(float x) { float l, b; tick(x, l, b); return l; }
    float hp(float x) { float l, b; tick(x, l, b); return x - b - l; }
    void null() { i1 = i2 = 0; }
};

// Schwingende Koerper: jede Eigenschwingung ist ein gedaempfter Zeiger. Ein Schlag beginnt bei 0, also ohne Knacken.
template <int N> struct Modi {
    static_assert(N % 4 == 0);
    float re[N]{}, im[N]{}, cr[N]{}, ci[N]{}, e[N]{}, wart[N]{}, hart = 1; int offen = 0;      // hart 1 = Stahl auf Stahl, klein = weicher Schlag
    void leer(float h = 1.f) { for (int i = 0; i < N; ++i) re[i] = im[i] = cr[i] = ci[i] = e[i] = wart[i] = 0.f; hart = h; offen = 0; }
    void set(int i, float f, float t60, float anteil) {
        if (f > 19000.f) { cr[i] = ci[i] = e[i] = 0.f; return; }
        float r = zerfall(t60), w = 2.f * PI * f / SR; cr[i] = r * std::cos(w); ci[i] = r * std::sin(w); e[i] = anteil;
    }
    void schlag(float s, int von = 0, int bis = N) {
        if (hart >= 1.f) { for (int i = von; i < bis; ++i) re[i] += e[i] * s; return; }
        for (int i = von; i < bis; ++i) wart[i] += e[i] * s; offen = int(12.f / hart);
    }
    void daempfe(float t60) { float r = zerfall(t60); for (int i = 0; i < N; ++i) { cr[i] *= r; ci[i] *= r; } }
    float kraft() const { float s = 0; for (int i = 0; i < N; ++i) s += re[i] * re[i] + im[i] * im[i]; return s; }
    float tick(float ein = 0.f) {               // ein: Anregung, z.B. Reibung
        if (offen > 0) { --offen; for (int i = 0; i < N; ++i) { float d = wart[i] * hart; re[i] += d; wart[i] -= d; } }
        __m128 sum = _mm_setzero_ps(), x = _mm_set1_ps(ein);
        for (int k = 0; k < N; k += 4) {
            __m128 a = _mm_loadu_ps(re + k), b = _mm_loadu_ps(im + k), c = _mm_loadu_ps(cr + k), s = _mm_loadu_ps(ci + k);
            __m128 na = _mm_add_ps(_mm_sub_ps(_mm_mul_ps(a, c), _mm_mul_ps(b, s)), _mm_mul_ps(x, _mm_loadu_ps(e + k)));
            __m128 nb = _mm_add_ps(_mm_mul_ps(a, s), _mm_mul_ps(b, c));
            _mm_storeu_ps(re + k, na); _mm_storeu_ps(im + k, nb); sum = _mm_add_ps(sum, nb);
        }
        sum = _mm_add_ps(sum, _mm_movehl_ps(sum, sum)); sum = _mm_add_ss(sum, _mm_shuffle_ps(sum, sum, 1));
        return _mm_cvtss_f32(sum);
    }
    void block(float* out, int n) { for (int i = 0; i < n; ++i) out[i] += tick(); }
};

// Gezupfte Saite nach Karplus und Strong: ein Umlauf mit Daempfung, genau gestimmt ueber einen Allpass
template <int N> struct Saite {
    float buf[N]{}; int w = 0, len = 0, seit = 0;
    float a = 1, lp = 0, g = 0, c = 0, x1 = 0, y1 = 0;
    void zupfen(float f, float t60, float grenze, float ort, float hell, float laut, Rauschen& rn) {
        float per = SR / f, om = 2.f * PI * f / SR;
        a = 1.f - std::exp(-2.f * PI * std::min(grenze, 18000.f) / SR);   // Daempfung der Obertoene im Umlauf
        float q = 1.f - a, verz = std::atan2(q * std::sin(om), 1.f - q * std::cos(om)) / om;
        float mag = a / std::sqrt(1.f - 2.f * q * std::cos(om) + q * q);
        g = std::min(std::pow(0.001f, per / (t60 * SR)) / mag, 0.99995f);
        float del = std::min(per - verz, float(N - 2)); len = std::max(int(del - 0.3f), 4); float fr = del - float(len);
        c = (1.f - fr) / (1.f + fr);
        // Anregung: weicher Knick der Saite plus etwas Fingerkuppe
        float ta = 1.f - std::exp(-2.f * PI * hell / SR), z = 0, z2 = 0, mittel = 0; int p = std::max(2, int(float(len) * ort));
        for (int i = 0; i < len; ++i) buf[(w - len + i + N) % N] = rn.tick() * 0.55f + (i < p ? 1.f - float(i) / float(p) : -float(i - p) / float(len - p) * 0.5f);
        for (int runde = 0; runde < 2; ++runde) for (int i = 0; i < len; ++i) {      // erste Runde nur zum Einschwingen, damit Anfang und Ende zusammenpassen
            float& b = buf[(w - len + i + N) % N]; z += ta * (b - z); z2 += ta * (z - z2); if (runde) { b = z2; mittel += z2; }
        }
        mittel /= float(len); float kraft = 1e-6f;
        for (int i = 0; i < len; ++i) { float& b = buf[(w - len + i + N) % N]; b -= mittel; kraft += b * b; }
        float s = laut / std::sqrt(kraft / float(len));
        for (int i = 0; i < len; ++i) buf[(w - len + i + N) % N] *= s;
        lp = x1 = y1 = 0; seit = 0;
    }
    void daempfe(float f) { g *= f; }
    float tick() {
        int r = w - len; if (r < 0) r += N;
        lp += a * (buf[r] - lp); float x = lp * g, y = c * (x - y1) + x1; x1 = x; y1 = y;
        buf[w] = y; if (++w == N) w = 0;
        return seit < 72 ? y * (float(++seit) / 72.f) : y;
    }
};

inline float blep(float t, float dt) {          // rundet Spruenge, damit nichts spiegelt
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
inline float saege(float& p, float inc) { dreh(p, inc); return 2.f * p - 1.f - blep(p, inc); }

// Hallraum: acht verzoegerte Wege, die sich gegenseitig speisen (Hadamard), dazu fruehe Wuerfe von Ziegelwaenden
class Hall {
public:
    Hall() { hp.set(130.f); setze(1.3f, 3200.f, 0.4f); }
    void setze(float t60, float dunkel, float frueh) {
        if (std::fabs(t60 - t) < 0.01f && std::fabs(dunkel - d) < 20.f && std::fabs(frueh - fr) < 0.01f) return;
        t = t60; d = dunkel; fr = frueh; aD = 1.f - std::exp(-2.f * PI * d / SR);
        for (int i = 0; i < 8; ++i) g[i] = std::pow(0.001f, float(LEN[i]) / (t * SR));
    }
    void block(const float* in, float* l, float* r) {        // addiert
        float mod[8], schritt[8];
        dreh(lfo, 0.31f * BDT); dreh(lfo2, 0.23f * BDT);
        for (int i = 0; i < 8; ++i) {
            float ziel = 9.f + 8.f * sinus((i & 1 ? lfo : lfo2) + float(i) * 0.137f);
            schritt[i] = (ziel - tiefe[i]) / float(BLOCK); mod[i] = tiefe[i]; tiefe[i] = ziel;
        }
        for (int n = 0; n < BLOCK; ++n) {
            float x = hp.tick(in[n]); vor[w & 4095] = x;
            float el = 0, er = 0;
            for (int k = 0; k < 5; ++k) { el += vor[(w - WL[k]) & 4095] * WG[k]; er += vor[(w - WR[k]) & 4095] * WG[k]; }
            fl += 0.35f * (el - fl); frr += 0.35f * (er - frr);
            float y = vor[(w - 1100) & 4095];
            for (int k = 0; k < 4; ++k) { float v = ap[k][(w - AL[k]) & 1023], u = y - 0.6f * v; ap[k][w & 1023] = u; y = v + 0.6f * u; }
            float o[8];
            for (int i = 0; i < 8; ++i) {
                float del = float(LEN[i]) + mod[i]; mod[i] += schritt[i]; int di = int(del); float f = del - float(di);
                float v = z[i][(w - di) & 4095]; v += (z[i][(w - di - 1) & 4095] - v) * f;
                lp[i] += aD * (v - lp[i]); o[i] = lp[i] * g[i];
            }
            l[n] += (o[0] - o[2] + o[4] - o[6] + o[1] * 0.3f) * 0.42f + fl * fr;
            r[n] += (o[1] - o[3] + o[5] - o[7] + o[0] * 0.3f) * 0.42f + frr * fr;
            for (int s = 1; s < 8; s <<= 1) for (int i = 0; i < 8; ++i) if (!(i & s)) { float a = o[i], b = o[i | s]; o[i] = a + b; o[i | s] = a - b; }
            for (int i = 0; i < 8; ++i) z[i][w & 4095] = o[i] * 0.35355339f + (i & 1 ? y : -y) * 0.5f;
            ++w;
        }
    }
private:
    static constexpr int LEN[8] = { 1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797 }, AL[4] = { 142, 107, 379, 277 };
    static constexpr int WL[5] = { 523, 991, 1427, 2111, 2903 }, WR[5] = { 617, 883, 1619, 2309, 2711 };
    static constexpr float WG[5] = { 0.55f, 0.42f, 0.34f, 0.24f, 0.17f };
    float z[8][4096]{}, ap[4][1024]{}, vor[4096]{}, g[8]{}, lp[8]{}, tiefe[8]{ 9, 9, 9, 9, 9, 9, 9, 9 };
    float t = 0, d = 0, fr = 0, aD = 1, lfo = 0, lfo2 = 0, fl = 0, frr = 0; Hoch hp; unsigned w = 0;
};
}  // namespace tn
