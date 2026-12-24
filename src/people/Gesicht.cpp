#include "people/Modell.h"
// Gesichter werden in jedem Bild neu gezeichnet: ein paar Striche auf der Haut.

using A = Ausdruck;

static Ausdruck miene(Miene m) {
    Ausdruck a; auto& v = a.v; v[A::Auf] = 1.f;
    switch (m) {
    case Miene::Froh: v[A::Auf] = 0.80f; v[A::Unten] = 0.62f; v[A::BrInnen] = 0.008f; v[A::BrAussen] = 0.004f; v[A::Kurve] = 1.f; v[A::Breite] = 0.26f; v[A::Offen] = 0.30f; v[A::Rot] = 0.35f; v[A::Neig] = 3; v[A::Nick] = -4; v[A::Zieh] = 1; break;
    case Miene::Traurig: v[A::Auf] = 0.74f; v[A::BrInnen] = 0.020f; v[A::BrAussen] = -0.012f; v[A::Kurve] = -0.9f; v[A::Breite] = -0.12f; v[A::BlickY] = -0.55f; v[A::Neig] = 5; v[A::Nick] = 10; v[A::Traene] = 1; v[A::Pup] = 0.15f; break;
    case Miene::Wuetend: v[A::Auf] = 0.76f; v[A::Unten] = 0.35f; v[A::BrInnen] = -0.021f; v[A::BrAussen] = 0.013f; v[A::Kurve] = -0.75f; v[A::Breite] = 0.10f; v[A::Offen] = 0.20f; v[A::Zorn] = 1; v[A::Nick] = 5; v[A::Pup] = -0.2f; v[A::Rot] = 0.3f; break;
    case Miene::Muede: v[A::Auf] = 0.36f; v[A::BrInnen] = 0.006f; v[A::BrAussen] = -0.008f; v[A::Kurve] = -0.25f; v[A::Breite] = -0.10f; v[A::BlickY] = -0.4f; v[A::Neig] = -5; v[A::Nick] = 8; v[A::Muede] = 1; break;
    case Miene::Staunen: v[A::Auf] = 1.45f; v[A::BrInnen] = 0.028f; v[A::BrAussen] = 0.025f; v[A::Rund] = 1; v[A::Offen] = 0.62f; v[A::Breite] = -0.25f; v[A::Pup] = -0.12f; v[A::Nick] = -5; break;
    case Miene::Verlegen: v[A::Auf] = 0.86f; v[A::Unten] = 0.2f; v[A::BrInnen] = 0.016f; v[A::BrAussen] = 0.f; v[A::Kurve] = 0.45f; v[A::Asym] = 0.6f; v[A::Breite] = -0.12f; v[A::Rot] = 1; v[A::BlickX] = 0.9f; v[A::BlickY] = -0.7f; v[A::Neig] = 8; v[A::Nick] = 7; break;
    case Miene::Skeptisch: v[A::Auf] = 0.72f; v[A::Unten] = 0.35f; v[A::BrAsym] = 1; v[A::BrInnen] = -0.005f; v[A::Kurve] = -0.25f; v[A::Asym] = -0.9f; v[A::BlickX] = -0.25f; v[A::Neig] = -7; v[A::Nick] = -2; break;
    default: break;
    }
    return a;
}
Ausdruck misch(const Ausdruck& a, const Ausdruck& b, float t) { Ausdruck r; for (int i = 0; i < 24; i++) r.v[i] = lerp(a.v[i], b.v[i], t); return r; }

