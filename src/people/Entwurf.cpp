#include "people/Handgriffe.h"
// Jede Figur ist hier einzeln entworfen: Masse, Koerperform, Kleidung, Kopf, Strichfuehrung.

// ================= ICH =================
static void ichMappe(Bauer& b, const Sdf& leib) {      // die Zeichenmappe auf dem Ruecken, Blaetter schauen heraus
    const Entwurf& e = b.e; float y = e.m.schulterH;
    Sdf s; vec3 c(-0.02f, y - 0.20f, -0.205f);
    s.box(c + vec3(0.02f, 0.035f, 0.003f), { 0.185f, 0.255f, 0.008f }, 0.004f, 6, 0.002f, { 0, 0, -9 });
    s.box(c + vec3(0, 0, 0.014f), { 0.20f, 0.25f, 0.007f }, 0.005f, 5, 0.002f, { 0, 0, -13 }).box(c - vec3(0, 0, 0.014f), { 0.20f, 0.25f, 0.007f }, 0.005f, 5, 0.002f, { 0, 0, -13 });
    b.teil(s, Brust, 0.014f, stil(1500, 0.07f, 0.018f, 0.95f, 0.2f, vec3(0.3f, -1, 0)));
    Wahl w = rumpfWahl(e); std::vector<vec3> g;      // Gurt quer ueber die Brust
    for (int i = 0; i <= 6; i++) { float t = float(i) / 6.f; g.push_back({ lerp(-0.12f, 0.17f, t), lerp(y - 0.005f, e.m.huefte + 0.02f, t), 0.2f }); }
    b.linie(&leib, 0, g, 0.034f, hex(0xD0A868), 1.25f, Kind::Line, 0.004f, w); b.linie(&leib, 0, g, 0.007f, hex(0x5A3E2A), 0.9f, Kind::Line, 0.016f, w);
}
static void ichLeib(Entwurf& e, Huelle& h, int kleid) {
    Bauer b(e, h, 100u + uint32_t(kleid)); Wahl w = rumpfWahl(e); Maler st = stoff(11u + uint32_t(kleid), 0.55f); Maler hm = haut(e, {});
    ScatterStyle hs = hautStil(0.034f, 0.011f, 0.3f, 5200);
    Sdf s; ScatterStyle z; ArmForm a; float y = e.m.schulterH;
    if (kleid == 0) {           // der alte Mantel, zwei Nummern zu gross
        z = stil(1250, 0.095f, 0.022f, 0.95f, 0.35f, vec3(0.12f, -1.f, 0.05f));
        saeule(s, { 0, 0.27f, 0.f }, { 0, 0.80f, 0 }, { 0.275f, 0.205f }, { 0.190f, 0.145f }, 0, 0.02f);
        saeule(s, { 0, 0.80f, 0 }, { 0, 1.08f, -0.005f }, { 0.190f, 0.145f }, { 0.185f, 0.125f }, 0, 0.06f);
        s.cone({ -0.135f, y - 0.052f, -0.01f }, { 0.135f, y - 0.052f, -0.01f }, 0.076f, 0.076f, 0, 0.06f);
        saum(s, 0.27f, 2);
        s.torus({ 0, y + 0.015f, 0.012f }, 0.088f, 0.030f, 0, 0.015f, { 14, 0, 0 });
        b.teil(s, 0, 0.024f, z, st, w);
        // Revers, Knopfleiste, Taschen, Flicken
        b.linie(&s, 0, { { 0.02f, y - 0.03f, 0.2f }, { 0.012f, y - 0.16f, 0.2f }, { 0.016f, 0.80f, 0.2f }, { 0.022f, 0.52f, 0.25f }, { 0.012f, 0.29f, 0.25f } }, 0.014f, TIEF, 1.05f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { 0.075f, y - 0.005f, 0.2f }, { 0.088f, y - 0.09f, 0.2f }, { 0.022f, y - 0.17f, 0.2f } }, 0.012f, TIEF, 1.f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { -0.06f, y - 0.005f, 0.2f }, { -0.075f, y - 0.10f, 0.2f }, { 0.008f, y - 0.18f, 0.2f } }, 0.012f, TIEF, 1.f, Kind::Line, 0.f, w);
        static const uint32_t kn[4] = { 0xE8D9B8, 0xE8D9B8, 0xC8483C, 0x7AA0B8 };      // zwei Knoepfe sind ersetzt
        for (int i = 0; i < 4; i++) knopf(b, s, w, { -0.022f + 0.004f * float(i & 1), y - 0.24f - 0.105f * float(i), 0.25f }, 0.0125f, hex(kn[i]));
        tasche(b, s, w, { 0.125f, 0.70f, 0.16f }, 0.05f, 0.055f, TIEF); tasche(b, s, w, { -0.125f, 0.71f, 0.16f }, 0.05f, 0.055f, TIEF);
        flicken(b, s, w, { -0.12f, 0.50f, 0.19f }, 0.105f, 0.095f, 0.15f, Pigment(0x5E7E9C, 0x8AA6B4), hex(0xF0E4C8));
        flicken(b, s, w, { 0.17f, 0.42f, -0.05f }, 0.075f, 0.08f, -0.2f, Pigment(0xA8503E, 0xC87A4A), hex(0xF0E4C8));
        for (int i = 0; i < 9; i++) { float t = float(i) * 0.7f; b.linie(&s, 0, { { std::sin(t) * 0.3f, 0.285f, std::cos(t) * 0.3f }, { std::sin(t + 0.05f) * 0.32f, 0.245f - b.r.f() * 0.02f, std::cos(t + 0.05f) * 0.32f } }, 0.007f, hex(0xA88458), 0.9f, Kind::Line, 0.f, w); }   // Fransen
        a = { 0.079f, 0.068f, 0.074f, 1.06f, 1.10f, 0, 0 };
    } else if (kleid == 1) {    // Arbeitsjacke: kurz, fest, viele Taschen
        z = stil(1250, 0.075f, 0.020f, 0.98f, 0.18f, vec3(-0.25f, -1.f, 0));
        saeule(s, { 0, 0.68f, 0 }, { 0, 1.08f, 0 }, { 0.185f, 0.140f }, { 0.180f, 0.125f }, 0, 0.02f);
        s.cone({ -0.135f, y - 0.052f, -0.01f }, { 0.135f, y - 0.052f, -0.01f }, 0.074f, 0.074f, 0, 0.06f); saum(s, 0.665f, 2);
        s.torus({ 0, y + 0.004f, 0.012f }, 0.080f, 0.024f, 0, 0.012f, { 16, 0, 0 });
        b.teil(s, 0, 0.024f, z, st, w);
        vec3 naht = hex(0xD8C49A);
        b.linie(&s, 0, { { 0, y - 0.03f, 0.2f }, { 0, 0.95f, 0.2f }, { 0, 0.68f, 0.2f } }, 0.013f, TIEF, 1.05f, Kind::Line, 0.f, w);
        for (float x : { -1.f, 1.f }) { tasche(b, s, w, { x * 0.095f, 1.03f, 0.16f }, 0.042f, 0.045f, naht); tasche(b, s, w, { x * 0.105f, 0.79f, 0.16f }, 0.052f, 0.055f, naht); }
        for (int i = 0; i < 5; i++) knopf(b, s, w, { 0.014f, y - 0.12f - 0.09f * float(i), 0.2f }, 0.010f, hex(0xD0A860));
        b.linie(&s, 0, { { -0.19f, 0.69f, 0.08f }, { -0.08f, 0.685f, 0.2f }, { 0.08f, 0.685f, 0.2f }, { 0.19f, 0.69f, 0.08f } }, 0.009f, naht, 0.9f, Kind::Line, 0.f, w);
        a = { 0.074f, 0.062f, 0.060f, 0.98f, 1.10f, 0, 0 };
    } else if (kleid == 2) {    // gelber Regenmantel
        z = stil(1150, 0.120f, 0.022f, 1.05f, 0.10f, vec3(0.05f, -1.f, 0));
        saeule(s, { 0, 0.44f, 0 }, { 0, 0.82f, 0 }, { 0.265f, 0.195f }, { 0.185f, 0.140f }, 0, 0.02f);
        saeule(s, { 0, 0.82f, 0 }, { 0, 1.08f, 0 }, { 0.185f, 0.140f }, { 0.178f, 0.125f }, 0, 0.06f);
        s.cone({ -0.13f, y - 0.052f, -0.01f }, { 0.13f, y - 0.052f, -0.01f }, 0.074f, 0.074f, 0, 0.06f); saum(s, 0.44f, 2);
        s.torus({ 0, y + 0.0f, 0.0f }, 0.090f, 0.026f, 0, 0.02f, { 18, 0, 0 }).ball({ 0, y - 0.03f, -0.115f }, { 0.11f, 0.075f, 0.055f }, 0, 0.03f);   // Kapuze liegt im Nacken
        b.teil(s, 0, 0.024f, z, st, w);
        vec3 dk = hex(0x8A4A1E);
        b.linie(&s, 0, { { 0.018f, y - 0.03f, 0.2f }, { 0.018f, 0.9f, 0.2f }, { 0.02f, 0.46f, 0.25f } }, 0.013f, dk, 1.05f, Kind::Line, 0.f, w);
        for (int i = 0; i < 4; i++) { float yy = y - 0.11f - 0.12f * float(i); b.linie(&s, 0, { { -0.02f, yy, 0.25f }, { 0.045f, yy + 0.006f, 0.25f } }, 0.013f, hex(0x5A3620), 1.1f, Kind::Line, 0.004f, w); }   // Knebel
        for (float x : { -1.f, 1.f }) b.linie(&s, 0, { { x * 0.16f, 0.76f, 0.12f }, { x * 0.10f, 0.72f, 0.18f } }, 0.018f, dk, 1.f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { -0.10f, 0.95f, 0.2f }, { -0.115f, 0.80f, 0.2f }, { -0.14f, 0.60f, 0.2f } }, 0.012f, hex(0xFFF3B0), 1.1f, Kind::Line, 0.f, w);   // nasser Glanz
        a = { 0.078f, 0.066f, 0.070f, 1.0f, 1.06f, 0, 0 };
    } else if (kleid == 4) {    // Ringelpulli: weit und weich, Buendchen
        z = stil(2100, 0.050f, 0.017f, 1.05f, 0.06f, [](vec3, vec3 n) { return glm::cross(vec3(0, 1, 0), n); });
        saeule(s, { 0, 0.68f, 0 }, { 0, 0.88f, 0 }, { 0.196f, 0.150f }, { 0.186f, 0.138f }, 0, 0.03f); saeule(s, { 0, 0.88f, 0 }, { 0, 1.08f, 0 }, { 0.186f, 0.138f }, { 0.178f, 0.124f }, 0, 0.06f);
        s.cone({ -0.13f, y - 0.052f, -0.01f }, { 0.13f, y - 0.052f, -0.01f }, 0.074f, 0.074f, 0, 0.06f); saum(s, 0.665f, 2); s.torus({ 0, y + 0.012f, 0.012f }, 0.080f, 0.026f, 0, 0.012f, { 14, 0, 0 });
        Maler grund = st; st = [grund](vec3 p, vec3 n, vec3 c) { vec3 q = grund(p, n, c); float u = std::fmod(p.y + 1.f, 0.098f); return u < 0.042f && p.y > 0.715f ? hex(0xF4EAD6) * glm::clamp(glm::length(q) / std::max(0.05f, glm::length(c)), 0.75f, 1.1f) : q; };
        b.teil(s, 0, 0.024f, z, st, w);
        for (int i = 0; i < 26; i++) { float t = float(i) / 26.f * 2 * PI; b.linie(&s, 0, { { std::sin(t) * 0.3f, 0.710f, std::cos(t) * 0.3f }, { std::sin(t) * 0.3f, 0.674f, std::cos(t) * 0.3f } }, 0.008f, TIEF, 0.8f, Kind::Line, 0.f, w); }
        a = { 0.074f, 0.066f, 0.056f, 1.0f, 1.14f, 0, 0 };
    } else if (kleid == 5) {    // Latzhose ueber hellem Hemd
        z = stil(1300, 0.070f, 0.020f, 0.98f, 0.2f, vec3(0.1f, -1.f, 0));
        saeule(s, { 0, 0.66f, 0 }, { 0, 0.90f, 0 }, { 0.180f, 0.136f }, { 0.172f, 0.128f }, 0, 0.02f); saeule(s, { 0, 0.90f, 0 }, { 0, 1.08f, 0 }, { 0.166f, 0.120f }, { 0.174f, 0.120f }, 1, 0.01f);
        s.cone({ -0.13f, y - 0.052f, -0.01f }, { 0.13f, y - 0.052f, -0.01f }, 0.070f, 0.070f, 1, 0.05f); saum(s, 0.655f, 2); s.torus({ 0, y + 0.004f, 0.012f }, 0.078f, 0.020f, 1, 0.012f, { 16, 0, 0 });
        b.teil(s, 0, 0.024f, z, st, w); vec3 naht = hex(0xF0DCA8);
        for (int i = 0; i < 11; i++) { float x = -0.095f + 0.019f * float(i); b.linie(&s, 0, { { x, 0.88f, 0.25f }, { x * 0.97f, 0.97f, 0.25f }, { x * 0.93f, 1.065f, 0.25f } }, 0.024f, e.mats[0].pick(b.r), 1.1f, Kind::Fill, 0.010f, w); }      // Latz
        for (float x : { -1.f, 1.f }) { b.linie(&s, 0, { { x * 0.078f, 1.05f, 0.25f }, { x * 0.090f, y - 0.05f, 0.2f }, { x * 0.085f, y + 0.02f, 0.02f } }, 0.030f, e.mats[0].main, 1.15f, Kind::Line, 0.012f, w); knopf(b, s, w, { x * 0.078f, 1.045f, 0.25f }, 0.013f, hex(0xF0C860)); tasche(b, s, w, { x * 0.10f, 0.79f, 0.16f }, 0.048f, 0.05f, naht); }
        b.linie(&s, 0, { { -0.09f, 1.068f, 0.25f }, { 0, 1.072f, 0.25f }, { 0.09f, 1.068f, 0.25f } }, 0.010f, naht, 1.f, Kind::Line, 0.016f, w); tasche(b, s, w, { 0.f, 0.985f, 0.25f }, 0.040f, 0.036f, naht);
        a = { 0.071f, 0.062f, 0.056f, 0.80f, 1.14f, 1, 1 };
    } else {                    // Samtjacke mit Schal
        z = stil(1500, 0.070f, 0.018f, 1.0f, 0.30f, vec3(0.45f, -1.f, 0));
        saeule(s, { 0, 0.64f, 0 }, { 0, 0.86f, 0 }, { 0.180f, 0.135f }, { 0.158f, 0.115f }, 0, 0.02f);
        saeule(s, { 0, 0.86f, 0 }, { 0, 1.09f, 0 }, { 0.158f, 0.115f }, { 0.175f, 0.120f }, 0, 0.06f);
        s.cone({ -0.135f, y - 0.050f, -0.01f }, { 0.135f, y - 0.050f, -0.01f }, 0.070f, 0.070f, 0, 0.05f); saum(s, 0.63f, 2);
        b.teil(s, 0, 0.024f, z, st, w);
        vec3 gold = hex(0xE8C070);
        b.linie(&s, 0, { { 0.06f, y - 0.05f, 0.2f }, { 0.05f, 1.02f, 0.2f }, { 0.012f, 0.93f, 0.2f }, { 0.02f, 0.72f, 0.2f }, { 0.05f, 0.64f, 0.2f } }, 0.012f, TIEF, 1.f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { -0.06f, y - 0.05f, 0.2f }, { -0.055f, 1.03f, 0.2f }, { 0.0f, 0.93f, 0.2f } }, 0.012f, TIEF, 1.f, Kind::Line, 0.f, w);
        for (int i = 0; i < 3; i++) knopf(b, s, w, { -0.008f, 0.91f - 0.07f * float(i), 0.2f }, 0.011f, gold);
        for (float x : { -1.f, 1.f }) tasche(b, s, w, { x * 0.10f, 0.74f, 0.16f }, 0.045f, 0.02f, gold);
        a = { 0.069f, 0.057f, 0.056f, 0.97f, 1.12f, 0, 0 };
        // Schal: dick um den Hals, zwei lose Enden
        ScatterStyle sch = stil(3000, 0.045f, 0.017f, 1.05f, 0.25f, [](vec3, vec3 n) { return glm::cross(vec3(0, 1, 0.2f), n); });
        Sdf t; t.torus({ 0, y + 0.012f, 0.018f }, 0.086f, 0.038f, 3, 0.02f, { 12, 0, 6 }).torus({ 0, y + 0.045f, 0.022f }, 0.075f, 0.030f, 3, 0.02f, { 16, 0, -7 });
        b.teil(t, Hals, 0.015f, sch);
        int k0 = e.anhang[0].kn, k1 = e.anhang[1].kn;
        for (int i = 0; i < 2; i++) {
            int kn = i ? k1 : k0; vec3 p = e.s.p[kn]; Sdf q; float l = i ? 0.22f : 0.30f;
            q.box(p - vec3(0, l * 0.5f, -0.004f), { 0.040f, l * 0.5f, 0.013f }, 0.012f, 3, 0.01f); b.teil(q, kn, 0.012f, stil(3000, 0.045f, 0.016f, 1.05f, 0.15f, vec3(1, 0, 0)));
            for (int j = 0; j < 7; j++) b.linie(nullptr, kn, { p + vec3(-0.036f + 0.012f * float(j), -l + 0.01f, 0.008f), p + vec3(-0.038f + 0.0125f * float(j) + b.r.sym(0.004f), -l - 0.045f, 0.004f) }, 0.008f, e.mats[3].pick(b.r), 1.05f);
            for (int j = 0; j < 3; j++) b.linie(&q, kn, { p + vec3(-0.04f, -l * (0.35f + 0.2f * float(j)), 0.03f), p + vec3(0.04f, -l * (0.35f + 0.2f * float(j)), 0.03f) }, 0.013f, hex(0xF4E3B4), 1.1f, Kind::Line, 0.006f);
        }
    }
    ichMappe(b, s);
    arme(b, a, z, st);
    ScatterStyle ho = stil(1500, 0.075f, 0.018f, 0.92f, 0.25f, vec3(0.1f, -1, 0));
    beine(b, kleid == 5 ? 0 : 1, 0.088f, 0.070f, 0.062f, ho, stoff(5, 0.5f)); if (kleid == 0) for (int i = 0; i < 2; i++) { Sdf q; int o = i ? WadeR : WadeL; q.cone(e.s.p[o], e.s.p[o + 1], 0.07f, 0.062f, 1); b.linie(&q, o, { e.s.p[o] + vec3(-0.03f, -0.06f, 0.1f), e.s.p[o] + vec3(0.03f, -0.075f, 0.1f) }, 0.01f, TIEF, 0.8f); }
    for (int v : { 1, -1 }) {
        b.hand(v, 4, hs, [hm](vec3 p, vec3 n, vec3 c) { vec3 o = hm(p, n, c); return o * vec3(0.96f, 0.93f, 0.93f); });
        b.schuh(v, 7, 8, stil(3200, 0.042f, 0.016f, 0.98f, 0.25f, vec3(0.2f, -0.4f, 1.f)), 0.235f, 0.098f, 0.055f, kleid == 2 || kleid == 3 ? 4 : 0);
        // Kreide unter den Naegeln
        int f = v > 0 ? FingL : FingR; vec3 d = glm::normalize(e.s.p[f] - e.s.p[f - 1]);
        for (int i = 0; i < 4; i++) { vec3 p = e.s.p[f] + d * (0.052f + 0.006f * float(i == 1 || i == 2)) + vec3(float(v) * 0.004f, 0, (0.030f - 0.0205f * float(i)) * e.m.hand); b.linie(nullptr, f, { p - vec3(0, 0, 0.006f), p + vec3(0, 0.002f, 0.006f) }, 0.011f, i == 0 ? hex(0x7AA0E0) : i == 1 ? hex(0xE86A50) : hex(0xF4EEDC), 1.1f, Kind::Line, 0.008f, {}, vec3(float(v), 0, 0)); }
    }
}
static Sdf ichKopfform(const Entwurf& e) {
    Sdf s; schaedel(s, e, { 0.140f, 0.148f, 0.152f }, { 0.110f, 0.106f, 0.114f }, 0.036f, 0.036f, 4);
    ohren(s, e, 0.140f, -0.012f, 1.05f, 4); float k = e.m.k;
    s.cone(kP(e, 0, 0.012f, 0.128f), kP(e, 0.002f, -0.034f, 0.182f), 0.013f * k, 0.0155f * k, 4, 0.02f).ball(kP(e, 0.002f, -0.043f, 0.188f), vec3(0.0165f, 0.0145f, 0.0190f) * k, 4, 0.012f);   // lange spitze Nase
    s.ball(kP(e, 0, 0.055f, 0.115f), vec3(0.09f, 0.022f, 0.03f) * k, 4, 0.03f);
    return s;
}
static void ichKopf(Entwurf& e, Huelle& h, int hut) {
    Bauer b(e, h, 200u + uint32_t(hut)); Sdf s = ichKopfform(e); HautTon t; t.nase = 0.62f; t.rot = 0.5f; t.kuehl = 0.75f; t.nasenPunkt = { 0, -0.04f, 0.185f };
    float k = e.m.k; vec3 C = e.m.kopf;
    Sdf haar; haar.ball(kP(e, 0, 0.055f, -0.030f), vec3(0.158f, 0.150f, 0.160f) * k, 9, 0.02f);
    if (hut == 0) haar.ball(kP(e, 0.05f, 0.165f, 0.01f), vec3(0.075f, 0.045f, 0.075f) * k, 9, 0.04f).ball(kP(e, -0.055f, 0.150f, -0.02f), vec3(0.075f, 0.055f, 0.08f) * k, 9, 0.04f).ball(kP(e, 0.0f, 0.172f, 0.055f), vec3(0.05f, 0.032f, 0.05f) * k, 9, 0.03f);
    haar.ball(kP(e, 0, -0.045f, -0.095f), vec3(0.128f, 0.10f, 0.075f) * k, 9, 0.05f);      // hinten lang
    for (float x : { -1.f, 1.f }) haar.ball(kP(e, x * 0.128f, -0.005f, -0.005f), vec3(0.030f, 0.085f, 0.045f) * k, 9, 0.03f, { 0, 0, x * 6 });
    haar.ball(kP(e, 0, -0.035f, 0.135f), vec3(0.125f, 0.115f, 0.10f) * k, 9, 0.02f).cut();   // Gesicht frei
    b.kantenMal = 1.6f;
    b.teil(s, Kopf, 0.0125f, hautStil(0.040f, 0.0115f, 0.28f), haut(e, t), {}, &haar);
    ScatterStyle hz = stil(4200, 0.070f, 0.0125f, 1.f, 0.55f, [C](vec3 p, vec3) { vec3 q = p - C; return vec3(q.x * 2.4f + 0.2f, -0.9f - q.y, q.z * 1.2f); });
    b.teil(haar, Kopf, 0.014f, dicht(hz), haarTon(e, 3));
    hals(b, 0.050f * k, 4, hautStil(0.04f, 0.013f, 0.3f, 3800), haut(e, t));
    // Zotteln: fallen in die Stirn, stehen ab
    auto zottel = [&](vec3 a, vec3 m, vec3 z, float br) { b.linie(nullptr, Kopf, { kP(e, a.x, a.y, a.z), kP(e, m.x, m.y, m.z), kP(e, z.x, z.y, z.z) }, br, e.mats[9].pick(b.r) * 1.15f, 1.15f, Kind::Line, 0.f, {}, glm::normalize(m + vec3(0, 0, 0.05f))); };
    if (hut == 0) {
        zottel({ 0.03f, 0.185f, 0.09f }, { 0.055f, 0.140f, 0.150f }, { 0.044f, 0.090f, 0.160f }, 0.020f); zottel({ 0.0f, 0.185f, 0.10f }, { 0.005f, 0.130f, 0.162f }, { -0.018f, 0.092f, 0.163f }, 0.018f);
        zottel({ -0.03f, 0.18f, 0.09f }, { -0.055f, 0.130f, 0.150f }, { -0.075f, 0.098f, 0.138f }, 0.020f); zottel({ 0.06f, 0.175f, 0.07f }, { 0.100f, 0.120f, 0.120f }, { 0.108f, 0.045f, 0.110f }, 0.020f);
        zottel({ -0.07f, 0.165f, 0.06f }, { -0.115f, 0.110f, 0.100f }, { -0.120f, 0.030f, 0.095f }, 0.020f);
        zottel({ 0.02f, 0.19f, 0.0f }, { 0.05f, 0.235f, 0.01f }, { 0.095f, 0.245f, 0.02f }, 0.016f); zottel({ -0.03f, 0.19f, -0.02f }, { -0.05f, 0.232f, -0.02f }, { -0.098f, 0.228f, -0.01f }, 0.016f); zottel({ -0.1f, 0.15f, -0.05f }, { -0.15f, 0.165f, -0.06f }, { -0.19f, 0.145f, -0.06f }, 0.015f);
        zottel({ 0.12f, 0.12f, -0.06f }, { 0.165f, 0.125f, -0.07f }, { 0.195f, 0.095f, -0.07f }, 0.015f);
    } else { zottel({ 0.05f, 0.10f, 0.135f }, { 0.075f, 0.070f, 0.145f }, { 0.070f, 0.035f, 0.145f }, 0.018f); zottel({ -0.06f, 0.10f, 0.13f }, { -0.090f, 0.070f, 0.130f }, { -0.095f, 0.030f, 0.125f }, 0.018f); }
    for (float x : { -1.f, 1.f }) for (int i = 0; i < 4; i++) zottel({ x * 0.14f, -0.02f, 0.015f - 0.035f * float(i) }, { x * 0.155f, -0.075f, 0.012f - 0.035f * float(i) }, { x * (0.150f + 0.02f * b.r.f()), -0.125f - 0.02f * b.r.f(), 0.02f - 0.035f * float(i) }, 0.018f);
    // Kohle hinterm Ohr
    Sdf ko; ko.cone(kP(e, -0.158f, 0.030f, -0.055f), kP(e, -0.150f, 0.044f, 0.085f), 0.0095f * k, 0.008f * k, 10); b.teil(ko, Kopf, 0.007f, stil(9000, 0.03f, 0.009f, 1.f, 0.1f, vec3(0, 0, 1)));
    if (hut == 1) {     // Strickmuetze, rutscht nach hinten
        Sdf m; m.ball(kP(e, 0, 0.100f, -0.030f), vec3(0.172f, 0.130f, 0.172f) * k, 11, 0.02f).ball(kP(e, 0.01f, 0.185f, -0.085f), vec3(0.095f, 0.065f, 0.095f) * k, 11, 0.07f).box(kP(e, 0, -0.06f, 0), { 0.3f, 0.135f * k, 0.3f }, 0, 11, 0.004f, { -10, 0, 0 }).cut();
        m.torus(kP(e, 0, 0.082f, -0.018f), 0.150f * k, 0.026f * k, 12, 0.006f, { -10, 0, 0 });
        b.teil(m, Kopf, 0.014f, dicht(stil(3600, 0.040f, 0.015f, 1.05f, 0.12f, [](vec3, vec3 n) { return n.y > 0.75f ? vec3(1, 0, 0.3f) : vec3(0, -1, 0); })), haarTon(e, 9, 0.35f));
        for (int i = 0; i < 26; i++) { float a = float(i) / 26.f * 2 * PI; vec3 o(std::sin(a), 0, std::cos(a)); float yy = 0.082f + o.z * 0.026f; b.linie(&m, Kopf, { kP(e, o.x * 0.178f, yy + 0.018f, o.z * 0.178f - 0.018f), kP(e, o.x * 0.178f, yy - 0.020f, o.z * 0.178f - 0.018f) }, 0.008f, hex(0x4E1E22), 0.9f); }
    } else if (hut == 2) {   // Filzhut mit Krempe, Band und Feder
        Sdf m; m.cone(kP(e, 0, 0.13f, -0.012f), kP(e, 0, 0.205f, -0.012f), 0.140f * k, 0.108f * k, 13, 0.02f).box(kP(e, 0, 0.385f, -0.012f), { 0.3f, 0.12f * k, 0.3f }, 0, 13, 0.03f).cut().ball(kP(e, 0.0f, 0.30f, 0.0f), vec3(0.03f, 0.055f, 0.11f) * k, 13, 0.04f).cut();
        m.box(kP(e, 0, -0.025f, -0.01f), { 0.3f, 0.125f * k, 0.3f }, 0, 13, 0.004f, { -4, 0, 0 }).cut();
        m.ball(kP(e, 0, 0.108f, -0.005f), vec3(0.245f, 0.014f, 0.240f) * k, 13, 0.012f, { -4, 0, -3 });
        b.teil(m, Kopf, 0.013f, dicht(stil(3200, 0.060f, 0.014f, 1.f, 0.15f, [C](vec3 p, vec3 n) { vec3 q = p - C; return n.y > 0.6f || n.y < -0.6f ? vec3(-q.z, 0, q.x) : vec3(0.2f, -1, 0); })), haarTon(e, 9, 0.4f));
        std::vector<vec3> bd; for (int i = 0; i <= 12; i++) { float a = float(i) / 12.f * 2 * PI; bd.push_back(kP(e, std::sin(a) * 0.15f, 0.140f, std::cos(a) * 0.15f - 0.012f)); }
        b.linie(&m, Kopf, bd, 0.026f, hex(0xC8503E), 1.15f, Kind::Line, 0.006f);
        b.linie(nullptr, Kopf, { kP(e, 0.135f, 0.13f, 0.03f), kP(e, 0.175f, 0.20f, -0.01f), kP(e, 0.180f, 0.285f, -0.06f) }, 0.020f, hex(0x5AA0C8), 1.15f, Kind::Line, 0, {}, { 0.8f, 0, 0.6f });
        b.linie(nullptr, Kopf, { kP(e, 0.137f, 0.13f, 0.034f), kP(e, 0.178f, 0.20f, -0.005f), kP(e, 0.182f, 0.28f, -0.055f) }, 0.006f, hex(0xF4ECD8), 1.1f, Kind::Line, 0.012f, {}, { 0.8f, 0, 0.6f });
    } else if (hut == 3) {   // Kopftuch, hinten geknotet
        Sdf m; m.ball(kP(e, 0, 0.075f, -0.022f), vec3(0.170f, 0.142f, 0.172f) * k, 11, 0.02f).box(kP(e, 0, -0.055f, 0.02f), { 0.3f, 0.135f * k, 0.3f }, 0, 11, 0.004f, { -20, 0, 0 }).cut();
        b.teil(m, Kopf, 0.014f, dicht(stil(3600, 0.050f, 0.015f, 1.05f, 0.2f, vec3(0.5f, -0.4f, -1))), haarTon(e, 9, 0.35f));
        for (int i = 0; i < 34; i++) { float a = float(i) * 2.4f, ho = 0.10f + 0.115f * float((i * 7) % 10) / 10.f, ra = 0.18f * std::sqrt(std::max(0.05f, 1.f - (ho - 0.075f) * (ho - 0.075f) / 0.021f)); b.punkt(&m, Kopf, kP(e, std::sin(a) * ra, ho, std::cos(a) * ra - 0.02f), 0.0085f, hex(0xF8EEDC), 0.008f); }
        for (float x : { -1.f, 1.f }) { Sdf q; q.cone(kP(e, 0, 0.0f, -0.185f), kP(e, x * 0.075f, -0.075f, -0.215f), 0.018f * k, 0.030f * k, 11, 0.01f); b.teil(q, Kopf, 0.010f, stil(5200, 0.036f, 0.013f, 1.05f, 0.2f, vec3(x, -1, 0))); }
    } else if (hut == 4) {   // Schiebermuetze
        Sdf m; m.ball(kP(e, 0, 0.122f, -0.020f), vec3(0.190f, 0.078f, 0.200f) * k, 13, 0.02f).ball(kP(e, 0, 0.090f, 0.150f), vec3(0.115f, 0.020f, 0.085f) * k, 13, 0.012f, { 14, 0, 0 }).box(kP(e, 0, -0.055f, -0.02f), { 0.3f, 0.13f * k, 0.3f }, 0, 13, 0.004f, { -4, 0, 0 }).cut();
        b.teil(m, Kopf, 0.014f, dicht(stil(3400, 0.048f, 0.015f, 1.f, 0.2f, [C](vec3 p, vec3 n) { vec3 q = p - C; return n.y > 0.5f ? vec3(q.x, 0, q.z + 0.01f) : vec3(0, -1, 0); })), haarTon(e, 9, 0.4f));
        for (int i = 0; i < 8; i++) { float a = float(i) / 8.f * 2 * PI; b.linie(&m, Kopf, { kP(e, 0, 0.21f, -0.02f), kP(e, std::sin(a) * 0.1f, 0.19f, std::cos(a) * 0.1f - 0.02f), kP(e, std::sin(a) * 0.19f, 0.125f, std::cos(a) * 0.19f - 0.02f) }, 0.007f, TIEF, 0.85f); } b.punkt(&m, Kopf, kP(e, 0, 0.21f, -0.02f), 0.016f, e.mats[13].main * 0.8f, 0.006f);
    }
}
// Farbe 0 ist die, in der das Stueck gefunden wurde. Der Rest kommt aus Nilays Faerbetopf
vec3 stoffFarbe(int f) { static const uint32_t F[] = { 0, 0xC8402E, 0xF0B828, 0x4E8A4E, 0x3A9A96, 0x34509A, 0x7E4AA6, 0x3A343E }; return hex(F[std::clamp(f, 0, 7)]); }
static const uint32_t ORIG[] = { 0xA6713F, 0x4E78A8, 0xF2C22E, 0x9A2F5C, 0x3E6E9A, 0xB86A3A }, HORIG[] = { 0, 0xB8463E, 0x4C5E54, 0x3A9A96, 0x7C6248 };
vec3 stoffUrton(bool hut, int nr) { return hut ? hex(HORIG[std::clamp(nr, 0, 4)]) : hex(ORIG[std::clamp(nr, 0, 5)]); }
static void ichToene(Entwurf& t, int i) {
    if (i == 1) { t.mats[0] = Pigment(0x4E78A8, 0x35507E, 0.35f, 0.12f); t.mats[1] = Pigment(0x6E5A48, 0x4E4038, 0.35f); }
    if (i == 2) { t.mats[0] = Pigment(0xF2C22E, 0xD9922A, 0.30f, 0.10f); t.mats[7] = Pigment(0x3E7A5A, 0x2A5648, 0.3f); }
    if (i == 3) { t.mats[0] = Pigment(0x9A2F5C, 0x6A2452, 0.35f, 0.16f); t.mats[1] = Pigment(0x3E4058, 0x2E2C44, 0.4f); t.mats[7] = Pigment(0x5A3A3A, 0x3E2830, 0.3f); }
    if (i == 4) { t.mats[0] = Pigment(0x3E6E9A, 0x2E4E7E, 0.35f, 0.12f); t.mats[1] = Pigment(0x5A4A44, 0x42363A, 0.35f); }
    if (i == 5) { t.mats[0] = Pigment(0xB86A3A, 0x8A4A3A, 0.35f, 0.12f); t.mats[1] = Pigment(0xF0E6D2, 0xCFC0B4, 0.3f, 0.06f); }
}
void ichStueck(Entwurf t, Huelle& h, bool hut, int nr, int farbe) {
    auto pig = [](vec3 c) { Pigment p = Pigment(0x808080, 0x606060, 0.35f, 0.12f); p.main = c; p.second = glm::mix(c * 0.68f, hex(0x4A3A70), 0.18f); return p; };
    if (hut) { if (nr == 3) t.mats[11] = pig(hex(HORIG[3])); if (nr == 4) t.mats[13] = pig(hex(HORIG[4])); if (farbe) { t.mats[11] = pig(stoffFarbe(farbe)); t.mats[12] = pig(stoffFarbe(farbe) * 1.2f); t.mats[13] = pig(stoffFarbe(farbe)); } ichKopf(t, h, nr); }
    else { ichToene(t, nr); if (farbe) t.mats[0] = pig(stoffFarbe(farbe)); ichLeib(t, h, nr); }
}
void ich(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.79f; m.schulterH = 1.225f; m.schulterB = 0.158f; m.kopf = { 0, 1.462f, 0.055f }; m.k = 1.0f; m.armO = 0.265f; m.armU = 0.235f; m.armAb = 17; m.beinB = 0.082f; m.hand = 1.12f;
    m.rock = true; m.rockOben = 0.76f; m.rockMitte = 0.53f; m.rockUnten = 0.27f; m.rockR = 0.21f; m.groesse = 1.68f;
    e.g.L = 1.12f; e.g.ruecken = 5; e.g.brust = 5; e.g.halsVor = 12; e.g.kopfHoch = -9; e.g.hub = 0.055f; e.g.armSchwung = 17; e.g.neigung = 3;
    skelett(e); anhaengen(e, Brust, { 0.055f, 1.20f, 0.135f }, Anhang::Schal, 1.f); anhaengen(e, Brust, { -0.030f, 1.19f, 0.140f }, Anhang::Schal, 1.2f);
    e.mats = { Pigment(0xA6713F, 0x7A4A34, 0.38f, 0.14f), Pigment(0x565A78, 0x43405E, 0.4f), Pigment(0x2A2228), Pigment(0x2FA39A, 0x1F6E84, 0.35f), Pigment(0xF0CAAC, 0xE2AE94, 0.30f, 0.05f),
        Pigment(0x3E5A54, 0x2C3E48, 0.3f), Pigment(0xF2EAD6, 0xD8CCB4, 0.2f), Pigment(0x7C5A40, 0x56392E, 0.35f), Pigment(0x3A2C2C), Pigment(0x5C4258, 0x3C2C44, 0.4f, 0.16f), Pigment(0x26222A, 0x3E3844, 0.3f), Pigment(0xB8463E, 0x8A2E3C, 0.35f), Pigment(0xD8685A, 0xA83E40, 0.3f), Pigment(0x4C5E54, 0x344448, 0.35f) };
    GesichtDef& f = e.f; f.auge = { 0.062f, 0.006f }; f.augeB = 0.037f; f.augeH = 0.028f; f.schraeg = -0.08f; f.iris = hex(0x6E8A5A); f.ringe = 0.6f; f.lid = 0.12f; f.braue = { 0.062f, 0.053f }; f.braueD = 0.015f; f.braueF = hex(0x4A3040); f.braueNeig = -0.10f; f.mund = { 0.002f, -0.098f }; f.mundB = 0.040f;
    f.lippe = hex(0xB85E54); f.wangeImmer = 0.3f;
    const Entwurf basis = e; e.leib.resize(4); e.kopf.resize(3);
    for (int i = 0; i < 4; i++) {
        Entwurf t = basis;     // jede Kleidung hat eigene Farben
        ichToene(t, i);
        ichLeib(t, e.leib[size_t(i)], i);
    }
    for (int i = 0; i < 3; i++) ichKopf(e, e.kopf[size_t(i)], i);
    e.feld.bau(ichKopfform(e), m.kopf, 0.165f * m.k);
    // Bettelmuetze: liegt in den Haenden, Oeffnung nach oben (Mitte bei 0,0,0)
    { Bauer b(e, e.kappe, 260); Sdf s; s.ball({ 0, -0.01f, 0 }, { 0.105f, 0.075f, 0.095f }, 11, 0.01f).ball({ 0, 0.045f, 0 }, { 0.092f, 0.075f, 0.082f }, 2, 0.006f).cut().box({ 0, 0.115f, 0 }, { 0.2f, 0.08f, 0.2f }, 0, 2, 0.004f).cut(); s.torus({ 0, 0.03f, 0 }, 0.096f, 0.014f, 12, 0.006f);
      b.teil(s, 0, 0.011f, stil(5200, 0.036f, 0.014f, 1.05f, 0.2f, vec3(0, -1, 0)));
      for (int i = 0; i < 3; i++) b.punkt(nullptr, 0, { -0.03f + 0.03f * float(i), -0.012f, 0.012f * float(i) }, 0.011f, hex(0xE8C060), 0, {}, { 0, 1, 0.3f }); }
}

