#include "Ton.h"
#include "Effekte.h"
#include "Kratzen.h"
#include "MiniaudioKonf.h"
#include "Musik.h"
#include "Stimme.h"
#include "Umwelt.h"
#include <atomic>
#include <cstdlib>

using namespace tn;

namespace {
enum : uint8_t { B_KLANG, B_SCHRITT, B_SILBE };
struct Befehl { uint8_t art = 0, bits = 0; int16_t wer = 0; float a = 0, b = 0; };
// alle stufenlosen Werte der Umgebung in fester Reihenfolge
constexpr int NU = 25;
std::array<float*, NU> felder(Umgebung& e) { return { &e.stunde, &e.regen, &e.feuer, &e.waesche, &e.kanal, &e.schrott, &e.bogen, &e.spannung, &e.freund[0], &e.freund[1], &e.freund[2], &e.freund[3], &e.freund[4], &e.freund[5], &e.freund[6], &e.freund[7], &e.laune, &e.schnee, &e.stadt, &e.innen, &e.uhr, &e.radio, &e.naeh, &e.menge, &e.fest }; }

// Weicher Begrenzer: ein Block Vorschau, danach ist der Pegel sicher unter der Grenze
struct Begrenzer {
    float l[BLOCK]{}, r[BLOCK]{}, soll = 1, faktor = 1;
    void block(float* x, float* y) {                 // gibt den vorigen Block aus
        constexpr float GRENZE = 0.90f; float spitze = 1e-9f;
        for (int i = 0; i < BLOCK; ++i) spitze = std::max(spitze, std::max(std::fabs(x[i]), std::fabs(y[i])));
        float neu = std::min(1.f, GRENZE / spitze), ziel = std::min({ soll, neu, faktor + (1.f - faktor) * 0.008f });
        for (int i = 0; i < BLOCK; ++i) {
            float f = lerp(faktor, ziel, float(i + 1) / float(BLOCK)), a = l[i] * f, b = r[i] * f;
            l[i] = x[i]; r[i] = y[i]; x[i] = a; y[i] = b;
        }
        soll = neu; faktor = ziel;
    }
};
inline float knie(float x) { float a = std::fabs(x); if (a < 0.6f) return x; return std::copysign(0.6f + 0.6f * weich((a - 0.6f) / 0.6f), x); }     // Spitzen erst rund, dann begrenzt
}  // namespace

struct Ton::Innen {
    // --- Spielfaden schreibt, Tonfaden liest
    std::atomic<float> vGesamt{ 1 }, vMusik{ 1 }, vGeraeusch{ 1 }, vStimme{ 1 }, vUmwelt{ 1 }, vSchritt{ 1 }, kTempo{ 0 }, kDruck{ 0 };
    std::atomic<int> kWerkzeug{ 0 }; std::atomic<uint32_t> kTakt{ 0 };
    std::array<std::atomic<float>, NU> u{};
    std::array<Befehl, 256> ring{}; std::atomic<uint32_t> schreib{ 0 }, lies{ 0 };
    void sende(const Befehl& b) {                    // voll = Klang faellt weg, niemand wartet
        uint32_t s = schreib.load(std::memory_order_relaxed); if (s - lies.load(std::memory_order_acquire) >= ring.size()) return;
        ring[s & 255u] = b; schreib.store(s + 1, std::memory_order_release);
    }
    // --- nur Tonfaden
    Musik musik; Umwelt umwelt; Effekte effekte; Stimmen stimmen; Kratzen kratzen; Hall hall; Begrenzer grenze;
    Bus bMusik, bGer, bNah, bStim; Rampe gG, gM, gK, anfang, hallZeit; Hoch gl, gr, nl, nr; float aus[BLOCK * 2]{}; int stand = BLOCK; uint32_t taktAlt = 0; float taktSeit = 1;
    // --- Geraet
    std::unique_ptr<ma_device> geraet;

