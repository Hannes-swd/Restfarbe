#include "people/Handgriffe.h"
// Zweiter Teil der Entwuerfe: Wuttke, Kiki, Adomeit, Sandmann, Juri und der Hund Sicherung.

void ich(Entwurf& e); void brzoska(Entwurf& e); void nilay(Entwurf& e); void tomek(Entwurf& e);

// ================= WUTTKE =================
static void wuttke(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.83f; m.schulterH = 1.325f; m.schulterB = 0.222f; m.kopf = { 0, 1.560f, 0.050f }; m.k = 1.02f; m.armO = 0.285f; m.armU = 0.255f; m.armAb = 14; m.beinB = 0.100f; m.hand = 1.22f;
    m.rock = true; m.rockOben = 0.84f; m.rockMitte = 0.68f; m.rockUnten = 0.50f; m.rockR = 0.23f; m.groesse = 1.77f;
    Gang& g = e.g; g.L = 1.26f; g.duty = 0.63f; g.hub = 0.05f; g.hueftRoll = 1.5f; g.dreh = 2; g.armSchwung = 11; g.armBeuge = 10; g.neigung = 0; g.spur = 0.11f; g.auswaerts = 12; g.ruecken = -3; g.brust = -2; g.halsVor = 5; g.kopfHoch = 1; g.kopfNick = 0.4f; g.tempo = 0.7f;
    skelett(e); e.mats = { Pigment(0x524A5E, 0x34303E, 0.45f, 0.18f), Pigment(0x6A6470, 0x4A4658, 0.35f), Pigment(0x1C181E), Pigment(0xE8B898, 0xD49C86, 0.30f, 0.05f), Pigment(0xAEB2B4, 0x8088A0, 0.35f, 0.08f), Pigment(0x7A5C48, 0x4E3A36, 0.4f, 0.14f), Pigment(0xF0E8D8, 0xC8C0C8, 0.25f), Pigment(0x2C2630, 0x4A4452, 0.35f), Pigment(0x181418), Pigment(0x9A6A3C, 0x7A4E30, 0.3f), Pigment(0xC8CCD4, 0x8A90A4, 0.35f), Pigment(0xB8482E, 0x8E3430, 0.3f) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 600); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(1350, 0.135f, 0.0195f, 1.f, 0.02f, vec3(0, -1.f, 0));          // steif und senkrecht, wie liniert
    // Meisterkittel: schaut unten und vorn heraus
    Sdf ki; saeule(ki, { 0, 0.50f, 0 }, { 0, 0.86f, 0 }, { 0.255f, 0.180f }, { 0.215f, 0.155f }, 4, 0.02f); saeule(ki, { 0, 0.86f, 0 }, { 0, 1.22f, 0.0f }, { 0.205f, 0.150f }, { 0.205f, 0.142f }, 4, 0.05f); saum(ki, 0.50f, 2);
    // Lederjacke: kastig, offen, breites Buendchen
    Sdf s; saeule(s, { 0, 0.86f, 0 }, { 0, 1.02f, 0.0f }, { 0.240f, 0.175f }, { 0.255f, 0.180f }, 0, 0.02f); saeule(s, { 0, 1.02f, 0 }, { 0, 1.21f, 0 }, { 0.255f, 0.178f }, { 0.250f, 0.158f }, 0, 0.06f); for (float x : { -1.f, 1.f }) s.cone({ x * 0.03f, 1.325f, -0.012f }, { x * 0.205f, 1.262f, -0.01f }, 0.082f, 0.080f, 0, 0.05f); saum(s, 0.85f, 2);
    s.box({ 0, 1.02f, 0.21f }, { 0.074f, 0.35f, 0.13f }, 0.0f, 2, 0.012f).cut(); s.box({ 0, 1.30f, 0.17f }, { 0.066f, 0.10f, 0.10f }, 0.0f, 2, 0.02f, { 0, 0, 45 }).cut();
    b.teil(ki, 0, 0.022f, stil(1700, 0.110f, 0.016f, 1.f, 0.02f, vec3(0, -1, 0)), stoff(3, 0.3f), w, &s);
    b.teil(s, 0, 0.020f, z, [](vec3 p, vec3 n, vec3 c) { float gl = std::pow(clamp01(noise2(p.x * 16 + 20, p.y * 5 + 4, 5) * 0.8f + 0.35f * n.y + 0.12f), 5.f); return glm::clamp(glm::mix(c * 0.95f, hex(0xA89CC0), clamp01(gl * 1.5f)), vec3(0), vec3(1)); }, w);     // Leder glaenzt in Streifen
    vec3 hell = hex(0x9C92B0);
    for (float x : { -1.f, 1.f }) {
        b.linie(&s, 0, { { x * 0.082f, 1.22f, 0.2f }, { x * 0.084f, 1.05f, 0.2f }, { x * 0.082f, 0.87f, 0.2f } }, 0.013f, hex(0xC8C0D0), 1.05f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { x * 0.060f, 1.395f, 0.1f }, { x * 0.125f, 1.31f, 0.2f }, { x * 0.150f, 1.235f, 0.2f }, { x * 0.088f, 1.175f, 0.2f } }, 0.014f, hell, 1.f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { x * 0.13f, 1.12f, 0.2f }, { x * 0.20f, 1.14f, 0.2f } }, 0.011f, hell, 1.f, Kind::Line, 0.f, w);
        b.linie(&s, 0, { { x * 0.14f, 1.00f, 0.2f }, { x * 0.195f, 0.93f, 0.2f } }, 0.012f, hell, 1.f, Kind::Line, 0.f, w);
    }
    std::vector<vec3> bu; for (int i = 0; i <= 14; i++) { float a = lerp(0.36f, 2 * PI - 0.36f, float(i) / 14.f); bu.push_back({ std::sin(a) * 0.4f, 0.90f, std::cos(a) * 0.4f }); } b.linie(&s, 0, bu, 0.010f, hell, 0.9f, Kind::Line, 0.f, w);
    // Hemd, Krawatte, Stifte in der Kitteltasche
    b.linie(&ki, 0, { { 0, 1.335f, 0.2f }, { 0.002f, 1.20f, 0.2f }, { 0.0f, 1.05f, 0.2f } }, 0.036f, hex(0xB8482E), 1.15f, Kind::Fill, 0.012f, w); b.linie(&ki, 0, { { 0.014f, 1.30f, 0.2f }, { 0.018f, 1.18f, 0.2f }, { 0.010f, 1.06f, 0.2f } }, 0.010f, hex(0x7A2A2A), 1.f, Kind::Line, 0.012f, w);
    for (int i = 0; i < 4; i++) knopf(b, ki, w, { 0.0f, 0.99f - 0.115f * float(i), 0.3f }, 0.0105f, hex(0xF2EEE4));
    b.linie(&ki, 0, { { 0.004f, 1.04f, 0.3f }, { 0.006f, 0.80f, 0.3f }, { 0.004f, 0.52f, 0.3f } }, 0.009f, hex(0x4A5068), 0.9f, Kind::Line, 0.f, w);
    tasche(b, ki, w, { 0.145f, 0.72f, 0.18f }, 0.052f, 0.055f, hex(0x4A5068)); tasche(b, ki, w, { -0.145f, 0.72f, 0.18f }, 0.052f, 0.055f, hex(0x4A5068));
    for (int i = 0; i < 3; i++) { static const uint32_t f[3] = { 0xD8483A, 0x3E6AC8, 0xE8E0C8 }; b.linie(&s, 0, { { 0.128f + 0.017f * float(i), 1.155f, 0.2f }, { 0.127f + 0.017f * float(i), 1.105f, 0.2f } }, 0.011f, hex(f[i]), 1.2f, Kind::Line, 0.012f, w); }
    arme(b, { 0.082f, 0.074f, 0.066f, 0.95f, 1.10f, 0, 0 }, z, [](vec3 p, vec3 n, vec3 c) { float gl = std::pow(clamp01(noise2(p.x * 22, p.y * 7, 8) * 0.8f + 0.3f * n.y + 0.15f), 5.f); return glm::mix(c * 0.95f, hex(0xA89CC0), clamp01(gl * 1.4f)); });
    beine(b, 1, 0.105f, 0.080f, 0.076f, z, stoff(5, 0.4f), 0.0f); for (int i = 0; i < 2; i++) { int o = i ? WadeR : WadeL; Sdf q; q.cone(e.s.p[o], e.s.p[o + 1], 0.08f, 0.076f, 1); b.linie(&q, o, { e.s.p[o] + vec3(0, 0.0f, 0.12f), e.s.p[o + 1] + vec3(0, 0.02f, 0.12f) }, 0.010f, hex(0xA8A0B0), 0.95f); }   // Buegelfalte
    HautTon t; t.rot = 0.6f; t.nase = 0.6f; t.kuehl = 0.6f; t.bart = 0.42f; t.nasenPunkt = { 0, -0.03f, 0.165f }; Maler hm = haut(e, t); ScatterStyle hs = hautStil(0.050f, 0.0115f, 0.05f, 5000);
    for (int v : { 1, -1 }) { b.hand(v, 3, hs, hm); b.schuh(v, 7, 8, stil(3000, 0.05f, 0.014f, 1.f, 0.05f, vec3(0, -0.4f, 1)), 0.265f, 0.100f, 0.02f, 0); }
    {   // Klemmbrett in der linken Hand, an den Unterarm gelehnt
        vec3 p = e.s.p[HandL], d = glm::normalize(e.s.p[HandL] - e.s.p[UarmL]); Sdf q; vec3 c = p - d * 0.015f + vec3(-0.040f, 0, 0.012f); q.box(c, { 0.0065f, 0.150f, 0.108f }, 0.005f, 9, 0.003f).box(c + vec3(-0.007f, -0.012f, 0), { 0.0035f, 0.126f, 0.092f }, 0.003f, 6, 0.002f).box(c + vec3(-0.011f, 0.137f, 0), { 0.010f, 0.012f, 0.040f }, 0.006f, 10, 0.003f);
        b.teil(q, HandL, 0.009f, stil(5200, 0.045f, 0.013f, 1.05f, 0.03f, vec3(0, -1, 0))); for (int i = 0; i < 7; i++) b.linie(&q, HandL, { c + vec3(-0.03f, 0.09f - 0.031f * float(i), -0.074f), c + vec3(-0.03f, 0.09f - 0.031f * float(i), 0.074f - (i % 3 == 2 ? 0.06f : 0.f)) }, 0.0065f, i == 0 ? hex(0xB8482E) : hex(0x3E4470), 1.f, Kind::Line, 0.002f);
    }
    // Kopf: Quadratschaedel, Geheimratsecken, Schnauzer
    Bauer c(e, e.kopf[0], 610); c.kantenMal = 1.5f; float k = m.k; Sdf q; schaedel(q, e, { 0.142f, 0.148f, 0.150f }, { 0.128f, 0.112f, 0.112f }, 0.038f, 0.048f, 3); q.box(kP(e, 0, -0.095f, 0.035f), vec3(0.112f, 0.062f, 0.090f) * k, 0.045f * k, 3, 0.04f); ohren(q, e, 0.146f, -0.010f, 1.12f, 3);
    q.cone(kP(e, 0, 0.022f, 0.130f), kP(e, 0.004f, -0.018f, 0.162f), 0.018f * k, 0.023f * k, 3, 0.018f).ball(kP(e, 0, -0.032f, 0.158f), vec3(0.036f, 0.021f, 0.022f) * k, 3, 0.012f).ball(kP(e, 0, 0.050f, 0.122f), vec3(0.095f, 0.018f, 0.026f) * k, 3, 0.03f);     // breite, einmal gebrochene Nase
    Sdf ha; ha.ball(kP(e, 0, 0.052f, -0.040f), vec3(0.154f, 0.152f, 0.150f) * k, 5, 0.02f).box(kP(e, 0, 0.0f, 0.16f), vec3(0.30f, 0.30f, 0.135f) * k, 0, 5, 0.01f).cut().ball(kP(e, 0, 0.150f, 0.030f), vec3(0.060f, 0.045f, 0.085f) * k, 5, 0.03f);
    for (float x : { -1.f, 1.f }) ha.ball(kP(e, x * 0.138f, -0.010f, 0.022f), vec3(0.014f, 0.046f, 0.016f) * k, 5, 0.012f);       // Koteletten
    Sdf sn; for (float x : { -1.f, 1.f }) sn.cone(kP(e, x * 0.012f, -0.064f, 0.156f), kP(e, x * 0.060f, -0.082f, 0.138f), 0.0185f * k, 0.015f * k, 5, 0.014f).cone(kP(e, x * 0.060f, -0.082f, 0.138f), kP(e, x * 0.078f, -0.108f, 0.118f), 0.015f * k, 0.008f * k, 5, 0.01f);
    for (int i = 0; i < 5; i++) { float x = (float(i) - 2.f) * 0.0085f; c.linie(&q, Kopf, { kP(e, x * 0.8f, 0.040f, 0.16f), kP(e, x, 0.012f, 0.18f), kP(e, x * 1.1f, -0.016f, 0.20f), kP(e, x * 1.2f, -0.044f, 0.21f) }, 0.0135f, hm(kP(e, x, -0.02f, 0.18f), vec3(0, 0.3f, 0.95f), e.mats[3].pick(c.r)), 1.35f, Kind::Fill, -0.002f); }      // Nasenruecken von Hand geschlossen
    c.teil(q, Kopf, 0.0125f, hs, hm, {}, &ha); c.teil(ha, Kopf, 0.0125f, dicht(stil(4200, 0.090f, 0.0115f, 1.05f, 0.04f, [](vec3, vec3) { return vec3(0, 0.25f, -1.f); })), haarTon(e, 8, 0.6f)); c.teil(sn, Kopf, 0.0085f, dicht(stil(8200, 0.036f, 0.0095f, 1.1f, 0.06f, [C = m.kopf](vec3 p, vec3) { return vec3((p.x - C.x) * 7.f, -1, 0); })), haarTon(e, 9, 0.5f));
    for (int i = 0; i < 7; i++) { float x = -0.045f + 0.015f * float(i); c.linie(&ha, Kopf, { kP(e, x, 0.185f, 0.09f), kP(e, x * 1.1f, 0.205f, 0.0f), kP(e, x * 1.1f, 0.160f, -0.12f) }, 0.008f, hex(i % 2 ? 0xB89A80 : 0x3A2A2A), 1.f, Kind::Line); }
    hals(c, 0.066f, 3, hs, hm); { Sdf kr; kr.torus({ 0, 1.360f, 0.014f }, 0.072f, 0.018f, 6, 0.01f, { 20, 0, 0 }); c.teil(kr, Hals, 0.011f, stil(4200, 0.05f, 0.013f, 1.05f, 0.05f, [](vec3, vec3 n) { return glm::cross(vec3(0, 1, 0), n); })); }
    GesichtDef& f = e.f; f.auge = { 0.058f, 0.012f }; f.augeB = 0.032f; f.augeH = 0.022f; f.schraeg = 0.02f; f.lid = 0.30f; f.iris = hex(0x7A8898); f.irisR = 0.0150f; f.pupille = 0.0085f; f.braue = { 0.060f, 0.050f }; f.braueB = 0.044f; f.braueD = 0.016f; f.braueNeig = 0.06f; f.braueF = hex(0x4A342E); f.mund = { 0, -0.114f }; f.mundB = 0.038f; f.ringe = 0.55f; f.lippe = hex(0xB05A50); f.falten = 0.6f; f.mienenSpiel = 0.75f; f.lebhaft = 0.4f; f.wangeImmer = 0.2f;
    e.feld.bau(q, m.kopf, 0.165f * k);
}

