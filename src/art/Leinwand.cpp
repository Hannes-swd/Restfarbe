#include "art/Leinwand.h"
#include "art/Papier.h"
#include <cstring>
#include <emmintrin.h>

// Pigment wird als q = 1/(Farbe + E) gemischt. Das zieht Mischungen ins Dunkle und Satte wie echte Farbe,
// ein einfacher Mittelwert wuerde aus Gelb und Blau nur Grau machen.
static constexpr float E = 0.28f;
static vec3 zuQ(vec3 c) { return 1.f / (glm::clamp(c, vec3(0.f), vec3(1.f)) + E); }
static float deckung(float m) { m = std::min(m, 1.f); return m * (2.f - m); }   // aus Dicke wird Deckung
static constexpr int KACHEL = 32;

// ---- Streifenmuster: die Spitze der Kreide und die Borsten sind nie ganz eben ----
struct Streifen {
    static constexpr int N = 256;
    std::vector<float> v;                       // [laengs][quer], quer in halben Pixeln
    Streifen(uint32_t s, float duenn, float lang) : v(size_t(N) * N) {
        auto rund = [&](float a, float b, float pa, float pb, uint32_t t) {    // kachelbares Rauschen
            int na = std::max(1, int(N / pa)), nb = std::max(1, int(N / pb));
            float x = a / N * na, y = b / N * nb; int ix = int(x), iy = int(y); float fx = x - ix, fy = y - iy;
            fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
            auto h = [&](int i, int j) { return hashF(uint32_t(i % na) * 7919u + uint32_t(j % nb) * 104729u + t * 31337u); };
            return lerp(lerp(h(ix, iy), h(ix + 1, iy), fx), lerp(h(ix, iy + 1), h(ix + 1, iy + 1), fx), fy);
        };
        for (int b = 0; b < N; b++) for (int a = 0; a < N; a++)
            v[size_t(b) * N + a] = rund(float(a), float(b), duenn, lang, s) * 0.55f + rund(float(a), float(b), duenn * 3.f, lang * 1.7f, s + 1) * 0.45f;
        // auf 0..1 gleich verteilen
        std::vector<float> o = v; std::sort(o.begin(), o.end());
        for (float& x : v) x = float(std::lower_bound(o.begin(), o.end(), x) - o.begin()) / float(o.size());
    }
    float bei(float quer, float laengs, uint32_t saat) const {
        int a = int(quer * 2.f + 4096.f) + int(saat & 255u), b = int(laengs * 0.25f + 4096.f) + int((saat >> 8) & 255u);
        return v[size_t(b & (N - 1)) * N + size_t(a & (N - 1))];
    }
    __m128 bei4(__m128 quer, __m128 laengs, uint32_t saat) const {
        const __m128 mitte = _mm_set1_ps(4096.f); const __m128i maske = _mm_set1_epi32(N - 1);
        __m128i a = _mm_and_si128(_mm_add_epi32(_mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(quer, _mm_set1_ps(2.f)), mitte)), _mm_set1_epi32(int(saat & 255u))), maske);
        __m128i b = _mm_and_si128(_mm_add_epi32(_mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(laengs, _mm_set1_ps(0.25f)), mitte)), _mm_set1_epi32(int((saat >> 8) & 255u))), maske);
        alignas(16) int i[4]; _mm_store_si128(reinterpret_cast<__m128i*>(i), _mm_or_si128(_mm_slli_epi32(b, 8), a));
        return _mm_setr_ps(v[size_t(i[0])], v[size_t(i[1])], v[size_t(i[2])], v[size_t(i[3])]);
    }
};
static const Streifen& kreideStreifen() { static const Streifen s(3, 4.5f, 11.f); return s; }
static const Streifen& borsten() { static const Streifen s(9, 3.2f, 52.f); return s; }

// ---- Papier und Ablage ----
void Leinwand::papierLegen() {
    const Bogen& b = papierBogen(papier_); const float rel = papierRelief(papier_);
    size_t n = size_t(w_) * h_; korn_.assign(n + 4, 0.5f); grund_.resize(n * 4);
    for (int y = 0; y < h_; y++) for (int x = 0; x < w_; x++) korn_[size_t(y) * w_ + x] = b.korn[size_t(bogenStelle(b, seed_, x, y, w_, h_))];
    for (int y = 0; y < h_; y++) for (int x = 0; x < w_; x++) {
        size_t i = size_t(y) * w_ + x;
        size_t lo = size_t(std::max(y - 1, 0)) * w_ + std::max(x - 1, 0), ru = size_t(std::min(y + 1, h_ - 1)) * w_ + std::min(x + 1, w_ - 1);
        vec3 c = b.ton[size_t(bogenStelle(b, seed_, x, y, w_, h_))] * (1.f + (korn_[ru] - korn_[lo]) * rel + (korn_[i] - 0.5f) * rel * 0.5f);
        for (int k = 0; k < 3; k++) grund_[i * 4 + k] = uint8_t(clamp01(c[k]) * 255.f + 0.5f);
        grund_[i * 4 + 3] = 255;
    }
}

void Leinwand::neu(Papier p, uint32_t seed) {
    const PapierInfo& in = papierInfo(p);
    papier_ = p; seed_ = hashU(seed) % PAPIER_SCHNITTE; w_ = in.w; h_ = in.h;
    papierLegen();
    px_ = grund_; pxVor_ = px_;
    lage_.assign(size_t(w_) * h_, Pigm{ 1, 1, 1, 0 }); lageVor_ = lage_;
    kachelAn_.assign(size_t((w_ + KACHEL - 1) / KACHEL) * ((h_ + KACHEL - 1) / KACHEL), 0);
    spanA_.assign(size_t(h_), 1 << 30); spanB_.assign(size_t(h_), -1); spanY0_ = 1 << 30; spanY1_ = -1;
    log_.clear(); rueck_.clear(); vor2_.clear(); gesamt_ = aktiv_ = tempo_ = 0; zeichnet_ = false; ruhe_ = 1; weg_ = 0; strichSaat_ = hashU(seed + 77u);
    d0_ = d1_ = 1 << 30; d2_ = d3_ = -1; merke(0, 0, w_ - 1, h_ - 1);
}