// ================= BRZOSKA =================
void brzoska(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.64f; m.schulterH = 1.045f; m.schulterB = 0.175f; m.kopf = { 0, 1.245f, 0.065f }; m.k = 1.0f; m.armO = 0.215f; m.armU = 0.195f; m.armAb = 26; m.beinB = 0.095f; m.hand = 1.02f; m.knoechel = 0.075f;
    m.rock = true; m.rockOben = 0.62f; m.rockMitte = 0.46f; m.rockUnten = 0.33f; m.rockR = 0.25f; m.groesse = 1.46f;
    Gang& g = e.g; g.L = 0.56f; g.duty = 0.74f; g.hub = 0.018f; g.hueftRoll = 6; g.dreh = 4; g.armSchwung = 9; g.armBeuge = 28; g.neigung = 4; g.spur = 0.10f; g.auswaerts = 16; g.ruecken = 3; g.brust = 7; g.halsVor = 14; g.kopfHoch = -13; g.rennL = 1.0f;
    skelett(e); int netz = anhaengen(e, HandL, e.s.p[HandL] + vec3(0.02f, -0.075f, 0), Anhang::Pendel, 1.f);
    e.mats = { Pigment(0xC63E3A, 0x9A2E50, 0.35f, 0.12f), Pigment(0x9C8EC0, 0x7468A4, 0.35f), Pigment(0x2C2030), Pigment(0xF4CFB8, 0xE8B4A6, 0.30f, 0.05f), Pigment(0xB08A78, 0x8E6A68, 0.3f), Pigment(0x9A5A3C, 0x6E3E34, 0.35f), Pigment(0xF3EAE0, 0xD8C4D0, 0.3f),
        Pigment(0xF0E8F4, 0xBDAED6, 0.42f, 0.10f), Pigment(0x4A3A5E, 0x2E2840, 0.3f), Pigment(0x4C9A6A, 0x2E6E58, 0.35f), Pigment(0x9A5A2E, 0x6A3A28, 0.3f), Pigment(0xE8D8B0) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 300); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(3000, 0.040f, 0.020f, 1.f, 1.3f, vec3(0.2f, -0.6f, 0));      // kurz und kraus
    Sdf s; saeule(s, { 0, 0.34f, 0 }, { 0, 0.66f, 0.005f }, { 0.285f, 0.245f }, { 0.262f, 0.225f }, 0, 0.02f); saeule(s, { 0, 0.66f, 0.005f }, { 0, 0.90f, 0 }, { 0.262f, 0.220f }, { 0.200f, 0.160f }, 0, 0.08f);
    s.ball({ 0, 0.86f, 0.115f }, { 0.185f, 0.095f, 0.105f }, 0, 0.07f).cone({ -0.13f, 0.985f, -0.01f }, { 0.13f, 0.985f, -0.01f }, 0.085f, 0.085f, 0, 0.06f); saum(s, 0.33f, 2);
    s.torus({ 0, 1.055f, 0.02f }, 0.082f, 0.024f, 6, 0.01f, { 18, 0, 0 });
    b.teil(s, 0, 0.024f, z, stoff(3, 0.4f), w);
    // Blumen: jede von Hand gesetzt
    static const vec3 bl[] = { { -0.10f, 0.93f, 1 }, { 0.09f, 0.86f, 1 }, { -0.04f, 0.79f, 1 }, { 0.16f, 0.74f, 1 }, { -0.17f, 0.70f, 1 }, { 0.03f, 0.66f, 1 }, { -0.09f, 0.57f, 1 }, { 0.12f, 0.55f, 1 }, { -0.20f, 0.50f, 1 }, { 0.02f, 0.46f, 1 }, { 0.20f, 0.42f, 1 }, { -0.10f, 0.39f, 1 },
        { 0.10f, 0.90f, -1 }, { -0.09f, 0.82f, -1 }, { 0.06f, 0.72f, -1 }, { -0.15f, 0.64f, -1 }, { 0.15f, 0.57f, -1 }, { -0.02f, 0.52f, -1 }, { -0.16f, 0.42f, -1 }, { 0.10f, 0.40f, -1 } };
    int nr = 0;
    auto blume = [&](vec3 p) {
        vec3 q = haft(s, p), n = s.normal(q), t = glm::normalize(glm::cross(vec3(0, 1, 0), n)), u = glm::cross(n, t); vec3 f = nr % 3 == 0 ? hex(0xF8E6C0) : nr % 3 == 1 ? hex(0xF2A8B8) : hex(0xF6D65A); float r = 0.026f + 0.006f * float(nr % 2);
        for (int j = 0; j < 5; j++) { float a = float(j) / 5.f * 2 * PI + float(nr); vec3 d = t * std::cos(a) + u * std::sin(a); b.linie(&s, 0, { q + d * r * 0.25f, q + d * r * 1.15f }, 0.019f, f, 1.15f, Kind::Fill, 0.013f, w); }
        b.punkt(&s, 0, q, 0.0075f, nr % 3 == 2 ? hex(0x8A2A3A) : hex(0xE89A2E), 0.012f, w);
        b.linie(&s, 0, { q - u * r, q - u * r * 2.0f + t * 0.012f }, 0.010f, hex(0x5E9A5A), 1.f, Kind::Fill, 0.010f, w); nr++;
    };
    for (vec3 p : bl) blume({ p.x, p.y, p.z * 0.35f });
    for (float x : { -1.f, 1.f }) for (float y : { 0.80f, 0.62f, 0.45f }) blume({ x * 0.4f, y, x * 0.03f + 0.02f });
    b.linie(&s, 0, { { 0.0f, 1.02f, 0.25f }, { 0.004f, 0.88f, 0.3f }, { -0.004f, 0.65f, 0.3f }, { 0.004f, 0.35f, 0.3f } }, 0.012f, hex(0x4A1626), 1.f, Kind::Line, 0.f, w);
    for (int i = 0; i < 5; i++) knopf(b, s, w, { 0.016f, 0.97f - 0.115f * float(i), 0.3f }, 0.0115f, hex(0xF6EEDC));
    tasche(b, s, w, { 0.145f, 0.60f, 0.22f }, 0.05f, 0.05f, hex(0x4A1626)); tasche(b, s, w, { -0.145f, 0.60f, 0.22f }, 0.05f, 0.05f, hex(0x4A1626));
    b.linie(&s, 0, { { -0.170f, 0.655f, 0.2f }, { -0.150f, 0.69f, 0.24f }, { -0.125f, 0.655f, 0.24f } }, 0.018f, hex(0xF4F0EA), 1.1f, Kind::Line, 0.008f, w);      // Taschentuch
    arme(b, { 0.076f, 0.066f, 0.056f, 0.92f, 1.18f, 1, 1 }, z, stoff(9, 0.4f));
    beine(b, 4, 0.085f, 0.066f, 0.046f, stil(2600, 0.045f, 0.017f, 0.95f, 0.8f, vec3(0.3f, -1, 0)), stoff(2, 0.3f));
    for (int i = 0; i < 2; i++) { int o = i ? WadeR : WadeL; Sdf q; q.cone(e.s.p[o], e.s.p[o + 1], 0.066f, 0.046f, 4); vec3 p = e.s.p[o + 1]; for (int j = 0; j < 3; j++) b.linie(&q, o, { p + vec3(-0.05f, 0.06f + 0.022f * float(j), 0.05f), p + vec3(0, 0.052f + 0.022f * float(j), 0.09f), p + vec3(0.05f, 0.062f + 0.022f * float(j), 0.05f) }, 0.008f, hex(0x5E4248), 0.8f); }   // Struempfe rutschen
    HautTon t; t.rot = 1.f; t.nase = 0.85f; t.kuehl = 0.35f; t.nasenPunkt = { 0, -0.045f, 0.165f }; Maler hm = haut(e, t);
    for (int v : { 1, -1 }) { b.hand(v, 3, hautStil(0.026f, 0.011f, 0.7f, 6500), hm); b.schuh(v, 5, 6, stil(3600, 0.032f, 0.016f, 1.f, 0.9f, vec3(1, 0.2f, 0.4f)), 0.225f, 0.105f, 0.f, 2); }
    {   // Einkaufsnetz mit Pfandflaschen
        vec3 p = e.s.p[netz]; Sdf q; q.ball(p + vec3(0, -0.235f, 0), { 0.085f, 0.090f, 0.070f }, 2, 0.01f);
        Sdf fl; auto flasche = [&](vec3 o, float neig, int mat) { vec3 u = glm::normalize(vec3(neig, 1, 0)); fl.cone(o, o + u * 0.10f, 0.030f, 0.030f, mat, 0.004f).cone(o + u * 0.10f, o + u * 0.165f, 0.026f, 0.012f, mat, 0.02f).cone(o + u * 0.165f, o + u * 0.185f, 0.0135f, 0.0135f, 11, 0.004f); };
        flasche(p + vec3(-0.035f, -0.285f, 0.015f), -0.18f, 9); flasche(p + vec3(0.038f, -0.290f, 0.0f), 0.22f, 10); flasche(p + vec3(0.0f, -0.280f, -0.030f), 0.02f, 9);
        b.teil(fl, netz, 0.010f, stil(5200, 0.045f, 0.013f, 1.05f, 0.15f, vec3(0.05f, -1, 0)));
        for (int i = 0; i < 9; i++) for (int dir = 0; dir < 2; dir++) { std::vector<vec3> l; float a0 = float(i) / 9.f * 2 * PI; for (int j = 0; j <= 6; j++) { float v = float(j) / 6.f, a = a0 + (dir ? 1.f : -1.f) * v * 1.3f, r = std::sin(0.22f + v * 2.6f) * 1.05f; l.push_back(p + vec3(std::sin(a) * 0.092f * r, -0.03f - v * 0.305f, std::cos(a) * 0.076f * r)); }
            b.linie(nullptr, netz, l, 0.0068f, hex(0xE6D6A8), 1.f, Kind::Line, 0, {}, glm::normalize(vec3(std::sin(a0), 0, std::cos(a0)))); }
        for (float x : { -1.f, 1.f }) b.linie(nullptr, netz, { p + vec3(x * 0.012f, 0.0f, 0), p + vec3(x * 0.022f, -0.05f, 0) }, 0.011f, hex(0xE6D6A8), 1.1f);
    }
    // Kopf
    Bauer c(e, e.kopf[0], 310); c.kantenMal = 1.5f; float k = m.k; Sdf q; schaedel(q, e, { 0.142f, 0.142f, 0.146f }, { 0.130f, 0.108f, 0.112f }, 0.050f, 0.036f, 3); ohren(q, e, 0.145f, -0.02f, 1.0f, 3);
    q.ball(kP(e, 0, -0.165f, 0.035f), vec3(0.075f, 0.030f, 0.055f) * k, 3, 0.04f);         // Doppelkinn
    q.ball(kP(e, 0, -0.040f, 0.150f), vec3(0.034f, 0.028f, 0.030f) * k, 3, 0.02f).cone(kP(e, 0, 0.015f, 0.125f), kP(e, 0, -0.03f, 0.145f), 0.014f * k, 0.018f * k, 3, 0.02f); for (float x : { -1.f, 1.f }) q.ball(kP(e, x * 0.026f, -0.047f, 0.138f), vec3(0.016f) * k, 3, 0.01f);
    Sdf dw; dw.ball(kP(e, 0, 0.060f, -0.035f), vec3(0.150f, 0.135f, 0.140f) * k, 7, 0.02f);      // Dauerwelle: lauter kleine Locken
    static const float ring[4][4] = { { 0.175f, 0.075f, 7, 0.1f }, { 0.125f, 0.128f, 11, 0.4f }, { 0.050f, 0.160f, 13, 0.0f }, { -0.030f, 0.150f, 9, 0.2f } };
    std::vector<vec3> locken;
    for (auto& ri : ring) for (int i = 0; i < int(ri[2]); i++) { float a = (float(i) + ri[3]) / ri[2] * 2 * PI; vec3 o(std::sin(a) * ri[1], ri[0] + c.r.sym(0.008f), std::cos(a) * ri[1] - 0.030f); if (o.z > 0.055f && o.y < 0.085f) continue; locken.push_back(o); dw.ball(kP(e, o.x, o.y, o.z), vec3(0.036f + c.r.f() * 0.008f) * k, 7, 0.008f); }
    c.teil(q, Kopf, 0.0125f, hautStil(0.028f, 0.012f, 0.9f, 6200), hm, {}, &dw);
    c.teil(dw, Kopf, 0.0125f, dicht(stil(5200, 0.032f, 0.013f, 1.05f, 0.5f, [](vec3 p, vec3 n) { return glm::cross(n, vec3(std::sin(p.x * 60), 0.6f, std::cos(p.y * 60))); })), haarTon(e, 6, 0.55f));
    for (vec3 o : locken) { vec3 n = glm::normalize(o - vec3(0, 0.04f, -0.03f)), mi = kP(e, o.x, o.y, o.z) + n * 0.040f * k, tt = glm::normalize(glm::cross(n, vec3(0.1f, 1, 0.2f))), u = glm::cross(n, tt); std::vector<vec3> l; for (int j = 0; j <= 5; j++) { float a = float(j) / 5.f * 4.6f + o.x * 40.f, r = lerp(0.027f, 0.010f, float(j) / 5.f); l.push_back(mi + (tt * std::cos(a) + u * std::sin(a)) * r); } c.linie(nullptr, Kopf, l, 0.009f, glm::mix(hex(0x7A6A9E), hex(0xFFFFFF), c.r.chance(0.35f) ? 0.9f : 0.1f), 1.f, Kind::Line, 0.f, {}, n); }
    // Brille: dicke Raender, dicke Glaeser
    Sdf br; for (float x : { -1.f, 1.f }) { br.torus(kP(e, x * 0.066f, 0.010f, 0.160f), 0.053f * k, 0.0052f * k, 8, 0.004f, { 90, x * 12.f, 0 }); br.cone(kP(e, x * 0.119f, 0.018f, 0.142f), kP(e, x * 0.150f, 0.015f, 0.0f), 0.006f * k, 0.006f * k, 8, 0.004f); } br.cone(kP(e, -0.014f, 0.018f, 0.170f), kP(e, 0.014f, 0.018f, 0.170f), 0.006f * k, 0.006f * k, 8, 0.004f);
    c.kantenMal = 0.f; c.teil(br, Kopf, 0.0070f, stil(0, 0.022f, 0.0075f, 1.1f, 0.1f, [C = m.kopf](vec3 p, vec3) { vec3 a = p - C; float x = std::abs(a.x) - 0.066f; return vec3(-(a.y - 0.01f) * (a.x > 0 ? 1.f : -1.f), x, 0) + vec3(0, 0, 0.02f); }));
    for (float x : { -1.f, 1.f }) { std::vector<vec3> l, glanz; for (int i = 0; i <= 14; i++) { float um = float(i) / 14.f * 2 * PI; mat3 R = dreh(0, x * 12.f, 0); vec3 o = R * vec3(std::cos(um) * 0.053f, std::sin(um) * 0.053f, 0.004f); l.push_back(kP(e, x * 0.066f + o.x, 0.010f + o.y, 0.160f + o.z)); if (i >= 3 && i <= 7) glanz.push_back(kP(e, x * 0.066f + o.x * 0.99f, 0.0115f + o.y * 0.99f, 0.164f + o.z)); }
        c.linie(nullptr, Kopf, l, 0.0125f, hex(0x54306A), 1.25f); c.linie(nullptr, Kopf, glanz, 0.0055f, hex(0xD8B8F0), 1.1f, Kind::Line, 0.006f);
    }      // keine Spiegelung auf dem Glas: sie laege beim Drehen des Kopfes auf der Pupille
    hals(c, 0.056f, 3, hautStil(0.03f, 0.014f, 0.8f, 4200), hm);
    GesichtDef& f = e.f; f.auge = { 0.066f, 0.008f }; f.augeB = 0.039f; f.augeH = 0.034f; f.schraeg = -0.05f; f.lid = 0.10f; f.iris = hex(0x5A86B8); f.irisR = 0.019f; f.pupille = 0.012f; f.braue = { 0.064f, 0.081f }; f.braueB = 0.044f; f.braueD = 0.014f; f.braueF = hex(0x8C789E); f.mund = { 0, -0.100f }; f.mundB = 0.040f; f.lippe = hex(0xC85A60); f.wange = hex(0xE05A58); f.wangeImmer = 0.75f; f.wangePos = { 0.088f, -0.058f }; f.falten = 1.f; f.mundKurve = 0.15f;
    e.feld.bau(q, m.kopf, 0.165f * k);
}