// ================= KIKI =================
static void kiki(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.87f; m.schulterH = 1.290f; m.schulterB = 0.138f; m.kopf = { 0, 1.500f, 0.065f }; m.k = 0.97f; m.armO = 0.285f; m.armU = 0.265f; m.armAb = 13; m.beinB = 0.076f; m.hand = 1.10f; m.rock = false; m.rockOben = 0.8f; m.rockMitte = 0.7f; m.groesse = 1.73f;
    Gang& g = e.g; g.L = 1.28f; g.duty = 0.55f; g.hub = 0.12f; g.wippen = 0.035f; g.hueftRoll = 5; g.dreh = 9; g.armSchwung = 24; g.armBeuge = 22; g.neigung = 2; g.spur = 0.06f; g.auswaerts = 4; g.ruecken = -4; g.brust = 12; g.halsVor = 16; g.kopfHoch = -14; g.kopfNick = 4; g.tempo = 1.3f;
    skelett(e); int k0 = anhaengen(e, Brust, { 0.045f, 1.225f, 0.125f }, Anhang::Pendel, 1.2f), k1 = anhaengen(e, Brust, { -0.045f, 1.225f, 0.125f }, Anhang::Pendel, 1.f);
    e.mats = { Pigment(0x2FA87A, 0x1E6E78, 0.38f, 0.16f), Pigment(0x3E3A52, 0x282438, 0.4f, 0.16f), Pigment(0x12161E), Pigment(0xF6DAC6, 0xE6BAB0, 0.30f, 0.05f), Pigment(0xE6E0EC, 0x9CE8B8, 0.35f, 0.10f), Pigment(0xE8E4EC, 0xB4B0D0, 0.3f), Pigment(0xF4F0E8, 0xC0C0D0, 0.3f), Pigment(0xF05A9A, 0xD83A6E, 0.3f), Pigment(0xC8D0DC, 0x7A88A0, 0.3f) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 700); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(1350, 0.105f, 0.0215f, 1.f, 1.25f, [](vec3 p, vec3) { float a = noise2(p.x * 7 + 9, p.y * 6, 3) * 7.f; return vec3(std::cos(a), std::sin(a) - 0.4f, 0); });       // wild durcheinander
    Sdf s; saeule(s, { 0, 0.80f, 0 }, { 0, 1.00f, 0 }, { 0.182f, 0.138f }, { 0.170f, 0.130f }, 0, 0.02f); saeule(s, { 0, 1.00f, 0 }, { 0, 1.16f, 0.005f }, { 0.170f, 0.130f }, { 0.162f, 0.118f }, 0, 0.05f); s.cone({ -0.108f, 1.238f, -0.005f }, { 0.108f, 1.238f, -0.005f }, 0.070f, 0.070f, 0, 0.05f).ball({ 0, 0.90f, 0.100f }, { 0.120f, 0.085f, 0.060f }, 0, 0.03f); saum(s, 0.775f, 2);
    b.teil(s, 0, 0.022f, z, stoff(4, 0.55f), w);
    b.linie(&s, 0, { { -0.118f, 0.965f, 0.25f }, { 0.118f, 0.965f, 0.25f } }, 0.011f, hex(0x0E3A3A), 1.f, Kind::Line, 0, w); for (float x : { -1.f, 1.f }) b.linie(&s, 0, { { x * 0.118f, 0.965f, 0.25f }, { x * 0.150f, 0.89f, 0.25f }, { x * 0.150f, 0.835f, 0.25f } }, 0.012f, hex(0x0E3A3A), 1.f, Kind::Line, 0, w);
    std::vector<vec3> bu; for (int i = 0; i <= 12; i++) { float a = float(i) / 12.f * 2 * PI; bu.push_back({ std::sin(a) * 0.3f, 0.815f, std::cos(a) * 0.3f }); } b.linie(&s, 0, bu, 0.010f, hex(0x0E3A3A), 0.95f, Kind::Line, 0, w);
    // selbst gemaltes Zeichen auf der Brust: ein schiefer Blitz
    b.linie(&s, 0, { { 0.030f, 1.165f, 0.2f }, { -0.028f, 1.095f, 0.2f } }, 0.019f, hex(0xF4F0E0), 1.2f, Kind::Line, 0.004f, w); b.linie(&s, 0, { { -0.028f, 1.095f, 0.2f }, { 0.030f, 1.090f, 0.2f } }, 0.017f, hex(0xF4F0E0), 1.2f, Kind::Line, 0.004f, w); b.linie(&s, 0, { { 0.030f, 1.090f, 0.2f }, { -0.022f, 1.015f, 0.2f } }, 0.019f, hex(0xF4F0E0), 1.2f, Kind::Line, 0.004f, w);
    for (int i = 0; i < 2; i++) { int kn = i ? k1 : k0; vec3 p = e.s.p[kn]; float l = i ? 0.13f : 0.17f; b.linie(nullptr, kn, { p, p + vec3(0.002f, -l * 0.5f, 0.004f), p + vec3(0, -l, 0) }, 0.011f, hex(0xF0F4E8), 1.1f); b.linie(nullptr, kn, { p + vec3(0, -l, 0), p + vec3(0.001f, -l - 0.022f, 0) }, 0.016f, hex(0xA8E8C0), 1.2f); }
    arme(b, { 0.074f, 0.061f, 0.060f, 1.02f, 0.92f, 0, 0 }, z, stoff(6, 0.5f));
    { Sdf q; q.cone({ -0.05f, 0.835f, 0 }, { 0.05f, 0.835f, 0 }, 0.098f, 0.098f, 1); b.teil(q, Huefte, 0.022f, z, stoff(5, 0.4f)); }
    ScatterStyle ho = stil(1900, 0.080f, 0.017f, 0.95f, 0.6f, vec3(0.3f, -1, 0)); beine(b, 1, 0.080f, 0.052f, 0.044f, ho, stoff(5, 0.5f), 0.03f);
    for (int i = 0; i < 2; i++) { int o = i ? WadeR : WadeL; Sdf q; q.cone(e.s.p[o], e.s.p[o + 1], 0.052f, 0.044f, 1).cone(e.s.p[o - 1], e.s.p[o], 0.08f, 0.052f, 1); vec3 p = e.s.p[o]; if (i) { for (int j = 0; j < 4; j++) b.linie(&q, o, { p + vec3(-0.032f, 0.018f - 0.016f * float(j), 0.1f), p + vec3(0.030f, 0.020f - 0.016f * float(j), 0.1f) }, 0.014f, hex(0xF0C6AC), 1.1f, Kind::Fill, 0.010f); for (int j = 0; j < 3; j++) b.linie(&q, o, { p + vec3(-0.040f, 0.016f - 0.020f * float(j), 0.1f), p + vec3(0.040f, 0.008f - 0.018f * float(j), 0.1f) }, 0.006f, hex(0xD8D4E4), 1.f, Kind::Line, 0.008f); } }     // Loch im Knie
    HautTon t; t.rot = 0.5f; t.nase = 0.7f; t.kuehl = 0.6f; t.nasenPunkt = { 0, -0.03f, 0.172f }; Maler hm = haut(e, t); ScatterStyle hs = hautStil(0.040f, 0.0115f, 0.7f, 5400);
    static const uint32_t spr[6] = { 0xF05A9A, 0x4AD0F0, 0xF4E04A, 0xF07A30, 0x58E088, 0xB878F0 };
    for (int v : { 1, -1 }) {
        b.hand(v, 3, hs, hm); b.schuh(v, 6, 5, stil(3400, 0.042f, 0.015f, 1.05f, 0.7f, vec3(0.4f, -0.4f, 1)), 0.285f, 0.108f, 0.065f, 1);
        int f = v > 0 ? FussL : FussR; vec3 A = e.s.p[f]; Sdf q; q.ball({ A.x, 0.018f + 0.108f * 0.36f, A.z + 0.285f * 0.44f }, { 0.061f, 0.054f, 0.086f }, 6, 0.01f).cone({ A.x, 0.053f, A.z - 0.015f }, { A.x, 0.053f, A.z + 0.0855f }, 0.05f, 0.045f, 6, 0.02f);
        for (int i = 0; i < 13; i++) { vec3 p(A.x + b.r.sym(0.055f), 0.05f + b.r.f() * 0.06f, A.z + b.r.range(-0.03f, 0.20f)); b.punkt(&q, f, p, 0.0055f + 0.0065f * b.r.f(), hex(spr[(i + (v > 0 ? 0 : 3)) % 6]), 0.006f); }      // die Kleckse, die sie abstreitet
        b.punkt(nullptr, v > 0 ? FingL : FingR, e.s.p[v > 0 ? FingL : FingR] + vec3(float(v) * 0.012f, -0.03f, 0.01f), 0.007f, hex(spr[v > 0 ? 1 : 4]), 0.f, {}, { float(v), 0, 0 });
    }
    {   // Spruehdose schaut aus der Gesaesstasche
        Sdf q; vec3 p(-0.095f, 0.80f, -0.100f); q.cone(p, p + vec3(-0.012f, 0.135f, -0.01f), 0.031f, 0.031f, 8, 0.004f).cone(p + vec3(-0.012f, 0.145f, -0.01f), p + vec3(-0.014f, 0.180f, -0.01f), 0.021f, 0.017f, 7, 0.006f); b.teil(q, Huefte, 0.010f, stil(5600, 0.040f, 0.012f, 1.1f, 0.1f, vec3(0, -1, 0)));
    }
    // Kopf im Kapuzenschatten, gebleichte Straehne ueber einem Auge
    Bauer c(e, e.kopf[0], 710); c.kantenMal = 1.4f; float k = m.k; Sdf q; schaedel(q, e, { 0.132f, 0.142f, 0.145f }, { 0.100f, 0.104f, 0.110f }, 0.034f, 0.029f, 3);
    q.cone(kP(e, 0, 0.008f, 0.130f), kP(e, 0, -0.026f, 0.166f), 0.011f * k, 0.014f * k, 3, 0.016f).ball(kP(e, 0, -0.030f, 0.170f), vec3(0.0165f, 0.0140f, 0.0145f) * k, 3, 0.01f);        // Stupsnase
    Sdf kz; kz.ball(kP(e, 0, 0.030f, -0.030f), vec3(0.186f, 0.202f, 0.185f) * k, 0, 0.02f).ball(kP(e, 0, 0.150f, -0.130f), vec3(0.085f, 0.075f, 0.095f) * k, 0, 0.07f).cone(kP(e, 0, -0.16f, -0.045f), kP(e, 0, -0.10f, -0.035f), 0.125f * k, 0.150f * k, 0, 0.05f);
    kz.ball(kP(e, 0, 0.002f, 0.150f), vec3(0.136f, 0.166f, 0.170f) * k, 2, 0.018f).cut(); kz.ball(kP(e, 0, 0.02f, 0.0f), vec3(0.150f, 0.165f, 0.155f) * k, 2, 0.01f).cut();
    c.teil(q, Kopf, 0.0125f, hs, [hm, C = m.kopf, k](vec3 p, vec3 n, vec3 col) { vec3 o = hm(p, n, col); float y = (p.y - C.y) / k; return o * (1.f - 0.45f * smooth01(0.05f, 0.13f, y)); }, {}, &kz);
    c.teil(kz, Kopf, 0.015f, dicht(stil(2300, 0.075f, 0.018f, 1.f, 1.1f, [](vec3 p, vec3) { float a = noise2(p.x * 9 + 9, p.y * 8, 5) * 7.f; return vec3(std::cos(a), std::sin(a) - 0.3f, 0.3f); })), haarTon(e, 6, 0.5f));
    { std::vector<vec3> l; for (int i = 0; i <= 16; i++) { float a = lerp(-2.7f, 2.7f, float(i) / 16.f); l.push_back(haft(kz, kP(e, std::sin(a) * 0.142f, std::cos(a) * 0.178f + 0.005f, 0.085f - 0.03f * std::abs(std::sin(a))))); } c.linie(&kz, Kopf, l, 0.014f, hex(0x9CF0C8), 0.95f); }
    Sdf po; po.ball(kP(e, 0.035f, 0.108f, 0.098f), vec3(0.085f, 0.050f, 0.056f) * k, 4, 0.02f).cone(kP(e, 0.085f, 0.085f, 0.118f), kP(e, 0.118f, -0.020f, 0.100f), 0.026f * k, 0.014f * k, 4, 0.02f).cone(kP(e, 0.118f, -0.020f, 0.100f), kP(e, 0.112f, -0.125f, 0.092f), 0.014f * k, 0.007f * k, 4, 0.01f);
    c.teil(po, Kopf, 0.011f, dicht(stil(6200, 0.055f, 0.0115f, 1.1f, 0.35f, [C = m.kopf](vec3 p, vec3) { return vec3(0.8f - (p.y < C.y + 0.05f ? 0.8f : 0.f), -1, 0); })), haarTon(e, 6, 0.4f));
    for (int i = 0; i < 7; i++) { float x = -0.055f + 0.018f * float(i); c.linie(nullptr, Kopf, { kP(e, x * 0.6f, 0.150f, 0.115f), kP(e, x + 0.012f, 0.105f, 0.158f), kP(e, x * 1.25f + 0.026f, 0.052f + 0.006f * float(i % 3), 0.156f) }, 0.0155f, i % 3 == 1 ? hex(0x8AE8AC) : hex(0xEAE4F0), 1.15f, Kind::Line, 0, {}, { 0, 0.2f, 1 }); }
    hals(c, 0.040f, 3, hs, hm); c.punkt(&q, Kopf, kP(e, 0.0165f, -0.032f, 0.17f), 0.0045f, hex(0xF0F0F8), 0.006f);      // Nasenstecker
    GesichtDef& f = e.f; f.auge = { 0.058f, 0.006f }; f.augeB = 0.036f; f.augeH = 0.026f; f.schraeg = 0.18f; f.lid = 0.22f; f.iris = hex(0x3E9A78); f.irisR = 0.0175f; f.lidschatten = hex(0x3A2A4A); f.wimpern = 0.4f; f.braue = { 0.058f, 0.055f }; f.braueB = 0.038f; f.braueD = 0.011f; f.braueNeig = 0.20f; f.braueF = hex(0x5A4650); f.mund = { 0.004f, -0.090f }; f.mundB = 0.036f; f.lippe = hex(0xB85068); f.wangePos = { 0.078f, -0.045f }; f.lebhaft = 1.3f; f.mienenSpiel = 1.1f;
    e.feld.bau(q, m.kopf, 0.160f * k);
}