void Leinwand::setzeRgba(const std::vector<uint8_t>& px, Papier p) {
    neu(p, 1);
    if (px.size() != px_.size()) return;            // passt nicht zum Papier: leeres Blatt statt Datenmuell
    // Der Schnitt des Papiers steht nicht im Bild. Unbemalte Stellen verraten ihn aber.
    const Bogen& b = papierBogen(p); uint32_t bester = 0; float best = 1e30f;
    std::vector<int> stellen; Rng r(5); for (int i = 0; i < 900; i++) stellen.push_back(r.i(w_ * h_));
    for (uint32_t s = 0; s < PAPIER_SCHNITTE; s++) {
        float f = 0;
        for (int i : stellen) {
            vec3 t = b.ton[size_t(bogenStelle(b, s, i % w_, i / w_, w_, h_))];
            vec3 c(px[size_t(i) * 4] / 255.f, px[size_t(i) * 4 + 1] / 255.f, px[size_t(i) * 4 + 2] / 255.f);
            f += std::min(glm::dot(glm::abs(c - t), vec3(1.f)), 0.12f);
        }
        if (f < best) { best = f; bester = s; }
    }
    if (bester != seed_) { seed_ = bester; papierLegen(); }
    px_ = px; for (size_t i = 3; i < px_.size(); i += 4) px_[i] = 255;
    for (size_t i = 0; i < lage_.size(); i++) {     // Pigment aus dem Unterschied zum Papier zurueckrechnen
        int d = 0; for (int k = 0; k < 3; k++) d = std::max(d, std::abs(int(px_[i * 4 + k]) - int(grund_[i * 4 + k])));
        if (d <= 1) { lage_[i].m = 0; continue; }
        float m = clamp01(0.12f + float(d) / 70.f), a = deckung(m); vec3 c;
        for (int k = 0; k < 3; k++) c[k] = clamp01((px_[i * 4 + k] / 255.f - grund_[i * 4 + k] / 255.f * (1.f - a)) / a);
        vec3 q = zuQ(c); lage_[i] = { q.r, q.g, q.b, m };
    }
    lageVor_ = lage_; pxVor_ = px_;
}

size_t Leinwand::Rueck::bytes() const { return lage.size() * sizeof(Pigm) + px.size(); }

void Leinwand::ablegen(bool geleert) {
    Rueck r; r.geleert = geleert;
    int kw = (w_ + KACHEL - 1) / KACHEL;
    for (size_t k = 0; k < kachelAn_.size(); k++) if (kachelAn_[k]) r.kachel.push_back(int(k));
    r.lage.reserve(r.kachel.size() * KACHEL * KACHEL); r.px.reserve(r.kachel.size() * KACHEL * KACHEL * 4);
    for (int k : r.kachel) {
        int x0 = k % kw * KACHEL, y0 = k / kw * KACHEL, n = std::min(KACHEL, w_ - x0);
        for (int y = y0; y < std::min(y0 + KACHEL, h_); y++) {
            auto i = ptrdiff_t(size_t(y) * w_ + x0);
            r.lage.insert(r.lage.end(), lageVor_.begin() + i, lageVor_.begin() + i + n); r.px.insert(r.px.end(), pxVor_.begin() + i * 4, pxVor_.begin() + (i + n) * 4);
            std::copy_n(lage_.begin() + i, n, lageVor_.begin() + i); std::copy_n(px_.begin() + i * 4, n * 4, pxVor_.begin() + i * 4);
        }
        kachelAn_[size_t(k)] = 0;
    }
    if (geleert) { r.log = log_; r.aktiv = aktiv_; }
    rueck_.push_back(std::move(r)); vor2_.clear();
    size_t sum = 0; for (const Rueck& x : rueck_) sum += x.bytes();
    while (rueck_.size() > 1 && (sum > (size_t(128) << 20) || rueck_.size() > 100)) { sum -= rueck_.front().bytes(); rueck_.erase(rueck_.begin()); }
}

// Kacheln zwischen Blatt und Ablage tauschen: danach liegt in r, was eben noch zu sehen war
void Leinwand::tausche(Rueck& r) {
    int kw = (w_ + KACHEL - 1) / KACHEL; size_t q = 0;
    for (int k : r.kachel) {
        int x0 = k % kw * KACHEL, y0 = k / kw * KACHEL, n = std::min(KACHEL, w_ - x0), y1 = std::min(y0 + KACHEL, h_);
        for (int y = y0; y < y1; y++, q += size_t(n)) {
            auto i = ptrdiff_t(size_t(y) * w_ + x0), s = ptrdiff_t(q);
            std::swap_ranges(r.lage.begin() + s, r.lage.begin() + s + n, lage_.begin() + i); std::copy_n(lage_.begin() + i, n, lageVor_.begin() + i);
            std::swap_ranges(r.px.begin() + s * 4, r.px.begin() + (s + n) * 4, px_.begin() + i * 4); std::copy_n(px_.begin() + i * 4, n * 4, pxVor_.begin() + i * 4);
        }
        merke(x0, y0, x0 + n - 1, y1 - 1);
    }
}

bool Leinwand::zurueck() {
    if (zeichnet_) strichEnde();
    if (rueck_.empty()) return false;
    Rueck r = std::move(rueck_.back()); rueck_.pop_back(); tausche(r);
    if (r.geleert) { std::swap(log_, r.log); aktiv_ += r.aktiv; }
    else if (!log_.empty()) { r.log.assign(1, log_.back()); log_.pop_back(); }
    vor2_.push_back(std::move(r));
    return true;
}

bool Leinwand::wieder() {
    if (zeichnet_ || vor2_.empty()) return false;
    Rueck r = std::move(vor2_.back()); vor2_.pop_back(); tausche(r);
    if (r.geleert) { std::swap(log_, r.log); aktiv_ -= r.aktiv; }
    else { log_.insert(log_.end(), r.log.begin(), r.log.end()); r.log.clear(); }
    rueck_.push_back(std::move(r));
    return true;
}

void Leinwand::kleben(const std::vector<uint8_t>& q, float sekunden) {
    if (zeichnet_) strichEnde();
    if (px_.empty() || q.size() != px_.size()) return;
    size_t da = 0; StrichLog l; l.lo = vec2(1e9f); l.hi = vec2(-1e9f); vec3 mittel(0);
    for (int y = 0; y < h_; y++) for (int x = 0; x < w_; x++) {
        const size_t i = size_t(y) * w_ + x; const float a = float(q[i * 4 + 3]) / 255.f; if (a <= 0.01f) continue;
        const vec3 c = vec3(q[i * 4], q[i * 4 + 1], q[i * 4 + 2]) / 255.f, p = zuQ(c); Pigm& z = lage_[i];
        if (z.m <= 0.001f) z = { p.r, p.g, p.b, a > 0.98f ? 1.f : 1.f - std::sqrt(1.f - a) }; else { z.r += (p.r - z.r) * a; z.g += (p.g - z.g) * a; z.b += (p.b - z.b) * a; z.m = lerp(z.m, 1.f, a); }
        spanA_[size_t(y)] = std::min(spanA_[size_t(y)], x); spanB_[size_t(y)] = std::max(spanB_[size_t(y)], x); spanY0_ = std::min(spanY0_, y); spanY1_ = std::max(spanY1_, y);
        if (a > 0.9f) { da++; mittel += c; l.lo = glm::min(l.lo, vec2(float(x), float(y))); l.hi = glm::max(l.hi, vec2(float(x), float(y))); }
    }
    if (spanY1_ < spanY0_) return;
    zeigen(); ablegen(false); if (!da) { l.lo = l.hi = vec2(0); da = 1; }
    l.start = gesamt_; l.dauer = sekunden; l.farbe = mittel / float(da); l.werkzeug = int(Werkzeug::Marker); l.radius = 10; l.von = l.lo; l.bis = l.hi; l.laenge = 2.f * (l.hi.x - l.lo.x + l.hi.y - l.lo.y); l.kleb = std::max(1e-4f, float(da) / (float(w_) * float(h_))); log_.push_back(l); aktiv_ += sekunden;
}