// ================= NILAY =================
void nilay(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.81f; m.schulterH = 1.215f; m.schulterB = 0.140f; m.kopf = { 0, 1.435f, 0.045f }; m.k = 0.99f; m.armO = 0.250f; m.armU = 0.225f; m.armAb = 17; m.beinB = 0.080f; m.hand = 1.0f;
    m.rock = true; m.rockOben = 0.79f; m.rockMitte = 0.66f; m.rockUnten = 0.53f; m.rockR = 0.19f; m.groesse = 1.66f;
    Gang& g = e.g; g.L = 1.06f; g.duty = 0.58f; g.hub = 0.075f; g.wippen = 0.012f; g.hueftRoll = 4; g.dreh = 7; g.armSchwung = 26; g.armBeuge = 42; g.neigung = 5; g.spur = 0.07f; g.ruecken = -2; g.brust = 2; g.halsVor = 7; g.kopfHoch = -5; g.tempo = 1.6f;
    skelett(e); e.mats = { Pigment(0x3F68D2, 0x2A3C9C, 0.35f, 0.12f), Pigment(0x4A4468, 0x35304E, 0.35f), Pigment(0x1E1A30), Pigment(0xDAA478, 0xC68A5E, 0.30f, 0.05f), Pigment(0xF0A83A, 0xDE7A34, 0.32f), Pigment(0x6C3A44, 0x96504A, 0.38f, 0.14f), Pigment(0xE8E0E8, 0xBCB8D0, 0.3f), Pigment(0xE8553E, 0xB83A46, 0.3f), Pigment(0xF4EEE0, 0xC8D0E0, 0.3f), Pigment(0x35304A, 0x5A5478, 0.3f) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 400); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(1550, 0.080f, 0.018f, 1.f, 0.12f, vec3(0.75f, -1.f, 0));      // schnelle Schraffur
    Sdf s; saeule(s, { 0, 0.53f, 0 }, { 0, 0.84f, 0 }, { 0.225f, 0.165f }, { 0.152f, 0.116f }, 0, 0.02f); saeule(s, { 0, 0.84f, 0 }, { 0, 1.08f, 0 }, { 0.150f, 0.116f }, { 0.158f, 0.110f }, 0, 0.05f);
    s.ball({ 0, 1.05f, 0.070f }, { 0.115f, 0.060f, 0.060f }, 0, 0.05f).cone({ -0.115f, 1.168f, -0.005f }, { 0.115f, 1.168f, -0.005f }, 0.062f, 0.062f, 0, 0.05f); saum(s, 0.53f, 2); b.teil(s, 0, 0.022f, z, stoff(4, 0.5f), w);
    b.linie(&s, 0, { { 0.0f, 1.14f, 0.2f }, { 0.004f, 0.95f, 0.2f }, { 0.0f, 0.54f, 0.25f } }, 0.012f, TIEF, 1.f, Kind::Line, 0.f, w);
    b.linie(&s, 0, { { 0.055f, 1.20f, 0.2f }, { 0.050f, 1.11f, 0.2f }, { 0.004f, 1.07f, 0.2f }, { -0.045f, 1.11f, 0.2f }, { -0.055f, 1.20f, 0.2f } }, 0.016f, hex(0x9AB8F4), 1.f, Kind::Line, 0.f, w);
    std::vector<vec3> guertel; for (int i = 0; i <= 10; i++) { float a = float(i) / 10.f * 2 * PI; guertel.push_back({ std::sin(a) * 0.3f, 0.865f, std::cos(a) * 0.3f }); } b.linie(&s, 0, guertel, 0.026f, hex(0x22306E), 1.1f, Kind::Line, 0.004f, w);
    for (int i = 0; i < 4; i++) knopf(b, s, w, { 0.016f, 1.02f - 0.12f * float(i) - (i > 1 ? 0.03f : 0.f), 0.25f }, 0.0095f, hex(0xF0E8D8));
    tasche(b, s, w, { 0.115f, 0.71f, 0.16f }, 0.050f, 0.050f, hex(0x18204E)); tasche(b, s, w, { -0.115f, 0.71f, 0.16f }, 0.050f, 0.050f, hex(0x18204E));
    static const uint32_t kl[3] = { 0xF4D24A, 0xE8604A, 0x68C890 };       // Waescheklammern an der Tasche
    for (int i = 0; i < 3; i++) { float x = 0.082f + 0.030f * float(i); b.linie(&s, 0, { { x, 0.785f, 0.2f }, { x + 0.003f, 0.725f, 0.2f } }, 0.017f, hex(kl[i]), 1.2f, Kind::Line, 0.016f, w); b.linie(&s, 0, { { x, 0.772f, 0.2f }, { x + 0.001f, 0.762f, 0.2f } }, 0.018f, hex(0x5A5A66), 1.1f, Kind::Line, 0.022f, w); }
    HautTon t; t.rot = 0.45f; t.nase = 0.35f; t.kuehl = 0.55f; t.nasenPunkt = { 0, -0.03f, 0.18f }; Maler hm = haut(e, t); ScatterStyle hs = hautStil(0.038f, 0.0115f, 0.2f, 5400); hs.dir = [](vec3, vec3) { return vec3(0.5f, -1, 0.1f); };
    for (int i = 0; i < 2; i++) {       // Aermel hochgekrempelt, Unterarme frei
        int o = i ? OarmR : OarmL; vec3 p0 = e.s.p[o], p1 = e.s.p[o + 1], p2 = e.s.p[o + 2], d = glm::normalize(p1 - p0); Sdf q; q.cone(p0, p1 - d * 0.03f, 0.062f, 0.056f, 0, 0.01f).cone(p1 - d * 0.045f, p1 - d * 0.010f, 0.062f, 0.063f, 4, 0.004f); b.teil(q, o, 0.017f, z, stoff(8, 0.4f));
        Sdf u; u.cone(p1, p2, 0.043f, 0.030f, 3, 0.01f).ball(p1 + (p2 - p1) * 0.3f, vec3(0.044f), 3, 0.03f); b.teil(u, o + 1, 0.014f, hs, hm);
    }
    { int o = UarmR; vec3 d = e.s.p[HandR] - e.s.p[UarmR]; Sdf u; u.torus(e.s.p[UarmR] + d * 0.90f, 0.034f, 0.0065f, 7, 0.003f, { 0, 0, -12 }).torus(e.s.p[UarmR] + d * 0.80f, 0.036f, 0.0055f, 4, 0.003f, { 0, 0, -12 }); b.teil(u, o, 0.007f, stil(7000, 0.022f, 0.010f, 1.1f, 0.1f, vec3(1, 0, 0))); }
    beine(b, 1, 0.082f, 0.058f, 0.044f, stil(1900, 0.075f, 0.016f, 0.95f, 0.15f, vec3(0.5f, -1, 0)), stoff(5, 0.4f));
    for (int v : { 1, -1 }) { b.hand(v, 3, hs, hm); b.schuh(v, 7, 8, stil(3600, 0.040f, 0.014f, 1.05f, 0.2f, vec3(0.4f, -0.5f, 1)), 0.225f, 0.088f, 0.045f, 1); }
    // Kopfhoerer um den Hals
    { Sdf q; q.torus({ 0, 1.232f, 0.012f }, 0.098f, 0.0135f, 9, 0.004f, { 24, 0, 0 }).box({ 0, 1.13f, 0.16f }, { 0.052f, 0.2f, 0.10f }, 0, 9, 0.004f).cut(); for (float x : { -1.f, 1.f }) q.ball({ x * 0.076f, 1.192f, 0.100f }, { 0.041f, 0.046f, 0.026f }, 9, 0.006f, { 24, x * 32.f, 0 }).ball({ x * 0.086f, 1.194f, 0.118f }, { 0.030f, 0.034f, 0.016f }, 7, 0.004f, { 24, x * 32.f, 0 });
      b.teil(q, Hals, 0.0095f, stil(6200, 0.030f, 0.012f, 1.1f, 0.2f, [](vec3, vec3 n) { return glm::cross(vec3(0.2f, 1, 0), n); }));
      b.linie(&s, 0, { { 0.075f, 1.15f, 0.2f }, { 0.095f, 1.02f, 0.2f }, { 0.070f, 0.90f, 0.2f }, { 0.100f, 0.78f, 0.2f } }, 0.0075f, hex(0xE8E0F0), 1.f, Kind::Line, 0.012f, w); }
    // Handtuch ueber der rechten Schulter
    { Sdf q; q.box({ -0.098f, 1.105f, 0.128f }, { 0.050f, 0.125f, 0.013f }, 0.012f, 6, 0.01f, { -9, 0, 3 }).box({ -0.100f, 1.09f, -0.108f }, { 0.050f, 0.135f, 0.013f }, 0.012f, 6, 0.01f, { 8, 0, 3 }).cone({ -0.150f, 1.226f, 0.0f }, { -0.055f, 1.238f, 0.0f }, 0.012f, 0.012f, 6, 0.01f).box({ -0.100f, 1.226f, 0.0f }, { 0.050f, 0.013f, 0.110f }, 0.012f, 6, 0.02f, { 0, 0, 8 });
      b.teil(q, Brust, 0.012f, stil(3600, 0.045f, 0.014f, 1.05f, 0.2f, vec3(0.1f, -1, 0.2f))); for (int i = 0; i < 2; i++) b.linie(&q, Brust, { { -0.150f, 1.02f - 0.022f * float(i), 0.18f }, { -0.046f, 1.018f - 0.022f * float(i), 0.18f } }, 0.010f, hex(0x4A78D8), 1.1f, Kind::Line, 0.008f); }
    // Kopf: kraeftige gebogene Nase, Tuch mit Knoten, Lockenberg
    Bauer c(e, e.kopf[0], 410); c.kantenMal = 1.6f; float k = m.k; Sdf q; schaedel(q, e, { 0.136f, 0.146f, 0.148f }, { 0.106f, 0.106f, 0.112f }, 0.040f, 0.033f, 3); ohren(q, e, 0.136f, -0.018f, 0.9f, 3);
    q.cone(kP(e, 0, 0.030f, 0.130f), kP(e, 0, -0.004f, 0.170f), 0.013f * k, 0.017f * k, 3, 0.018f).cone(kP(e, 0, -0.004f, 0.170f), kP(e, 0, -0.045f, 0.170f), 0.017f * k, 0.017f * k, 3, 0.012f); for (float x : { -1.f, 1.f }) q.ball(kP(e, x * 0.018f, -0.046f, 0.150f), vec3(0.012f) * k, 3, 0.012f);
    q.ball(kP(e, 0, -0.090f, 0.118f), vec3(0.034f, 0.016f, 0.020f) * k, 3, 0.015f);      // volle Lippen
    Sdf tu; tu.ball(kP(e, 0, 0.060f, -0.018f), vec3(0.154f, 0.142f, 0.160f) * k, 4, 0.02f).box(kP(e, 0, -0.045f, 0.045f), { 0.3f, 0.128f * k, 0.3f }, 0, 4, 0.004f, { -24, 0, 0 }).cut().ball(kP(e, 0, 0.215f, -0.055f), vec3(0.115f, 0.075f, 0.12f) * k, 4, 0.01f).cut();
    tu.ball(kP(e, 0.0f, 0.165f, 0.125f), vec3(0.026f, 0.022f, 0.022f) * k, 4, 0.012f).cone(kP(e, 0.012f, 0.170f, 0.125f), kP(e, 0.082f, 0.232f, 0.115f), 0.012f * k, 0.021f * k, 4, 0.01f).cone(kP(e, -0.012f, 0.170f, 0.125f), kP(e, -0.070f, 0.240f, 0.118f), 0.012f * k, 0.019f * k, 4, 0.01f);      // Knoten mit Zipfeln
    Sdf lo; struct Loc { vec3 p; float r; }; static const Loc L[] = { { { 0, 0.205f, -0.03f }, 0.062f }, { { 0.075f, 0.190f, -0.02f }, 0.052f }, { { -0.078f, 0.195f, -0.03f }, 0.054f }, { { 0.040f, 0.238f, -0.055f }, 0.050f }, { { -0.045f, 0.242f, -0.045f }, 0.050f }, { { 0.0f, 0.225f, -0.110f }, 0.056f }, { { 0.085f, 0.180f, -0.100f }, 0.052f }, { { -0.085f, 0.180f, -0.105f }, 0.052f }, { { 0.0f, 0.140f, -0.160f }, 0.055f }, { { 0.075f, 0.110f, -0.145f }, 0.048f }, { { -0.075f, 0.110f, -0.145f }, 0.048f },
        { { 0.0f, 0.030f, -0.145f }, 0.060f }, { { 0.080f, 0.010f, -0.115f }, 0.048f }, { { -0.080f, 0.010f, -0.115f }, 0.048f }, { { 0.0f, -0.05f, -0.115f }, 0.050f }, { { 0.133f, 0.034f, 0.050f }, 0.021f }, { { -0.133f, 0.034f, 0.050f }, 0.021f }, { { 0.142f, -0.010f, 0.034f }, 0.022f }, { { 0.146f, -0.055f, 0.018f }, 0.018f }, { { -0.142f, -0.010f, 0.034f }, 0.022f }, { { -0.146f, -0.058f, 0.016f }, 0.018f } };
    for (const Loc& l : L) lo.ball(kP(e, l.p.x, l.p.y, l.p.z), vec3(l.r) * k, 5, 0.012f);
    c.teil(q, Kopf, 0.0125f, hs, hm, {}, &tu); c.teil(tu, Kopf, 0.0125f, dicht(stil(4600, 0.050f, 0.013f, 1.05f, 0.15f, [C = m.kopf](vec3 p, vec3) { vec3 a = p - C; return vec3(1.f, a.x * -3.f, -a.x * 6.f); })), haarTon(e, 2, 0.35f));
    c.teil(lo, Kopf, 0.015f, dicht(stil(3600, 0.040f, 0.012f, 1.f, 0.6f, [](vec3 p, vec3 n) { return glm::cross(n, vec3(std::sin(p.y * 70), std::cos(p.x * 70), 0.4f)); })), haarTon(e, 12, 0.6f));
    for (const Loc& l : L) for (int v = 0; v < (l.r > 0.03f ? 5 : 1); v++) {      // Kringel
        vec3 n = glm::normalize(vec3(c.r.sym(1), c.r.sym(0.8f), l.p.z > 0.08f ? 1.f : c.r.sym(1)) + l.p * 6.f), tt = glm::normalize(glm::cross(n, vec3(0.1f, 1, 0.2f))), u = glm::cross(n, tt); vec3 mi = kP(e, l.p.x, l.p.y, l.p.z) + n * l.r * 1.02f * k; std::vector<vec3> li; float a0 = c.r.f() * 6;
        for (int j = 0; j <= 5; j++) { float a = float(j) / 5.f * 5.f + a0, r = lerp(l.r * 0.62f, l.r * 0.2f, float(j) / 5.f); li.push_back(mi + (tt * std::cos(a) + u * std::sin(a)) * r); } c.linie(nullptr, Kopf, li, 0.0095f, c.r.chance(0.4f) ? hex(0xB0705A) : hex(0x5E3440), 1.05f, Kind::Line, 0.f, {}, n);
    }
    for (int i = 0; i < 16; i++) { float x = c.r.range(-0.13f, 0.13f), y = c.r.range(0.095f, 0.175f); c.punkt(&tu, Kopf, kP(e, x, y, 0.2f), 0.0065f, hex(0xFFF4D8), 0.002f); }   // Tupfen
    hals(c, 0.042f, 3, hs, hm); for (float x : { -1.f, 1.f }) c.punkt(nullptr, Kopf, kP(e, x * 0.150f, -0.062f, 0.004f), 0.009f, hex(0xF8D868), 0, {}, { x, 0, 0.4f });
    GesichtDef& f = e.f; f.auge = { 0.060f, 0.014f }; f.augeB = 0.039f; f.augeH = 0.031f; f.schraeg = 0.13f; f.iris = hex(0x6A3A22); f.irisR = 0.019f; f.wimpern = 1.f; f.braue = { 0.062f, 0.069f }; f.braueB = 0.044f; f.braueD = 0.015f; f.braueNeig = 0.12f; f.braueF = hex(0x35202A); f.mund = { 0, -0.092f }; f.mundB = 0.043f; f.mundKurve = 0.2f; f.lippe = hex(0xC04A4C); f.wange = hex(0xD0584A); f.lebhaft = 1.6f; f.mienenSpiel = 1.15f;
    e.feld.bau(q, m.kopf, 0.165f * k);
}