// ================= ADOMEIT =================
static void adomeit(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.86f; m.schulterH = 1.340f; m.schulterB = 0.172f; m.kopf = { 0, 1.560f, 0.035f }; m.k = 0.98f; m.armO = 0.280f; m.armU = 0.250f; m.armAb = 13; m.beinB = 0.082f; m.hand = 1.06f;
    m.rock = true; m.rockOben = 0.88f; m.rockMitte = 0.60f; m.rockUnten = 0.30f; m.rockR = 0.20f; m.groesse = 1.80f;
    Gang& g = e.g; g.L = 1.34f; g.duty = 0.62f; g.hub = 0.075f; g.hueftRoll = 1; g.dreh = 3; g.armSchwung = 20; g.armBeuge = 5; g.neigung = -1; g.spur = 0.07f; g.auswaerts = 14; g.ruecken = -3; g.brust = -4; g.halsVor = 3; g.kopfHoch = 2; g.kopfNick = 0.6f; g.tempo = 0.8f;
    skelett(e); int kanne = anhaengen(e, Brust, { 0.195f, 0.985f, 0.02f }, Anhang::Pendel, 0.7f), schluessel = anhaengen(e, Huefte, { -0.170f, 0.945f, 0.085f }, Anhang::Pendel, 1.2f);
    e.mats = { Pigment(0x6A5CB4, 0x473E86, 0.38f, 0.10f), Pigment(0x3A3658, 0x2A2844, 0.4f), Pigment(0x1A1626), Pigment(0xEAC2AA, 0xD6A69A, 0.30f, 0.05f), Pigment(0xE8B84A, 0xB8823A, 0.3f), Pigment(0xD8D4DC, 0xA09CB4, 0.35f), Pigment(0x2A2436, 0x453C5A, 0.35f), Pigment(0xC8443A, 0x9A2E3A, 0.3f), Pigment(0xC8D0DC, 0x8890A8, 0.35f), Pigment(0x181420) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 800); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(1550, 0.070f, 0.0185f, 1.f, 0.05f, [](vec3, vec3 n) { return glm::cross(vec3(0, 1, 0), n) + vec3(0, -0.28f, 0); });       // ordentliche Querlagen
    Sdf s; saeule(s, { 0, 0.30f, 0 }, { 0, 0.92f, 0 }, { 0.250f, 0.190f }, { 0.168f, 0.128f }, 0, 0.02f); saeule(s, { 0, 0.93f, 0 }, { 0, 1.20f, 0.005f }, { 0.168f, 0.128f }, { 0.192f, 0.134f }, 0, 0.04f); s.cone({ -0.145f, 1.285f, -0.01f }, { 0.145f, 1.285f, -0.01f }, 0.078f, 0.078f, 0, 0.05f); saum(s, 0.30f, 2); s.torus({ 0, 1.355f, 0.012f }, 0.070f, 0.027f, 0, 0.012f, { 10, 0, 0 });
    b.teil(s, 0, 0.022f, z, stoff(3, 0.42f), w);
    std::vector<vec3> gu; for (int i = 0; i <= 14; i++) { float a = float(i) / 14.f * 2 * PI; gu.push_back({ std::sin(a) * 0.3f, 0.945f, std::cos(a) * 0.3f }); } b.linie(&s, 0, gu, 0.034f, hex(0x2A2030), 1.2f, Kind::Line, 0.004f, w); b.linie(&s, 0, { { -0.024f, 0.945f, 0.3f }, { 0.024f, 0.945f, 0.3f } }, 0.034f, hex(0xE8B84A), 1.2f, Kind::Line, 0.014f, w);
    for (float x : { -1.f, 1.f }) { for (int i = 0; i < 6; i++) knopf(b, s, w, { x * (0.052f + 0.004f * float(std::max(0, 2 - i))), 1.255f - 0.082f * float(i) - (i > 3 ? 0.06f : 0.f), 0.3f }, 0.0115f, hex(0xF0C858)); tasche(b, s, w, { x * 0.128f, 0.80f, 0.16f }, 0.045f, 0.05f, hex(0x241E44)); tasche(b, s, w, { x * 0.112f, 1.12f, 0.16f }, 0.032f, 0.035f, hex(0x241E44));
        b.linie(&s, 0, { { x * 0.080f, 1.375f, 0.02f }, { x * 0.175f, 1.345f, 0.0f } }, 0.030f, hex(0x3A3070), 1.1f, Kind::Line, 0.004f, w); b.linie(&s, 0, { { x * 0.165f, 1.36f, -0.012f }, { x * 0.168f, 1.36f, 0.018f } }, 0.010f, hex(0xF0C858), 1.2f, Kind::Line, 0.012f, w); }
    b.linie(&s, 0, { { 0.090f, 1.31f, 0.2f }, { 0.088f, 1.10f, 0.2f }, { 0.078f, 0.97f, 0.2f }, { 0.095f, 0.70f, 0.25f }, { 0.110f, 0.33f, 0.3f } }, 0.011f, hex(0x241E44), 1.f, Kind::Line, 0.f, w);
    b.linie(&s, 0, { { -0.055f, 1.40f, 0.1f }, { -0.035f, 1.345f, 0.15f }, { 0.0f, 1.33f, 0.15f } }, 0.012f, hex(0x241E44), 1.f, Kind::Line, 0.f, w); b.linie(&s, 0, { { 0, 0.40f, -0.3f }, { 0, 0.62f, -0.3f }, { 0, 0.88f, -0.3f } }, 0.012f, hex(0x241E44), 1.f, Kind::Line, 0, w);
    arme(b, { 0.077f, 0.062f, 0.060f, 0.98f, 1.14f, 0, 1 }, z, stoff(9, 0.4f));
    beine(b, 1, 0.085f, 0.064f, 0.062f, stil(1900, 0.06f, 0.017f, 0.95f, 0.05f, vec3(0, -1, 0)), stoff(5, 0.4f), 0.0f);
    HautTon t; t.rot = 0.55f; t.nase = 0.7f; t.kuehl = 0.7f; t.bart = 0.22f; t.nasenPunkt = { 0, -0.055f, 0.185f }; Maler hm = haut(e, t); ScatterStyle hs = hautStil(0.034f, 0.0115f, 0.12f, 5600); hs.dir = [](vec3, vec3 n) { return glm::cross(vec3(0, 1, 0), n) * 0.7f + vec3(0, -0.8f, 0); };
    for (int v : { 1, -1 }) { b.hand(v, 3, hs, hm); b.schuh(v, 6, 9, stil(3000, 0.04f, 0.014f, 1.f, 0.05f, vec3(0, -0.4f, 1)), 0.260f, 0.094f, 0.05f, 0); }
    {   // Thermoskanne am Riemen, Schluesselbund
        vec3 p = e.s.p[kanne]; Sdf q; q.cone(p + vec3(0.020f, -0.030f, 0), p + vec3(0.020f, -0.185f, 0), 0.044f, 0.044f, 7, 0.004f).box(p + vec3(0.020f, -0.25f, 0), { 0.08f, 0.032f, 0.08f }, 0, 7, 0.004f).cut().cone(p + vec3(0.020f, 0.012f, 0), p + vec3(0.020f, 0.032f, 0), 0.038f, 0.036f, 8, 0.004f).torus(p + vec3(0.020f, -0.010f, 0), 0.043f, 0.007f, 8, 0.003f).torus(p + vec3(0.066f, -0.085f, 0), 0.030f, 0.008f, 8, 0.004f, { 90, 0, 0 });
        b.teil(q, kanne, 0.0105f, stil(5200, 0.045f, 0.013f, 1.12f, 0.05f, vec3(0, -1, 0))); b.linie(&q, kanne, { p + vec3(0.03f, -0.03f, 0.1f), p + vec3(0.03f, -0.17f, 0.1f) }, 0.010f, hex(0xF8D8C8), 1.1f);
        b.linie(&s, 0, { { 0.19f, 1.02f, 0.05f }, { 0.12f, 1.14f, 0.2f }, { 0.0f, 1.24f, 0.2f }, { -0.09f, 1.355f, 0.1f } }, 0.018f, hex(0x7A4A30), 1.1f, Kind::Line, 0.012f, w);
        vec3 u = e.s.p[schluessel]; Sdf r; r.torus(u + vec3(0, -0.022f, 0), 0.024f, 0.004f, 8, 0.003f, { 90, 0, 0 }); for (int i = 0; i < 4; i++) { float x = -0.020f + 0.013f * float(i); r.box(u + vec3(x, -0.075f - 0.004f * float(i & 1), 0.004f * float(i - 1)), { 0.0045f, 0.028f, 0.003f }, 0.002f, i & 1 ? 4 : 8, 0.003f, { 0, 0, -12.f + 9.f * float(i) }).ball(u + vec3(x, -0.046f, 0.004f * float(i - 1)), { 0.008f, 0.010f, 0.004f }, i & 1 ? 4 : 8, 0.003f); }
        b.teil(r, schluessel, 0.006f, stil(10000, 0.022f, 0.009f, 1.15f, 0.1f, vec3(0, -1, 0)));
    }
    // Kopf: lang und schmal, grosse Nase, traurige Augen, Schirmmuetze
    Bauer c(e, e.kopf[0], 810); c.kantenMal = 1.5f; float k = m.k; Sdf q; schaedel(q, e, { 0.128f, 0.145f, 0.145f }, { 0.094f, 0.118f, 0.110f }, 0.030f, 0.036f, 3); ohren(q, e, 0.128f, -0.018f, 1.3f, 3);
    q.cone(kP(e, 0, 0.026f, 0.124f), kP(e, 0, -0.012f, 0.166f), 0.0195f * k, 0.0215f * k, 3, 0.020f).cone(kP(e, 0, -0.012f, 0.166f), kP(e, 0, -0.060f, 0.176f), 0.0215f * k, 0.0235f * k, 3, 0.014f); for (float x : { -1.f, 1.f }) q.ball(kP(e, x * 0.019f, -0.060f, 0.155f), vec3(0.013f) * k, 3, 0.012f).ball(kP(e, x * 0.075f, -0.085f, 0.075f), vec3(0.026f, 0.036f, 0.026f) * k, 3, 0.03f);
    Sdf ha; ha.ball(kP(e, 0, 0.030f, -0.035f), vec3(0.138f, 0.115f, 0.130f) * k, 5, 0.02f).box(kP(e, 0, 0.0f, 0.115f), vec3(0.3f, 0.3f, 0.11f) * k, 0, 5, 0.01f).cut(); for (float x : { -1.f, 1.f }) ha.ball(kP(e, x * 0.122f, -0.022f, 0.028f), vec3(0.014f, 0.050f, 0.020f) * k, 5, 0.012f);
    for (int i = 0; i < 5; i++) { float x = (float(i) - 2.f) * 0.0085f; c.linie(&q, Kopf, { kP(e, x * 0.8f, 0.040f, 0.16f), kP(e, x, 0.012f, 0.18f), kP(e, x * 1.1f, -0.016f, 0.20f), kP(e, x * 1.2f, -0.042f, 0.21f), kP(e, x * 1.2f, -0.066f, 0.205f) }, 0.0135f, hm(kP(e, x, -0.02f, 0.18f), vec3(0, 0.3f, 0.95f), e.mats[3].pick(c.r)), 1.35f, Kind::Fill, -0.002f); }      // Nasenruecken von Hand geschlossen
    c.teil(q, Kopf, 0.0125f, hs, hm, {}, &ha); c.teil(ha, Kopf, 0.0125f, dicht(stil(4200, 0.040f, 0.0115f, 1.05f, 0.15f, vec3(0, -1, -0.4f))), haarTon(e, 4, 0.5f));
    Sdf mu; mu.cone(kP(e, 0, 0.112f, -0.012f), kP(e, 0, 0.150f, -0.012f), 0.139f * k, 0.148f * k, 6, 0.02f).box(kP(e, 0, 0.300f, 0), { 0.3f, 0.125f * k, 0.3f }, 0, 6, 0.01f).cut().box(kP(e, 0, -0.030f, -0.01f), { 0.3f, 0.120f * k, 0.3f }, 0, 6, 0.004f, { -3, 0, 0 }).cut().ball(kP(e, 0, 0.182f, -0.006f), vec3(0.196f, 0.040f, 0.190f) * k, 0, 0.02f, { -13, 0, 0 });
    Sdf sch; sch.ball(kP(e, 0, 0.090f, 0.148f), vec3(0.108f, 0.011f, 0.062f) * k, 9, 0.008f, { 16, 0, 0 }); c.teil(sch, Kopf, 0.0075f, stil(6500, 0.040f, 0.0095f, 1.1f, 0.05f, vec3(1, 0, 0)));       // Schirm
    c.teil(mu, Kopf, 0.0125f, dicht(stil(3900, 0.048f, 0.0135f, 1.05f, 0.06f, [](vec3, vec3 n) { return n.y > 0.8f ? vec3(1, 0, 0) : glm::cross(vec3(0, 1, 0), n); })), haarTon(e, 7, 0.35f));
    mu.prims.insert(mu.prims.end(), sch.prims.begin(), sch.prims.end()); c.linie(&mu, Kopf, { kP(e, -0.10f, 0.112f, 0.12f), kP(e, 0, 0.108f, 0.2f), kP(e, 0.10f, 0.112f, 0.12f) }, 0.011f, hex(0xF0C858), 1.2f, Kind::Line, 0.004f); c.punkt(&mu, Kopf, kP(e, 0, 0.158f, 0.25f), 0.018f, hex(0xF0C858), 0.004f); c.punkt(&mu, Kopf, kP(e, 0, 0.158f, 0.25f), 0.009f, hex(0x8A3AC8), 0.010f);
    c.linie(&mu, Kopf, { kP(e, -0.085f, 0.082f, 0.190f), kP(e, 0.0f, 0.075f, 0.209f), kP(e, 0.085f, 0.082f, 0.190f) }, 0.007f, hex(0x9A90B8), 0.9f, Kind::Line, 0.002f);
    hals(c, 0.050f, 3, hs, hm);
    GesichtDef& f = e.f; f.auge = { 0.054f, -0.002f }; f.augeB = 0.033f; f.augeH = 0.025f; f.schraeg = -0.24f; f.lid = 0.20f; f.iris = hex(0x6A7AA8); f.irisR = 0.0165f; f.braue = { 0.057f, 0.039f }; f.braueB = 0.048f; f.braueD = 0.021f; f.braueNeig = -0.18f; f.braueF = hex(0xE8E4F0); f.mund = { 0, -0.108f }; f.mundB = 0.036f; f.mundKurve = -0.12f; f.ringe = 0.9f; f.falten = 0.9f; f.lippe = hex(0xB06058); f.wangePos = { 0.072f, -0.05f }; f.wangeImmer = 0.35f; f.mienenSpiel = 0.9f; f.lebhaft = 0.6f;
    e.feld.bau(q, m.kopf, 0.165f * k);
}