void Leinwand::leeren() {
    if (zeichnet_) strichEnde();
    if (px_.empty()) return;
    std::fill(kachelAn_.begin(), kachelAn_.end(), uint8_t(1));
    std::fill(lage_.begin(), lage_.end(), Pigm{ 1, 1, 1, 0 }); px_ = grund_;
    ablegen(true); log_.clear(); aktiv_ = 0;        // was weg ist, zaehlt nicht als Arbeit; zurueck() holt alles wieder
    merke(0, 0, w_ - 1, h_ - 1);
}

void Leinwand::merke(int x0, int y0, int x1, int y1) {
    d0_ = std::min(d0_, std::max(x0, 0)); d1_ = std::min(d1_, std::max(y0, 0));
    d2_ = std::max(d2_, std::min(x1, w_ - 1)); d3_ = std::max(d3_, std::min(y1, h_ - 1));
}
bool Leinwand::dirty(int& x0, int& y0, int& x1, int& y1) {
    if (d2_ < d0_ || d3_ < d1_) return false;
    x0 = d0_; y0 = d1_; x1 = d2_ + 1; y1 = d3_ + 1;     // x1,y1 liegen hinter dem letzten Pixel
    d0_ = d1_ = 1 << 30; d2_ = d3_ = -1; return true;
}

void Leinwand::tick(float dt) {
    if (!(dt > 0)) return;
    gesamt_ += dt;
    if (weg_ > 0) ruhe_ = 0; else ruhe_ += dt;
    if (zeichnet_ && ruhe_ < 0.12f) aktiv_ += std::min(dt, 0.25f);
    tempo_ = approach(tempo_, zeichnet_ ? weg_ / dt : 0.f, 14.f, dt); weg_ = 0;
}

// ---- Strichfuehrung ----
void Leinwand::strichStart(vec2 p, Werkzeug w, vec3 farbe, float radius, float druck) {
    if (zeichnet_) strichEnde();
    if (px_.empty() || !std::isfinite(p.x + p.y)) return;
    p = glm::clamp(p, vec2(-150.f), vec2(float(w_), float(h_)) + 150.f);
    zeichnet_ = true; bewegt_ = false; amZiel_ = true; werkzeug_ = w; radius_ = std::clamp(radius, 0.8f, 80.f); druck = clamp01(druck);
    farbe_ = glm::clamp(farbe, vec3(0.f), vec3(1.f));
    if (w == Werkzeug::Kohle) farbe_ = glm::mix(vec3(0.075f, 0.068f, 0.075f), farbe_, 0.18f);    // Kohle bleibt dunkel, egal was man will
    spitze_ = zuQ(farbe_); vor_ = letzter_ = ort_ = p; letzterDruck_ = ortDruck_ = druck; rest_ = 0; weite_ = 0; letzteRichtung_ = vec2(0.f); fingerVoll_ = false;
    strichSaat_ = hashU(strichSaat_ + 0x51ed27u);
    kehrPunkt_ = p; kehrSumme_ = 0; kehrStart_ = false;
    strich_ = {}; strich_.start = gesamt_; strich_.radius = radius_; strich_.werkzeug = int(w); strich_.farbe = farbe_; strich_.von = strich_.bis = p;
    strich_.lo = strich_.hi = glm::clamp(p, vec2(0.f), vec2(float(w_ - 1), float(h_ - 1)));
    float a = hashF(strichSaat_) * PI; vec2 t(std::cos(a), std::sin(a));
    int tupfer = w == Werkzeug::Finger ? 1 : 3;
    for (int i = 0; i < tupfer; i++) stempel(p, t, druck);
    zeigen();
}

void Leinwand::strichWeiter(vec2 p, float druck) {
    if (!zeichnet_ || !std::isfinite(p.x + p.y)) return;
    p = glm::clamp(p, vec2(-150.f), vec2(float(w_), float(h_)) + 150.f); druck = clamp01(druck);
    float d = glm::length(p - letzter_);
    if (d < 1.2f) {
        // Stift ruht: das letzte Stueck bis zur Maus nachziehen
        if (!amZiel_) { bogen(ort_, letzter_, letzter_, ortDruck_, druck); amZiel_ = true; vor_ = letzter_; zeigen(); }
        return;
    }
    weg_ += d;
    const vec2 g{ float(w_), float(h_) }; vec2 m = (p + letzter_) * 0.5f;
    if (m.x > -radius_ && m.y > -radius_ && m.x < g.x + radius_ && m.y < g.y + radius_) strich_.laenge += d;    // neben dem Blatt malt man nichts
    strich_.lo = glm::min(strich_.lo, glm::clamp(p, vec2(0.f), g - 1.f)); strich_.hi = glm::max(strich_.hi, glm::clamp(p, vec2(0.f), g - 1.f)); strich_.bis = p;
    // Richtungswechsel: Drehung aufsummieren (mit Vorzeichen, damit Zittern sich aufhebt)
    if (vec2 k = p - kehrPunkt_; glm::dot(k, k) > 36.f) {
        float w = std::atan2(k.y, k.x);
        if (kehrStart_) {
            float dw = w - kehrWinkel_; while (dw > PI) dw -= 2 * PI; while (dw < -PI) dw += 2 * PI;
            kehrSumme_ += dw;
            while (std::abs(kehrSumme_) > 2.35f) { strich_.kehren++; kehrSumme_ -= kehrSumme_ > 0 ? PI : -PI; }
        }
        kehrWinkel_ = w; kehrStart_ = true; kehrPunkt_ = p;
    }
    // Glaetten: Bogen von Mitte zu Mitte, der alte Mauspunkt ist nur der Zug
    float md = (letzterDruck_ + druck) * 0.5f;
    bogen(ort_, letzter_, m, ortDruck_, md);
    ortDruck_ = md; vor_ = letzter_; letzter_ = p; letzterDruck_ = druck; amZiel_ = false; bewegt_ = true;
    zeigen();
}

