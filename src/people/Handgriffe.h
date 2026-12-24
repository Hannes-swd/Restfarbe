#pragma once
// Privat: Handgriffe, die mehrere Figuren teilen (Kopf, Haut, Arme, Beine, Naehte).
#include "people/Modell.h"
inline const vec3 TIEF = hex(0x17121C);     // dunkle Kreide fuer Naehte und Falten

// ---- gemeinsame Handgriffe ----
inline vec3 kP(const Entwurf& e, float x, float y, float z) { return e.m.kopf + vec3(x, y, z) * e.m.k; }

// Grundform des Kopfes; Nase, Kinn, Ohren macht jede Person selbst
inline void schaedel(Sdf& s, const Entwurf& e, vec3 ob, vec3 un, float wange, float kinn, int mat) {
    float k = e.m.k;
    s.ball(kP(e, 0, 0.035f, -0.012f), ob * k, mat, 0.01f);
    s.ball(kP(e, 0, -0.055f, 0.018f), un * k, mat, 0.06f * k);
    for (float x : { -1.f, 1.f }) s.ball(kP(e, x * 0.070f, -0.045f, 0.088f), vec3(wange) * k, mat, 0.05f * k);
    s.ball(kP(e, 0, -0.138f, 0.066f), vec3(kinn * 1.25f, kinn * 0.85f, kinn) * k, mat, 0.05f * k);
}
inline void ohren(Sdf& s, const Entwurf& e, float x, float y, float gr, int mat) {
    for (float v : { -1.f, 1.f }) s.ball(kP(e, v * x, y, -0.01f), vec3(0.018f, 0.042f, 0.028f) * gr * e.m.k, mat, 0.012f, vec3(0, v * -25.f, v * -8.f));
}
// Haut wird gemalt, nicht eingefaerbt: Nase und Wangen warm, Augenhoehlen kuehl, Stirn hell
struct HautTon { float rot = 0.5f, nase = 0.6f, kuehl = 0.5f, bart = 0.f; vec3 nasenPunkt{ 0, -0.04f, 0.18f }; vec3 bartF = hex(0x5A5A72); };
inline Maler haut(const Entwurf& e, HautTon t) {
    vec3 C = e.m.kopf; float k = e.m.k; vec2 au = e.f.auge;
    return [=](vec3 p, vec3 n, vec3 c) {
        vec3 q = (p - C) / k; auto fl = [](vec3 d, float r) { return std::exp(-glm::dot(d, d) / (r * r)); };
        vec3 ax(std::abs(q.x), q.y, q.z);
        float na = fl(q - t.nasenPunkt, 0.045f) * t.nase, wa = fl(ax - vec3(0.088f, -0.05f, 0.10f), 0.045f) * t.rot, au2 = fl(ax - vec3(au.x, au.y + 0.012f, 0.13f), 0.052f) * t.kuehl;
        c = glm::mix(c, vec3(0.93f, 0.44f, 0.36f), clamp01(na * 0.7f + wa * 0.6f));
        c = glm::mix(c, c * vec3(0.80f, 0.70f, 0.90f), clamp01(au2));
        if (t.bart > 0) c = glm::mix(c, t.bartF, clamp01(t.bart * smooth01(-0.045f, -0.10f, q.y) * smooth01(-0.02f, 0.05f, q.z)));
        c *= 0.90f + 0.16f * smooth01(-0.2f, 0.7f, n.y) + 0.05f * n.z;
        if (n.y < -0.3f) c = glm::mix(c, c * vec3(0.72f, 0.58f, 0.70f), smooth01(0.3f, 0.8f, -n.y));
        return glm::clamp(c, vec3(0), vec3(1));
    };
}
inline ScatterStyle hautStil(float len = 0.040f, float breite = 0.0115f, float curl = 0.25f, float dichte = 5600.f) {
    ScatterStyle st = stil(dichte * 1.12f, len, breite * 1.6f, 1.14f, curl, [](vec3, vec3 n) { return vec3(n.x * 0.9f, -1.f, 0.1f); }); st.underpaint = 1.7f; return st;
}
inline ScatterStyle dicht(ScatterStyle st) { st.underpaint = 1.65f; return st; }      // deckend: fuer Haar, Huete, Felle
inline Maler haarTon(const Entwurf& e, uint32_t saat, float tiefe = 0.55f) {
    vec3 C = e.m.kopf;
    return [=](vec3 p, vec3 n, vec3 c) { float w = std::atan2(p.x - C.x, p.z - C.z); float f = noise2(w * 9.f + 30.f, p.y * 7.f, saat); return glm::clamp(c * (1.f - tiefe * 0.5f + tiefe * f + 0.18f * n.y), vec3(0), vec3(1)); };
}
inline void hals(Bauer& b, float r, int mat, const ScatterStyle& st, const Maler& m) {
    Sdf s; vec3 a = b.e.s.p[Hals]; s.cone(a + vec3(0, -0.05f, -0.01f), kP(b.e, 0, -0.07f, -0.03f), r * 1.12f, r, mat, 0.02f); b.teil(s, Hals, 0.018f, st, m);
}
struct ArmForm { float r0 = 0.07f, r1 = 0.06f, r2 = 0.055f, bis = 1.f, bund = 0.f; int mat = 0, bundMat = 0; };
inline void arme(Bauer& b, const ArmForm& a, const ScatterStyle& st, const Maler& m) {
    for (int i = 0; i < 2; i++) {
        int o = i ? OarmR : OarmL; vec3 p0 = b.e.s.p[o], p1 = b.e.s.p[o + 1], p2 = b.e.s.p[o + 2]; vec3 d = glm::normalize(p2 - p1);
        Sdf s; s.cone(p0, p1, a.r0, a.r1, a.mat, 0.01f); b.teil(s, o, 0.018f, st, m);
        Sdf u; vec3 ende = p1 + (p2 - p1) * a.bis; u.cone(p1, ende, a.r1 * 0.99f, a.r2, a.mat, 0.01f);
        if (a.bund > 0) u.cone(ende - d * 0.012f, ende + d * 0.014f, a.r2 * a.bund, a.r2 * a.bund * 1.04f, a.bundMat, 0.006f);
        u.box(ende + d * (a.r2 + 0.02f), { 0.09f, a.r2, 0.09f }, 0.f, a.bundMat, 0.004f, vec3(0, 0, i ? -b.e.m.armAb * 0.7f : b.e.m.armAb * 0.7f)).cut();
        b.teil(u, o + 1, 0.016f, st, m);
        std::vector<vec3> falte; vec3 q = glm::normalize(glm::cross(d, vec3(1, 0, 0)));   // Knitter in der Armbeuge
        for (float v : { 0.0f, 0.12f }) { falte.clear(); for (int j = -2; j <= 2; j++) falte.push_back(p1 + d * (0.02f + v * 0.3f + 0.012f * std::abs(float(j))) - q * a.r1 * 1.2f + vec3(float(j) * 0.024f, 0, 0)); b.linie(&u, o + 1, falte, 0.010f, TIEF, 0.7f); }
    }
}
inline void beine(Bauer& b, int mat, float r0, float r1, float r2, const ScatterStyle& st, const Maler& m, float saum = 0.05f) {
    for (int i = 0; i < 2; i++) {
        int o = i ? BeinR : BeinL; vec3 p0 = b.e.s.p[o], p1 = b.e.s.p[o + 1], p2 = b.e.s.p[o + 2];
        Sdf s; s.cone(p0, p1, r0, r1, mat, 0.01f); b.teil(s, o, 0.02f, st, m);
        Sdf u; u.cone(p1, p2 + vec3(0, saum, 0), r1 * 0.99f, r2, mat, 0.01f); b.teil(u, o + 1, 0.018f, st, m);
    }
}
inline void saum(Sdf& s, float y, int mat) { s.box({ 0, y - 0.35f, 0 }, { 0.7f, 0.35f, 0.7f }, 0.f, mat, 0.004f).cut(); }