// ================= SANDMANN =================
static void sandmann(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.96f; m.schulterH = 1.415f; m.schulterB = 0.150f; m.kopf = { 0, 1.672f, 0.045f }; m.k = 0.93f; m.armO = 0.295f; m.armU = 0.262f; m.armAb = 12; m.beinB = 0.072f; m.knoechel = 0.095f; m.hand = 1.0f;
    m.rock = true; m.rockOben = 0.94f; m.rockMitte = 0.68f; m.rockUnten = 0.38f; m.rockR = 0.18f; m.groesse = 1.84f;
    Gang& g = e.g; g.L = 1.36f; g.duty = 0.60f; g.hub = 0.05f; g.hueftRoll = 4.5f; g.dreh = 6; g.armSchwung = 15; g.armBeuge = 12; g.neigung = 0; g.spur = 0.025f; g.auswaerts = 5; g.ruecken = -3; g.brust = -3; g.halsVor = 4; g.kopfHoch = -3; g.kopfNick = 0.5f; g.tempo = 0.7f;
    skelett(e); int rl = anhaengen(e, Kopf, kP(e, 0.140f, -0.052f, -0.004f), Anhang::Pendel, 1.5f), rr = anhaengen(e, Kopf, kP(e, -0.140f, -0.052f, -0.004f), Anhang::Pendel, 1.5f);
    e.mats = { Pigment(0xF0E4CE, 0xCFC0BE, 0.35f, 0.06f), Pigment(0x3A4A5E, 0x2A3246, 0.35f, 0.08f), Pigment(0x54484E), Pigment(0xF4D8C6, 0xE2C0B8, 0.30f, 0.04f), Pigment(0xD0D4DC, 0x969CB0, 0.40f, 0.08f), Pigment(0x2FB0B4, 0x207A90, 0.3f), Pigment(0xF4C850, 0xC8923A, 0.3f), Pigment(0x8E2A3E, 0x6A2036, 0.3f), Pigment(0x241C22), Pigment(0xF8F4EA) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 900); Wahl w = rumpfWahl(e);
    ScatterStyle z = stil(1900, 0.170f, 0.0125f, 1.02f, 0.012f, [](vec3 p, vec3) { return vec3(p.x * 0.5f, -1.f, p.z * 0.5f); });        // fein, glatt, lang
    Maler tuch = stoff(7, 0.38f, 7.f);
    Sdf ro; saeule(ro, { 0, 0.92f, 0 }, { 0, 1.30f, 0 }, { 0.128f, 0.096f }, { 0.148f, 0.100f }, 1, 0.03f); ro.cone({ 0, 1.36f, 0.0f }, { 0, 1.505f, 0.014f }, 0.058f, 0.046f, 1, 0.05f);
    Sdf s; saeule(s, { 0, 0.38f, 0 }, { 0, 0.98f, 0 }, { 0.215f, 0.170f }, { 0.146f, 0.112f }, 0, 0.02f); saeule(s, { 0, 0.98f, 0 }, { 0, 1.28f, 0 }, { 0.144f, 0.112f }, { 0.168f, 0.114f }, 0, 0.05f); s.cone({ -0.128f, 1.372f, -0.008f }, { 0.128f, 1.372f, -0.008f }, 0.064f, 0.064f, 0, 0.05f); saum(s, 0.38f, 2);
    s.box({ 0, 1.30f, 0.15f }, { 0.055f, 0.20f, 0.11f }, 0.f, 2, 0.02f, { 0, 0, 0 }).cut(); s.box({ 0, 1.10f, 0.15f }, { 0.040f, 0.040f, 0.10f }, 0.f, 2, 0.02f, { 0, 0, 45 }).cut();
    for (float x : { -1.f, 1.f }) s.cone({ x * 0.056f, 1.450f, 0.045f }, { x * 0.088f, 1.270f, 0.108f }, 0.013f, 0.021f, 0, 0.012f).cone({ x * 0.088f, 1.270f, 0.108f }, { x * 0.022f, 1.085f, 0.122f }, 0.021f, 0.009f, 0, 0.012f);     // grosse Revers
    s.torus({ 0, 1.452f, -0.004f }, 0.074f, 0.019f, 0, 0.012f, { 16, 0, 0 });
    b.teil(ro, 0, 0.018f, stil(2300, 0.080f, 0.013f, 1.f, 0.02f, vec3(0, -1, 0)), {}, w, &s); b.teil(s, 0, 0.019f, z, tuch, w);
    vec3 naht = hex(0x8A7478); b.linie(&s, 0, { { 0.022f, 1.07f, 0.2f }, { 0.020f, 0.80f, 0.25f }, { 0.030f, 0.40f, 0.3f } }, 0.0085f, naht, 1.05f, Kind::Line, 0, w);
    for (float x : { -1.f, 1.f }) { b.linie(&s, 0, { { x * 0.058f, 1.45f, 0.1f }, { x * 0.108f, 1.275f, 0.2f }, { x * 0.024f, 1.075f, 0.2f } }, 0.0085f, naht, 1.f, Kind::Line, 0, w); b.linie(&s, 0, { { x * 0.105f, 0.90f, 0.2f }, { x * 0.125f, 0.79f, 0.2f } }, 0.0085f, naht, 1.f, Kind::Line, 0, w); }
    for (int i = 0; i < 3; i++) knopf(b, s, w, { -0.022f, 1.02f - 0.085f * float(i), 0.2f }, 0.0105f, hex(0x5A4850));
    std::vector<vec3> gu; for (int i = 0; i <= 12; i++) { float a = float(i) / 12.f * 2 * PI; gu.push_back({ std::sin(a) * 0.3f, 1.045f - 0.01f * std::cos(a), std::cos(a) * 0.3f }); } b.linie(&s, 0, gu, 0.0095f, naht, 0.9f, Kind::Line, 0, w); b.linie(&s, 0, { { 0, 0.42f, -0.3f }, { 0, 0.72f, -0.3f }, { 0, 1.0f, -0.3f } }, 0.009f, naht, 0.95f, Kind::Line, 0, w);
    arme(b, { 0.063f, 0.052f, 0.051f, 0.98f, 1.08f, 0, 0 }, z, tuch);
    beine(b, 1, 0.074f, 0.052f, 0.046f, stil(2400, 0.110f, 0.012f, 1.f, 0.02f, vec3(0, -1, 0)), stoff(5, 0.35f), -0.01f);
    HautTon t; t.rot = 0.35f; t.nase = 0.18f; t.kuehl = 0.5f; t.nasenPunkt = { 0, -0.04f, 0.17f }; Maler hm = haut(e, t); ScatterStyle hs = hautStil(0.055f, 0.0088f, 0.04f, 6200);
    for (int v : { 1, -1 }) { b.hand(v, 3, hs, hm); b.schuh(v, 7, 8, stil(4200, 0.060f, 0.0095f, 1.05f, 0.03f, vec3(0, -0.3f, 1)), 0.235f, 0.076f, 0.f, 3); int f = v > 0 ? FingL : FingR; vec3 d = glm::normalize(e.s.p[f] - e.s.p[f - 1]); static const float ln[4] = { 0.058f, 0.069f, 0.065f, 0.048f }; for (int i = 0; i < 4; i++) { vec3 p = e.s.p[f] + d * ln[i] + vec3(float(v) * 0.002f, 0, 0.030f - 0.0205f * float(i)); b.linie(nullptr, f, { p - d * 0.006f, p + d * 0.006f }, 0.012f, hex(0xB02840), 1.2f, Kind::Line, 0.008f, {}, { float(v), 0, 0.2f }); } }
    {   // schmale Mappe mit den Kaufvertraegen unterm linken Arm
        vec3 p = e.s.p[HandL], d = glm::normalize(e.s.p[HandL] - e.s.p[UarmL]); vec3 c = p - d * 0.03f + vec3(-0.036f, 0, 0.0f); Sdf q; q.box(c, { 0.010f, 0.115f, 0.165f }, 0.006f, 5, 0.003f).box(c + vec3(0, 0.006f, 0.004f), { 0.0055f, 0.117f, 0.160f }, 0.004f, 9, 0.002f); b.teil(q, HandL, 0.010f, stil(4600, 0.090f, 0.011f, 1.08f, 0.02f, vec3(0, -0.2f, 1))); b.linie(&q, HandL, { c + vec3(0.03f, -0.105f, 0.10f), c + vec3(0.03f, 0.105f, 0.10f) }, 0.009f, hex(0xF4C850), 1.1f, Kind::Line, 0.004f);
    }
    // Kopf: kantig elegant, silbernes Kurzhaar mit Schwung, grosse Ringe
    Bauer c(e, e.kopf[0], 910); c.kantenMal = 1.7f; float k = m.k; Sdf q; schaedel(q, e, { 0.124f, 0.146f, 0.146f }, { 0.080f, 0.116f, 0.104f }, 0.033f, 0.026f, 3); ohren(q, e, 0.126f, -0.020f, 0.9f, 3);
    q.cone(kP(e, 0, 0.022f, 0.128f), kP(e, 0, -0.038f, 0.172f), 0.0105f * k, 0.0125f * k, 3, 0.014f); for (float x : { -1.f, 1.f }) q.ball(kP(e, x * 0.0125f, -0.043f, 0.154f), vec3(0.009f) * k, 3, 0.01f); q.ball(kP(e, 0, -0.092f, 0.114f), vec3(0.030f, 0.012f, 0.016f) * k, 3, 0.012f);
    Sdf ha; ha.ball(kP(e, 0, 0.055f, -0.028f), vec3(0.150f, 0.150f, 0.158f) * k, 4, 0.02f).ball(kP(e, 0.035f, 0.160f, 0.045f), vec3(0.115f, 0.050f, 0.098f) * k, 4, 0.05f, { 0, 0, -10 }).ball(kP(e, 0, -0.040f, -0.090f), vec3(0.092f, 0.075f, 0.062f) * k, 4, 0.04f).box(kP(e, 0, -0.095f, 0.11f), vec3(0.3f, 0.190f, 0.105f) * k, 0, 4, 0.02f, { -10, 0, 7 }).cut();
    ha.cone(kP(e, -0.040f, 0.155f, 0.120f), kP(e, 0.090f, 0.120f, 0.122f), 0.030f * k, 0.024f * k, 4, 0.03f).cone(kP(e, 0.090f, 0.120f, 0.122f), kP(e, 0.140f, 0.045f, 0.070f), 0.024f * k, 0.010f * k, 4, 0.02f).cone(kP(e, -0.115f, 0.090f, 0.070f), kP(e, -0.135f, 0.010f, 0.045f), 0.018f * k, 0.008f * k, 4, 0.02f);
    c.teil(q, Kopf, 0.0120f, hs, hm, {}, &ha); c.teil(ha, Kopf, 0.0120f, dicht(stil(5200, 0.095f, 0.0090f, 1.08f, 0.03f, [C = m.kopf](vec3 p, vec3) { vec3 a = p - C; return a.y > 0.06f ? vec3(1.f, -a.x * 5.f - 0.1f, a.z > 0 ? 0.0f : -1.0f) : vec3(0.1f, -1.f, -0.5f); })), haarTon(e, 9, 0.6f));
    for (int i = 0; i < 9; i++) { float v = float(i) / 8.f; c.linie(&ha, Kopf, { kP(e, -0.085f + 0.02f * v, 0.165f - 0.03f * v, 0.13f - 0.10f * v), kP(e, 0.02f, 0.200f - 0.02f * v, 0.12f - 0.11f * v), kP(e, 0.115f, 0.125f, 0.10f - 0.12f * v) }, 0.0065f, i % 2 ? hex(0xFFFFFF) : hex(0x5E6480), 1.05f, Kind::Line, 0.002f); }
    for (int i = 0; i < 2; i++) { int kn = i ? rr : rl; float x = i ? -1.f : 1.f; Sdf r; r.torus(e.s.p[kn] + vec3(x * 0.006f, -0.046f, 0), 0.040f, 0.0062f, 6, 0.003f, { 90, x * 20.f, 0 }); c.kantenMal = 0; c.teil(r, kn, 0.0065f, stil(0, 0.028f, 0.0095f, 1.2f, 0.05f, vec3(0, -1, 0)));
        for (int d = 0; d < 2; d++) { std::vector<vec3> l; for (int j = 0; j <= 12; j++) { float w2 = float(j) / 12.f * (d ? 2.2f : 2 * PI) + (d ? 1.8f : 0.f); l.push_back(e.s.p[kn] + vec3(x * 0.006f, -0.046f, 0) + dreh(0, x * 20.f, 0) * vec3(std::cos(w2) * 0.040f, std::sin(w2) * 0.040f, 0)); } c.linie(nullptr, kn, l, d ? 0.0050f : 0.0125f, d ? hex(0xFFF6D0) : hex(0xE8AE3A), 1.25f, Kind::Line, d ? 0.008f : 0.002f); } }
    c.kantenMal = 1.7f;
    hals(c, 0.033f, 3, hs, hm);
    GesichtDef& f = e.f; f.auge = { 0.052f, 0.010f }; f.augeB = 0.034f; f.augeH = 0.0235f; f.schraeg = 0.14f; f.lid = 0.22f; f.iris = hex(0x4AA0A8); f.irisR = 0.0160f; f.wimpern = 0.8f; f.lidschatten = hex(0x8A6A88); f.braue = { 0.058f, 0.060f }; f.braueB = 0.042f; f.braueD = 0.0085f; f.braueNeig = 0.24f; f.braueF = hex(0x6A6470); f.mund = { 0, -0.094f }; f.mundB = 0.034f; f.mundD = 0.013f; f.lippe = hex(0xC02E42); f.wange = hex(0xC8707A); f.wangeImmer = 0.2f; f.falten = 0.4f; f.mienenSpiel = 0.8f; f.lebhaft = 0.6f;
    e.feld.bau(q, m.kopf, 0.165f * k);
}