void Leinwand::strichEnde() {
    if (!zeichnet_) return;
    if (!amZiel_) bogen(ort_, letzter_, letzter_, ortDruck_, letzterDruck_ * (1.f - 0.6f * smooth01(500.f, 1800.f, tempo_)));      // aus dem Schwung abheben: laeuft duenn aus
    zeigen();
    zeichnet_ = false; amZiel_ = true;
    strich_.dauer = float(double(gesamt_) - strich_.start);
    log_.push_back(strich_); ablegen(false);
}

// ---- Hilfen: gerade Linie und gefuellte Flaeche. Beide sehen aus wie von Hand und zaehlen als ein Strich. ----
void Leinwand::gebraucht(float s) { strich_.start -= s; aktiv_ += s; }

void Leinwand::zug(vec2 a, vec2 b, float druck) {
    const vec2 d = b - a; const float l = glm::length(d); if (l < 0.5f) return;
    const vec2 n(-d.y / l, d.x / l); const int k = std::max(2, int(l / 45.f)); vec2 alt = a;
    for (int i = 1; i <= k; i++) {       // ein Lineal wackelt nicht, eine ruhige Hand schon ein bisschen
        float t = float(i) / float(k); vec2 q = a + d * t; if (i < k) q += n * (hashF(hashU(strichSaat_ + uint32_t(i))) - 0.5f) * 1.1f;
        bogen(alt, (alt + q) * 0.5f, q, druck, druck); alt = q;
    }
}

void Leinwand::gerade(vec2 a, vec2 b, Werkzeug w, vec3 farbe, float radius, float druck, float sekunden) {
    strichStart(a, w, farbe, radius, druck); if (!zeichnet_) return;
    a = glm::clamp(a, vec2(-150.f), vec2(float(w_), float(h_)) + 150.f); b = glm::clamp(b, vec2(-150.f), vec2(float(w_), float(h_)) + 150.f);
    gebraucht(sekunden); zug(a, b, clamp01(druck));
    const vec2 g{ float(w_ - 1), float(h_ - 1) }, bi = glm::clamp(b, vec2(0.f), g);
    strich_.laenge = glm::length(bi - glm::clamp(a, vec2(0.f), g)); strich_.lo = glm::min(strich_.lo, bi); strich_.hi = glm::max(strich_.hi, bi); strich_.bis = b;
    letzter_ = b; strichEnde();
}

void Leinwand::fuellen(const std::vector<vec2>& roh, Werkzeug w, vec3 farbe, float radius, float druck, float sekunden) {
    if (px_.empty() || !maltFarbe(int(w))) return;
    const vec2 g{ float(w_), float(h_) }; std::vector<vec2> P; vec2 lo(1e9f), hi(-1e9f); float umfang = 0;
    for (vec2 p : roh) { if (!std::isfinite(p.x + p.y)) continue; p = glm::clamp(p, vec2(-20.f), g + 20.f); if (P.empty() || glm::length(p - P.back()) > 2.5f) { if (!P.empty()) umfang += glm::length(p - P.back()); P.push_back(p); lo = glm::min(lo, p); hi = glm::max(hi, p); } }
    if (P.size() < 3 || hi.x - lo.x < 5.f || hi.y - lo.y < 5.f) return;
    const float dick = std::clamp(radius, 3.f, 40.f), rand = std::min(dick * 0.55f, 7.f);
    strichStart(P[0], w, farbe, rand, druck); if (!zeichnet_) return; gebraucht(sekunden); druck = clamp01(druck);
    for (size_t i = 1; i <= P.size(); i++) { vec2 a = P[i - 1], b = P[i % P.size()]; bogen(a, (a + b) * 0.5f, b, druck, druck); if (w == Werkzeug::Pinsel && weite_ > 200.f) weite_ = 0; }
    // Schraffur schraeg wie bei einer rechten Hand, jede Bahn ein kleines Stueck anders
    const float win = -0.62f + (hashF(strichSaat_ + 9u) - 0.5f) * 0.3f; const vec2 u(std::cos(win), std::sin(win)), v(-u.y, u.x);
    float v0 = 1e9f, v1 = -1e9f; for (vec2 p : P) { v0 = std::min(v0, glm::dot(p, v)); v1 = std::max(v1, glm::dot(p, v)); }
    radius_ = dick; const float schritt = dick * (w == Werkzeug::Pinsel ? 1.15f : 1.05f), einzug = std::max(dick * 0.8f - rand * 0.6f, 0.5f); int bahn = 0; std::vector<float> s;
    for (float y = v0 + dick * 0.75f; y < v1; y += schritt, bahn++) {
        s.clear(); for (size_t i = 0; i < P.size(); i++) { vec2 a = P[i], b = P[(i + 1) % P.size()]; float ya = glm::dot(a, v), yb = glm::dot(b, v); if ((ya <= y) == (yb <= y)) continue; s.push_back(lerp(glm::dot(a, u), glm::dot(b, u), (y - ya) / (yb - ya))); }
        std::sort(s.begin(), s.end());
        for (size_t i = 0; i + 1 < s.size(); i += 2) {
            float a = s[i] + einzug, b = s[i + 1] - einzug; if (b - a < 1.f) continue; if (bahn & 1) std::swap(a, b);
            letzteRichtung_ = vec2(0.f); rest_ = 0; if (w == Werkzeug::Pinsel) weite_ = dick * 2.f; float n = druck * (0.90f + 0.14f * hashF(hashU(strichSaat_ + uint32_t(bahn) * 31u))); ort_ = u * a + v * y; zug(ort_, u * b + v * y, n);
        }
    }
    radius_ = rand; strich_.radius = dick; strich_.laenge = umfang; strich_.lo = glm::clamp(lo, vec2(0.f), g - 1.f); strich_.hi = glm::clamp(hi, vec2(0.f), g - 1.f); strich_.bis = P.back(); letzter_ = ort_; amZiel_ = true; strichEnde();
}

// Dicke Werkzeuge stempeln etwas seltener und dafuer kraeftiger, das spart Zeit und faellt nicht auf
float Leinwand::dichte() const { return 1.f + 0.55f * smooth01(12.f, 36.f, radius_); }
static float kraft(float a, float dichte) { return dichte > 1.001f ? 1.f - std::pow(1.f - std::min(a, 0.95f), dichte) : a; }

float Leinwand::abstand() const {
    switch (werkzeug_) {
    case Werkzeug::Finger: return std::max(1.f, radius_ * (0.125f + 0.03f * smooth01(16.f, 36.f, radius_)));
    case Werkzeug::Pinsel: return std::max(0.7f, radius_ * 0.13f * dichte());
    case Werkzeug::Feder: return std::max(0.45f, radius_ * 0.18f);
    default: return std::max(0.7f, radius_ * 0.17f * dichte());
    }
}