Ausdruck ausdruck(const Entwurf& e, const FigurZustand& z) {
    Ausdruck a = miene(z.miene); float sp = e.f.mienenSpiel; for (int i : { A::BrInnen, A::BrAussen, A::BrAsym, A::Kurve, A::Breite, A::Asym }) a.v[i] *= sp;
    if (e.wer == Wer::Ich || e.wer == Wer::Adomeit || e.wer == Wer::Brzoska) a.v[A::Nick] = std::min(a.v[A::Nick], e.wer == Wer::Ich ? -4.f : 1.f);      // lange Nasen: sonst verschwindet der Mund darunter
    float y = std::remainder(z.yaw, 360.f), zu = std::abs(y) > 125 ? 0.f : std::clamp(y / 55.f, -1.f, 1.f);
    if (z.tun != Tun::Gehen && z.tun != Tun::Rennen) a.v[A::BlickX] += 0.45f * zu;      // Kopf zum Publikum, Augen zum Gegenueber
    if (z.tun == Tun::Zeichnen) a.v[A::BlickY] -= 0.7f;
    if (z.tun == Tun::Betteln) a.v[A::BlickY] += 0.35f;
    // Blickspruenge
    float per = 1.7f / e.f.lebhaft, q = z.zeit / per + float(e.saat % 17u); float k = std::floor(q), u = smooth01(0.f, 0.08f, q - k);
    auto bl = [&](float n, uint32_t s) { return (hashF(uint32_t(int(n)) * 31u + s + e.saat) - 0.5f); }; float ruh = z.tun == Tun::Reden ? 0.45f : 0.9f;
    a.v[A::BlickX] += lerp(bl(k - 1, 1), bl(k, 1), u) * ruh; a.v[A::BlickY] += lerp(bl(k - 1, 2), bl(k, 2), u) * ruh * 0.5f;
    return a;
}

namespace {
struct Pinsel {
    const Gesichtsfeld& feld; const mat4& M; mat3 R; vec3 blick; int zone; std::vector<Stroke>& out; float k;       // k = Kopfgroesse
    bool eben = false; vec2 eM{ 0 }; vec3 eP{ 0 }, eN{ 0 }, eX{ 0 }, eY{ 0 };      // Auge: alles auf einer Ebene, sonst schneiden sich die Scheiben
    float fz = 1.f, vorE = 0, vorM = 0; vec3 cW{ 0 };      // wie weit das Auge zum Betrachter zeigt
    void ebene(vec2 m, float B) { eM = m; feld.auf(m * k, eP, eN); eN = glm::normalize(eN + vec3(0, 0, 0.35f)); eX = glm::normalize(glm::cross(vec3(0, 1, 0), eN)); eY = glm::cross(eN, eX); cW = vec3(M * vec4(eP, 1)); fz = glm::dot(R * eN, blick); vorE = 0.9f * B * k * std::abs(glm::dot(R * eX, blick)); eben = true; }
    void auf(vec2 q, vec3& a, vec3& n) const { if (eben) { vec2 d = q - eM * k; a = eP + eX * (d.x / std::max(0.6f, eX.x)) + eY * d.y; n = eN; } else feld.auf(q, a, n); }
    // seed -11 macht den zufaelligen Abstand im Shader zu null: so liegen die Lagen sicher uebereinander
    void lege(vec3 a, vec3 b, vec3 c, vec3 n, float w, vec3 col, float press, float vor, Kind art, float glow, float seed) {
        vec3 v = blick * (vor + vorM); auto W = [&](vec3 p) { vec3 q = vec3(M * vec4(p, 1)); if (eben) q += blick * (vorE - glm::dot(q - cW, blick)); return q + v; };      // Augen flach zum Betrachter, sonst verdeckt der aeussere Augenwinkel die Pupille
        out.push_back(makeStroke(W(a), W(b), W(c), w * k, glm::normalize(R * n), glm::clamp(col, vec3(0), vec3(1)), press, seed, art, glm::dot(col, vec3(0.33f)) < 0.24f ? 0 : zone, 0, glow));      // Dunkles bleibt dunkel, auch wenn die Person noch Skizze ist
    }
    void linie(vec2 a, vec2 b, vec2 c, float w, vec3 col, float press, int lage, float glow = 0.f, bool fest = true) {       // geht durch b
        vec3 pa, pb, pc, n, m; auf(a * k, pa, m); auf(c * k, pc, m); auf(b * k, pb, n);
        lege(pa, pb * 2.f - (pa + pc) * 0.5f, pc, n, w, col, press, 0.0032f * float(lage), Kind::Line, glow, fest ? -11.f : a.x * 37.f + c.y * 53.f + 3.f);
    }
    void pille(vec2 a, vec2 c, float w, vec3 col, int lage, float glow = 0.f, float press = 1.35f) {
        vec3 pa, pc, n, m; auf(a * k, pa, n); auf(c * k, pc, m); if (glm::length(pa - pc) < 0.0008f) pc = pa + vec3(0.0008f, 0, 0);
        lege(pa, (pa + pc) * 0.5f, pc, n, w, col, press, 0.0185f + 0.0032f * float(lage), Kind::Text, glow, -11.f);
    }
};
float blinzeln(float t, float lebhaft, uint32_t saat, float muede) {
    float per = lerp(3.4f, 2.3f, muede) / std::max(0.4f, lebhaft); float q = t / per + hashF(saat) * 9.f, k = std::floor(q), u = (q - k) * per, st = 0.3f + hashF(uint32_t(int(k)) * 7u + saat) * (per - 0.8f), d = lerp(0.17f, 0.42f, muede);
    auto puls = [&](float s) { float x = (u - s) / d; return x <= 0 || x >= 1 ? 0.f : smooth01(0, 0.35f, x) * (1 - smooth01(0.5f, 1.f, x)); };
    float b = puls(st); if (hashF(uint32_t(int(k)) * 13u + saat) > 0.75f) b = std::max(b, puls(st + 0.26f)); return b;
}
}