// ================= JURI =================
static void juri(Entwurf& e) {
    Masse& m = e.m; m.huefte = 0.49f; m.schulterH = 0.790f; m.schulterB = 0.112f; m.kopf = { 0, 0.985f, 0.035f }; m.k = 0.96f; m.armO = 0.165f; m.armU = 0.150f; m.armAb = 24; m.beinB = 0.062f; m.knoechel = 0.065f; m.hand = 0.84f;
    m.rock = true; m.rockOben = 0.50f; m.rockMitte = 0.42f; m.rockUnten = 0.35f; m.rockR = 0.15f; m.groesse = 1.28f;
    Gang& g = e.g; g.L = 0.86f; g.duty = 0.44f; g.hub = 0.10f; g.wippen = 0.045f; g.hueftRoll = 3; g.dreh = 9; g.armSchwung = 30; g.armBeuge = 40; g.neigung = 5; g.spur = 0.06f; g.auswaerts = 6; g.ruecken = -3; g.brust = 4; g.halsVor = 6; g.kopfHoch = -9; g.kopfNick = 3; g.tempo = 1.5f; g.rennL = 1.35f;
    skelett(e); int bommel = anhaengen(e, Kopf, kP(e, 0, 0.225f, -0.035f), Anhang::Wippe, 2.2f), anh = anhaengen(e, Brust, { 0.165f, 0.60f, -0.215f }, Anhang::Pendel, 1.5f);
    e.mats = { Pigment(0xF58A2E, 0xDC5E2C, 0.33f, 0.10f), Pigment(0x4E5E94, 0x3A4272, 0.35f), Pigment(0x2A1E1E), Pigment(0xF8D2B4, 0xF0B49C, 0.30f, 0.05f), Pigment(0x3E78D0, 0x2C4EA0, 0.35f, 0.10f), Pigment(0xF4ECDC, 0xD0C8D8, 0.25f), Pigment(0xE84A4A, 0xB8343E, 0.3f), Pigment(0x8E6236, 0x6A4430, 0.35f, 0.14f), Pigment(0x3FA060, 0x2C7450, 0.3f), Pigment(0x24402E), Pigment(0xF8E45A, 0xF0C040, 0.2f), Pigment(0xB04ACE, 0x7A34A0, 0.3f) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 1000); Wahl w = rumpfWahl(e);
    auto kringel = [](vec3 p, vec3 n) { float a = p.x * 45.f + p.y * 38.f; return glm::cross(n, vec3(std::cos(a), std::sin(a) + 0.3f, std::sin(a * 0.7f))) + vec3(0, -0.5f, 0); };       // Kinderkritzel, dicke Kreide
    ScatterStyle z = stil(2300, 0.062f, 0.024f, 1.06f, 0.5f, kringel);
    Sdf s; saeule(s, { 0, 0.36f, 0 }, { 0, 0.55f, 0 }, { 0.198f, 0.158f }, { 0.140f, 0.112f }, 0, 0.02f); saeule(s, { 0, 0.55f, 0 }, { 0, 0.70f, 0 }, { 0.138f, 0.112f }, { 0.128f, 0.095f }, 0, 0.05f); s.cone({ -0.085f, 0.748f, 0 }, { 0.085f, 0.748f, 0 }, 0.060f, 0.060f, 0, 0.05f); saum(s, 0.355f, 2); s.torus({ 0, 0.805f, 0.012f }, 0.072f, 0.030f, 0, 0.012f, { 14, 0, 0 });
    b.teil(s, 0, 0.019f, z, stoff(4, 0.35f), w);
    b.linie(&s, 0, { { 0, 0.79f, 0.2f }, { 0.003f, 0.6f, 0.2f }, { 0, 0.37f, 0.25f } }, 0.012f, hex(0x7A2A1A), 1.05f, Kind::Line, 0, w); for (int i = 0; i < 4; i++) knopf(b, s, w, { 0.014f, 0.735f - 0.095f * float(i), 0.25f }, 0.0115f, hex(0xF8E45A));
    std::vector<vec3> rf; for (int i = 0; i <= 14; i++) { float a = float(i) / 14.f * 2 * PI; rf.push_back({ std::sin(a) * 0.3f, 0.425f, std::cos(a) * 0.3f }); } b.linie(&s, 0, rf, 0.024f, hex(0xF0F0E0), 1.2f, Kind::Line, 0.004f, w);        // Leuchtstreifen
    tasche(b, s, w, { 0.095f, 0.51f, 0.12f }, 0.035f, 0.03f, hex(0x7A2A1A)); tasche(b, s, w, { -0.095f, 0.51f, 0.12f }, 0.035f, 0.03f, hex(0x7A2A1A));
    {   // der Schulranzen: groesser als Juri
        Sdf q; q.box({ 0, 0.640f, -0.205f }, { 0.168f, 0.195f, 0.088f }, 0.030f, 4, 0.01f).box({ 0, 0.735f, -0.225f }, { 0.174f, 0.110f, 0.092f }, 0.028f, 8, 0.006f).box({ 0, 0.545f, -0.300f }, { 0.115f, 0.070f, 0.026f }, 0.020f, 4, 0.01f); q.cone({ -0.045f, 0.850f, -0.200f }, { 0.045f, 0.850f, -0.200f }, 0.012f, 0.012f, 6, 0.004f);
        b.teil(q, Brust, 0.016f, stil(2100, 0.060f, 0.022f, 1.05f, 0.35f, vec3(0.5f, -1, 0.2f)), [](vec3 p, vec3 n, vec3 c) { return c * (0.85f + 0.25f * n.y + 0.12f * noise2(p.x * 20, p.y * 20)); });
        for (float x : { -1.f, 1.f }) { b.linie(&q, Brust, { { x * 0.075f, 0.655f, -0.4f }, { x * 0.075f, 0.600f, -0.4f } }, 0.024f, hex(0xF8E45A), 1.2f, Kind::Line, 0.008f); b.linie(&q, Brust, { { x * 0.30f, 0.52f, -0.20f }, { x * 0.30f, 0.62f, -0.20f } }, 0.026f, hex(0xF8E45A), 1.2f, Kind::Line, 0.006f); b.linie(&q, Brust, { { x * 0.30f, 0.75f, -0.29f }, { x * 0.30f, 0.76f, -0.16f } }, 0.018f, hex(0xF4ECDC), 1.1f, Kind::Line, 0.006f);
            b.linie(&s, 0, { { x * 0.080f, 0.80f, -0.05f }, { x * 0.088f, 0.775f, 0.10f }, { x * 0.092f, 0.68f, 0.2f }, { x * 0.125f, 0.58f, 0.1f }, { x * 0.150f, 0.555f, -0.02f } }, 0.027f, hex(0x2C5AB0), 1.2f, Kind::Line, 0.010f, w); }
        b.linie(&q, Brust, { { -0.035f, 0.745f, -0.4f }, { 0.0f, 0.785f, -0.4f }, { 0.035f, 0.745f, -0.4f }, { 0, 0.715f, -0.4f }, { -0.035f, 0.745f, -0.4f } }, 0.012f, hex(0xF8E45A), 1.1f, Kind::Line, 0.008f);       // Stern-Aufkleber
        vec3 p = e.s.p[anh]; Sdf a; a.ball(p + vec3(0.004f, -0.060f, 0), { 0.024f, 0.027f, 0.022f }, 11, 0.004f).ball(p + vec3(0.004f, -0.028f, 0), vec3(0.017f), 11, 0.008f).ball(p + vec3(0.016f, -0.012f, 0), vec3(0.0075f), 11, 0.004f).ball(p + vec3(-0.009f, -0.012f, 0), vec3(0.0075f), 11, 0.004f); b.teil(a, anh, 0.0075f, stil(9000, 0.020f, 0.010f, 1.1f, 0.6f, vec3(0, -1, 0)));
    }
    arme(b, { 0.062f, 0.053f, 0.051f, 0.98f, 1.10f, 0, 0 }, z, stoff(6, 0.35f));
    { Sdf q; q.cone({ -0.04f, 0.46f, 0 }, { 0.04f, 0.46f, 0 }, 0.075f, 0.075f, 1); b.teil(q, Huefte, 0.02f, z); }
    beine(b, 1, 0.070f, 0.056f, 0.054f, z, stoff(5, 0.4f), 0.06f);
    HautTon t; t.rot = 0.95f; t.nase = 1.f; t.kuehl = 0.3f; t.nasenPunkt = { 0, -0.036f, 0.165f }; Maler hm = haut(e, t); ScatterStyle hs = hautStil(0.034f, 0.0125f, 0.6f, 5400);
    for (int v : { 1, -1 }) { b.hand(v, 3, hs, hm); b.schuh(v, 6, 5, stil(3400, 0.040f, 0.019f, 1.08f, 0.4f, vec3(0.2f, -1, 0.3f)), 0.205f, 0.096f, 0.105f, 4); }
    // Kopf: rund, Pausbacken, Pudelmuetze mit Bommel
    Bauer c(e, e.kopf[0], 1010); c.kantenMal = 1.4f; float k = m.k; Sdf q; schaedel(q, e, { 0.146f, 0.142f, 0.146f }, { 0.130f, 0.102f, 0.114f }, 0.050f, 0.030f, 3); q.ball(kP(e, 0, -0.030f, 0.148f), vec3(0.0225f, 0.0190f, 0.0210f) * k, 3, 0.012f);
    for (float x : { -1.f, 1.f }) q.ball(kP(e, x * 0.148f, -0.030f, -0.005f), vec3(0.020f, 0.030f, 0.024f) * k, 3, 0.01f);
    Sdf ha; for (float x : { -1.f, 1.f }) ha.ball(kP(e, x * 0.132f, 0.020f, 0.030f), vec3(0.022f, 0.050f, 0.045f) * k, 7, 0.02f); ha.ball(kP(e, 0, -0.030f, -0.095f), vec3(0.120f, 0.070f, 0.060f) * k, 7, 0.03f).ball(kP(e, 0.020f, 0.080f, 0.116f), vec3(0.080f, 0.028f, 0.032f) * k, 7, 0.02f);
    Sdf mu; mu.ball(kP(e, 0, 0.092f, -0.020f), vec3(0.166f, 0.138f, 0.168f) * k, 4, 0.02f).box(kP(e, 0, -0.045f, 0), { 0.3f, 0.130f * k, 0.3f }, 0, 4, 0.004f, { -8, 0, 0 }).cut().torus(kP(e, 0, 0.088f, -0.014f), 0.148f * k, 0.027f * k, 6, 0.006f, { -8, 0, 0 });
    c.teil(q, Kopf, 0.0125f, hs, hm, {}, &mu); c.teil(ha, Kopf, 0.012f, dicht(stil(4600, 0.045f, 0.0135f, 1.05f, 0.6f, vec3(0.3f, -1, 0))), haarTon(e, 7, 0.5f), {}, &mu);
    c.teil(mu, Kopf, 0.0135f, dicht(stil(3900, 0.038f, 0.017f, 1.08f, 0.3f, vec3(0, -1, 0.1f))), [C = m.kopf, k](vec3 p, vec3 n, vec3 col) { float y = (p.y - C.y) / k + 0.12f * (p.z - C.z); if (y > 0.115f && std::fmod(y * 26.f, 2.f) < 0.85f) col = hex(0xF4ECDC); return col * (0.90f + 0.16f * n.y); });
    for (int i = 0; i < 24; i++) { float a = float(i) / 24.f * 2 * PI; vec3 o(std::sin(a), 0, std::cos(a)); float yy = 0.088f + o.z * 0.021f; c.linie(&mu, Kopf, { kP(e, o.x * 0.177f, yy + 0.018f, o.z * 0.177f - 0.014f), kP(e, o.x * 0.177f, yy - 0.020f, o.z * 0.177f - 0.014f) }, 0.008f, hex(0x7A2030), 0.95f); }
    { vec3 p = e.s.p[bommel] + vec3(0, 0.038f, 0); Sdf o; o.ball(p, vec3(0.046f), 5, 0.01f); c.teil(o, bommel, 0.013f, dicht(stil(4200, 0.028f, 0.012f, 1.05f, 1.2f, vec3(0, -1, 0)))); for (int i = 0; i < 70; i++) { vec3 n = glm::normalize(c.r.v3(1.f) + vec3(0.001f)); c.linie(nullptr, bommel, { p + n * 0.030f, p + n * (0.058f + c.r.f() * 0.014f) + vec3(0, -0.008f, 0) }, 0.0105f, i % 3 ? hex(0xF6F0E4) : hex(0xE86A5A), 1.05f, Kind::Line, 0, {}, n); } }
    for (int i = 0; i < 7; i++) { float x = -0.075f + 0.026f * float(i); c.linie(nullptr, Kopf, { kP(e, x * 0.9f, 0.095f, 0.140f), kP(e, x + 0.006f, 0.070f, 0.152f - std::abs(x) * 0.25f), kP(e, x * 1.15f + 0.014f, 0.046f + 0.008f * float(i % 2), 0.148f - std::abs(x) * 0.35f) }, 0.0150f, e.mats[7].pick(c.r) * 1.1f, 1.1f, Kind::Line, 0, {}, { 0, 0, 1 }); }
    hals(c, 0.040f, 3, hs, hm); for (int i = 0; i < 9; i++) c.punkt(&q, Kopf, kP(e, (i < 5 ? 1.f : -1.f) * (0.045f + 0.011f * float(i % 5)), -0.034f - 0.009f * float((i * 2) % 3), 0.2f), 0.0032f, hex(0xB8603A), 0.004f);        // Sommersprossen
    GesichtDef& f = e.f; f.auge = { 0.060f, 0.004f }; f.augeB = 0.036f; f.augeH = 0.035f; f.schraeg = 0.0f; f.iris = hex(0x7A5230); f.irisR = 0.0215f; f.pupille = 0.0135f; f.braue = { 0.060f, 0.062f }; f.braueB = 0.034f; f.braueD = 0.011f; f.braueF = hex(0x7A5230); f.mund = { 0, -0.088f }; f.mundB = 0.042f; f.mundKurve = 0.3f; f.luecke = true; f.lippe = hex(0xC85E58); f.wange = hex(0xEA5E4E); f.wangeImmer = 0.7f; f.wangePos = { 0.088f, -0.046f }; f.mienenSpiel = 1.25f; f.lebhaft = 1.7f;
    e.feld.bau(q, m.kopf, 0.165f * k);
}