void Leinwand::bogen(vec2 a, vec2 b, vec2 c, float d0, float d1) {
    float lang = glm::length(b - a) + glm::length(c - b);
    if (lang < 1e-3f) return;
    int n = std::clamp(int(lang / 2.5f), 1, 600); const float ab = abstand();
    vec2 alt = a;
    for (int i = 1; i <= n; i++) {
        float t = float(i) / float(n), s = 1.f - t;
        vec2 q = a * (s * s) + b * (2.f * s * t) + c * (t * t), dq = q - alt; float l = glm::length(dq);
        if (l < 1e-5f) continue;
        vec2 r = dq / l;
        // Richtung traege nachziehen, sonst flackern die Schlieren
        if (letzteRichtung_ == vec2(0.f)) letzteRichtung_ = r;
        else {
            vec2 z = glm::mix(letzteRichtung_, r, 1.f - std::exp(-l / (radius_ * 0.45f + 1.5f)));
            float zl = glm::length(z); letzteRichtung_ = zl > 0.15f ? z / zl : r;
        }
        while (rest_ + ab <= l) { rest_ += ab; weite_ += ab; stempel(alt + r * rest_, letzteRichtung_, lerp(d0, d1, t)); }
        rest_ -= l; alt = q;
    }
    ort_ = c;
}

// ---- Stempel ----
bool Leinwand::kasten(vec2 p, float r, int& x0, int& y0, int& x1, int& y1) {
    x0 = std::max(int(std::floor(p.x - r)), 0); y0 = std::max(int(std::floor(p.y - r)), 0);
    x1 = std::min(int(std::ceil(p.x + r)), w_ - 1); y1 = std::min(int(std::ceil(p.y + r)), h_ - 1);
    if (x1 < x0 || y1 < y0) return false;
    for (int y = y0; y <= y1; y++) { spanA_[size_t(y)] = std::min(spanA_[size_t(y)], x0); spanB_[size_t(y)] = std::max(spanB_[size_t(y)], x1); }
    spanY0_ = std::min(spanY0_, y0); spanY1_ = std::max(spanY1_, y1);
    return true;
}

void Leinwand::stempel(vec2 p, vec2 t, float druck) {
    switch (werkzeug_) {
    case Werkzeug::Kreide: kreide(p, t, druck); if (radius_ > 3.f && hashF(hashU(uint32_t(weite_ * 4.f)) + strichSaat_) < abstand() * (0.004f + 0.012f * druck)) kruemel(p, t, druck); break;
    case Werkzeug::Kohle: kohle(p, t, druck); break;
    case Werkzeug::Pinsel: pinsel(p, t, druck); break;
    case Werkzeug::Feder: feder(p, t, druck); break;
    case Werkzeug::Marker: marker(p); break;
    case Werkzeug::Finger: wischen(p, druck); break;
    default: radieren(p, t, druck); break;
    }
}

// Kreis zeilenweise eingrenzen
static float halb(vec2 p, float r, int y) { float d = float(y) + 0.5f - p.y; return std::sqrt(std::max(r * r - d * d, 0.f)); }
static int zeileA(vec2 p, float r, int x0, int y) { return std::max(x0, int(std::floor(p.x - halb(p, r, y)))); }
static int zeileB(vec2 p, float r, int x1, int y) { return std::min(x1, int(std::floor(p.x + halb(p, r, y)))); }

static inline __m128 V(float x) { return _mm_set1_ps(x); }
#define VIER _mm_setr_ps(0.f, 1.f, 2.f, 3.f)

// Pigment auflegen: neue Farbe deckt, nimmt aber etwas von der alten mit
static inline void auflegen(float* z, __m128 q, float a, float halt, float voll) {
    float m = z[3], w = a / (a + m * halt);
    __m128 alt = _mm_loadu_ps(z), neu = _mm_add_ps(alt, _mm_mul_ps(_mm_sub_ps(q, alt), _mm_set1_ps(w)));
    _mm_storeu_ps(z, neu);
    z[3] = m < voll ? m + a * (voll - m) : m;
}

void Leinwand::kreide(vec2 p, vec2 t, float druck) {
    const float r = std::max(radius_ * (0.84f + 0.16f * druck), 0.9f), ir2 = 1.f / (r * r);
    int x0, y0, x1, y1; if (!kasten(p, r, x0, y0, x1, y1)) return;
    const Streifen& S = kreideStreifen();
    // Spitze wird vom Untergrund etwas schmutzig und reibt sich wieder sauber
    int mx = std::clamp(int(p.x), 0, w_ - 1), my = std::clamp(int(p.y), 0, h_ - 1); const Pigm& u = lage_[size_t(my) * w_ + mx];
    if (u.m > 0.3f) spitze_ = glm::mix(spitze_, vec3(u.r, u.g, u.b), 0.020f);
    spitze_ = glm::mix(spitze_, zuQ(farbe_), 0.05f);
    const float schwelle = 0.80f - 0.92f * druck, voll = 0.55f + 0.60f * druck, fluss = kraft(0.10f + 0.16f * druck, dichte());
    const vec2 n(-t.y, t.x); const float kante = std::max(r * 0.5f, 1.f);
    const __m128 q0 = _mm_setr_ps(spitze_.r, spitze_.g, spitze_.b, 0.f);
    for (int y = y0; y <= y1; y++) {
        float dy = float(y) + 0.5f - p.y, halb2 = r * r - dy * dy; if (halb2 <= 0) continue;
        float halb = std::sqrt(halb2); int a = std::max(x0, int(p.x - halb)), b = std::min(x1, int(p.x + halb) + 1);
        size_t zeile = size_t(y) * w_;
        const __m128 vdy2 = V(dy * dy), qy = V(dy * n.y), ly = V(weite_ + dy * t.y);
        for (int x = a; x <= b; x += 4) {
            __m128 dx = _mm_add_ps(V(float(x) + 0.5f - p.x), VIER), rand = _mm_sub_ps(V(1.f), _mm_mul_ps(_mm_add_ps(_mm_mul_ps(dx, dx), vdy2), V(ir2)));
            __m128 s = S.bei4(_mm_add_ps(_mm_mul_ps(dx, V(n.x)), qy), _mm_add_ps(_mm_mul_ps(dx, V(t.x)), ly), strichSaat_);
            __m128 k = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(_mm_loadu_ps(&korn_[zeile + x]), V(0.72f)), _mm_mul_ps(s, V(0.42f))), V(schwelle + 0.10f));
            k = _mm_sub_ps(k, _mm_mul_ps(_mm_max_ps(_mm_sub_ps(V(0.30f), rand), _mm_setzero_ps()), V(1.5f)));    // am Rand liegt die Kreide nicht auf
            int an = _mm_movemask_ps(_mm_and_ps(_mm_cmpgt_ps(k, _mm_setzero_ps()), _mm_cmpgt_ps(rand, _mm_setzero_ps()))); if (!an) continue;
            alignas(16) float auf[4], ton[4];
            _mm_store_ps(auf, _mm_mul_ps(_mm_mul_ps(_mm_min_ps(_mm_mul_ps(k, V(3.f)), V(1.f)), V(fluss)), _mm_min_ps(_mm_mul_ps(rand, V(kante)), V(1.f))));
            _mm_store_ps(ton, _mm_sub_ps(V(1.06f), _mm_mul_ps(s, V(0.12f))));      // Schlieren: mal heller, mal satter
            for (int j = 0; j < 4 && x + j <= b; j++) if (an >> j & 1) auflegen(&lage_[zeile + x + j].r, _mm_mul_ps(q0, V(ton[j])), auf[j], 0.30f, voll);
        }
    }
}

