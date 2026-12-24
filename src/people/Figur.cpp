#include "people/Modell.h"
#include "people/Kamera.h"
#include <future>
#include <map>
#include <thread>

static vec3 g_kamera(0); static bool g_kameraDa = false;
void figurenKamera(vec3 cam) { g_kamera = cam; g_kameraDa = true; }

struct Figuren::Modell {
    Modell() = default; Modell(Modell&&) noexcept = default;
    Entwurf e;
    // Gedaechtnis fuer weiche Uebergaenge
    bool da = false; float zeit = 0; vec3 pos{ 0 }; Tun tun = Tun::Stehen; bool lampe = false; Ausdruck mimik; float rede = 0;
    Haltung zuletzt, von; float wechsel = 1.f; int kopfzahl = 0;
    std::map<int, Huelle> stueck; std::map<int, std::future<Huelle>> naht; const Huelle* zuletztAn[2]{};
    // Gefaerbte und neue Stuecke werden nebenher gezeichnet; bis sie fertig sind, bleibt das alte an
    const Huelle* hole(Renderer& r, bool hut, int nr, int farbe) {
        auto& fest = hut ? e.kopf : e.leib; const Huelle*& alt = zuletztAn[hut]; if (!farbe && size_t(nr) < fest.size()) return alt = &fest[size_t(nr)];
        int k = (hut ? 1000 : 0) + nr * 10 + farbe; if (auto i = stueck.find(k); i != stueck.end()) return alt = &i->second;
        auto n = naht.find(k); if (n == naht.end()) { Entwurf b = e; b.leib.clear(); b.kopf.clear(); n = naht.emplace(k, std::async(std::launch::async, [b = std::move(b), hut, nr, farbe] { auto t0 = std::chrono::steady_clock::now(); Huelle h; ichStueck(b, h, hut, nr, farbe); logLine("Stoff " + std::to_string(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()) + " s"); return h; })).first; }
        if (alt && n->second.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return alt;
        Huelle h = n->second.get(); naht.erase(n); h.gpu = r.upload(h.geo); h.geo = Geo(); return alt = &(stueck[k] = std::move(h));
    }
};

Figuren::Figuren() = default;
Figuren::~Figuren() = default;

int Figuren::zone(Wer w) { return w == Wer::Ich || w == Wer::Mara || w > Wer::Ehmke ? 0 : w == Wer::Hund ? 13 : w > Wer::Hund ? 6 : 7 + int(w); }
vec3 Figuren::kreide(Wer w) {
    static const uint32_t f[WER_ANZAHL] = { 0xF6EDD8, 0xFF6F5E, 0x86A8FF, 0xFFE24A, 0xCDA27C, 0x62DC84, 0xC294FF, 0xA4F0EC, 0xFF9E3E, 0xF0A8BE, 0x9CE4C4, 0xFFB070, 0xD0A8E8, 0xFF7FB0, 0xE8D06A, 0xB8BCC8, 0xF0E0A0, 0xC8B090 };
    return hex(f[std::clamp(int(w), 0, WER_ANZAHL - 1)]);
}

bool Figuren::init(Renderer& r) {
    m_.clear(); m_.resize(size_t(WER_ANZAHL)); std::vector<std::thread> f;
    for (int i = 0; i < WER_ANZAHL; i++) f.emplace_back([this, i] { entwirf(m_[size_t(i)].e, Wer(i)); });
    for (auto& t : f) t.join();
    for (Modell& m : m_) {
        auto hoch = [&](Huelle& h) { h.gpu = r.upload(h.geo); h.geo = Geo(); };
        for (Huelle& h : m.e.leib) hoch(h);
        for (Huelle& h : m.e.kopf) hoch(h);
        hoch(m.e.schal[0]); hoch(m.e.schal[1]); hoch(m.e.baender); hoch(m.e.lampe); hoch(m.e.pappe); hoch(m.e.kappe);
    }
    return true;
}
float Figuren::groesse(Wer w) const { return size_t(w) < m_.size() ? m_[size_t(w)].e.m.groesse : 1.7f; }

static mat4 ort(const FigurZustand& z) { return glm::rotate(glm::translate(mat4(1), z.pos + vec3(0, z.hoch, 0)), glm::radians(z.yaw), vec3(0, 1, 0)); }

// Haltung fuer diesen Zustand, vom letzten Bild her weich uebergeblendet
template <class M> static void pose(const M& m, const FigurZustand& z, Haltung& h, Ausdruck& a, bool& folge) {
    a = ausdruck(m.e, z); float dt = z.zeit - m.zeit; folge = m.da && dt > 0 && dt < 0.4f && glm::length(vec3(z.pos.x - m.pos.x, 0, z.pos.z - m.pos.z)) < 1.2f;
    float rede = z.tun == Tun::Reden ? 0.30f + 0.70f * z.sprechen : 0.f; bool gleich = m.da && dt == 0.f && z.pos == m.pos && z.tun == m.tun;
    if (folge) { a = misch(m.mimik, a, 1.f - std::exp(-dt * 11.f)); rede = lerp(m.rede, rede, 1.f - std::exp(-dt * 3.5f)); } else if (gleich) { a = m.mimik; rede = m.rede; }
    a.v[Ausdruck::Rede] = rede; stelle(m.e, z, a, h);
    if (folge || gleich) { bool neu = folge && (z.tun != m.tun || z.lampe != m.lampe); float w = neu ? 0.f : m.wechsel + (folge ? dt / 0.28f : 0.f); if (w < 1.f) mische(m.e.s, h, neu ? m.zuletzt : m.von, smooth01(0, 1, std::max(w, neu ? dt / 0.28f : 0.f))); }
}

vec3 Figuren::kopf(Wer w, const FigurZustand& z) const {
    if (size_t(w) >= m_.size()) return z.pos + vec3(0, 1.5f, 0);
    const Modell& m = m_[size_t(w)]; Haltung h; Ausdruck a; bool f; pose(m, z, h, a, f); int k = w == Wer::Hund ? int(HKopf) : int(Kopf);
    return vec3(ort(z) * vec4(h.P[k] + h.W[k] * (m.e.m.kopf - m.e.s.p[k]), 1));
}
vec3 Figuren::hand(Wer w, const FigurZustand& z) const {
    if (size_t(w) >= m_.size()) return z.pos + vec3(0, 1, 0);
    const Modell& m = m_[size_t(w)]; Haltung h; Ausdruck a; bool f; pose(m, z, h, a, f);
    if (w == Wer::Hund) return vec3(ort(z) * vec4(h.P[HKopf] + h.W[HKopf] * vec3(0, 0, 0.12f), 1));
    vec3 f0 = glm::normalize(m.e.s.p[HandR] - m.e.s.p[UarmR]), p = f0 * 0.078f * m.e.m.hand + (z.lampe ? vec3(0.030f * m.e.m.hand, 0, 0.115f) : vec3(0));
    return vec3(ort(z) * vec4(h.P[HandR] + h.W[HandR] * p, 1));
}

// Umrisslinien: kurze Striche genau dort, wo die Form vom Betrachter wegkippt
static void umriss(const Huelle& h, const mat4* B, const Entwurf& e, vec3 blick, std::vector<Stroke>& dyn) {
    for (size_t i = 0; i < h.kanten.size(); i++) {
        const Kante& k = h.kanten[i]; const mat4& M = B[k.bone]; vec3 n = mat3(M) * k.n; float d = glm::dot(n, blick); const float gr = 0.17f; if (std::abs(d) > gr) continue;
        vec3 t = glm::cross(n, blick); float l = glm::length(t); if (l < 0.2f) continue; t *= k.len * 0.5f / l; vec3 p = vec3(M * vec4(k.p, 1));
        float s = float((i * 37u) % 997u) * 0.1f; vec3 nl = glm::normalize(n + blick); dyn.push_back(makeStroke(p - t, p + n * (k.len * 0.06f), p + t, k.breite, nl, k.farbe, e.umrissDruck * (1.12f - 0.5f * std::abs(d) / gr), s, Kind::Line, e.zone));
    }
}

// Wo sich der Stoff beim Hocken und Sitzen spannt, wird nachgemalt
static void nachmalen(const Huelle& h, const mat4* B, const Entwurf& e, vec3 blick, std::vector<Stroke>& dyn) {
    for (size_t i = 0; i < h.naehte.size(); i++) {
        const Naht& q = h.naehte[i]; vec3 p[3]; for (int j = 0; j < 3; j++) p[j] = vec3(B[q.bone[j]] * vec4(q.p[j], 1));
        int k = 0; float l = 0; for (int j = 0; j < 3; j++) { float d = glm::length(p[(j + 1) % 3] - p[j]); if (d > l) { l = d; k = j; } } if (l < q.lang * 1.45f) continue;
        vec3 a = p[k], b = p[(k + 1) % 3], c = p[(k + 2) % 3], n = glm::cross(b - a, c - a); float ln = glm::length(n); if (ln < 1e-7f) continue; n /= ln; if (glm::dot(n, mat3(B[q.bone[0]]) * q.n + mat3(B[q.bone[1]]) * q.n + mat3(B[q.bone[2]]) * q.n) < 0) n = -n; if (glm::dot(n, blick) < -0.1f) continue;
        float s = float((i * 53u) % 991u) * 0.1f, br = std::clamp(ln / l * 1.5f, 0.014f, 0.030f); int teile = std::max(1, int(l / 0.13f + 0.5f));
        vec3 u = glm::mix(a, c, 0.35f), w = glm::mix(b, c, 0.35f);
        for (int j = 0; j < teile; j++) { float t0 = (float(j) - 0.12f) / float(teile), t1 = (float(j) + 1.12f) / float(teile); dyn.push_back(makeStroke(glm::mix(u, w, t0), glm::mix(u, w, (t0 + t1) * 0.5f), glm::mix(u, w, t1), br, n, q.farbe * (0.86f + 0.24f * float((i * 7u + size_t(j) * 3u) % 8u) / 8.f), 1.f, s + float(j), Kind::Fill, e.zone)); }
    }
}

static void schatten(const Entwurf& e, const FigurZustand& z, const Haltung& h, std::vector<Stroke>& dyn) {
    float g = e.m.groesse / 1.7f; bool hund = e.wer == Wer::Hund; vec3 ri(std::sin(glm::radians(z.yaw)), 0, std::cos(glm::radians(z.yaw))); vec3 c = z.pos + vec3(0, 0.012f, 0); float a = 0.36f * g, b = 0.30f * g;
    if (hund) { a = 0.16f; b = 0.34f; } else if (e.m.rock) a = std::max(a, e.m.rockR * 1.6f); bool sitzt = !hund && h.P[Huefte].y < e.m.huefte * 0.5f; if (sitzt) { b = 0.62f * g; c += ri * 0.16f * g; } if (z.tun == Tun::Rennen) { a *= 0.85f; b *= 1.1f; }
    vec3 qu(ri.z, 0, -ri.x); const int n = 13; Rng r(e.saat + 5u);
    for (int i = 0; i < n; i++) {        // Zickzack quer zur Kamera
        float v = lerp(-0.95f, 0.95f, float(i) / float(n - 1)); float w = std::sqrt(1 - v * v); 
        // Ellipse in Blickrichtung der Figur, Striche immer entlang x: so liest man sie als Bodenschatten
        float hz = std::sqrt(a * a * ri.x * ri.x + b * b * ri.z * ri.z), hx = std::sqrt(a * a * ri.z * ri.z + b * b * ri.x * ri.x); (void)qu; vec3 m = c + vec3(r.sym(0.03f), 0, v * hz); float l = hx * w * r.range(0.85f, 1.15f), sg = i & 1 ? 1.f : -1.f;
        dyn.push_back(makeStroke(m + vec3(-l * sg, 0, 0.012f), m + vec3(0, 0, r.sym(0.02f)), m + vec3(l * sg, 0, -0.012f), 0.060f * std::max(0.7f, g), { 0, 1, 0 }, hex(0x07060B), 1.05f * w + 0.25f, r.f() * 90.f, Kind::Fill, 0));
    }
}

// Was jemand je nach Lage zusaetzlich traegt
static void lage(Renderer& r, const Entwurf& e, const FigurZustand& z, const mat4* B, const Haltung& h, vec3 blick, std::vector<Stroke>& dyn) {
    if (z.schal) { const Huelle& q = e.schal[z.schal == 2]; r.drawModel(q.gpu, B, e.s.n); umriss(q, B, e, blick, dyn); }
    if (z.baender && e.baender.gpu.strokes) r.drawModel(e.baender.gpu, B, e.s.n);
    const float sz = float(e.wer) * 11.f; mat3 L(B[Brust]);
    if (z.blume) { const vec3 m = vec3(B[Brust] * vec4(e.anstecker, 1)), n = L * vec3(0, 0, 1); for (int i = 0; i < 6; i++) { const float a = float(i) / 6.f * 2 * PI; const vec3 d = L * vec3(std::cos(a), std::sin(a), .15f); dyn.push_back(makeStroke(m + d * .010f, m + d * .026f, m + d * .042f, .026f, n, z.blumeF * (i % 2 ? 1.f : .84f), 1.15f, sz + float(i), Kind::Fill)); } dyn.push_back(makeStroke(m + n * .012f - L * vec3(.006f, 0, 0), m + n * .012f, m + n * .012f + L * vec3(.006f, 0, 0), .024f, n, { .96f, .94f, .86f }, 1.2f, sz, Kind::Line)); }
    if (!z.schirm || z.lampe || h.requisit || e.wer == Wer::Kaefig) return;      // sie haelt statt des Schirms den Kaefig hoch
    const vec3 f0 = glm::normalize(e.s.p[HandR] - e.s.p[UarmR]), H = vec3(B[HandR] * vec4(e.s.p[HandR] + f0 * .078f * e.m.hand, 1)); const float oben = z.pos.y + z.hoch + e.m.groesse * 1.0f + .36f; vec3 spitze(glm::mix(H.x, z.pos.x, .45f), oben, glm::mix(H.z, z.pos.z, .3f));
    dyn.push_back(makeStroke(H - vec3(0, .10f, 0), (H + spitze) * .5f, spitze + vec3(0, .06f, 0), .020f, blick, hex(0x4A3E44), 1.1f, sz, Kind::Line)); const vec3 col = e.wer == Wer::Zaehler ? hex(0x86849C) : Figuren::kreide(e.wer) * .82f; const float R = .56f;
    for (int i = 0; i < 8; i++) for (int j = 0; j < 9; j++) { const float a = (float(i) + (float(j) + .5f) / 9.f) / 8.f * 2 * PI + .2f, durch = .05f * std::sin((float(j) + .5f) / 9.f * PI); auto q = [&](float t) { return spitze + vec3(std::cos(a) * R * t, -.26f * t * t + durch * t, std::sin(a) * R * t); }; vec3 n = glm::normalize(vec3(std::cos(a) * .6f, 1.f, std::sin(a) * .6f)); if (n.z < 0) n.z *= .3f; dyn.push_back(makeStroke(q(.02f), q(.52f), q(1.f), .062f, n, col * (i % 2 ? 1.f : .80f) * lerp(.92f, 1.08f, hashF(uint32_t(i * 9 + j))), 1.15f, sz + float(i * 9 + j), Kind::Fill)); }
    for (int i = 0; i < 8; i++) { const float a = float(i) / 8.f * 2 * PI + .2f, b = a + PI / 4.f; auto q = [&](float w, float y) { return spitze + vec3(std::cos(w) * R * 1.01f, -.26f + y, std::sin(w) * R * 1.01f); }; dyn.push_back(makeStroke(q(a, 0), q((a + b) * .5f, .075f), q(b, 0), .016f, { 0, .5f, .8f }, col * .5f, 1.f, sz + float(i), Kind::Line)); }
}

void Figuren::draw(Renderer& r, Wer w, const FigurZustand& z, std::vector<Stroke>& dyn) {
    if (size_t(w) >= m_.size()) return;
    Modell& m = m_[size_t(w)]; const Entwurf& e = m.e; Haltung h; Ausdruck a; bool folge; pose(m, z, h, a, folge);
    bool neuesBild = !m.da || folge || z.zeit < m.zeit - 0.001f || z.zeit > m.zeit + 0.4f;
    if (neuesBild) {       // Gedaechtnis nur einmal pro Bild fortschreiben (Portraits im selben Bild stoeren nicht)
        float dt = z.zeit - m.zeit; bool neu = folge && (z.tun != m.tun || z.lampe != m.lampe); if (neu) { m.von = m.zuletzt; m.wechsel = dt / 0.28f; } else m.wechsel = folge ? std::min(1.f, m.wechsel + dt / 0.28f) : 1.f;
        m.da = true; m.zeit = z.zeit; m.pos = z.pos; m.tun = z.tun; m.lampe = z.lampe; m.mimik = a; m.rede = a[Ausdruck::Rede]; m.zuletzt = h;
    }
    mat4 O = ort(z), B[KN_MAX]; for (int i = 0; i < KN_MAX; i++) B[i] = i < e.s.n ? O * glm::translate(mat4(1), h.P[i]) * mat4(h.W[i]) * glm::translate(mat4(1), -e.s.p[i]) : O;
    vec3 mitte = z.pos + vec3(0, z.hoch + e.m.groesse * 0.6f, 0), blick = g_kameraDa && glm::length(g_kamera - mitte) > 0.5f && glm::length(g_kamera - mitte) < 40.f ? glm::normalize(g_kamera - mitte) : glm::normalize(vec3(0, 0.07f, 1));
    size_t kl = w == Wer::Ich ? size_t(std::clamp(z.kleidung, 0, KLEID_ZAHL - 1)) : 0, hu = w == Wer::Ich ? size_t(std::clamp(z.hut, 0, HUT_ZAHL - 1)) : 0; if (w == Wer::Ich && z.tun == Tun::Betteln) hu = 0;       // Muetze liegt in den Haenden
    const Huelle* Lb = kl < e.leib.size() ? &e.leib[kl] : nullptr, *K2 = hu < e.kopf.size() ? &e.kopf[hu] : nullptr; if (w == Wer::Ich) { Lb = m.hole(r, false, int(kl), std::clamp(z.kleidFarbe, 0, STOFFFARBEN - 1)); K2 = m.hole(r, true, int(hu), hu ? std::clamp(z.hutFarbe, 0, STOFFFARBEN - 1) : 0); }
    if (Lb) { r.drawModel(Lb->gpu, B, e.s.n); umriss(*Lb, B, e, blick, dyn); if (e.m.rock) nachmalen(*Lb, B, e, blick, dyn); }
    if (K2) { r.drawModel(K2->gpu, B, e.s.n); umriss(*K2, B, e, blick, dyn); }
    if (w != Wer::Hund) lage(r, e, z, B, h, blick, dyn);
    bool lampe = z.lampe && w != Wer::Hund && h.requisit == 0;
    if (lampe) {
        r.drawModel(e.lampe.gpu, B, e.s.n); umriss(e.lampe, B, e, blick, dyn); vec3 f0 = glm::normalize(e.s.p[HandR] - e.s.p[UarmR]), p = e.s.p[HandR] + f0 * 0.078f * e.m.hand + vec3(0.030f * e.m.hand, 0, 0); mat3 L = mat3(B[HandR]); vec3 l = vec3(B[HandR] * vec4(p + vec3(0, 0, 0.112f), 1)), vo = L * vec3(0, 0, 1), s1 = L * vec3(1, 0, 0), s2 = L * vec3(0, 1, 0);
        for (int i = 0; i < 3; i++) dyn.push_back(makeStroke(l - s1 * 0.0005f + blick * 0.004f * float(i), l + blick * 0.004f * float(i), l + s1 * 0.0005f + blick * 0.004f * float(i), 0.062f - 0.020f * float(i), vo, i == 2 ? hex(0xFFFFF4) : hex(0xFFE9A0), 1.f, 3.f + float(i), Kind::Text, 0, 0, 1.f));
        for (int i = 0; i < 11; i++) { float w2 = float(i) / 11.f * 2 * PI + 0.3f, l0 = 0.035f + 0.02f * float(i % 3), l1 = 0.13f + 0.09f * float((i * 5) % 4); vec3 d = glm::normalize(vo * 1.6f + (s1 * std::cos(w2) + s2 * std::sin(w2)) * 0.75f); dyn.push_back(makeStroke(l + d * l0, l + d * (l0 + l1) * 0.5f, l + d * l1, 0.013f, vo, hex(0xFFE08A), 0.62f - 0.05f * float(i % 4), float(i) * 7.7f, Kind::Glow, 0, 0, 1.f)); }       // gezeichneter Lichtschein
    }
    if (h.requisit == 2) { r.drawModel(e.pappe.gpu, B, e.s.n); umriss(e.pappe, B, e, blick, dyn); }
    if (h.requisit == 1) { const Huelle& q = m_[0].e.kappe; mat4 K = O * glm::translate(mat4(1), h.P[KN_MAX - 1]) * mat4(h.W[KN_MAX - 1]) * glm::scale(mat4(1), vec3(std::clamp(e.m.groesse / 1.7f, 0.75f, 1.2f))); r.drawModel(q.gpu, &K, 1); umriss(q, &K, m_[0].e, blick, dyn); }
    if (w == Wer::Hund) gesichtHund(e, z, a, B[HKopf], blick, dyn); else if (glm::dot(mat3(B[Kopf]) * vec3(0, 0, 1), blick) > -0.35f) gesicht(e, z, a, B[Kopf], blick, dyn);
    if (z.hoch < 0.05f) schatten(e, z, h, dyn);
}