// ================= SICHERUNG (Hund) =================
void entwirfHund(Entwurf& e) {
    Skelett& s = e.s; auto set = [&](int k, vec3 p, int v) { s.p[k] = p; s.vater[k] = v; };
    set(HRumpf, { 0, 0.215f, -0.14f }, -1); set(HBrust, { 0, 0.225f, 0.06f }, HRumpf); set(HHals, { 0, 0.265f, 0.150f }, HBrust); set(HKopf, { 0, 0.345f, 0.195f }, HHals); set(HKiefer, { 0, 0.335f, 0.245f }, HKopf);
    set(HOhrL, { 0.052f, 0.425f, 0.190f }, HKopf); set(HOhrR, { -0.052f, 0.425f, 0.190f }, HKopf); set(HSchwanz1, { 0, 0.262f, -0.225f }, HRumpf); set(HSchwanz2, { 0, 0.335f, -0.270f }, HSchwanz1);
    set(HBeinVL, { 0.058f, 0.180f, 0.100f }, HBrust); set(HPfoteVL, { 0.060f, 0.085f, 0.090f }, HBeinVL); set(HBeinVR, { -0.058f, 0.180f, 0.100f }, HBrust); set(HPfoteVR, { -0.060f, 0.085f, 0.090f }, HBeinVR);
    set(HBeinHL, { 0.058f, 0.190f, -0.160f }, HRumpf); set(HPfoteHL, { 0.060f, 0.090f, -0.185f }, HBeinHL); set(HBeinHR, { -0.058f, 0.190f, -0.160f }, HRumpf); set(HPfoteHR, { -0.060f, 0.090f, -0.185f }, HBeinHR); set(HMarke, { 0, 0.262f, 0.215f }, HHals); s.n = HUND_KN;
    e.m.groesse = 0.50f; e.m.kopf = { 0, 0.385f, 0.225f }; e.m.k = 0.5f; e.umrissMix = 0.35f;
    e.mats = { Pigment(0xB86E3E, 0x8A4A34, 0.38f, 0.16f), Pigment(0xF0E0C4, 0xD0B49C, 0.35f, 0.08f), Pigment(0x4A2E34, 0x6A3E3A, 0.3f), Pigment(0x201820), Pigment(0xD8786E, 0xB85A5A, 0.3f), Pigment(0x7A4AD0, 0x5A34A0, 0.3f), Pigment(0xF4F0EA, 0xE0D8E0, 0.2f), Pigment(0xE0A83E) };
    e.leib.resize(1); e.kopf.resize(1); Bauer b(e, e.leib[0], 1100); b.kantenMal = 1.5f;
    auto fell = [](vec3 p, vec3 n) { return vec3(std::sin(p.z * 60.f) * 0.25f, -0.45f - 0.3f * std::abs(n.x), -1.f); };
    ScatterStyle z = stil(4600, 0.046f, 0.0135f, 1.02f, 0.35f, fell);
    Maler decke = [](vec3 p, vec3 n, vec3 c) { float unten = smooth01(-0.2f, -0.75f, n.y) + smooth01(0.135f, 0.175f, p.z) * smooth01(0.29f, 0.23f, p.y); c = glm::mix(c, hex(0xF0E0C4), clamp01(unten)); float sattel = smooth01(0.25f, 0.9f, n.y) * smooth01(0.12f, 0.0f, std::abs(p.z + 0.06f) - 0.05f); c = glm::mix(c, hex(0x5A3434), sattel * 0.75f); return c * (0.92f + 0.16f * n.y); };
    Sdf r; r.cone({ 0, 0.215f, -0.165f }, { 0, 0.225f, 0.085f }, 0.080f, 0.088f, 0, 0.03f).ball({ 0, 0.205f, 0.115f }, { 0.078f, 0.092f, 0.070f }, 0, 0.04f).ball({ 0, 0.215f, -0.175f }, { 0.082f, 0.082f, 0.070f }, 0, 0.03f).cone({ 0, 0.250f, 0.125f }, { 0, 0.335f, 0.190f }, 0.066f, 0.058f, 0, 0.04f);
    b.teil(r, HBrust, 0.013f, z, decke, [](vec3 p) { return p.z > 0.13f && p.y > 0.255f ? int(HHals) : p.z > -0.03f ? int(HBrust) : int(HRumpf); });
    static const int be[4] = { HBeinVL, HBeinVR, HBeinHL, HBeinHR };
    for (int i = 0; i < 4; i++) { vec3 p = s.p[be[i]], q = s.p[be[i] + 1]; bool hi = i > 1; Sdf o; o.cone(p, q, hi ? 0.052f : 0.042f, 0.028f, 0, 0.01f); b.teil(o, be[i], 0.010f, z, decke); Sdf u; u.cone(q, { q.x, 0.034f, q.z + (hi ? 0.012f : 0.0f) }, 0.028f, 0.0225f, 0, 0.01f).ball({ q.x, 0.022f, q.z + (hi ? 0.028f : 0.016f) }, { 0.031f, 0.022f, 0.040f }, 1, 0.012f); b.teil(u, be[i] + 1, 0.009f, z, [](vec3 k, vec3, vec3 c) { return glm::mix(c, hex(0xF0E0C4), smooth01(0.075f, 0.045f, k.y)); });
        for (float x : { -0.010f, 0.010f }) b.linie(nullptr, be[i] + 1, { { q.x + x, 0.030f, q.z + (hi ? 0.066f : 0.054f) }, { q.x + x, 0.012f, q.z + (hi ? 0.070f : 0.058f) } }, 0.006f, TIEF, 1.f); }
    { Sdf o; o.cone(s.p[HSchwanz1], s.p[HSchwanz2], 0.022f, 0.018f, 0, 0.01f); b.teil(o, HSchwanz1, 0.009f, z, decke); Sdf u; u.cone(s.p[HSchwanz2], s.p[HSchwanz2] + vec3(0, 0.065f, -0.005f), 0.018f, 0.014f, 0, 0.01f).ball(s.p[HSchwanz2] + vec3(0, 0.085f, 0.004f), { 0.021f, 0.036f, 0.021f }, 1, 0.01f); b.teil(u, HSchwanz2, 0.009f, stil(6000, 0.035f, 0.012f, 1.05f, 0.4f, vec3(0, 1, 0))); }
    // Halsband mit einer alten Schmelzsicherung
    { Sdf o; o.torus({ 0, 0.290f, 0.158f }, 0.068f, 0.011f, 5, 0.004f, { 42, 0, 0 }); b.teil(o, HHals, 0.0075f, dicht(stil(9000, 0.026f, 0.011f, 1.15f, 0.1f, [](vec3, vec3 n) { return glm::cross(vec3(0, 0.75f, 0.65f), n); }))); vec3 p = s.p[HMarke]; Sdf q; q.cone(p + vec3(0, -0.018f, 0.010f), p + vec3(0, -0.044f, 0.012f), 0.0130f, 0.0110f, 6, 0.003f).cone(p + vec3(0, -0.006f, 0.010f), p + vec3(0, -0.010f, 0.010f), 0.0095f, 0.0095f, 7, 0.002f).cone(p + vec3(0, -0.055f, 0.012f), p + vec3(0, -0.060f, 0.012f), 0.0075f, 0.0060f, 7, 0.002f); b.teil(q, HMarke, 0.0055f, stil(14000, 0.018f, 0.0085f, 1.2f, 0.1f, vec3(0, -1, 0))); }
    // Kopf
    Bauer c(e, e.kopf[0], 1110); c.kantenMal = 2.f; vec3 C = e.m.kopf; Sdf q; q.ball(C, { 0.078f, 0.070f, 0.074f }, 0, 0.02f).cone(C + vec3(0, -0.018f, 0.045f), C + vec3(0, -0.026f, 0.112f), 0.042f, 0.032f, 1, 0.025f).ball(C + vec3(0, -0.004f, 0.135f), { 0.0190f, 0.0150f, 0.0150f }, 3, 0.004f).ball(C + vec3(0, 0.040f, 0.030f), { 0.055f, 0.022f, 0.035f }, 0, 0.02f);
    ScatterStyle ks = stil(8200, 0.030f, 0.0100f, 1.04f, 0.3f, [C](vec3 p, vec3) { vec3 a = p - C; return vec3(a.x * 8.f, a.y * 6.f + 0.1f, -1.f); });
    c.teil(q, HKopf, 0.0085f, ks, [C](vec3 p, vec3 n, vec3 col) { vec3 a = p - C; float bl = std::exp(-a.x * a.x / 0.00035f) * smooth01(-0.03f, 0.02f, a.y) * smooth01(-0.02f, 0.03f, a.z); if (a.z < 0.120f) col = glm::mix(col, hex(0xF0E0C4), clamp01(bl)); vec3 au(std::abs(a.x) - 0.036f, a.y - 0.018f, a.z - 0.06f); if (a.x < 0 && a.z > 0) col = glm::mix(col, hex(0x5A3434), std::exp(-glm::dot(au, au) / 0.0011f) * 0.8f); return col * (0.92f + 0.14f * n.y); });
    { Sdf o; o.cone(C + vec3(0, -0.048f, 0.030f), C + vec3(0, -0.050f, 0.098f), 0.026f, 0.021f, 1, 0.01f); c.teil(o, HKiefer, 0.008f, ks); }
    // ein Ohr oben, eins unten
    { Sdf o; vec3 p = s.p[HOhrL]; o.cone(p + vec3(0, -0.012f, 0), p + vec3(0.022f, 0.062f, -0.006f), 0.026f, 0.007f, 2, 0.01f).ball(p + vec3(0.012f, 0.026f, 0.022f), { 0.013f, 0.034f, 0.014f }, 4, 0.006f).cut(); c.teil(o, HOhrL, 0.0075f, stil(9000, 0.028f, 0.010f, 1.05f, 0.25f, vec3(0.2f, 1, 0))); }
    { Sdf o; vec3 p = s.p[HOhrR]; o.cone(p + vec3(0.004f, -0.006f, 0), p + vec3(-0.026f, 0.006f, 0.010f), 0.021f, 0.022f, 2, 0.01f).ball(p + vec3(-0.044f, -0.040f, 0.016f), { 0.014f, 0.048f, 0.027f }, 2, 0.02f, { 0, 0, -14 }); c.teil(o, HOhrR, 0.0075f, stil(9000, 0.030f, 0.010f, 1.05f, 0.25f, vec3(-0.3f, -1, 0))); }
    GesichtDef& f = e.f; f.auge = { 0.036f, 0.020f }; f.augeB = 0.0155f; f.augeH = 0.0145f; f.iris = hex(0x3A2018); f.lebhaft = 1.4f; e.feld.bau(q, C, 0.075f);
}