void Leinwand::kruemel(vec2 p, vec2 t, float druck) {
    uint32_t h = hashU(uint32_t(weite_ * 7.f) ^ strichSaat_); const vec2 n(-t.y, t.x);
    float seite = (hashF(h + 1) < 0.5f ? -1.f : 1.f) * radius_ * (0.92f + 0.45f * hashF(h + 2)), r = 0.35f + hashF(h + 3) * hashF(h + 5) * (1.1f + radius_ * 0.04f);
    vec2 c = p + n * seite + t * (hashF(h + 4) - 0.5f) * radius_; int x0, y0, x1, y1; if (!kasten(c, r + 0.5f, x0, y0, x1, y1)) return;
    const __m128 q = _mm_setr_ps(spitze_.r, spitze_.g, spitze_.b, 0.f);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float d = glm::length(vec2(float(x) + 0.5f, float(y) + 0.5f) - c), a = clamp01(r + 0.5f - d) * (0.35f + 0.5f * druck);
        if (a > 0) auflegen(&lage_[size_t(y) * w_ + x].r, q, a, 0.3f, 1.1f);
    }
}

void Leinwand::kohle(vec2 p, vec2 t, float druck) {
    const float r = std::max(radius_ * (0.52f + 0.30f * druck), 0.9f), ir2 = 1.f / (r * r);
    int x0, y0, x1, y1; if (!kasten(p, r, x0, y0, x1, y1)) return;
    const Streifen& S = kreideStreifen();
    const vec2 n(-t.y, t.x); const __m128 q = _mm_setr_ps(spitze_.r, spitze_.g, spitze_.b, 0.f);
    const float schwelle = 0.80f - 0.72f * druck, voll = 0.34f + 0.50f * druck, fluss = kraft(0.10f + 0.16f * druck, dichte()), kante = std::max(r * 0.5f, 1.f), staub = 0.008f + 0.016f * druck;
    for (int y = y0; y <= y1; y++) for (int x = zeileA(p, r, x0, y), xe = zeileB(p, r, x1, y); x <= xe; x++) {
        float dx = float(x) + 0.5f - p.x, dy = float(y) + 0.5f - p.y, rand = 1.f - (dx * dx + dy * dy) * ir2; if (rand <= 0) continue;
        size_t i = size_t(y) * w_ + x;
        float s = S.bei(dx * n.x + dy * n.y, weite_ + dx * t.x + dy * t.y, strichSaat_), fein = hashF(uint32_t(i) * 2654435761u);
        float k = korn_[i] * 0.62f + fein * 0.30f + s * 0.20f - schwelle - (1.f - rand) * 0.38f;
        float weich = std::min(rand * kante, 1.f);
        if (k > 0) auflegen(&lage_[i].r, q, std::min(k * 2.4f, 1.f) * fluss * weich, 0.55f, voll);
        if (lage_[i].m < 0.22f) auflegen(&lage_[i].r, q, staub * rand, 0.5f, 0.55f);     // feiner Staub in den Taelern
    }
}

// Feder: klare Tinte, die auch dicke Kreide deckt. Quer zum Zug breiter als laengs, darum lebt die Linie in Kurven.
void Leinwand::feder(vec2 p, vec2 t, float druck) {
    const float quer = std::abs(t.x * 0.80f + t.y * 0.60f), r = std::max(radius_ * (0.42f + 0.62f * druck) * (1.f - 0.24f * quer), 0.55f);
    int x0, y0, x1, y1; if (!kasten(p, r + 1.f, x0, y0, x1, y1)) return;
    const __m128 q = _mm_setr_ps(spitze_.r, spitze_.g, spitze_.b, 0.f); const float trocken = smooth01(1500.f, 3600.f, tempo_);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float a = clamp01(r + 0.5f - glm::length(vec2(float(x) + 0.5f, float(y) + 0.5f) - p)); if (a <= 0) continue;
        size_t i = size_t(y) * w_ + x; a *= 0.62f * (1.f - trocken * smooth01(0.45f, 0.85f, 1.f - korn_[i]));
        if (a > 0.004f) auflegen(&lage_[i].r, q, a, 0.10f, 0.92f);
    }
}

// Marker: durchsichtig und ganz gleichmaessig. Gerechnet wird immer gegen den Stand vor dem Strich, darum wird er beim Drueberfahren nicht dunkler.
void Leinwand::marker(vec2 p) {
    const float r = std::max(radius_, 1.5f); int x0, y0, x1, y1; if (!kasten(p, r + 1.f, x0, y0, x1, y1)) return;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        const float dx = float(x) + .5f - p.x, dy = float(y) + .5f - p.y; if (std::abs(dx) * .55f + std::abs(dy) * .45f > r * .62f || std::abs(dy) > r) continue;      // schraege Filzspitze
        const size_t i = size_t(y) * w_ + x; const Pigm& v = lageVor_[i]; const float neu = 0.46f, m = std::min(1.f, v.m + neu * (1.f - 0.45f * std::min(v.m, 1.f))), a = v.m <= 0.001f ? 1.f : neu * 1.05f;
        lage_[i] = { v.r + (spitze_.r - v.r) * a, v.g + (spitze_.g - v.g) * a, v.b + (spitze_.b - v.b) * a, std::max(m, v.m) };
    }
}