// Ein aufgenaehter Flicken: kurze Querstriche und grobe Stiche
inline void flicken(Bauer& b, const Sdf& s, const Wahl& w, vec3 m, float B, float H, float schief, Pigment pig, vec3 garn) {
    vec3 n = s.normal(haft(s, m)), t = glm::normalize(glm::cross(vec3(0, 1, 0), n)), u = glm::cross(n, t);
    t = glm::normalize(t + u * schief); u = glm::cross(n, t);
    int zeilen = int(H / 0.013f);
    for (int i = 0; i < zeilen; i++) for (int j = 0; j < 3; j++) {
        float y = lerp(-H, H, (float(i) + 0.5f) / float(zeilen)) * 0.5f, x0 = lerp(-B, B, float(j) / 3.f) * 0.5f - 0.006f, x1 = lerp(-B, B, float(j + 1) / 3.f) * 0.5f + 0.006f;
        b.linie(&s, 0, { m + t * x0 + u * (y + b.r.sym(0.004f)), m + t * x1 + u * (y + b.r.sym(0.004f)) }, 0.017f, pig.pick(b.r), 1.05f, Kind::Fill, 0.014f, w);
    }
    for (int k = 0; k < 4; k++) for (int j = 0; j < 5; j++) {
        float v = lerp(-0.42f, 0.42f, float(j) / 4.f); vec2 q = k == 0 ? vec2(v, 0.5f) : k == 1 ? vec2(v, -0.5f) : k == 2 ? vec2(0.5f, v) : vec2(-0.5f, v);
        vec2 r = k < 2 ? vec2(0.004f, 0.012f) : vec2(0.012f, 0.004f); vec3 p = m + t * (q.x * B) + u * (q.y * H);
        b.linie(&s, 0, { p - t * r.x - u * r.y, p + t * r.x + u * r.y }, 0.008f, garn, 1.1f, Kind::Line, 0.012f, w);
    }
}
inline void tasche(Bauer& b, const Sdf& s, const Wahl& w, vec3 m, float B, float H, vec3 farbe) {
    b.linie(&s, 0, { m + vec3(-B, H, 0), m + vec3(0, H - 0.006f, 0), m + vec3(B, H, 0) }, 0.012f, farbe, 1.f, Kind::Line, 0.f, w);
    b.linie(&s, 0, { m + vec3(-B, H, 0), m + vec3(-B * 0.98f, -H * 0.7f, 0), m + vec3(-B * 0.6f, -H, 0), m + vec3(B * 0.6f, -H, 0), m + vec3(B * 0.98f, -H * 0.7f, 0), m + vec3(B, H, 0) }, 0.009f, farbe, 0.85f, Kind::Line, 0.f, w);
}
inline void knopf(Bauer& b, const Sdf& s, const Wahl& w, vec3 p, float r, vec3 f) {
    b.punkt(&s, 0, p + vec3(0.002f, -0.003f, 0), r * 1.35f, TIEF, 0.f, w); b.punkt(&s, 0, p, r, f, 0.004f, w);
}