// ================= TOMEK =================
void tomek(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.96f; m.schulterH = 1.535f; m.schulterB = 0.258f; m.kopf = { 0, 1.765f, 0.095f }; m.k = 1.12f; m.armO = 0.345f; m.armU = 0.300f; m.armAb = 15; m.beinB = 0.130f; m.knoechel = 0.10f; m.hand = 1.38f; m.rock = false; m.rockOben = 0.90f; m.rockMitte = 0.8f; m.groesse = 2.02f;
    Gang& g = e.g; g.L = 1.52f; g.duty = 0.66f; g.hub = 0.06f; g.wippen = 0.f; g.hueftRoll = 5; g.dreh = 8; g.armSchwung = 18; g.armBeuge = 14; g.neigung = 3; g.spur = 0.13f; g.auswaerts = 14; g.ruecken = 3; g.brust = 8; g.halsVor = 14; g.kopfHoch = -13; g.tempo = 0.6f;
    skelett(e); int kl = anhaengen(e, Kopf, kP(e, 0.150f, 0.040f, 0.0f), Anhang::Wippe, 1.f), kr = anhaengen(e, Kopf, kP(e, -0.150f, 0.040f, 0.0f), Anhang::Wippe, 1.1f), klinken = Brust;
    e.mats = { Pigment(0x7E7A48, 0x565A3C, 0.4f, 0.14f), Pigment(0x47557A, 0x343E5E, 0.4f, 0.14f), Pigment(0x241E22), Pigment(0xECC09E, 0xDCA282, 0.30f, 0.05f), Pigment(0xF5CE2E, 0xDC9A28, 0.32f, 0.08f), Pigment(0x9A5232, 0x6A3628, 0.4f, 0.16f), Pigment(0x8A5E3C, 0x5E3E30, 0.35f), Pigment(0xEBDCBC, 0xC4AE94, 0.35f), Pigment(0x6A4A3A, 0x46302E, 0.35f), Pigment(0x3A2E30), Pigment(0xE0B24A, 0xB07A34, 0.35f), Pigment(0xB8432E, 0x8A2E30, 0.3f) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 500); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(820, 0.115f, 0.032f, 1.f, 0.22f, vec3(-0.15f, -1.f, 0));       // schwere breite Zuege
    Sdf s; float ys[5] = { 0.93f, 1.05f, 1.17f, 1.29f, 1.41f }; float rb[5] = { 0.252f, 0.262f, 0.268f, 0.270f, 0.268f };     // Steppjacke: fuenf Wuelste
    s.cone({ -0.10f, 0.95f, 0 }, { -0.12f, 1.42f, 0 }, 0.150f, 0.150f, 0, 0.02f).cone({ 0.10f, 0.95f, 0 }, { 0.12f, 1.42f, 0 }, 0.150f, 0.150f, 0, 0.05f);
    for (int i = 0; i < 5; i++) s.ball({ 0, ys[i], 0.012f }, { rb[i], 0.082f, rb[i] * 0.76f }, 0, 0.022f);
    s.cone({ -0.19f, 1.462f, -0.01f }, { 0.19f, 1.462f, -0.01f }, 0.105f, 0.105f, 0, 0.05f); saum(s, 0.868f, 2); s.torus({ 0, 1.560f, 0.025f }, 0.120f, 0.042f, 7, 0.02f, { 14, 0, 0 });    // Fellkragen
    b.teil(s, 0, 0.028f, z, stoff(6, 0.35f), w);
    for (int i = 0; i < 4; i++) { std::vector<vec3> l; for (int j = 0; j <= 14; j++) { float a = float(j) / 14.f * 2 * PI; l.push_back({ std::sin(a) * 0.4f, (ys[i] + ys[i + 1]) * 0.5f + 0.004f * std::sin(a * 5), std::cos(a) * 0.4f }); } b.linie(&s, 0, l, 0.013f, TIEF, 0.95f, Kind::Line, 0.f, w); }
    b.linie(&s, 0, { { 0.0f, 1.50f, 0.3f }, { 0.004f, 1.2f, 0.3f }, { 0.f, 0.88f, 0.3f } }, 0.016f, hex(0xC8A858), 1.05f, Kind::Line, 0.f, w);
    std::vector<vec3> fell; for (int i = 0; i < 46; i++) { float a = float(i) * 0.61f; vec3 o(std::sin(a), 0, std::cos(a)); vec3 p = vec3(0, 1.560f + b.r.sym(0.035f) - o.z * 0.03f, 0.025f) + o * (0.150f + b.r.f() * 0.012f); b.linie(nullptr, Brust, { p, p + o * 0.022f + vec3(b.r.sym(0.02f), -0.030f, 0) }, 0.012f, e.mats[7].pick(b.r), 1.05f, Kind::Line, 0.f, {}, glm::normalize(o + vec3(0, 0.4f, 0))); }
    b.linie(&s, 0, { { -0.10f, 1.40f, 0.3f }, { -0.16f, 1.385f, 0.3f } }, 0.028f, hex(0xB8432E), 1.1f, Kind::Line, 0.006f, w);
    arme(b, { 0.098f, 0.090f, 0.082f, 0.90f, 1.08f, 0, 8 }, z, stoff(7, 0.35f));
    for (int i = 0; i < 2; i++) { int o = i ? OarmR : OarmL; for (int t = 0; t < 2; t++) { vec3 p0 = e.s.p[o + t], p1 = e.s.p[o + t + 1]; Sdf q; q.cone(p0, p1, t ? 0.094f : 0.112f, t ? 0.082f : 0.094f, 0); for (float v : { 0.38f, 0.75f }) { std::vector<vec3> l; for (int j = 0; j <= 8; j++) { float a = float(j) / 8.f * 2 * PI; l.push_back(glm::mix(p0, p1, v) + vec3(std::sin(a) * 0.12f, 0, std::cos(a) * 0.12f)); } b.linie(&q, o + t, l, 0.012f, TIEF, 0.85f); } } }
    beine(b, 1, 0.128f, 0.100f, 0.090f, z, stoff(5, 0.45f), 0.06f);
    { Sdf q; q.cone({ -0.09f, 0.90f, 0 }, { 0.09f, 0.90f, 0 }, 0.125f, 0.125f, 1); b.teil(q, Huefte, 0.026f, z, stoff(5, 0.4f)); }
    { Sdf q; q.cone(e.s.p[WadeL], e.s.p[FussL], 0.10f, 0.09f, 1); flicken(b, q, [](vec3) { return int(WadeL); }, e.s.p[WadeL] + vec3(0.0f, -0.03f, 0.15f), 0.115f, 0.12f, 0.08f, Pigment(0x8A7A4A, 0x6A5A3E), hex(0xE8D8A8)); }
    ScatterStyle hg = stil(3000, 0.045f, 0.018f, 1.08f, 0.25f, vec3(0.1f, -1, 0.1f));
    for (int v : { 1, -1 }) { b.hand(v, 4, hg, stoff(4, 0.25f), true); b.schuh(v, 8, 9, stil(2100, 0.055f, 0.022f, 1.f, 0.25f, vec3(0.2f, -0.5f, 1)), 0.315f, 0.138f, 0.09f, 0);
        int o = v > 0 ? HandL : HandR; Sdf st; vec3 d = glm::normalize(e.s.p[o] - e.s.p[o - 1]); st.cone(e.s.p[o] - d * 0.055f, e.s.p[o] + d * 0.005f, 0.066f, 0.052f, 4, 0.01f); b.teil(st, o, 0.013f, hg, stoff(4, 0.25f)); }     // Stulpen
    {   // Tuerklinken schauen aus der Brusttasche
        Sdf q; auto klinke = [&](vec3 o, float gier, float roll, float gr, int mat) { mat3 R = ::dreh(-6, gier, roll); auto an = [&](float x, float y, float zz) { return o + R * vec3(x, y, zz) * gr; };
            q.box(an(0, -0.03f, 0), vec3(0.019f, 0.075f, 0.007f) * gr, 0.005f, mat, 0.004f, { -6, gier, roll }).cone(an(0, 0.020f, 0), an(0, 0.020f, 0.036f), 0.0115f * gr, 0.0115f * gr, mat, 0.006f).cone(an(0, 0.020f, 0.036f), an(0.098f, 0.014f, 0.040f), 0.0125f * gr, 0.0095f * gr, mat, 0.008f).ball(an(0.102f, 0.016f, 0.040f), vec3(0.0145f) * gr, mat, 0.006f); };
        vec3 p = haft(s, { 0.125f, 1.275f, 0.4f }); klinke(p + vec3(-0.020f, 0.045f, 0.012f), 14, 5, 1.20f, 10); klinke(p + vec3(0.030f, 0.012f, 0.026f), 20, -12, 1.05f, 7);
        b.teil(q, klinken, 0.0085f, stil(7600, 0.030f, 0.011f, 1.15f, 0.10f, vec3(0.4f, -1, 0)));
        Sdf ta; ta.box(p + vec3(0.004f, -0.075f, 0.010f), { 0.075f, 0.066f, 0.028f }, 0.016f, 0, 0.01f, { 0, 16, 0 }); b.teil(ta, klinken, 0.015f, z, stoff(6, 0.35f)); b.linie(&ta, klinken, { p + vec3(-0.066f, -0.020f, 0.2f), p + vec3(0.005f, -0.026f, 0.2f), p + vec3(0.076f, -0.020f, 0.2f) }, 0.012f, hex(0xC8A858), 1.05f, Kind::Line, 0.002f);
    }
    // Kopf: Bart, breite Nase, Ohrenklappenmuetze
    Bauer c(e, e.kopf[0], 510); c.kantenMal = 1.3f; float k = m.k; HautTon t; t.rot = 0.7f; t.nase = 0.75f; t.kuehl = 0.55f; t.nasenPunkt = { 0, -0.03f, 0.17f }; Maler hm = haut(e, t);
    Sdf q; schaedel(q, e, { 0.140f, 0.142f, 0.150f }, { 0.122f, 0.108f, 0.114f }, 0.042f, 0.036f, 3);
    q.cone(kP(e, 0, 0.020f, 0.130f), kP(e, 0, -0.025f, 0.164f), 0.018f * k, 0.026f * k, 3, 0.02f).ball(kP(e, 0, -0.032f, 0.166f), vec3(0.032f, 0.024f, 0.022f) * k, 3, 0.015f).ball(kP(e, 0, 0.052f, 0.118f), vec3(0.10f, 0.022f, 0.032f) * k, 3, 0.03f);
    Sdf bart; bart.ball(kP(e, 0, -0.118f, 0.050f), vec3(0.130f, 0.105f, 0.105f) * k, 5, 0.02f).ball(kP(e, 0, -0.205f, 0.075f), vec3(0.085f, 0.080f, 0.065f) * k, 5, 0.06f);
    for (float x : { -1.f, 1.f }) bart.ball(kP(e, x * 0.112f, -0.040f, 0.030f), vec3(0.030f, 0.070f, 0.050f) * k, 5, 0.03f).cone(kP(e, x * 0.010f, -0.060f, 0.158f), kP(e, x * 0.072f, -0.092f, 0.120f), 0.017f * k, 0.010f * k, 5, 0.014f);     // Schnurrbart
    ScatterStyle bs = stil(3600, 0.060f, 0.0135f, 1.05f, 0.40f, [C = m.kopf](vec3 p, vec3) { vec3 a = p - C; return vec3(a.x * 3.5f, -1.f, 0.2f); });
    c.teil(q, Kopf, 0.014f, hautStil(0.046f, 0.0145f, 0.25f, 4300), hm, {}, &bart); c.teil(bart, Kopf, 0.014f, dicht(bs), haarTon(e, 4, 0.55f));
    for (int i = 0; i < 34; i++) { float a = lerp(-1.5f, 1.5f, float(i) / 33.f), l = 0.24f - std::abs(a) * 0.06f; vec3 p = haft(bart, kP(e, std::sin(a) * 0.12f, -l + 0.02f, 0.06f + std::cos(a) * 0.06f)); c.linie(nullptr, Kopf, { p, p + vec3(std::sin(a) * 0.020f + c.r.sym(0.008f), -0.034f - c.r.f() * 0.012f, 0.012f) }, 0.012f, e.mats[5].pick(c.r) * 1.1f, 1.05f, Kind::Line, 0.f, {}, glm::normalize(vec3(std::sin(a), 0, std::cos(a)))); }
    Sdf hu; hu.cone(kP(e, 0, 0.080f, -0.012f), kP(e, 0, 0.170f, -0.018f), 0.168f * k, 0.150f * k, 6, 0.02f).box(kP(e, 0, 0.395f, 0), { 0.4f, 0.165f * k, 0.4f }, 0, 6, 0.045f, { 6, 0, 2 }).cut().box(kP(e, 0, -0.058f, 0), { 0.4f, 0.115f * k, 0.4f }, 0, 6, 0.004f, { -20, 0, 0 }).cut();
    hu.box(kP(e, 0, 0.118f, 0.138f), vec3(0.108f, 0.046f, 0.024f) * k, 0.020f, 7, 0.012f, { -14, 0, 0 });      // hochgeklappter Fellschirm
    c.teil(hu, Kopf, 0.015f, dicht(stil(2600, 0.055f, 0.017f, 1.05f, 0.35f, [](vec3 p, vec3) { return vec3(std::sin(p.y * 30) * 0.5f, -1.f, 0.2f); })), haarTon(e, 5, 0.35f));
    for (int i = 0; i < 40; i++) { vec3 p = haft(hu, kP(e, c.r.range(-0.105f, 0.105f), c.r.range(0.08f, 0.16f), 0.2f)), n = hu.normal(p); c.linie(nullptr, Kopf, { p + n * 0.004f, p + n * 0.018f + vec3(c.r.sym(0.014f), -0.024f, 0) }, 0.0125f, e.mats[7].pick(c.r), 1.05f, Kind::Line, 0.f, {}, n); }
    for (int i = 0; i < 2; i++) { int kn = i ? kr : kl; float x = i ? -1.f : 1.f; Sdf o; o.box(kP(e, x * 0.162f, 0.000f, -0.004f), vec3(0.016f, 0.115f, 0.070f) * k, 0.015f * k, 7, 0.01f, { 0, x * -6.f, x * 9.f }).box(kP(e, x * 0.180f, 0.004f, -0.004f), vec3(0.013f, 0.106f, 0.061f) * k, 0.012f * k, 6, 0.008f, { 0, x * -6.f, x * 9.f });
        c.teil(o, kn, 0.0125f, dicht(stil(3400, 0.045f, 0.015f, 1.05f, 0.4f, vec3(0.1f, -1, 0.2f))), haarTon(e, 5, 0.35f)); c.linie(nullptr, kn, { kP(e, x * 0.196f, -0.10f, 0.0f), kP(e, x * 0.210f, -0.15f, 0.01f), kP(e, x * 0.196f, -0.205f, 0.015f) }, 0.010f, hex(0xE8D8B0), 1.1f, Kind::Line, 0, {}, { x, 0, 0.5f }); }
    { Sdf na; na.ball(kP(e, 0, -0.045f, -0.050f), vec3(0.128f, 0.090f, 0.105f) * k, 5, 0.02f); c.teil(na, Kopf, 0.016f, dicht(stil(2600, 0.055f, 0.015f, 1.f, 0.35f, vec3(0.1f, -1, 0))), haarTon(e, 4, 0.5f)); }     // Nackenhaar
    hals(c, 0.075f, 3, hautStil(0.045f, 0.016f, 0.3f, 3000), hm);
    GesichtDef& f = e.f; f.auge = { 0.056f, 0.012f }; f.augeB = 0.031f; f.augeH = 0.024f; f.schraeg = -0.16f; f.iris = hex(0x4E7AA0); f.irisR = 0.0165f; f.lid = 0.14f; f.braue = { 0.058f, 0.047f }; f.braueB = 0.050f; f.braueD = 0.021f; f.braueNeig = -0.12f; f.braueF = hex(0x5A2A1C); f.mund = { 0, -0.105f }; f.mundB = 0.034f; f.mundF = hex(0x30121A); f.lippe = hex(0xD07A68); f.wangePos = { 0.080f, -0.036f }; f.wangeImmer = 0.45f; f.mienenSpiel = 0.85f; f.lebhaft = 0.6f; f.mundD = 0.012f;
    Sdf beides = q; for (Prim p : bart.prims) beides.prims.push_back(p); e.feld.bau(beides, m.kopf, 0.165f * k);
}