void Leinwand::pinsel(vec2 p, vec2 t, float druck) {
    float schnell = smooth01(250.f, 2600.f, tempo_), anlauf = lerp(0.62f, 1.f, clamp01(weite_ / (radius_ * 1.3f)));
    const float r = std::max(radius_ * (0.34f + 0.66f * druck) * (1.f - 0.42f * schnell) * anlauf, 0.8f), ir2 = 1.f / (r * r);
    int x0, y0, x1, y1; if (!kasten(p, r + 0.5f, x0, y0, x1, y1)) return;
    const Streifen& B = borsten();
    // Vorrat im Pinsel: erst satt, dann reissen die Borsten einzeln ab
    float nass = clamp01(1.25f - weite_ / (radius_ * 46.f + 240.f)); nass = std::max(nass, 0.10f);
    int mx = std::clamp(int(p.x), 0, w_ - 1), my = std::clamp(int(p.y), 0, h_ - 1); const Pigm& u = lage_[size_t(my) * w_ + mx];
    if (u.m > 0.2f) spitze_ = glm::mix(spitze_, vec3(u.r, u.g, u.b), 0.035f * (1.3f - nass));
    spitze_ = glm::mix(spitze_, zuQ(farbe_), 0.03f * nass);
    const vec2 n(-t.y, t.x); const __m128 q0 = _mm_setr_ps(spitze_.r, spitze_.g, spitze_.b, 0.f);
    const float fluss = kraft(0.34f, dichte()), trocken = 1.f - nass, basis = nass * 2.3f - 1.0f, breit = 0.9f / std::max(r / radius_, 0.35f);
    const float grundauf = basis - 0.5f * (0.35f + trocken * 1.7f) - 0.45f * trocken;
    for (int y = y0; y <= y1; y++) {
        const int a = zeileA(p, r + 0.6f, x0, y), e = zeileB(p, r + 0.6f, x1, y); const float dy = float(y) + 0.5f - p.y; const size_t zeile = size_t(y) * w_;
        const __m128 vdy2 = V(dy * dy), qy = V(dy * n.y * breit), ly = V(weite_ + dy * t.y);
        for (int x = a; x <= e; x += 4) {
            __m128 dx = _mm_add_ps(V(float(x) + 0.5f - p.x), VIER), rr = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(dx, dx), vdy2), V(ir2));
            __m128 rand = _mm_min_ps(_mm_add_ps(_mm_mul_ps(_mm_sub_ps(V(1.f), rr), V(r * 0.5f)), V(0.5f)), V(1.f));      // weiche Kante von einem Pixel
            __m128 b = B.bei4(_mm_add_ps(_mm_mul_ps(dx, V(n.x * breit)), qy), _mm_add_ps(_mm_mul_ps(dx, V(t.x)), ly), strichSaat_);
            __m128 au = _mm_add_ps(_mm_add_ps(V(grundauf), _mm_mul_ps(b, V(0.35f + trocken * 1.7f))), _mm_mul_ps(_mm_loadu_ps(&korn_[zeile + x]), V(trocken * 0.9f)));
            int an = _mm_movemask_ps(_mm_and_ps(_mm_cmpgt_ps(au, _mm_setzero_ps()), _mm_cmpgt_ps(rand, _mm_setzero_ps()))); if (!an) continue;
            alignas(16) float auf[4], voll[4], ton[4];
            _mm_store_ps(auf, _mm_mul_ps(_mm_mul_ps(_mm_min_ps(_mm_mul_ps(au, V(2.5f)), V(1.f)), rand), V(fluss)));
            _mm_store_ps(voll, _mm_add_ps(_mm_add_ps(V(0.72f), _mm_mul_ps(b, V(0.30f))), _mm_and_ps(_mm_cmpgt_ps(rr, V(0.62f)), V(0.22f * nass))));    // Borstenrillen und ein kleiner Farbwulst am Rand
            _mm_store_ps(ton, _mm_sub_ps(V(1.05f), _mm_mul_ps(b, V(0.10f))));
            for (int j = 0; j < 4 && x + j <= e; j++) if (an >> j & 1) auflegen(&lage_[zeile + x + j].r, _mm_mul_ps(q0, V(ton[j])), auf[j], 0.24f, voll[j]);
        }
    }
}

void Leinwand::wischen(vec2 p, float druck) {
    // Finger: traegt einen Abdruck mit sich, gibt ihn ab und nimmt neues auf. Ganze Pixel, damit nichts verwaschen wird.
    const int R = std::max(int(radius_ + 0.5f), 2), N = 2 * R + 1; const float ir2 = 1.f / (float(R) * float(R) + 0.5f);
    const int cx = int(std::floor(p.x)), cy = int(std::floor(p.y));
    int x0, y0, x1, y1; bool da = kasten(vec2(cx, cy), float(R), x0, y0, x1, y1);
    finger_.resize(size_t(N) * N * 4);
    if (!fingerVoll_) std::fill(finger_.begin(), finger_.end(), 0.f);
    if (!da) return;
    const float stark = 0.55f + 0.42f * druck; const __m128 eins = _mm_setr_ps(0, 0, 0, 1);
    for (int y = y0; y <= y1; y++) for (int x = zeileA(vec2(cx, cy) + 0.5f, float(R) + 1.f, x0, y), xe = zeileB(vec2(cx, cy) + 0.5f, float(R) + 1.f, x1, y); x <= xe; x++) {
        int dx = x - cx, dy = y - cy; float rand = 1.f - float(dx * dx + dy * dy) * ir2; if (rand <= 0) continue;
        float* f = &finger_[(size_t(dy + R) * N + size_t(dx + R)) * 4]; float* z = &lage_[size_t(y) * w_ + x].r;
        float m = z[3];
        // vormultipliziert: (q*m, m)
        __m128 zv = _mm_loadu_ps(z), mm = _mm_set1_ps(m), cur = _mm_mul_ps(zv, _mm_or_ps(_mm_andnot_ps(_mm_castsi128_ps(_mm_setr_epi32(0, 0, 0, -1)), mm), eins));
        if (!fingerVoll_) {          // erster Abdruck: weich, sonst zieht der Finger das Korn als Kamm hinter sich her
            vec4 s(0.f); float n = 0; for (int b = -4; b <= 4; b += 2) for (int a = -4; a <= 4; a += 2) { int xx = x + a, yy = y + b; if (xx < 0 || yy < 0 || xx >= w_ || yy >= h_) continue; const Pigm& q = lage_[size_t(yy) * w_ + xx]; s += vec4(q.r * q.m, q.g * q.m, q.b * q.m, q.m); n += 1.f; }
            for (int k = 0; k < 4; k++) f[k] = s[k] / n;
            continue;
        }
        __m128 buf = _mm_loadu_ps(f);
        if (m <= 0.0005f && f[3] <= 0.0005f) continue;
        float beweglich = 1.f - 0.42f * std::min(m, 1.f);                     // Kohlestaub gibt nach, dicke Kreide klebt
        float k = std::min(rand * 2.2f, 1.f) * stark * beweglich;
        __m128 neu = _mm_add_ps(cur, _mm_mul_ps(_mm_sub_ps(buf, cur), _mm_set1_ps(k)));
        _mm_storeu_ps(f, _mm_add_ps(buf, _mm_mul_ps(_mm_sub_ps(cur, buf), _mm_set1_ps(0.16f))));
        float nm = _mm_cvtss_f32(_mm_shuffle_ps(neu, neu, 0xFF));
        if (nm > 0.0008f) { _mm_storeu_ps(z, _mm_mul_ps(neu, _mm_set1_ps(1.f / nm))); z[3] = nm; } else z[3] = 0.f;
    }
    fingerVoll_ = true;
}