void gesicht(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, const mat4& M, vec3 blick, std::vector<Stroke>& dyn) {
    const GesichtDef& f = e.f; float k = e.m.k; Pinsel p{ e.feld, M, mat3(M), blick, e.zone, dyn, k };
    float bz = blinzeln(z.zeit, f.lebhaft, e.saat, a[A::Muede]); float gl = 0.10f; vec3 haut = e.mats[size_t(e.wer == Wer::Ich ? 4 : 3)].main;
    for (float sx : { 1.f, -1.f }) {
        // ---- Auge ----
        vec2 E(sx * f.auge.x, f.auge.y); float B = f.augeB, H = f.augeH; float hoch = H * a[A::Auf] * (1.f - 0.62f * f.lid) + (a[A::BrAsym] * sx < 0 ? 0.22f * H * std::abs(a[A::BrAsym]) : 0.f), tief = H * f.unterlid * (1.f - 0.62f * a[A::Unten]);
        float tilt = f.schraeg + 0.16f * a[A::Zorn] - 0.18f * a[A::Traene] - (0.10f + 0.6f * std::max(0.f, f.schraeg)) * a[A::Muede];
        auto ob = [&](float u) { return E.y + tilt * u * B + hoch * std::pow(std::max(0.f, 1 - u * u), 0.62f); }; auto un = [&](float u) { return E.y + tilt * u * B - tief * std::pow(std::max(0.f, 1 - u * u), 0.72f); };
        auto top = [&](float u) { return lerp(ob(u), un(u) + 0.002f, bz); }; auto X = [&](float u) { return E.x + sx * u * B; };
        if (f.lidschatten.x >= 0) for (int i = 0; i < 2; i++) p.linie({ X(-0.85f), ob(-0.85f) + 0.006f }, { X(0.05f), ob(0) + 0.007f + 0.006f * float(i) }, { X(1.05f), ob(0.9f) + 0.009f + 0.005f * float(i) }, 0.013f, f.lidschatten, 0.72f, 0);
        if (bz > 0.02f || f.lid > 0.05f || a[A::Auf] < 0.7f) {       // Lidhaut
            float y0 = E.y + H * 0.95f; for (int i = 0; i < 3; i++) { float v = (float(i) + 0.5f) / 3.f, y1 = lerp(top(0) + 0.002f, y0, v); if (y0 - top(0) > 0.006f) p.linie({ X(-0.80f), lerp(top(-0.8f), y1, 0.55f) }, { X(0), y1 }, { X(0.84f), lerp(top(0.84f), y1, 0.55f) }, 0.012f, haut * (0.80f + 0.08f * float(i)), 0.95f, 0); }
        }
        p.ebene(E, B); if (p.fz < 0.06f) { p.eben = false; continue; } const float fz = std::min(1.f, p.fz * 1.15f);
        float offen = top(0) - un(0);
        if (offen > 0.0045f) {
            const int n = 8; float w = 2.f * B * 0.86f / float(n - 1) * 1.75f * std::max(0.4f, fz);
            for (int i = 0; i < n; i++) { float u = lerp(-0.86f, 0.86f, float(i) / float(n - 1)), t = top(u), b = un(u), ww = std::min(w, std::max(0.0035f, t - b)); float y1 = t - ww * 0.5f, y0 = b + ww * 0.5f; vec3 c = f.weiss * (0.86f + 0.14f * smooth01(0.95f, 0.2f, std::abs(u))); p.pille({ X(u), y1 }, { X(u), std::min(y0, y1 - 0.0006f) }, ww, c, 0, gl); }
            float bx = std::clamp(a[A::BlickX], -1.f, 1.f) * B * 0.36f, by = std::clamp(a[A::BlickY], -1.f, 1.f) * H * 0.26f; vec2 I(E.x + bx, E.y + (hoch - tief) * 0.30f + by);
            auto scheibe = [&](vec2 m, float r, vec3 c, int lage, float g) { float u = (m.x - E.x) * sx / B, t = top(u) - 0.0008f, b = un(u) + 0.0008f, y1 = std::min(m.y + r, t), y0 = std::max(m.y - r, b), h = y1 - y0; if (h < 0.0022f) return; if (fz < 0.8f) { float bw = std::min(h, 2.f * r * std::max(0.35f, fz)); p.pille({ m.x, y1 - bw * 0.5f }, { m.x, std::min(y0 + bw * 0.5f, y1 - bw * 0.5f - 0.0006f) }, bw, c, lage, g); return; } float l = std::max(0.f, r - h * 0.5f); p.pille({ m.x - l, (y0 + y1) * 0.5f }, { m.x + l, (y0 + y1) * 0.5f }, h, c, lage, g); };
            float pu = 1.f + a[A::Pup]; scheibe(I, f.irisR + 0.0022f, f.linie, 1, 0.f); scheibe(I, f.irisR, f.iris, 2, gl); scheibe({ I.x, I.y - f.irisR * 0.30f }, f.irisR * 0.62f, glm::mix(f.iris, vec3(1, 0.95f, 0.8f), 0.30f), 3, gl); scheibe(I, f.pupille * pu, hex(0x120E16), 4, 0.f);
            vec2 G(I.x - 0.0062f, I.y + 0.0070f); if (G.y + 0.003f < top((G.x - E.x) * sx / B)) p.pille(G, G, 0.0082f, hex(0xFFFCF4), 6, 0.35f); if (a[A::Traene] > 0.4f) p.pille({ I.x + 0.006f, I.y - 0.0075f }, { I.x + 0.006f, I.y - 0.0075f }, 0.0062f, hex(0xE4F0FF), 6, 0.3f);
        }
        // Lider
        float ld = 0.0105f + 0.004f * f.wimpern; for (vec3 b : { vec3(-1.02f, -0.70f, -0.32f), vec3(-0.52f, -0.05f, 0.45f), vec3(0.22f, 0.66f, 1.04f) }) p.linie({ X(b.x), top(b.x) + 0.0012f }, { X(b.y), top(b.y) + 0.0012f }, { X(b.z) + (b.z > 1.f ? sx * 0.003f * f.wimpern : 0.f), top(b.z) + 0.0012f + (b.z > 1.f ? 0.004f * f.wimpern : 0.f) }, ld, f.linie, 1.35f, 6);
        if (f.wimpern > 0.2f) for (int i = 0; i < 3; i++) { float u = 0.62f + 0.22f * float(i); vec2 q(X(u), top(std::min(u, 1.f))); p.linie(q, q + vec2(sx * 0.005f, 0.005f - bz * 0.008f), q + vec2(sx * (0.009f + 0.002f * float(i)), 0.011f - bz * 0.019f) * (0.6f + 0.5f * f.wimpern), 0.0062f, f.linie, 1.2f, 6); }
        p.linie({ X(-0.80f), un(-0.80f) - 0.001f }, { X(0.05f), un(0.05f) - 0.0025f }, { X(0.95f), un(0.92f) - 0.001f }, 0.0062f, glm::mix(f.linie, haut, 0.30f), 0.95f, 5);
        if (a[A::Traene] > 0.05f) p.linie({ X(-0.6f), un(-0.6f) + 0.0015f }, { X(0.1f), un(0.1f) + 0.001f }, { X(0.8f), un(0.8f) + 0.0015f }, 0.0058f, hex(0xD8ECFF), a[A::Traene] * 1.1f, 7, 0.2f);
        float ri = f.ringe * 0.75f + a[A::Muede] * 0.55f; if (ri > 0.05f) for (int i = 0; i < 2; i++) p.linie({ X(-0.72f), un(-0.7f) - 0.009f - 0.006f * float(i) }, { X(0.10f), un(0.1f) - 0.012f - 0.007f * float(i) }, { X(0.85f), un(0.85f) - 0.006f - 0.006f * float(i) }, 0.0085f, glm::mix(haut, hex(0x5A3A6E), 0.62f), std::min(1.f, ri * (0.95f - 0.25f * float(i))), 0);
        p.eben = false;
        // ---- Braue ----
        float as = a[A::BrAsym] * (sx < 0 ? 0.017f : -0.009f); vec2 Q(sx * f.braue.x, f.braue.y + as); float bB = f.braueB * 0.5f, ne = f.braueNeig * bB;
        vec2 in(Q.x - sx * bB, Q.y + a[A::BrInnen] - ne), au(Q.x + sx * bB, Q.y + a[A::BrAussen] + ne - 0.003f), mi((in.x + au.x) * 0.5f, (in.y + au.y) * 0.5f + 0.0060f * (1.f - 0.8f * a[A::Zorn]));
        p.linie(in, glm::mix(in, mi, 0.72f) + vec2(0, 0.001f), glm::mix(mi, au, 0.45f), f.braueD * 1.12f, f.braueF, 1.35f, 3); p.linie(glm::mix(in, mi, 0.65f), glm::mix(mi, au, 0.35f) + vec2(0, 0.001f), au, f.braueD * 0.82f, f.braueF * 0.92f, 1.3f, 3);
        if (f.braueD > 0.012f) for (int i = 0; i < 4; i++) { float v = float(i) / 3.f; vec2 q = glm::mix(in, au, 0.08f + 0.72f * v) + vec2(0, 0.004f * std::sin(v * PI)); p.linie(q - vec2(0, f.braueD * 0.35f), q + vec2(sx * 0.004f, 0), q + vec2(sx * 0.009f, f.braueD * 0.62f), 0.0055f, glm::mix(f.braueF, vec3(1, 0.9f, 0.85f), i % 2 ? 0.28f : 0.05f), 1.1f, 4); }
        // ---- Wange ----
        float rot = f.wangeImmer * 0.55f + a[A::Rot] * 0.75f; if (rot > 0.05f) for (int i = 0; i < 5; i++) { float v = float(i) - 2.f; vec2 q(sx * (f.wangePos.x + v * 0.0095f), f.wangePos.y + 0.004f * a[A::Zieh] + 0.002f * std::abs(v)); p.linie(q + vec2(sx * 0.006f, 0.0125f), q, q - vec2(sx * 0.006f, 0.0125f), 0.0098f, glm::mix(f.wange, haut, 0.25f), std::min(1.05f, 0.30f + rot * 0.75f), 0, 0.f, false); }
        if (a[A::Rot] > 0.8f && a[A::Zorn] < 0.5f) for (int i = 0; i < 3; i++) { vec2 q(sx * (f.wangePos.x - 0.012f + 0.012f * float(i)), f.wangePos.y + 0.002f); p.linie(q + vec2(sx * 0.004f, 0.011f), q, q - vec2(sx * 0.004f, 0.009f), 0.0055f, f.wange * 0.72f, 1.f, 2); }
        // Lachfalten, Nasenfalten, Zornfalten
        float lf = clamp01(f.falten * 0.55f + a[A::Zieh] * 0.55f + a[A::Zorn] * 0.45f + a[A::Traene] * 0.35f); vec3 dl = glm::mix(haut * 0.42f, f.linie, 0.35f);
        if (lf > 0.1f && e.wer != Wer::Tomek) { float w = f.mundB * (1.12f + a[A::Breite] * 0.8f); p.linie({ sx * (f.nase.x + 0.012f), f.nase.y + 0.010f }, { sx * (w + 0.004f), (f.nase.y + f.mund.y) * 0.5f + 0.004f }, { sx * (w + 0.010f), f.mund.y + 0.004f + a[A::Kurve] * 0.008f }, 0.0060f, dl, 0.40f + 0.55f * lf, 1); }
        if (f.falten > 0.3f || a[A::Zieh] > 0.6f) for (int i = 0; i < 2; i++) { float s = std::max(f.falten * 0.6f, a[A::Zieh] * 0.75f); vec2 q(X(1.28f), E.y - 0.002f + 0.011f * float(i)); p.linie(q, q + vec2(sx * 0.007f, 0.002f * float(i * 2 - 1)), q + vec2(sx * 0.014f, 0.006f * float(i * 2 - 1)), 0.0055f, dl, s, 1); }
        if (a[A::Zorn] > 0.1f) p.linie({ sx * 0.0085f, Q.y + 0.014f }, { sx * 0.0065f, Q.y + 0.001f }, { sx * 0.0095f, Q.y - 0.013f }, 0.0068f, dl, a[A::Zorn] * 1.2f, 2);
        // Nasenloecher
        p.pille({ sx * f.nase.x * 0.62f, f.nase.y }, { sx * f.nase.x * 0.72f, f.nase.y + 0.0005f }, 0.0068f, haut * vec3(0.34f, 0.22f, 0.28f), 0, 0.f, 1.f);
    }
    vec3 dl = glm::mix(haut * 0.42f, f.linie, 0.35f);
    p.linie({ f.nase.x + 0.0045f, f.nase.y + 0.013f }, { f.nase.x + 0.0060f, f.nase.y + 0.003f }, { f.nase.x * 0.5f, f.nase.y - 0.005f }, 0.0062f, dl, 0.95f, 1);
    p.linie({ -0.006f, f.nase.y + 0.030f }, { -0.005f, f.nase.y + 0.021f }, { -0.0085f, f.nase.y + 0.013f }, 0.0085f, glm::mix(haut, vec3(1, 0.97f, 0.90f), 0.65f), 0.85f, 2);      // Licht auf der Nase
    float st = clamp01(f.falten * 0.55f + smooth01(0.012f, 0.026f, a[A::BrInnen]) * 0.9f); if (st > 0.1f) for (int i = 0; i < 2; i++) { float y = f.braue.y + 0.034f + 0.014f * float(i), w = 0.050f - 0.012f * float(i); p.linie({ -w, y - 0.003f }, { 0.004f, y + 0.003f * (a[A::Traene] > 0.5f ? 2.f : 0.5f) }, { w, y - 0.004f }, 0.0058f, dl, st * 0.75f, 0); }

    // ---- Mund ----
    p.vorM = 0.034f * k * smooth01(0.35f, 0.80f, glm::dot(p.R * vec3(0, 0, 1), blick));      // naeher zum Betrachter: sonst verdeckt die Nase bei gesenktem Kopf den Mund
    float sp = z.sprechen, fl = noise1(z.zeit * 9.f, e.saat + 7), rund = clamp01(a[A::Rund] + sp * (fl > 0.62f ? 0.7f : 0.f)), auf = std::max(a[A::Offen] * (1.f - 0.4f * sp), sp * (0.45f + 0.55f * noise1(z.zeit * 7.f, e.saat + 8)));
    float w = f.mundB * (1.f + a[A::Breite] - 0.34f * rund + 0.10f * sp * (fl - 0.5f)), ku = f.mundKurve + a[A::Kurve]; ku = std::clamp(ku, -1.15f, 1.15f); vec2 m = f.mund; m.y -= 0.004f * auf;
    vec2 L(m.x + w, m.y + ku * 0.0125f + a[A::Asym] * 0.0095f), R(m.x - w, m.y + ku * 0.0125f - a[A::Asym] * 0.0095f); float hub = auf * lerp(0.0045f, 0.016f, rund), senk = auf * lerp(0.036f, 0.038f, rund);
    auto kurve = [&](float u, float bauch) { return lerp(R.y, L.y, u * 0.5f + 0.5f) + bauch * (rund > 0.5f ? std::sqrt(std::max(0.f, 1 - u * u)) : 1 - u * u); }; float bo = -ku * 0.0155f + hub, bu = -ku * 0.0155f - senk - ku * auf * 0.006f; auto MX = [&](float u) { return m.x + u * w; };
    if (auf > 0.07f) {
        const int n = 9; float br = 2.f * w * 0.86f / float(n - 1) * 1.8f;
        for (int i = 0; i < n; i++) { float u = lerp(-0.86f, 0.86f, float(i) / float(n - 1)), t = kurve(u, bo), b = kurve(u, bu), ww = std::min(br, std::max(0.003f, t - b)); p.pille({ MX(u), t - ww * 0.5f }, { MX(u), std::min(b + ww * 0.5f, t - ww * 0.5f - 0.0006f) }, ww, f.mundF, 1); }
        if (senk > 0.014f) { float y = kurve(0, bu) + 0.0075f; p.linie({ MX(-0.42f), y - 0.001f }, { MX(0), y + 0.0015f }, { MX(0.42f), y - 0.001f }, 0.0110f, hex(0xCC5658), 1.2f, 3); }
        if (rund < 0.6f && f.zaehne > 0) {
            float zh = std::min(0.0098f, senk * 0.55f + 0.0025f); vec3 zc = hex(0xF4ECDA);
            if (f.luecke) { for (float u : { -0.46f, -0.17f, 0.42f }) p.pille({ MX(u - 0.10f), kurve(u, bo) - zh * 0.62f }, { MX(u + 0.10f), kurve(u, bo) - zh * 0.62f }, zh * 1.25f, zc, 3, 0.08f); }
            else for (int i = 0; i < 4; i++) { float u0 = lerp(-0.62f, 0.62f, float(i) / 4.f), u1 = lerp(-0.62f, 0.62f, float(i + 1) / 4.f); p.pille({ MX(u0), kurve(u0, bo) - zh * 0.58f }, { MX(u1), kurve(u1, bo) - zh * 0.58f }, zh, zc, 3, 0.08f); }
            if (a[A::Zorn] > 0.5f && sp < 0.2f) for (int i = -2; i <= 2; i++) { float u = float(i) * 0.24f; p.linie({ MX(u), kurve(u, bo) }, { MX(u), (kurve(u, bo) + kurve(u, bu)) * 0.5f }, { MX(u), kurve(u, bo) - zh * 1.2f }, 0.0042f, hex(0x5A3A3A), 0.9f, 7); }
        }
        p.linie({ MX(-0.92f), kurve(-0.92f, bu) - 0.002f }, { MX(0), kurve(0, bu) - 0.0045f }, { MX(0.92f), kurve(0.92f, bu) - 0.002f }, f.mundD * 0.95f, f.lippe, 1.2f, 5); p.linie({ MX(-0.95f), kurve(-0.95f, bo) + 0.001f }, { MX(0), kurve(0, bo) + 0.003f }, { MX(0.95f), kurve(0.95f, bo) + 0.001f }, f.mundD * 0.85f, f.lippe * 0.80f, 1.2f, 5);
    } else {
        p.linie({ MX(-0.62f), kurve(-0.62f, bo) - 0.0075f }, { MX(0), kurve(0, bo) - 0.0095f }, { MX(0.62f), kurve(0.62f, bo) - 0.0075f }, f.mundD * 1.15f, f.lippe, 1.05f, 1); if (f.mundD > 0.0115f || f.wimpern > 0.5f) p.linie({ MX(-0.66f), kurve(-0.66f, bo) + 0.0045f }, { MX(0), kurve(0, bo) + 0.0060f }, { MX(0.66f), kurve(0.66f, bo) + 0.0045f }, f.mundD * 0.8f, f.lippe * 0.88f, 1.05f, 1);
    }
    if (auf <= 0.16f) { p.linie(R, { MX(-0.28f), kurve(-0.28f, bo) }, { MX(0.30f), kurve(0.30f, bo) }, 0.0088f, f.linie, 1.35f, 5); p.linie({ MX(-0.30f), kurve(-0.30f, bo) }, { MX(0.28f), kurve(0.28f, bo) }, L, 0.0088f, f.linie, 1.35f, 5); }
    for (float sx : { 1.f, -1.f }) { vec2 c = sx > 0 ? L : R; float s = std::abs(ku) * 0.9f; if (s > 0.2f && rund < 0.5f) p.linie(c + vec2(sx * -0.001f, 0.0045f * (ku > 0 ? 1.f : -1.4f)), c + vec2(sx * 0.0045f, 0.001f), c + vec2(sx * 0.0040f, -0.0050f), 0.0060f, dl, std::min(1.1f, s), 4); }
    p.linie({ -0.016f, m.y - senk - 0.022f }, { 0.001f, m.y - senk - 0.0245f }, { 0.017f, m.y - senk - 0.0215f }, 0.0075f, dl, 0.55f, 0);       // Schatten unter der Lippe
}