    Innen() { gl.set(14.f); gr.set(14.f); gG.a = gG.b = gM.a = gM.b = gK.a = gK.b = 1.f; for (auto& x : u) x.store(0.f, std::memory_order_relaxed); u[0].store(12.f, std::memory_order_relaxed); }
    void block();
    static void rueckruf(ma_device* g, void* out, const void*, ma_uint32 n) { static_cast<Ton*>(g->pUserData)->render(static_cast<float*>(out), int(n)); }
};

void Ton::Innen::block() {
    constexpr auto R = std::memory_order_relaxed;
    Umgebung e; const auto ziel = felder(e);
    for (int i = 0; i < NU; ++i) *ziel[size_t(i)] = u[size_t(i)].load(R);
    int w = kWerkzeug.load(R); e.atelier = (w & 256) != 0;
    // Befehle abholen
    uint32_t l = lies.load(R); const uint32_t s = schreib.load(std::memory_order_acquire);
    for (; l != s; ++l) {
        const Befehl& b = ring[l & 255u];
        if (b.art == B_KLANG) effekte.spiele(Klang(b.wer), b.a, b.b); else if (b.art == B_SCHRITT) effekte.schritt(b.a, b.bits & 1, Boden(b.bits >> 1), b.b * vSchritt.load(R)); else stimmen.silbe(b.wer, b.a);
    }
    lies.store(l, std::memory_order_release);
    // Ohne frische Meldung vom Spiel verstummt die Kreide von selbst
    uint32_t takt = kTakt.load(R); taktSeit = takt != taktAlt ? 0.f : taktSeit + BDT; taktAlt = takt;

    bMusik.leer(); bGer.leer(); bNah.leer(); bStim.leer();
    musik.block(e, std::max(0.55f * stimmen.redet(), effekte.platz()), bMusik);
    umwelt.block(e, bGer); effekte.block(bNah); stimmen.block(bStim); { const float s0 = vStimme.load(R), u0 = vUmwelt.load(R), a = s0 * s0, b = u0 * u0; for (int i = 0; i < BLOCK; ++i) { bNah.l[i] += bStim.l[i] * a; bNah.r[i] += bStim.r[i] * a; bNah.h[i] += bStim.h[i] * a; bGer.l[i] *= b; bGer.r[i] *= b; bGer.h[i] *= b; } }
    kratzen.block(taktSeit < 0.2f ? kTempo.load(R) : 0.f, w & 255, kDruck.load(R), bNah);

    auto regler = [](float x) { x = clamp01(x); return x * x; };        // das Ohr hoert Verhaeltnisse, daher quadratisch
    gG.weiter(regler(vGesamt.load(R)), 0.05f); gM.weiter(regler(vMusik.load(R)), 0.05f); gK.weiter(regler(vGeraeusch.load(R)), 0.05f); anfang.weiter(1.f, 0.25f);
    hallZeit.weiter(e.bogen, 0.6f); hall.setze(1.15f + 1.75f * hallZeit.b, 3600.f - 1500.f * hallZeit.b, 0.40f + 0.35f * hallZeit.b);
    float L[BLOCK], RR[BLOCK], h[BLOCK]; const float raum = 1.f + 0.8f * hallZeit.b;
    for (int i = 0; i < BLOCK; ++i) {
        float m = gM.bei(i), k = gK.bei(i);
        L[i] = bMusik.l[i] * m + (bGer.l[i] + bNah.l[i]) * k; RR[i] = bMusik.r[i] * m + (bGer.r[i] + bNah.r[i]) * k;
        h[i] = bMusik.h[i] * m + (bGer.h[i] + bNah.h[i] * raum) * k;
    }
    hall.block(h, L, RR);
    for (int i = 0; i < BLOCK; ++i) { float g = gG.bei(i) * anfang.bei(i); L[i] = nl.tick(knie(gl.tick(L[i]) * g)); RR[i] = nr.tick(knie(gr.tick(RR[i]) * g)); }      // das Runden schiebt schiefe Wellen aus der Mitte, nl/nr holen sie zurueck
    grenze.block(L, RR);
    for (int i = 0; i < BLOCK; ++i) { aus[i * 2] = L[i]; aus[i * 2 + 1] = RR[i]; }
}