void vogt(Entwurf& e); void quint(Entwurf& e); void pohl(Entwurf& e); void mara(Entwurf& e); void ehmke(Entwurf& e); void zaehler(Entwurf& e); void kaefig(Entwurf& e); void mantel(Entwurf& e); void lagenKleid(Entwurf& e);       // Entwurf3.cpp
void entwirf(Entwurf& e, Wer w) {
    e.wer = w; e.saat = 77u + uint32_t(w) * 1000u; e.zone = Figuren::zone(w);
    static const vec2 SPAR[WER_ANZAHL] = { { .88f, .83f }, { .62f, .72f }, { .86f, .84f }, { .82f, .72f }, { .80f, .85f }, { 1, 1 }, { .81f, .82f }, { .84f, .95f }, { 1, 1 }, { 1, 1 }, { .84f, .84f }, { .84f, .84f }, { .84f, .84f }, { .84f, .84f }, { .84f, .84f }, { .84f, .84f }, { .84f, .84f }, { .84f, .84f } }; e.sparLeib = SPAR[int(w)].x; e.sparKopf = SPAR[int(w)].y;
    switch (w) {
    case Wer::Ich: ich(e); break;
    case Wer::Brzoska: brzoska(e); break;
    case Wer::Nilay: nilay(e); break;
    case Wer::Tomek: tomek(e); break;
    case Wer::Wuttke: wuttke(e); break;
    case Wer::Kiki: kiki(e); break;
    case Wer::Adomeit: adomeit(e); break;
    case Wer::Sandmann: sandmann(e); break;
    case Wer::Juri: juri(e); break;
    case Wer::Hund: entwirfHund(e); break;
    case Wer::Vogt: vogt(e); break;
    case Wer::Quint: quint(e); break;
    case Wer::Pohl: pohl(e); break;
    case Wer::Mara: mara(e); break;
    case Wer::Ehmke: ehmke(e); break;
    case Wer::Zaehler: zaehler(e); break;
    case Wer::Kaefig: kaefig(e); break;
    case Wer::Mantel: mantel(e); break;
    default: break;
    }
    if (w != Wer::Hund) lagenKleid(e);
    // Taschenlampe: wird in der rechten Faust gehalten, leuchtet nach vorn
    if (w != Wer::Hund) {
        Bauer b(e, e.lampe, 1200); int i0 = int(e.mats.size()); e.mats.push_back(Pigment(0x4A4A58, 0x2E2E3C, 0.3f)); e.mats.push_back(Pigment(0xC8CCD8, 0x8A90A4, 0.3f)); e.mats.push_back(Pigment(0xFFF0B0));
        vec3 f0 = glm::normalize(e.s.p[HandR] - e.s.p[UarmR]), p = e.s.p[HandR] + f0 * 0.078f * e.m.hand + vec3(0.030f * e.m.hand, 0, 0); Sdf q; q.cone(p + vec3(0, 0, -0.080f), p + vec3(0, 0, 0.060f), 0.0165f, 0.0165f, i0, 0.004f).cone(p + vec3(0, 0, 0.070f), p + vec3(0, 0, 0.098f), 0.020f, 0.030f, i0 + 1, 0.006f).box(p + vec3(0, 0, 0.165f), { 0.05f, 0.05f, 0.05f }, 0, i0 + 2, 0.002f).cut();
        b.teil(q, HandR, 0.008f, stil(7000, 0.032f, 0.011f, 1.05f, 0.08f, vec3(0, 0.05f, 1)));
        // Pappe zum Zeichnen: haengt an der linken Hand; Kohlestueck in der rechten
        int i1 = int(e.mats.size()); e.mats.push_back(Pigment(0xC49A66, 0xA07A50, 0.35f)); e.mats.push_back(Pigment(0x26222A));
        Bauer d(e, e.pappe, 1210); vec3 fl = glm::normalize(e.s.p[HandL] - e.s.p[UarmL]), h = e.s.p[HandL] + fl * 0.085f * e.m.hand; Sdf a; a.box(h + vec3(-0.028f, 0, 0) * e.m.hand + vec3(-0.005f, 0, -0.10f), { 0.0090f, 0.165f, 0.215f }, 0.004f, i1, 0.002f); d.teil(a, HandL, 0.0105f, stil(2600, 0.065f, 0.016f, 1.02f, 0.2f, vec3(0, 0.15f, 1)));
        vec3 bm = h + vec3(-0.028f * e.m.hand - 0.05f, 0, -0.10f);
        d.linie(&a, HandL, { bm + vec3(0, 0.07f, -0.12f), bm + vec3(0, 0.02f, -0.04f), bm + vec3(0, 0.08f, 0.03f), bm + vec3(0, -0.02f, 0.10f) }, 0.012f, hex(0x2A2430), 1.1f, Kind::Line, 0.002f); d.linie(&a, HandL, { bm + vec3(0, -0.06f, -0.13f), bm + vec3(0, -0.08f, 0.0f), bm + vec3(0, -0.06f, 0.13f) }, 0.012f, hex(0x2A2430), 1.1f, Kind::Line, 0.002f); d.linie(&a, HandL, { bm + vec3(0, 0.04f, -0.06f), bm + vec3(0, -0.05f, -0.07f) }, 0.016f, hex(0xF2EAD6), 1.1f, Kind::Line, 0.002f);
        Sdf ko; vec3 kp = e.s.p[HandR] + f0 * 0.150f * e.m.hand + vec3(0.034f * e.m.hand, 0, 0.018f); ko.cone(kp - f0 * 0.030f, kp + f0 * 0.035f, 0.0080f, 0.0070f, i1 + 1, 0.002f); d.teil(ko, HandR, 0.006f, stil(12000, 0.022f, 0.009f, 1.1f, 0.05f, vec3(0, -1, 0)));
    }
}