void gesichtHund(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, const mat4& M, vec3 blick, std::vector<Stroke>& dyn) {
    const GesichtDef& f = e.f; Pinsel p{ e.feld, M, mat3(M), blick, e.zone, dyn, 1.f }; float bz = blinzeln(z.zeit, 1.2f, e.saat, a[A::Muede]), gl = 0.12f; vec3 dk = hex(0x1A1218);
    for (float sx : { 1.f, -1.f }) {
        vec2 E(sx * f.auge.x, f.auge.y); float r = f.augeH * std::min(1.15f, 0.55f + 0.45f * a[A::Auf]), h = std::max(0.f, r * 2.f * std::min(1.f, 0.30f + 0.70f * a[A::Auf]) * (1 - bz));
        if (h > 0.006f) {
            float l = std::max(0.f, r - h * 0.5f); p.pille({ E.x - l, E.y }, { E.x + l, E.y }, h + 0.0062f, dk, 0); p.pille({ E.x - l * 0.9f, E.y }, { E.x + l * 0.9f, E.y }, h * 0.88f, hex(0x7A4622), 1, gl); vec2 I = E + vec2(std::clamp(a[A::BlickX], -1.f, 1.f), std::clamp(a[A::BlickY], -1.f, 1.f)) * 0.0028f; float ph = std::min(h * 0.86f, r * 1.25f); p.pille(I, I, ph, hex(0x0C080C), 2); p.pille(I + vec2(-0.0032f, 0.0036f), I + vec2(-0.0032f, 0.0036f), 0.0058f, vec3(1), 4, 0.4f);
        } else p.linie({ E.x - 0.012f, E.y + 0.001f }, { E.x, E.y - 0.004f }, { E.x + 0.012f, E.y + 0.001f }, 0.0062f, dk, 1.3f, 3);
        // Brauenflecke machen das Hundegesicht
        float bi = a[A::BrInnen] * 0.55f, ba = a[A::BrAussen] * 0.55f + a[A::BrAsym] * (sx < 0 ? 0.008f : -0.004f); p.linie({ sx * 0.020f, E.y + 0.022f + bi }, { sx * 0.031f, E.y + 0.0275f + (bi + ba) * 0.5f }, { sx * 0.044f, E.y + 0.022f + ba }, 0.0090f, hex(0xF0D8B0), 1.2f, 3);
        p.linie({ sx * 0.003f, -0.018f }, { sx * 0.014f, -0.030f - 0.004f * a[A::Kurve] }, { sx * 0.027f, -0.024f + 0.007f * a[A::Kurve] }, 0.0058f, dk, 1.2f, 2);
        for (int i = 0; i < 2; i++) p.pille({ sx * (0.013f + 0.007f * float(i)), -0.013f - 0.005f * float(i) }, { sx * (0.013f + 0.007f * float(i)), -0.013f - 0.005f * float(i) }, 0.0030f, dk, 1);
    }
    p.linie({ 0, -0.006f }, { 0, -0.012f }, { 0, -0.020f }, 0.0050f, dk, 1.2f, 2); p.pille({ -0.006f, 0.003f }, { -0.003f, 0.004f }, 0.0045f, hex(0xB8A8C0), 3, 0.2f);
}