Ton::Ton() : d(std::make_unique<Innen>()) {}
Ton::~Ton() { if (d->geraet) ma_device_uninit(d->geraet.get()); }

bool Ton::start() {
    if (d->geraet) return true;
    if (const char* s = std::getenv("RESTFARBE_STUMM"); s && *s && *s != '0') return false;      // fuer Tests des Spiels
    auto g = std::make_unique<ma_device>();
    ma_device_config c = ma_device_config_init(ma_device_type_playback);
    c.playback.format = ma_format_f32; c.playback.channels = 2; c.sampleRate = ma_uint32(SR); c.periodSizeInFrames = 480;
    c.dataCallback = &Innen::rueckruf; c.pUserData = this; c.noPreSilencedOutputBuffer = MA_TRUE; c.noClip = MA_TRUE;
    if (ma_device_init(nullptr, &c, g.get()) != MA_SUCCESS) { logLine("Ton: keine Soundkarte, das Spiel laeuft stumm"); return false; }
    if (ma_device_start(g.get()) != MA_SUCCESS) { ma_device_uninit(g.get()); logLine("Ton: Soundkarte startet nicht, das Spiel laeuft stumm"); return false; }
    d->geraet = std::move(g); return true;
}

void Ton::lautstaerke(float gesamt, float musik, float geraeusch, float stimme, float umwelt, float schritte) { constexpr auto R = std::memory_order_relaxed; d->vGesamt.store(gesamt, R); d->vMusik.store(musik, R); d->vGeraeusch.store(geraeusch, R); d->vStimme.store(stimme, R); d->vUmwelt.store(umwelt, R); d->vSchritt.store(schritte, R); }
void Ton::umgebung(const Umgebung& neu) {
    constexpr auto R = std::memory_order_relaxed;
    Umgebung e = neu; const auto w = felder(e); for (size_t i = 0; i < size_t(NU); ++i) if (std::isfinite(*w[i])) d->u[i].store(i == 0 ? *w[i] : std::clamp(*w[i], -1.f, 1.f), R);
    int z = d->kWerkzeug.load(R); d->kWerkzeug.store((z & 255) | (e.atelier ? 256 : 0), R);
}
void Ton::kreide(float tempo, int werkzeug, float druck) {
    constexpr auto R = std::memory_order_relaxed;
    d->kTempo.store(std::isfinite(tempo) ? tempo : 0.f, R); d->kDruck.store(std::isfinite(druck) ? druck : 0.f, R);
    int z = d->kWerkzeug.load(R); d->kWerkzeug.store((z & 256) | (std::clamp(werkzeug, 0, 5)), R); d->kTakt.fetch_add(1, R);
}
void Ton::schritt(float p, bool rennen, Boden boden, float laut) { Befehl b; b.art = B_SCHRITT; b.bits = uint8_t((rennen ? 1 : 0) | (int(boden) << 1)); b.a = p; b.b = laut; d->sende(b); }
void Ton::murmeln(int wer, float betonung) { Befehl b; b.art = B_SILBE; b.wer = int16_t(wer); b.a = betonung; d->sende(b); }
void Ton::spiele(Klang k, float p, float laut) { if (int(k) < 0 || k >= Klang::ANZAHL) return; Befehl b; b.art = B_KLANG; b.wer = int16_t(k); b.a = p; b.b = laut; d->sende(b); }

void Ton::render(float* stereo, int frames) {
    const unsigned alt = _mm_getcsr(); _mm_setcsr(alt | 0x8040u);       // winzige Werte als 0 rechnen, sonst wird Ausklingen teuer
    while (frames > 0) {
        if (d->stand >= BLOCK) { d->block(); d->stand = 0; }
        int n = std::min(frames, BLOCK - d->stand); std::memcpy(stereo, d->aus + d->stand * 2, size_t(n) * 2 * sizeof(float));
        d->stand += n; stereo += n * 2; frames -= n;
    }
    _mm_setcsr(alt);
}