void Leinwand::radieren(vec2 p, vec2 t, float druck) {
    const float r = std::max(radius_, 1.2f), ir2 = 1.f / (r * r);
    int x0, y0, x1, y1; if (!kasten(p, r, x0, y0, x1, y1)) return;
    const Streifen& S = kreideStreifen(); const vec2 n(-t.y, t.x); const float kante = std::max(r * 0.35f, 1.f);
    const float fluss = kraft(0.16f + 0.34f * druck, dichte());
    for (int y = y0; y <= y1; y++) {
        const int a = zeileA(p, r, x0, y), e = zeileB(p, r, x1, y); const float dy = float(y) + 0.5f - p.y; const size_t zeile = size_t(y) * w_;
        const __m128 vdy2 = V(dy * dy), qy = V(dy * n.y), ly = V(weite_ + dy * t.y);
        for (int x = a; x <= e; x += 4) {
            __m128 dx = _mm_add_ps(V(float(x) + 0.5f - p.x), VIER), rand = _mm_sub_ps(V(1.f), _mm_mul_ps(_mm_add_ps(_mm_mul_ps(dx, dx), vdy2), V(ir2)));
            __m128 s = S.bei4(_mm_add_ps(_mm_mul_ps(dx, V(n.x)), qy), _mm_add_ps(_mm_mul_ps(dx, V(t.x)), ly), strichSaat_), ko = _mm_loadu_ps(&korn_[zeile + x]);
            __m128 w = _mm_mul_ps(_mm_min_ps(_mm_mul_ps(_mm_max_ps(rand, _mm_setzero_ps()), V(kante)), V(1.f)), V(fluss));
            w = _mm_mul_ps(w, _mm_mul_ps(_mm_add_ps(V(0.55f), _mm_mul_ps(s, V(0.9f))), _mm_add_ps(V(0.6f), _mm_mul_ps(ko, V(0.4f)))));
            alignas(16) float weg[4], spur[4]; _mm_store_ps(weg, w); _mm_store_ps(spur, _mm_sub_ps(V(0.105f), _mm_mul_ps(ko, V(0.085f))));   // in den Taelern bleibt etwas haengen
            for (int j = 0; j < 4 && x + j <= e; j++) { float& m = lage_[zeile + x + j].m; if (m > spur[j]) m += (spur[j] - m) * weg[j]; }
        }
    }
}

// ---- Aus Papier und Pigment das sichtbare Bild mischen ----
void Leinwand::zeigen() {
    if (spanY1_ < spanY0_) return;
    const float rel = papierRelief(papier_); int kw = (w_ + KACHEL - 1) / KACHEL;
    const int ya = std::max(spanY0_ - 1, 0), yb = std::min(spanY1_ + 1, h_ - 1);
    const __m128 e = _mm_set1_ps(E), eins = _mm_set1_ps(1.f), i255 = _mm_set1_ps(1.f / 255.f), v255 = _mm_set1_ps(255.f); const __m128i nul = _mm_setzero_si128();
    int bx0 = 1 << 30, bx1 = -1;
    for (int y = ya; y <= yb; y++) {
        int a = 1 << 30, b = -1;                    // Schatten haengt am Nachbarn, deshalb eine Zeile und Spalte mehr
        for (int k = std::max(y - 1, 0); k <= std::min(y + 1, h_ - 1); k++) { a = std::min(a, spanA_[size_t(k)]); b = std::max(b, spanB_[size_t(k)]); }
        if (b < a) continue;
        a = std::max(a - 1, 0); b = std::min(b + 1, w_ - 1); bx0 = std::min(bx0, a); bx1 = std::max(bx1, b);
        for (int k = a / KACHEL; k <= b / KACHEL; k++) kachelAn_[size_t(y / KACHEL) * kw + k] = 1;
        const Pigm* z = &lage_[size_t(y) * w_]; const float* ko = &korn_[size_t(y) * w_];
        const int up = y > 0 ? -w_ : 0, dn = y < h_ - 1 ? w_ : 0;
        uint8_t* px = &px_[size_t(y) * w_ * 4]; const uint8_t* gr = &grund_[size_t(y) * w_ * 4];
        for (int x = a; x <= b; x++) {
            float m = z[x].m;
            if (m <= 0.0005f) { std::memcpy(px + x * 4, gr + x * 4, 4); continue; }
            int l = x > 0 ? x - 1 : x, r = x < w_ - 1 ? x + 1 : x;
            // Licht von links oben auf Korn und Farbschicht
            float hang = (std::min(z[r + dn].m, 1.3f) - std::min(z[l + up].m, 1.3f)) * 0.17f + (ko[r + dn] - ko[l + up]) * rel * 0.8f;
            float hell = 1.f + std::clamp(hang, -0.26f, 0.26f), glanz = hell > 1.12f ? (hell - 1.12f) * 0.35f : 0.f;
            m = std::min(m, 1.f); float d = m * (2.f - m);
            __m128 c = _mm_sub_ps(_mm_div_ps(eins, _mm_max_ps(_mm_loadu_ps(&z[x].r), _mm_set1_ps(0.5f))), e);
            c = _mm_add_ps(_mm_mul_ps(c, _mm_set1_ps(hell)), _mm_set1_ps(glanz));
            int gi; std::memcpy(&gi, gr + x * 4, 4);
            __m128 g = _mm_mul_ps(_mm_cvtepi32_ps(_mm_unpacklo_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(gi), nul), nul)), i255);
            __m128i o = _mm_cvtps_epi32(_mm_mul_ps(_mm_add_ps(g, _mm_mul_ps(_mm_sub_ps(c, g), _mm_set1_ps(d))), v255));
            o = _mm_packus_epi16(_mm_packs_epi32(o, o), nul);
            uint32_t aus = uint32_t(_mm_cvtsi128_si32(o)) | 0xff000000u; std::memcpy(px + x * 4, &aus, 4);
        }
    }
    if (bx1 >= bx0) merke(bx0, ya, bx1, yb);
    for (int y = spanY0_; y <= spanY1_; y++) { spanA_[size_t(y)] = 1 << 30; spanB_[size_t(y)] = -1; }
    spanY0_ = 1 << 30; spanY1_ = -1;
}
