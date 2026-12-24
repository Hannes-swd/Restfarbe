// Kleidung, Hausrat, Moebel und was sonst noch zum Atelier und zum Wagen gehoert
#include "core/Sprache.h"
#include "world/Gegenstand_Modell.h"

static const Pigment STAHL(0x9CA6B6, 0x7C8498, 0.35f, 0.08f), HOLZ(0xB07A48, 0x94623A, 0.35f, 0.10f), HELLHOLZ(0xCE9C62, 0xB4824E, 0.35f, 0.09f), MESSING(0xC99A3E, 0xE4BE62, 0.35f, 0.10f), GUMMI(0x4C4C60, 0x5E5E74, 0.35f, 0.07f);
static const vec3 GLANZ = hex(0xFFF8E6), ROT = hex(0xC23A2C);
static Weg reif(float R, float y, float x = 0.f, float z = 0.f, int n = 18) { Weg w; for (int i = 0; i < n; i++) { float a = float(i) / float(n) * 2.f * PI; w.push_back({ x + std::sin(a) * R, y, z + std::cos(a) * R }); } return w; }

void ding::kanne(Modell& m) {
    Pigment rot(0xB8402E, 0xA23628, 0.25f, 0.05f), creme(0xF0E6CC, 0xDED2B4, 0.3f, 0.04f);
    vec3 gr = hex(0x3E6A54);      // Karo wie auf jeder Werkskanne
    m.teil("Boden"); m.dreh({ { 0.f, -1.f }, { 0.36f, -1.f }, { 0.39f, -0.97f }, { 0.39f, -0.88f } }, STAHL);
    m.teil("Bauch"); m.fein(0.05f, 0.16f, [&] { for (int j = 0; j < 7; j++) for (int i = 0; i < 14; i++) { bool a = i % 2 == 0, q = j % 2 == 0; Pigment p = a && q ? pig(gr, gr * 0.86f) : a || q ? rot : creme; float u0 = float(i) / 14.f, y0 = -0.88f + 1.22f * float(j) / 7.f; m.haut([=](float u, float v) { float w = (u0 + u / 14.f) * 2.f * PI; return vec3(std::sin(w) * 0.385f, y0 + v * 1.22f / 7.f, std::cos(w) * 0.385f); }, 2, 1, p, true); } });
    m.teil("Hals"); m.dreh({ { 0.39f, 0.34f }, { 0.40f, 0.38f }, { 0.36f, 0.46f }, { 0.31f, 0.50f }, { 0.31f, 0.54f } }, STAHL); m.teil("Deckel"); m.dreh({ { 0.33f, 0.52f }, { 0.34f, 0.56f }, { 0.31f, 0.92f }, { 0.28f, 0.98f }, { 0.f, 1.f } }, creme);
    m.teil("Deckel", true); for (float y : { 0.60f, 0.66f, 0.72f }) m.linie(reif(0.338f - (y - 0.56f) * 0.08f, y), 0.020f, hex(0xA89C84), true, true);
    m.teil("Griff"); m.rohr({ { 0.38f, 0.24f, 0 }, { 0.58f, 0.28f, 0 }, { 0.66f, 0.10f, 0 }, { 0.64f, -0.32f, 0 }, { 0.54f, -0.50f, 0 }, { 0.38f, -0.48f, 0 } }, 0.065f, 0.065f, creme);
    m.teil("Deckelgriff"); m.rohr({ { 0.33f, 0.86f, 0 }, { 0.48f, 0.86f, 0 }, { 0.49f, 0.68f, 0 }, { 0.34f, 0.65f, 0 } }, 0.042f, 0.042f, creme);
    m.teil("Bauch", true); m.linie({ { -0.22f, -0.80f, 0.33f }, { -0.22f, 0.28f, 0.33f } }, 0.05f, hex(0xFFE4CC), false, true, { -.6f, 0, .8f }); m.teil("Deckel", true); m.linie({ { -0.18f, 0.58f, 0.30f }, { -0.16f, 0.90f, 0.27f } }, 0.045f, GLANZ, false, true, { -.6f, 0, .8f });
    m.teil("Hals", true); m.linie({ { 0.10f, 0.40f, 0.385f }, { 0.16f, 0.36f, 0.37f }, { 0.22f, 0.41f, 0.345f } }, 0.03f, hex(0x565E78), false, true);
    m.schau = gedreht(0, 0, -6);
}
void ding::kopfhoerer(Modell& m) {
    Pigment tk(0x3E94A0, 0x2E7486, 0.35f, 0.08f), po(0xE88A3C, 0xCC702C, 0.35f, 0.08f); Weg bg, pl; for (int i = 0; i <= 16; i++) { float a = PI * (1.f - float(i) / 16.f); bg.push_back({ std::cos(a) * 0.80f, 0.12f + std::sin(a) * 0.82f, 0 }); if (i > 3 && i < 13) pl.push_back({ std::cos(a) * 0.74f, 0.12f + std::sin(a) * 0.76f, 0 }); }
    m.mit(glm::scale(mat4(1), vec3(1, 1, 1.6f)), [&] { m.teil("Bügel"); m.rohr(bg, 0.05f, 0.05f, STAHL); m.teil("Polster oben"); m.rohr(pl, 0.095f, 0.095f, po); });
    for (float s : { -1.f, 1.f }) {
        const char* mu = s < 0 ? "Linke Muschel" : "Rechte Muschel"; m.teil(mu); m.rohr({ { s * 0.80f, 0.20f, 0 }, { s * 0.82f, 0.02f, 0 }, { s * 0.84f, -0.18f, 0 } }, 0.075f, 0.075f, tk);
        m.mit(versetzt(vec3(s * 0.78f, -0.34f, 0)) * gedreht(0, 0, -s * 90.f + s * 6.f), [&] { m.teil(s < 0 ? "Linkes Polster" : "Rechtes Polster"); m.dreh({ { 0.f, -0.22f }, { 0.28f, -0.22f }, { 0.40f, -0.18f }, { 0.43f, -0.08f }, { 0.40f, 0.f }, { 0.36f, 0.02f } }, po); m.teil(mu); m.dreh({ { 0.36f, 0.f }, { 0.41f, 0.04f }, { 0.41f, 0.13f }, { 0.34f, 0.20f }, { 0.20f, 0.23f }, { 0.f, 0.235f } }, tk); m.teil(mu, true); m.linie(reif(0.24f, 0.235f), 0.03f, hex(0xBFE6E6), true, true, { 0, 1, 0 }); m.punkt({ 0, 0.245f, 0 }, 0.09f, hex(0xF2C24A), { 0, 1, 0 }); });
    }
    // Kabel mit abgerissenem Ende: die sind seit Mai kaputt
    m.teil("Kabel"); m.rohr({ { -0.86f, -0.74f, 0.f }, { -0.82f, -0.92f, 0.10f }, { -0.55f, -1.02f, 0.22f }, { -0.20f, -0.90f, 0.26f }, { 0.05f, -0.96f, 0.28f }, { 0.12f, -1.10f, 0.28f }, { 0.34f, -1.12f, 0.28f } }, 0.036f, 0.036f, Pigment(0x5C5A78, 0x6E6C8C));
    m.linie({ { 0.33f, -1.12f, 0.28f }, { 0.45f, -1.06f, 0.29f }, { 0.52f, -0.98f, 0.30f } }, 0.03f, ROT, false, true); m.linie({ { 0.33f, -1.12f, 0.28f }, { 0.48f, -1.13f, 0.29f }, { 0.58f, -1.10f, 0.30f } }, 0.03f, hex(0xE8B84A), false, true); m.linie({ { 0.33f, -1.12f, 0.28f }, { 0.44f, -1.19f, 0.29f }, { 0.52f, -1.24f, 0.30f } }, 0.03f, hex(0xF0EAE0), false, true);
    m.schau = gedreht(0, 24, 0);
}
void ding::fahrrad(Modell& m) {
    Pigment ra(0xC8442E, 0xAA3628, 0.3f, 0.07f), reifen(0x5A586C, 0x6A687E, 0.35f, 0.06f); const vec3 H(-0.60f, 0.40f, 0), V(0.62f, 0.40f, 0), T(-0.06f, 0.38f, 0), S(-0.22f, 0.86f, 0), K(0.42f, 0.90f, 0), G(0.46f, 0.78f, 0);
    for (vec3 q : { H, V }) {
        const bool hi = q.x < 0; m.teil(hi ? "Reifen hinten" : "Reifen vorn");
        m.rohr([&] { Weg w; for (int i = 0; i < 24; i++) { float a = float(i) / 24.f * 2.f * PI; w.push_back(q + vec3(std::cos(a), std::sin(a), 0) * 0.355f); } return w; }(), 0.038f, 0.038f, reifen, true);
        m.teil(hi ? "Speichen hinten" : "Speichen vorn"); Weg f; for (int i = 0; i < 20; i++) { float a = float(i) / 20.f * 2.f * PI; f.push_back(q + vec3(std::cos(a), std::sin(a), 0) * 0.315f); } m.linie(f, 0.024f, hex(0xD4DAE4), true, true);
        for (int i = 0; i < 14; i++) { float a = float(i) / 14.f * 2.f * PI, c = a + (i % 2 ? 0.25f : -0.25f); m.linie({ q + vec3(std::cos(c) * 0.04f, std::sin(c) * 0.04f, i % 2 ? 0.03f : -0.03f), q + vec3(std::cos(a), std::sin(a), 0) * 0.32f }, 0.011f, hex(0xC4CAD8)); }
        m.mit(versetzt(q) * gedreht(90, 0, 0), [&] { m.dreh({ { 0.f, -0.06f }, { 0.045f, -0.06f }, { 0.045f, 0.06f }, { 0.f, 0.06f } }, STAHL); });
        m.teil("Schutzbleche"); m.fein(0.045f, 0.2f, [&] { m.haut([q](float u, float v) { float a = lerp(20.f, 165.f, u) * PI / 180.f; return q + vec3(std::cos(a) * 0.415f, std::sin(a) * 0.415f, lerp(-0.055f, 0.055f, v)); }, 12, 1, Pigment(0xF0E4C8, 0xD8CCB0, 0.3f)); });      // Schutzblech
    }
    m.fein(0.05f, 0.26f, [&] {
        m.teil("Rahmen"); m.rohr({ T, G }, 0.040f, 0.040f, ra); m.rohr({ T, S }, 0.036f, 0.036f, ra); m.rohr({ S + vec3(0.02f, -0.08f, 0), K + vec3(0.01f, -0.02f, 0) }, 0.034f, 0.034f, ra); m.rohr({ G + vec3(-0.01f, -0.06f, 0), K }, 0.045f, 0.045f, ra);
        for (float z : { -0.055f, 0.055f }) { m.teil("Rahmen"); m.rohr({ T, H + vec3(0, 0, z) }, 0.022f, 0.022f, ra); m.rohr({ S + vec3(0, -0.08f, 0), H + vec3(0, 0, z) }, 0.022f, 0.022f, ra); m.teil("Gabel"); m.rohr({ G + vec3(0, -0.06f, z), V + vec3(0, 0, z) }, 0.026f, 0.024f, ra); }
        m.teil("Sattel"); m.rohr({ S, S + vec3(-0.03f, 0.10f, 0) }, 0.026f, 0.026f, STAHL); m.teil("Lenker"); m.rohr({ K, K + vec3(-0.02f, 0.14f, 0) }, 0.026f, 0.026f, STAHL);
        for (float s : { -1.f, 1.f }) { m.teil("Lenker"); m.rohr({ K + vec3(-0.02f, 0.14f, 0), K + vec3(0.03f, 0.20f, s * 0.12f), K + vec3(-0.06f, 0.21f, s * 0.24f) }, 0.022f, 0.022f, STAHL); m.teil("Griffe"); m.rohr({ K + vec3(-0.06f, 0.21f, s * 0.24f), K + vec3(-0.18f, 0.20f, s * 0.27f) }, 0.036f, 0.036f, Pigment(0x3E78A8, 0x2E608E)); }
    });
    m.teil("Sattel"); Sdf sa; sa.ball({ -0.28f, 0.985f, 0 }, { 0.16f, 0.045f, 0.10f }, 0, 0.05f).ball({ -0.14f, 0.985f, 0 }, { 0.12f, 0.035f, 0.05f }, 0, 0.05f); m.b.form(sa, { Pigment(0x7A4A32, 0x94603E, 0.3f) }, 0.022f, 900.f, 0.12f, 0.035f);
    // Gepaecktraeger: da soll Mama sitzen. Mit Kissen
    m.teil("Gepäckträger"); m.quader({ -0.66f, 0.855f, 0 }, { 0.20f, 0.012f, 0.09f }, STAHL); m.linie({ { -0.80f, 0.85f, 0.08f }, H + vec3(0, 0, 0.07f) }, 0.022f, hex(0xBAC2D0)); m.linie({ { -0.80f, 0.85f, -0.08f }, H + vec3(0, 0, -0.07f) }, 0.022f, hex(0x9AA2B4));
    m.teil("Kissen"); Sdf ki; ki.box({ -0.66f, 0.915f, 0 }, { 0.17f, 0.045f, 0.105f }, 0.04f, 0); m.b.form(ki, { Pigment(0xF0BE46, 0xE0A434, 0.3f) }, 0.022f, 900.f, 0.12f, 0.035f); m.teil("Punkte am Kissen"); for (int i = 0; i < 6; i++) m.punkt({ -0.78f + 0.05f * float(i), 0.90f + 0.03f * float(i % 2), 0.115f }, 0.016f, hex(0xD8542E));
    // Kettenblatt, Kurbel, Pedale, Kette
    m.teil("Kette und Pedale"); m.mit(versetzt(T + vec3(0, 0, 0.07f)) * gedreht(90, 0, 0), [&] { m.fein(0.03f, 0.12f, [&] { m.dreh({ { 0.f, -0.012f }, { 0.095f, -0.012f }, { 0.095f, 0.012f }, { 0.f, 0.012f } }, MESSING); }); }); m.linie({ T + vec3(0, 0.09f, 0.08f), H + vec3(0, 0.045f, 0.08f) }, 0.018f, hex(0x6E7690)); m.linie({ T + vec3(0, -0.09f, 0.08f), H + vec3(0, -0.045f, 0.08f) }, 0.018f, hex(0x6E7690));
    for (float s : { -1.f, 1.f }) { vec3 e = T + vec3(s * 0.11f, -s * 0.13f, s * 0.11f); m.rohr({ T + vec3(0, 0, s * 0.10f), e }, 0.018f, 0.018f, STAHL); m.quader(e + vec3(0, 0, s * 0.06f), { 0.055f, 0.016f, 0.045f }, GUMMI); }
    m.teil("Klingel, Lampe"); m.mit(versetzt(K + vec3(0.05f, 0.24f, 0.10f)), [&] { m.dreh({ { 0.055f, 0.f }, { 0.045f, 0.035f }, { 0.f, 0.05f } }, STAHL); }); m.kugel({ 0.52f, 0.92f, 0 }, { 0.055f, 0.06f, 0.06f }, Pigment(0xF6D468, 0xF0C04A, 0.3f)); m.punkt({ -0.875f, 0.88f, 0 }, 0.03f, ROT, { -1, 0, 0 });
    m.teil("Rahmen", true); m.linie({ T + vec3(0.06f, 0.10f, 0.045f), G + vec3(-0.10f, -0.05f, 0.045f) }, 0.014f, hex(0xF6A48C)); m.linie({ S + vec3(0.08f, -0.05f, 0.04f), K + vec3(-0.08f, 0.005f, 0.04f) }, 0.014f, hex(0xF6A48C));
    m.schau = gedreht(0, 0, 0); m.hoch = 10.f;
}
void ding::muetze(Modell& m) {
    Pigment wo(0xB4483A, 0xC86450, 0.35f, 0.09f), bund(0xC86450, 0xB4483A, 0.3f, 0.08f); vec3 streif = hex(0xF0DCB0);
    m.verzug = [](vec3 p) { float k = clamp01(p.y + 0.3f); return p + vec3(0.12f * k * k, 0, -0.05f * k); };      // rutscht zur Seite
    m.fein(0.06f, 0.20f, [&] { m.dreh({ { 0.74f, -0.34f }, { 0.76f, -0.10f }, { 0.71f, 0.16f }, { 0.58f, 0.40f }, { 0.38f, 0.56f }, { 0.16f, 0.64f }, { 0.f, 0.65f } }, wo, true, [streif](float, float v, vec3 c) { return v > 0.27f && v < 0.40f ? streif : c; }); });
    m.dreh({ { 0.70f, -0.66f }, { 0.80f, -0.65f }, { 0.85f, -0.56f }, { 0.85f, -0.34f }, { 0.81f, -0.25f }, { 0.73f, -0.24f } }, bund, true); m.dreh({ { 0.70f, -0.65f }, { 0.68f, -0.30f }, { 0.f, -0.24f } }, pig(wo.main * 0.72f, wo.main * 0.62f), true);
    for (int i = 0; i < 30; i++) { float a = float(i) / 30.f * 2.f * PI; vec3 d(std::sin(a), 0, std::cos(a)); m.linie({ d * 0.82f + vec3(0, -0.63f, 0), d * 0.865f + vec3(0, -0.45f, 0), d * 0.82f + vec3(0, -0.27f, 0) }, 0.032f, hex(0x7E2C2A), false, true, d); }      // Rippen
    for (int j = 0; j < 4; j++) for (int i = 0; i < 20; i++) { float a = (float(i) + 0.5f * float(j % 2)) / 20.f * 2.f * PI, y = -0.14f + 0.15f * float(j), R = 0.775f - 0.42f * std::max(0.f, y) * std::max(0.f, y) * 2.0f - 0.07f * std::max(0.f, y); vec3 d(std::sin(a), 0, std::cos(a)), q(std::cos(a), 0, -std::sin(a)); vec3 p = d * R + vec3(0, y, 0); m.linie({ p - q * 0.045f + vec3(0, 0.045f, 0), p, p + q * 0.045f + vec3(0, 0.045f, 0) }, 0.020f, hex(0x8C3430), false, false, d); }      // Maschen
    m.kugel({ 0.05f, 0.80f, 0 }, vec3(0.22f), Pigment(0xF0DCB0, 0xD8C090, 0.3f)); for (int i = 0; i < 190; i++) { vec3 d = m.r.v3(1.f); float l = glm::length(d); if (l < 0.1f) continue; d /= l; vec3 p = vec3(0.05f, 0.80f, 0) + d * 0.17f; m.linie({ p, p + d * 0.13f + m.r.v3(0.03f) }, 0.036f, i % 3 ? hex(0xF4E4BC) : hex(0xD4B884), false, true, d, 1.f, Kind::Fill); }
    m.hoch = 10.f;
}
// Alles, was am Buegel haengt. lang: Saum tief unten
static void buegel(Modell& m, float oben) {
    m.rohr({ { 0, oben - 0.02f, 0 }, { 0, oben + 0.10f, 0 }, { 0.09f, oben + 0.17f, 0 }, { 0.10f, oben + 0.27f, 0 }, { 0.f, oben + 0.33f, 0 }, { -0.09f, oben + 0.27f, 0 } }, 0.024f, 0.024f, STAHL);
}
static Sdf rock(float saum, float weit, float aermel, float ob) {      // Rumpf mit haengenden Aermeln
    Sdf s; s.box({ 0, (ob - 0.10f + saum) * 0.5f, 0 }, { weit * 0.86f, (ob - 0.10f - saum) * 0.5f, 0.17f }, 0.13f, 0, 0.02f).box({ 0, saum + 0.22f, 0 }, { weit, 0.24f, 0.19f }, 0.14f, 0, 0.12f);
    for (float x : { -1.f, 1.f }) { s.cone({ x * 0.10f, ob - 0.06f, 0 }, { x * 0.42f, ob - 0.19f, 0 }, 0.12f, 0.145f, 0, 0.08f); s.cone({ x * 0.45f, ob - 0.22f, 0 }, { x * 0.70f, ob - 0.22f - aermel * 0.5f, 0.04f }, 0.145f, 0.125f, 0, 0.05f).cone({ x * 0.70f, ob - 0.22f - aermel * 0.5f, 0.04f }, { x * 0.74f, ob - 0.22f - aermel, 0.10f }, 0.125f, 0.115f, 0, 0.03f); }
    s.box({ 0, saum - 0.20f, 0 }, { 2.f, 0.20f, 1.f }, 0.f, 0, 0.01f).cut(); return s;
}
static auto auf(const Sdf& s) { return [&s](float x, float y) { vec3 h; return s.ray({ x, y, 1.f }, { 0, 0, -1 }, 2.f, h) ? h + vec3(0, 0, 0.006f) : vec3(x, y, 0.2f); }; }
void ding::jacke(Modell& m) {
    const Pigment bl(0x3E6CA4, 0x4E80B8, 0.35f, 0.09f); const float ob = 0.72f; Sdf s = rock(-0.72f, 0.50f, 0.92f, ob); buegel(m, ob); auto q = auf(s); vec3 naht = hex(0xF0C868), tief = hex(0x243E68);
    m.b.form(s, { bl }, 0.036f, 330.f, 0.24f, 0.065f, mat4(1), [](vec3, vec3) { return vec3(0.08f, -1, 0); });
    auto L = [&](std::initializer_list<vec2> p, float w, vec3 c, bool gl = false) { Weg k; for (vec2 v : p) k.push_back(q(v.x, v.y)); m.linie(k, w, c, false, gl); };
    L({ { 0.02f, 0.52f }, { 0.02f, 0.0f }, { 0.02f, -0.70f } }, 0.035f, tief); L({ { 0.075f, 0.50f }, { 0.075f, 0.0f }, { 0.075f, -0.70f } }, 0.016f, naht); L({ { -0.46f, -0.66f }, { 0.f, -0.66f }, { 0.46f, -0.66f } }, 0.018f, naht);
    // Kragen
    for (float x : { -1.f, 1.f }) { m.fein(0.05f, 0.18f, [&] { vec3 a(x * 0.02f, 0.47f, 0.25f), b(x * 0.28f, 0.41f, 0.25f), c(x * 0.25f, 0.66f, 0.17f), d(x * 0.09f, 0.75f, 0.13f); const Pigment kr(0x5E90C6, 0x4E80B8, 0.35f, 0.06f); if (x > 0) m.viereck(a, b, c, d, kr, true); else m.viereck(b, a, d, c, kr, true); m.linie({ d, a, b, c }, 0.028f, tief, false, false); }); 
        // Taschen mit Naht
        for (int t = 0; t < 2; t++) { float cx = x * 0.28f, cy = t ? -0.38f : 0.20f, w = t ? 0.155f : 0.115f, h = t ? 0.17f : 0.12f; Weg k; for (vec2 v : { vec2(-w, h), vec2(-w, -h * 0.8f), vec2(0, -h), vec2(w, -h * 0.8f), vec2(w, h) }) k.push_back(q(cx + v.x, cy + v.y)); m.linie(k, 0.028f, tief, true, false); Weg k2; for (vec2 v : { vec2(-w * 0.82f, h * 0.55f), vec2(w * 0.82f, h * 0.55f) }) k2.push_back(q(cx + v.x, cy + v.y)); m.linie(k2, 0.018f, naht); }
        L({ { x * 0.42f, 0.42f }, { x * 0.45f, 0.18f }, { x * 0.47f, -0.10f } }, 0.026f, tief, true); }
    for (int i = 0; i < 5; i++) m.punkt(q(0.045f, 0.38f - 0.23f * float(i)) + vec3(0, 0, 0.01f), 0.032f, hex(0xF2D27A));
    m.linie({ q(0.20f, 0.33f) + vec3(0, 0, 0.02f), q(0.20f, 0.20f) + vec3(0, 0, 0.02f) }, 0.04f, hex(0xE8792A)); m.linie({ q(0.26f, 0.35f) + vec3(0, 0, 0.02f), q(0.26f, 0.20f) + vec3(0, 0, 0.02f) }, 0.035f, hex(0xF0E6D0));      // Stifte in der Brusttasche
    m.hoch = 6.f;
}
void ding::mantel(Modell& m) {
    const Pigment br(0x8E6A44, 0xA67E52, 0.35f, 0.10f); const float ob = 0.80f; Sdf s = rock(-1.02f, 0.50f, 0.98f, ob); buegel(m, ob); auto q = auf(s); vec3 tief = hex(0x4E3626);
    m.b.form(s, { br }, 0.036f, 330.f, 0.27f, 0.065f, mat4(1), [](vec3, vec3) { return vec3(0.05f, -1, 0); });
    auto L = [&](std::initializer_list<vec2> p, float w, vec3 c, bool gl = false) { Weg k; for (vec2 v : p) k.push_back(q(v.x, v.y)); m.linie(k, w, c, false, gl); };
    L({ { 0.f, 0.36f }, { 0.03f, -0.30f }, { 0.05f, -1.0f } }, 0.036f, tief);
    for (float x : { -1.f, 1.f }) { m.fein(0.055f, 0.2f, [&] { vec3 a(x * 0.02f, 0.28f, 0.25f), b(x * 0.33f, 0.50f, 0.245f), c(x * 0.24f, 0.76f, 0.17f), d(x * 0.09f, 0.83f, 0.13f); Pigment k(0x5E422E, 0x6E4E36, 0.3f, 0.06f); if (x > 0) m.viereck(a, b, c, d, k, true); else m.viereck(b, a, d, c, k, true); m.linie({ a, b, c }, 0.030f, hex(0xC8A070), false, false); });
        L({ { x * 0.42f, 0.48f }, { x * 0.45f, 0.20f }, { x * 0.47f, -0.10f } }, 0.028f, tief, true); }
    static const uint32_t kn[] = { 0xE8DCC0, 0x5E88B0, 0xE8DCC0, 0xC8503E }; for (int i = 0; i < 4; i++) m.punkt(q(0.11f, 0.20f - 0.25f * float(i)) + vec3(0, 0, 0.01f), 0.042f, hex(kn[i]));      // jeder Knopf von woanders
    auto flick = [&](float x, float y, float w, float h, float gr, Pigment p) { mat3 R = mat3(gedreht(0, 0, gr)); auto P = [&](float u, float v) { vec3 d = R * vec3(lerp(-w, w, u), lerp(-h, h, v), 0); return q(x + d.x, y + d.y) + vec3(0, 0, 0.020f); }; m.fein(0.05f, 0.15f, [&] { m.haut(P, 4, 4, p); }); for (int k = 0; k < 4; k++) for (int i = 0; i < 5; i++) { float t = (float(i) + 0.5f) / 5.f; vec2 a = k == 0 ? vec2(t, 0.10f) : k == 1 ? vec2(t, 0.90f) : k == 2 ? vec2(0.08f, t) : vec2(0.92f, t), c = k == 0 ? vec2(t, -0.12f) : k == 1 ? vec2(t, 1.12f) : k == 2 ? vec2(-0.12f, t) : vec2(1.12f, t); m.linie({ P(a.x, a.y), P(c.x, c.y) }, 0.022f, hex(0xF4E8CC)); } };
    flick(-0.27f, -0.42f, 0.15f, 0.14f, 9.f, Pigment(0x5E7E9C, 0x8AA6B4)); flick(0.31f, -0.76f, 0.11f, 0.11f, -12.f, Pigment(0xB0543E, 0xC87A4A));
    L({ { -0.38f, -0.10f }, { -0.14f, -0.13f } }, 0.036f, tief); L({ { 0.20f, -0.13f }, { 0.42f, -0.10f } }, 0.036f, tief); for (int i = 0; i < 13; i++) { float x = -0.45f + 0.075f * float(i); vec3 p = q(x, -0.985f); m.linie({ p, p + vec3(m.r.sym(0.02f), -0.07f - 0.05f * m.r.f(), 0) }, 0.020f, hex(0xB08E60)); }      // Fransen
    m.hoch = 6.f;
}
void ding::hut(Modell& m) {
    Pigment filz(0x7C6A58, 0x94806A, 0.35f, 0.08f);
    auto kr = [](float hoch) { return [hoch](float u, float v) { float a = u * 2.f * PI, R = lerp(0.52f, 1.f, v), s = std::sin(a), c = std::cos(a); return vec3(s * R * 0.96f, hoch - 0.30f + (0.16f * s * s - 0.07f * c) * v * v, c * R * 0.92f); }; };
    auto P = kr(0.f), Q = kr(0.045f); m.haut([P](float u, float v) { return P(u, v); }, 32, 4, pig(filz.main * 0.95f, filz.second * 0.95f), false, true); m.haut([Q](float u, float v) { return Q(u, 1.f - v); }, 32, 4, filz, false, true);
    Weg r; for (int i = 0; i < 26; i++) r.push_back(Q(float(i) / 26.f, 1.f)); m.linie(r, 0.05f, hex(0xB8A284), true, true, { 0, 1, 0 });
    auto alt = m.verzug; m.verzug = [](vec3 p) { float k = smooth01(0.10f, 0.42f, p.y), d = std::exp(-p.x * p.x * 22.f) * k; float vorn = smooth01(0.1f, 0.5f, p.z) * k; return vec3(p.x * (1.f - 0.30f * vorn), p.y - 0.19f * d - 0.05f * vorn, p.z); };      // Knick oben
    m.dreh({ { 0.555f, -0.28f }, { 0.54f, 0.02f }, { 0.50f, 0.28f }, { 0.44f, 0.40f }, { 0.34f, 0.46f }, { 0.f, 0.48f } }, filz); m.verzug = alt;
    m.fein(0.06f, 0.24f, [&] { m.dreh({ { 0.575f, -0.255f }, { 0.565f, -0.06f } }, Pigment(0xC8503E, 0xB04234, 0.3f)); });
    for (int k = 0; k < 2; k++) m.linie({ { 0.545f, -0.16f, 0.16f }, { 0.68f, 0.14f, 0.10f + 0.02f * float(k) }, { 0.76f, 0.44f, -0.02f }, { 0.74f, 0.66f, -0.12f } }, k ? 0.022f : 0.11f, k ? GLANZ : hex(0x4E94C0), false, true, { .8f, 0, .6f }); for (int i = 0; i < 6; i++) { float y = 0.08f + 0.09f * float(i); m.linie({ { 0.655f + 0.022f * float(i), y, 0.10f - 0.03f * float(i) }, { 0.735f + 0.016f * float(i), y + 0.10f, 0.09f - 0.03f * float(i) } }, 0.030f, hex(0x86C0E0), false, true, { .8f, 0, .6f }); }
    m.linie({ { -0.42f, 0.02f, 0.36f }, { -0.36f, 0.26f, 0.32f } }, 0.05f, hex(0xB8A284), false, true, { -.6f, 0, .8f });
    // Zettel aus der Reinigung haengt noch dran
    m.linie({ { -0.36f, -0.10f, 0.46f }, { -0.42f, -0.28f, 0.72f }, { -0.44f, -0.40f, 0.84f } }, 0.018f, hex(0xF0E8D8), false, true); m.mit(versetzt(vec3(-0.45f, -0.56f, 0.90f)) * gedreht(0, -12, 8), [&] { m.fein(0.04f, 0.14f, [&] { m.platte(eck(-0.12f, -0.15f, 0.12f, 0.15f), -0.01f, 0.01f, Pigment(0xF2C8B8, 0xE4B4A4, 0.3f, 0.03f)); }); m.text("17", { 0, 0, 0.01f }, 0.13f, hex(0x34406E), 0.024f); });
    m.hoch = 16.f;
}
void ding::lichterkette(Modell& m) {
    static const uint32_t F[] = { 0xF25A3C, 0xF6C23E, 0x5CC46E, 0x4EA6EA, 0xF08ABE, 0xF89A3C }; Pigment ka(0x4E7A5C, 0x3E624C, 0.3f);
    Weg w{ { -1.f, 0.62f, 0 }, { -0.62f, 0.34f, 0.04f }, { -0.10f, 0.26f, 0.08f }, { 0.50f, 0.42f, 0.04f }, { 0.92f, 0.62f, 0 }, { 1.0f, 0.44f, -0.04f }, { 0.72f, 0.02f, 0 }, { 0.20f, -0.22f, 0.06f }, { -0.38f, -0.16f, 0.06f }, { -0.82f, 0.06f, 0 }, { -0.98f, -0.12f, -0.02f }, { -0.72f, -0.48f, 0.02f }, { -0.24f, -0.64f, 0.05f }, { 0.28f, -0.58f, 0.04f }, { 0.60f, -0.46f, 0.02f } };
    m.rohr(w, 0.026f, 0.026f, ka); m.mit(versetzt(w.back()) * gedreht(0, 0, -72.f), [&] { m.fein(0.05f, 0.16f, [&] { m.dreh({ { 0.f, -0.04f }, { 0.06f, -0.02f }, { 0.10f, 0.08f }, { 0.10f, 0.22f }, { 0.f, 0.23f } }, Pigment(0xECE4D4, 0xD0C8BC, 0.3f)); m.rohr({ { -0.05f, 0.22f, 0 }, { -0.05f, 0.34f, 0 } }, 0.018f, 0.018f, MESSING); m.rohr({ { 0.05f, 0.22f, 0 }, { 0.05f, 0.34f, 0 } }, 0.018f, 0.018f, MESSING); }); });
    static const vec3 O[] = { { -0.80f, 0.46f, 0.02f }, { -0.36f, 0.27f, 0.06f }, { 0.14f, 0.31f, 0.07f }, { 0.60f, 0.46f, 0.03f }, { 0.88f, 0.22f, -0.02f }, { 0.46f, -0.13f, 0.03f }, { -0.06f, -0.22f, 0.06f }, { -0.58f, -0.07f, 0.03f }, { -0.88f, -0.30f, 0.f }, { -0.48f, -0.60f, 0.04f }, { 0.02f, -0.64f, 0.05f } };
    for (int i = 0; i < 11; i++) {
        vec3 c = hex(F[i % 6]), p = O[i]; bool aus = i == 6; m.mit(versetzt(p) * gedreht(0, 0, m.r.sym(16.f)), [&] {
            m.fein(0.04f, 0.10f, [&] { m.dreh({ { 0.045f, -0.09f }, { 0.045f, 0.03f }, { 0.f, 0.035f } }, ka); });
            m.fein(0.045f, 0.13f, [&] { m.dreh({ { 0.f, -0.31f }, { 0.05f, -0.30f }, { 0.095f, -0.24f }, { 0.095f, -0.17f }, { 0.05f, -0.09f } }, aus ? Pigment(0x8E8A9C, 0x7A7688, 0.3f) : pig(c, misch(c, vec3(1), 0.35f), 0.3f, 0.04f)); });
            if (aus) return;      // eine ist immer kaputt
            for (int k = 0; k < 5; k++) { float x = -0.06f + 0.03f * float(k); m.linie({ { x, -0.13f, 0.09f }, { x * 1.2f, -0.20f, 0.11f }, { x * 0.7f, -0.28f, 0.07f } }, 0.036f, misch(c, vec3(1), k == 2 ? 0.75f : 0.25f), false, true, vec3(0, 0, 1), 1.f, Kind::Glow, 1.f); }
            for (int k = 0; k < 9; k++) { float a = float(k) / 9.f * 2.f * PI + 0.3f; vec3 d(std::cos(a), std::sin(a), 0); m.linie({ vec3(0, -0.20f, 0) + d * 0.155f, vec3(0, -0.20f, 0) + d * 0.215f }, 0.022f, c, false, true, vec3(0, 0, 1), 0.8f, Kind::Glow, 1.f); } });
    }
    m.hoch = 6.f;
}
void ding::schild(Modell& m) {
    for (int i = 0; i < 3; i++) { float y = 0.26f - 0.30f * float(i); m.platte({ { -1.f + 0.02f * float(i), y - 0.145f }, { 0.98f + 0.02f * float(i % 2), y - 0.14f }, { 1.f, y + 0.14f }, { -0.98f, y + 0.145f } }, -0.05f, 0.05f, i == 1 ? HELLHOLZ : Pigment(0xC48E56, 0xA87444, 0.35f, 0.08f), 1.5f); m.linie2({ { -0.98f, y - 0.147f }, { 0.98f, y - 0.143f } }, 0.05f, 0.022f, hex(0x5E3E28)); m.linie({ { -0.7f + 0.2f * float(i), y + 0.05f, 0.052f }, { 0.f, y + 0.07f, 0.052f }, { 0.6f, y + 0.04f, 0.052f } }, 0.014f, hex(0x8A5C36), false, true); }
    m.linie2({ { -0.99f, 0.41f }, { 0.99f, 0.41f } }, 0.05f, 0.03f, hex(0xF0CC92)); m.linie2({ { -0.99f, -0.48f }, { 0.99f, -0.48f } }, 0.05f, 0.03f, hex(0x7A5232));
    for (float x : { -0.80f, 0.80f }) { m.fein(0.045f, 0.2f, [&] { m.platte(eck(x - 0.05f, -0.42f, x + 0.05f, 0.34f), -0.09f, -0.05f, HOLZ, 90.f); }); m.punkt({ x, 0.32f, 0.055f }, 0.035f, hex(0x5A6078)); m.punkt({ x, -0.38f, 0.055f }, 0.026f, hex(0x5A6078)); for (int k = 0; k < 5; k++) m.mit(versetzt(vec3(x * (1.f - 0.02f * float(k)), 0.46f + 0.095f * float(k), 0)) * gedreht(0, k % 2 ? 80.f : 0.f, 0), [&] { m.rohr(raum(kreis({ 0, 0 }, 0.042f, 0.066f, 8), 0.f), 0.018f, 0.018f, STAHL, true); }); }
    static const uint32_t F[] = { 0xC8402E, 0xE8792A, 0x2E7A54, 0x2E68A8, 0x7A3E90, 0xC8402E }; static const char* D[] = { "B", "I", "L", "D", "E", "R" }; static const char* E[] = { "S", "K", "E", "T", "C", "H" }; const char* const (&B)[6] = sprache() == Sprache::Englisch ? E : D; const float gr = 0.46f; float ges = 0; for (auto s : B) ges += schrift::breite(s, gr) + 0.13f; float x = -ges * 0.5f + 0.065f;
    for (int i = 0; i < 6; i++) { float w = schrift::breite(B[i], gr); vec3 c = hex(F[i]); float y = -0.02f + (i % 2 ? 0.02f : -0.02f); m.text(B[i], { x + w * 0.5f, y, 0.052f }, gr, c, 0.092f); x += w + 0.13f; }
    m.linie({ { -0.62f, -0.36f, 0.056f }, { -0.2f, -0.40f, 0.056f }, { 0.2f, -0.35f, 0.056f }, { 0.62f, -0.39f, 0.056f } }, 0.05f, hex(0xF6E8C4), false, true); m.hoch = 7.f;
}
void ding::palette(Modell& m) {
    m.duenn = true;
    Umriss u; static const vec2 K[] = { { -0.95f, 0.05f }, { -0.72f, 0.50f }, { -0.20f, 0.72f }, { 0.40f, 0.66f }, { 0.86f, 0.34f }, { 0.98f, -0.10f }, { 0.76f, -0.44f }, { 0.44f, -0.42f }, { 0.22f, -0.28f }, { 0.04f, -0.42f }, { -0.18f, -0.64f }, { -0.60f, -0.62f }, { -0.88f, -0.34f } };
    int n = 13; for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) { float t = float(k) / 4.f; vec2 a = K[(i + n - 1) % n], b = K[i], c = K[(i + 1) % n], d = K[(i + 2) % n]; u.push_back(0.5f * (2.f * b + (c - a) * t + (2.f * a - 5.f * b + 4.f * c - d) * t * t + (3.f * b - a - 3.f * c + d) * t * t * t)); }
    Umriss loch = kreis({ 0.58f, -0.10f }, 0.15f, 0.115f, 16); m.platte(u, -0.035f, 0.035f, HELLHOLZ, 12.f, { loch }); m.linie2(u, 0.035f, 0.03f, hex(0xF0CC94), true); m.linie2(loch, 0.035f, 0.03f, hex(0x7A5230), true);
    for (int i = 0; i < 6; i++) m.linie({ { -0.75f + 0.12f * float(i), -0.45f + 0.12f * float(i), 0.037f }, { -0.3f + 0.12f * float(i), -0.40f + 0.13f * float(i), 0.037f }, { 0.1f + 0.1f * float(i), -0.20f + 0.10f * float(i), 0.037f } }, 0.012f, hex(0xA87C4A), false, true);
    static const uint32_t F[] = { 0xC8402E, 0xE8792A, 0xF0C03A, 0x4FA35A, 0x2F9AA0, 0x3A62B4, 0x7A4CA4, 0xF4EEE2 }; static const vec2 O[] = { { -0.74f, -0.08f }, { -0.60f, 0.28f }, { -0.30f, 0.50f }, { 0.06f, 0.54f }, { 0.42f, 0.44f }, { 0.72f, 0.20f }, { -0.64f, -0.40f }, { -0.30f, -0.46f } };
    for (int i = 0; i < 8; i++) { vec3 c = hex(F[i]); float R = 0.125f + 0.012f * float(i % 3); m.fein(0.045f, 0.14f, [&] { m.kugel(vec3(O[i], 0.045f), { R, R * 0.9f, 0.075f }, pig(c, misch(c, vec3(1), 0.25f), 0.25f, 0.05f)); m.kugel(vec3(O[i] + vec2(0.02f, 0.025f), 0.10f), { R * 0.5f, R * 0.45f, 0.05f }, pig(c, misch(c, vec3(1), 0.25f), 0.25f, 0.05f)); }); m.punkt(vec3(O[i] + vec2(-0.035f, 0.05f), 0.125f), 0.022f, misch(c, vec3(1), 0.75f)); }
    // in der Mitte wurde gemischt
    m.linie({ { -0.36f, 0.12f, 0.04f }, { -0.14f, 0.22f, 0.04f }, { 0.08f, 0.10f, 0.04f } }, 0.11f, hex(0xE0983A), false, true); m.linie({ { -0.34f, 0.f, 0.045f }, { -0.10f, 0.08f, 0.045f }, { 0.16f, -0.02f, 0.045f } }, 0.10f, hex(0x6E9A4A), false, true); m.linie({ { -0.28f, -0.13f, 0.04f }, { -0.08f, -0.06f, 0.04f }, { 0.12f, -0.14f, 0.04f } }, 0.10f, hex(0x4E7A9A), false, true);
    m.schau = gedreht(-24, 0, 0); m.hoch = 12.f;
}
void ding::lampe(Modell& m) {
    vec3 warm = hex(0xFFD488);
    m.dreh({ { 0.f, 0.f }, { 0.30f, 0.f }, { 0.31f, 0.03f }, { 0.22f, 0.07f }, { 0.06f, 0.10f }, { 0.035f, 0.16f } }, MESSING); m.dreh({ { 0.035f, 0.14f }, { 0.030f, 1.42f } }, MESSING, true); for (float y : { 0.55f, 0.98f }) m.mit(versetzt(vec3(0, y, 0)), [&] { m.fein(0.04f, 0.1f, [&] { m.dreh({ { 0.03f, -0.05f }, { 0.06f, 0.f }, { 0.03f, 0.05f } }, MESSING); }); });
    m.linie({ { -0.012f, 0.18f, 0.04f }, { -0.012f, 1.40f, 0.036f } }, 0.018f, hex(0xFFF0B8));
    // Schirm: Stoff, von innen beleuchtet
    Pigment st(0xE8A85A, 0xD88E48, 0.35f, 0.07f); m.dreh({ { 0.46f, 1.34f }, { 0.40f, 1.56f }, { 0.30f, 1.80f }, { 0.22f, 1.96f } }, st, true); m.dreh({ { 0.45f, 1.36f }, { 0.f, 1.44f } }, pig(warm, warm)); m.dreh({ { 0.22f, 1.95f }, { 0.f, 1.93f } }, pig(warm * 0.9f, warm * 0.8f));
    for (int i = 0; i < 44; i++) { float a = float(i) / 44.f * 2.f * PI, s = std::sin(a), c = std::cos(a); m.linie({ { s * 0.445f, 1.42f, c * 0.445f }, { s * 0.385f, 1.62f, c * 0.385f }, { s * 0.30f, 1.82f, c * 0.30f } }, 0.045f, i % 2 ? hex(0xFFC468) : hex(0xFFE0A0), false, true, { s, 0, c }, 0.72f, Kind::Glow, 1.f); }
    for (int i = 0; i < 8; i++) { float a = float(i) / 8.f * 2.f * PI, s = std::sin(a), c = std::cos(a); m.linie({ { s * 0.465f, 1.34f, c * 0.465f }, { s * 0.405f, 1.57f, c * 0.405f }, { s * 0.225f, 1.96f, c * 0.225f } }, 0.018f, hex(0xA85E34), false, true, { s, 0, c }); }
    m.linie(reif(0.465f, 1.345f), 0.045f, hex(0xB8502E), true, true); m.linie(reif(0.225f, 1.955f), 0.035f, hex(0xB8502E), true, true); for (int i = 0; i < 46; i++) { float a = float(i) / 46.f * 2.f * PI; vec3 p(std::sin(a) * 0.465f, 1.33f, std::cos(a) * 0.465f); m.linie({ p, p - vec3(0, 0.085f, 0) }, 0.020f, i % 2 ? hex(0xD87A48) : hex(0xF0B878), false, true, { std::sin(a), 0, std::cos(a) }); }      // Fransen
    m.linie({ { 0.14f, 1.36f, 0.10f }, { 0.14f, 1.12f, 0.11f } }, 0.012f, hex(0xE8D8B0)); m.punkt({ 0.14f, 1.10f, 0.11f }, 0.028f, ROT);
    // Flicken auf dem Schirm, Kabel am Boden
    m.mit(gedreht(0, 24, 0) * versetzt(vec3(0, 1.58f, 0.415f)) * gedreht(-14, 0, 6), [&] { m.fein(0.04f, 0.12f, [&] { m.platte(eck(-0.08f, -0.08f, 0.08f, 0.08f), 0.f, 0.015f, Pigment(0x6E94A8, 0x5A7E94, 0.3f)); }); for (int i = 0; i < 3; i++) for (float s : { -1.f, 1.f }) { float t = -0.05f + 0.05f * float(i); m.linie({ { t, s * 0.06f, 0.016f }, { t, s * 0.105f, 0.016f } }, 0.014f, GLANZ); m.linie({ { s * 0.06f, t, 0.016f }, { s * 0.105f, t, 0.016f } }, 0.014f, GLANZ); } });
    m.rohr({ { -0.28f, 0.03f, 0 }, { -0.44f, 0.02f, 0.06f }, { -0.50f, 0.02f, 0.18f }, { -0.36f, 0.02f, 0.26f } }, 0.016f, 0.016f, GUMMI); m.hoch = 9.f;
}
void ding::staffelei(Modell& m) {
    auto latte = [&](vec3 a, vec3 c, float b) { m.fein(0.045f, 0.3f, [&] { vec3 d = glm::normalize(c - a), x = glm::normalize(glm::cross(d, vec3(0, 0, 1))), z = glm::cross(x, d); mat4 M(vec4(x, 0), vec4(d, 0), vec4(z, 0), vec4((a + c) * 0.5f, 1)); m.mit(M, [&] { m.quader(vec3(0), { b, glm::distance(a, c) * 0.5f, b * 0.7f }, HELLHOLZ, hex(0xF0CC94), 0.012f, true); }); }); };
    latte({ -0.56f, 0.f, 0.22f }, { -0.09f, 1.86f, -0.14f }, 0.034f); latte({ 0.56f, 0.f, 0.22f }, { 0.09f, 1.86f, -0.14f }, 0.034f); latte({ 0.f, 0.f, -0.72f }, { 0.f, 1.78f, -0.18f }, 0.030f); latte({ -0.42f, 0.58f, 0.12f }, { 0.42f, 0.58f, 0.12f }, 0.028f); latte({ 0.f, 0.56f, 0.10f }, { 0.f, 2.0f, -0.16f }, 0.030f);
    m.quader({ 0, 0.66f, 0.17f }, { 0.58f, 0.028f, 0.085f }, HOLZ, hex(0xDCA868), 0.016f); m.quader({ 0, 1.66f, -0.04f }, { 0.09f, 0.035f, 0.07f }, HOLZ, hex(0xDCA868), 0.014f);
    // Leinwand mit angefangenem Bild
    m.mit(versetzt(vec3(0, 1.17f, 0.09f)) * gedreht(-9.f, 0, 0), [&] {
        m.platte(eck(-0.62f, -0.47f, 0.62f, 0.47f), -0.03f, 0.03f, Pigment(0xF2ECE0, 0xE2DACC, 0.3f, 0.03f), 4.f); const float z = 0.034f; auto L = [&](std::initializer_list<vec2> p, float w, uint32_t c) { m.linie2(p, z, w, hex(c), false, true); };
        for (int i = 0; i < 5; i++) L({ { -0.52f + 0.03f * float(i), 0.36f - 0.055f * float(i) }, { -0.1f, 0.39f - 0.055f * float(i) }, { 0.30f + 0.04f * float(i % 3), 0.35f - 0.055f * float(i) } }, 0.06f, i < 2 ? 0x4E76B0 : i < 4 ? 0xE8A04A : 0xF0C468);
        for (int i = 0; i < 7; i++) L({ { -0.48f + 0.075f * float(i), -0.34f }, { -0.47f + 0.075f * float(i), -0.02f + 0.05f * float(i % 3) } }, 0.07f, i % 2 ? 0xB0482E : 0xC86040); L({ { 0.16f, -0.34f }, { 0.17f, 0.12f } }, 0.075f, 0x8E3A34); m.punkt({ 0.38f, 0.20f, z }, 0.085f, hex(0xF2D25A));
        L({ { 0.24f, -0.34f }, { 0.36f, -0.10f }, { 0.52f, -0.34f } }, 0.020f, 0x5A5668); L({ { -0.54f, -0.36f }, { 0.f, -0.37f }, { 0.55f, -0.36f } }, 0.024f, 0x5A5668); });
    m.linie({ { -0.30f, 0.71f, 0.24f }, { -0.14f, 0.71f, 0.24f } }, 0.045f, ROT); m.linie({ { -0.08f, 0.71f, 0.24f }, { 0.06f, 0.71f, 0.235f } }, 0.045f, hex(0x3E7EC0)); m.linie({ { 0.12f, 0.71f, 0.24f }, { 0.24f, 0.71f, 0.24f } }, 0.045f, hex(0xF0C03A)); m.hoch = 7.f;
}
void ding::regal(Modell& m) {
    const float B = 0.68f, H = 2.f, Z = 0.22f; vec3 ka = hex(0xE8BC80);
    m.quader({ 0, H * 0.5f, -Z - 0.01f }, { B, H * 0.5f, 0.015f }, Pigment(0x7E5636, 0x6E4A30, 0.35f, 0.06f), vec3(0), 0.03f, true); for (float s : { -1.f, 1.f }) m.quader({ s * B, H * 0.5f, 0 }, { 0.035f, H * 0.5f, Z }, HOLZ, ka, 0.018f, true);
    static const float Y[] = { 0.10f, 0.56f, 1.02f, 1.50f, 1.97f }; for (float y : Y) m.quader({ 0, y, 0 }, { B, 0.028f, Z }, HOLZ, ka, 0.018f);
    static const uint32_t F[] = { 0xC8402E, 0xF0C03A, 0x4FA35A, 0x7A4CA4, 0x2F9AA0, 0xE8792A, 0x3A62B4, 0xF08ABE };
    auto glas = [&](float x, float y, float z, float R, float h, vec3 c, bool deckel) { m.mit(versetzt(vec3(x, y + 0.03f, z)), [&] { m.fein(0.05f, 0.18f, [&] { m.dreh({ { 0.f, 0.f }, { R, 0.f }, { R, h * 0.70f } }, pig(c, misch(c, vec3(1), 0.2f), 0.3f)); m.dreh({ { R, h * 0.70f }, { R, h * 0.86f }, { R * 0.82f, h * 0.92f } }, Pigment(0xC8DCE4, 0xAEC6D4, 0.3f)); if (deckel) m.dreh({ { R * 0.9f, h * 0.90f }, { R * 0.9f, h * 1.06f }, { 0.f, h * 1.07f } }, STAHL); else m.dreh({ { R * 0.82f, h * 0.92f }, { 0.f, h * 0.72f } }, pig(c, c * 0.8f)); }); m.linie({ { -R * 0.55f, h * 0.10f, R * 0.86f }, { -R * 0.55f, h * 0.80f, R * 0.86f } }, 0.020f, misch(c, vec3(1), 0.7f)); }); };
    for (int i = 0; i < 4; i++) glas(-0.48f + 0.32f * float(i), Y[2], 0.04f, 0.125f, 0.32f, hex(F[i]), i != 2); for (int i = 0; i < 4; i++) if (i != 1) glas(-0.48f + 0.31f * float(i), Y[1], 0.04f, 0.115f, 0.28f, hex(F[4 + i]), i != 3);
    // Pinselglas
    m.mit(versetzt(vec3(-0.42f, Y[3] + 0.03f, 0.05f)), [&] { m.dreh({ { 0.f, 0.f }, { 0.095f, 0.f }, { 0.105f, 0.20f }, { 0.f, 0.17f } }, Pigment(0xE8DCC4, 0xD0C2A8, 0.3f)); for (int i = 0; i < 5; i++) { vec3 a(-0.04f + 0.02f * float(i), 0.14f, 0), c(-0.12f + 0.06f * float(i), 0.34f + 0.02f * float(i % 2), 0.02f * float(i % 3)); m.rohr({ a, c }, 0.012f, 0.012f, HELLHOLZ); m.linie({ c, c + (c - a) * 0.35f }, 0.034f, hex(F[(i * 3) % 8])); } });
    for (int i = 0; i < 5; i++) { float h = 0.28f + 0.03f * float((i * 2) % 3); m.mit(versetzt(vec3(-0.04f + 0.085f * float(i), Y[3] + 0.03f, 0.02f)) * gedreht(0, 0, i == 4 ? -9.f : 0.f), [&] { m.quader({ 0, h * 0.5f, 0 }, { 0.038f, h * 0.5f, 0.14f }, pig(hex(F[(i * 5 + 1) % 8]) * 0.8f, hex(F[(i * 5 + 1) % 8]) * 0.65f), vec3(0), 0.03f, true); m.linie2({ { -0.022f, h * 0.75f }, { 0.022f, h * 0.75f } }, 0.142f, 0.026f, hex(0xF0E4C4)); }); }
    // unten Karton und Papierrollen
    m.quader({ -0.30f, Y[0] + 0.18f, 0.02f }, { 0.27f, 0.15f, 0.17f }, Pigment(0xC89C64, 0xB08650, 0.3f), hex(0x8A6238), 0.018f); m.linie2({ { -0.56f, Y[0] + 0.24f }, { -0.04f, Y[0] + 0.24f } }, 0.195f, 0.05f, hex(0xE6D2A0)); m.text("Reste", { -0.30f, Y[0] + 0.12f, 0.192f }, 0.10f, hex(0x4A3426), 0.018f);
    for (int i = 0; i < 3; i++) { float x = 0.20f + 0.17f * float(i % 2) + 0.085f * float(i / 2), y = Y[0] + 0.115f + 0.15f * float(i / 2); m.mit(versetzt(vec3(x, y, 0)) * gedreht(90, 0, 0), [&] { m.fein(0.045f, 0.2f, [&] { m.dreh({ { 0.f, -0.18f }, { 0.082f, -0.18f }, { 0.082f, 0.20f }, { 0.03f, 0.20f }, { 0.f, 0.17f } }, Pigment(0xF0E8D8, 0xDCD2C0, 0.3f)); }); }); m.linie(raum(kreis({ x, y }, 0.048f, 0.048f, 10), 0.202f), 0.014f, hex(0xA09480), true, true); }
    m.hoch = 8.f;
}
void ding::ofen(Modell& m) {
    Pigment ei(0x6A6C84, 0x565870, 0.35f, 0.08f), rost(0xA85E3C, 0x8A4A34, 0.4f); vec3 li = hex(0xA8AEC8); const float z = 0.36f;
    for (float x : { -0.36f, 0.36f }) for (float q : { -0.24f, 0.24f }) m.rohr({ { x, 0.18f, q }, { x * 1.12f, 0.08f, q * 1.1f }, { x * 1.2f, 0.f, q * 1.2f } }, 0.055f, 0.04f, ei);
    m.quader({ 0, 0.60f, 0 }, { 0.46f, 0.42f, 0.34f }, ei, li, 0.022f, true); m.quader({ 0, 1.05f, 0 }, { 0.53f, 0.04f, 0.40f }, Pigment(0x7C7E98, 0x666882, 0.35f), li, 0.024f); m.quader({ 0, 0.19f, 0 }, { 0.50f, 0.035f, 0.38f }, ei, li, 0.02f);
    // Feuertuer mit Glut
    m.platte(eck(-0.32f, 0.44f, 0.32f, 0.92f, 0.08f), 0.34f, z + 0.03f, Pigment(0x585A72, 0x4A4C62, 0.35f), 85.f); m.linie2(eck(-0.32f, 0.44f, 0.32f, 0.92f, 0.08f), z + 0.03f, 0.026f, li, true); m.platte(eck(-0.23f, 0.53f, 0.23f, 0.83f, 0.06f), z + 0.03f, z + 0.036f, Pigment(0xE8722A, 0xD0502A, 0.4f), 80.f);
    for (int i = 0; i < 34; i++) { float x = m.r.sym(0.20f), h = 0.10f + 0.13f * m.r.f() * (1.f - std::abs(x) * 2.2f); m.linie({ { x, 0.55f, z + 0.045f }, { x + m.r.sym(0.03f), 0.55f + h * 0.5f, z + 0.045f }, { x * 0.8f, 0.55f + h, z + 0.045f } }, 0.045f, i % 3 == 0 ? hex(0xFFE890) : i % 3 == 1 ? hex(0xFFA83C) : hex(0xF2602C), false, true, vec3(0, 0, 1), 0.95f, Kind::Glow, 1.f); }
    for (float x : { -0.115f, 0.f, 0.115f }) m.linie2({ { x, 0.54f }, { x, 0.82f } }, z + 0.055f, 0.026f, hex(0x5A5C74)); m.rohr({ { 0.27f, 0.62f, z + 0.03f }, { 0.27f, 0.62f, z + 0.09f }, { 0.27f, 0.74f, z + 0.09f } }, 0.022f, 0.028f, MESSING);
    m.platte(eck(-0.32f, 0.26f, 0.32f, 0.38f, 0.03f), 0.34f, z + 0.02f, ei, 3.f); m.linie2(eck(-0.32f, 0.26f, 0.32f, 0.38f, 0.03f), z + 0.02f, 0.020f, li, true); m.punkt({ 0, 0.32f, z + 0.04f }, 0.032f, MESSING.second); for (int i = 0; i < 4; i++) if (i != 1 && i != 2) m.linie2({ { -0.24f + 0.14f * float(i), 0.32f }, { -0.17f + 0.14f * float(i), 0.32f } }, z + 0.025f, 0.022f, hex(0xF08A3C));
    // Rohr mit Manschette und Rost, Kessel oben drauf
    m.dreh({ { 0.15f, 1.08f }, { 0.16f, 1.12f }, { 0.115f, 1.14f }, { 0.115f, 2.f }, { 0.f, 2.f } }, ei, true, [rost](float u, float v, vec3 c) { return noise2(u * 6.f, v * 11.f, 8u) > 0.66f ? misch(c, rost.main, 0.7f) : c; }); for (float y : { 1.45f, 1.78f }) m.mit(versetzt(vec3(0, y, 0)), [&] { m.fein(0.05f, 0.2f, [&] { m.dreh({ { 0.12f, -0.035f }, { 0.138f, -0.025f }, { 0.138f, 0.025f }, { 0.12f, 0.035f } }, Pigment(0x868AA6, 0x74789A, 0.3f)); }); });
    m.linie({ { -0.045f, 1.16f, 0.11f }, { -0.045f, 1.97f, 0.11f } }, 0.022f, hex(0xC4CAE0));
    m.mit(versetzt(vec3(0.33f, 1.09f, 0.14f)), [&] { Pigment em(0x4E88B0, 0x3E7098, 0.3f, 0.06f); m.fein(0.045f, 0.16f, [&] { m.dreh({ { 0.f, 0.f }, { 0.13f, 0.f }, { 0.145f, 0.05f }, { 0.12f, 0.15f }, { 0.07f, 0.19f }, { 0.f, 0.20f } }, em); m.rohr({ { 0.12f, 0.06f, 0 }, { 0.20f, 0.11f, 0 }, { 0.225f, 0.17f, 0 } }, 0.032f, 0.020f, em); m.rohr({ { -0.10f, 0.16f, 0 }, { -0.07f, 0.29f, 0 }, { 0.07f, 0.29f, 0 }, { 0.10f, 0.16f, 0 } }, 0.016f, 0.016f, GUMMI); }); m.punkt({ 0, 0.215f, 0 }, 0.022f, hex(0xF0E4C8), { 0, 1, 0 }); });
    m.hoch = 11.f;
}
void ding::sofa(Modell& m) {
    Pigment st(0x9A5A72, 0xAE6E80, 0.35f, 0.08f), hell(0xB47688, 0xA2647A, 0.35f, 0.07f), fuss(0x7A5030, 0x64402A, 0.3f);
    Sdf s; s.box({ 0, 0.27f, 0 }, { 0.92f, 0.15f, 0.36f }, 0.05f, 0, 0.02f).box({ 0, 0.62f, -0.30f }, { 0.86f, 0.34f, 0.13f }, 0.11f, 0, 0.03f, { -8, 0, 0 }).ball({ 0, 0.94f, -0.35f }, { 0.60f, 0.09f, 0.11f }, 0, 0.10f); for (float x : { -0.89f, 0.89f }) s.box({ x, 0.40f, 0.f }, { 0.11f, 0.27f, 0.37f }, 0.09f, 0, 0.03f).cone({ x, 0.64f, -0.28f }, { x, 0.64f, 0.29f }, 0.125f, 0.125f, 0, 0.03f);
    m.b.form(s, { st }, 0.036f, 330.f, 0.22f, 0.062f); Sdf k; for (float x : { -0.385f, 0.385f }) k.box({ x, 0.465f - (x < 0 ? 0.02f : 0.f), 0.07f }, { 0.375f, 0.085f, 0.32f }, 0.07f, 0, 0.002f); m.b.form(k, { hell }, 0.032f, 330.f, 0.22f, 0.062f, mat4(1), [](vec3, vec3 n) { return std::abs(n.y) > 0.6f ? vec3(1, 0, 0.1f) : vec3(1, 0.05f, 0); });
    for (float x : { -0.82f, 0.82f }) for (float z : { -0.28f, 0.30f }) m.mit(versetzt(vec3(x, 0, z)), [&] { m.fein(0.04f, 0.12f, [&] { m.dreh({ { 0.f, 0.f }, { 0.035f, 0.f }, { 0.055f, 0.14f } }, fuss); }); });
    vec3 tief = hex(0x5E3048), li = hex(0xD8A0AC); m.linie({ { 0, 0.55f, 0.36f }, { 0, 0.54f, 0.02f }, { 0, 0.56f, -0.14f } }, 0.03f, tief, false, true, { 0, 1, .3f }); m.linie({ { 0, 0.54f, 0.395f }, { 0, 0.40f, 0.395f } }, 0.03f, tief); m.linie({ { -0.76f, 0.375f, 0.39f }, { 0.f, 0.365f, 0.40f }, { 0.76f, 0.375f, 0.39f } }, 0.03f, tief, false, true);
    for (float x : { -0.89f, 0.89f }) { m.linie(raum(kreis({ x, 0.64f }, 0.095f, 0.095f, 12), 0.425f), 0.022f, li, true, true); m.punkt({ x, 0.64f, 0.43f }, 0.03f, li); m.linie({ { x, 0.52f, 0.385f }, { x, 0.18f, 0.375f } }, 0.018f, li); }
    for (int i = 0; i < 5; i++) for (int j = 0; j < 2; j++) { float x = -0.60f + 0.30f * float(i), y = 0.66f + 0.16f * float(j); vec3 h; if (s.ray({ x, y, 0.6f }, { 0, 0, -1 }, 2.f, h)) { m.punkt(h + vec3(0, 0, 0.01f), 0.026f, tief); m.linie({ h + vec3(0.02f, 0.02f, 0.01f), h + vec3(0.06f, 0.055f, 0.01f) }, 0.016f, tief); m.linie({ h + vec3(-0.02f, 0.02f, 0.01f), h + vec3(-0.06f, 0.055f, 0.01f) }, 0.016f, tief); } }
    // Flicken, Feder und ein gebluemtes Kissen
    m.mit(versetzt(vec3(-0.46f, 0.27f, 0.365f)) * gedreht(0, 0, 7), [&] { m.fein(0.045f, 0.16f, [&] { m.platte(eck(-0.12f, -0.085f, 0.12f, 0.085f), 0.f, 0.015f, Pigment(0x6E94A8, 0x5A7E94, 0.3f), 40.f); }); for (int i = 0; i < 4; i++) for (float q : { -1.f, 1.f }) { float t = -0.09f + 0.06f * float(i); m.linie({ { t, q * 0.065f, 0.018f }, { t, q * 0.115f, 0.018f } }, 0.016f, GLANZ); } });
    Weg fe; for (int i = 0; i <= 40; i++) { float a = float(i) / 40.f * 5.f * 2.f * PI, y = 0.55f + 0.20f * float(i) / 40.f; fe.push_back({ -0.30f + 0.04f * float(i) / 40.f + std::sin(a) * 0.045f, y, 0.20f + std::cos(a) * 0.045f }); } m.rohr(fe, 0.013f, 0.013f, STAHL); m.linie({ { -0.38f, 0.565f, 0.24f }, { -0.30f, 0.57f, 0.27f }, { -0.22f, 0.565f, 0.23f } }, 0.03f, hex(0xF0E4C8), false, true, { 0, 1, 0 });
    Sdf ki; ki.box({ 0, 0, 0 }, { 0.22f, 0.20f, 0.075f }, 0.07f, 0); mat4 K = versetzt(vec3(0.56f, 0.72f, -0.04f)) * gedreht(-18, -14, 14); m.b.form(ki, { Pigment(0xF0D080, 0xE4BE64, 0.3f, 0.05f) }, 0.026f, 500.f, 0.16f, 0.05f, K); m.mit(K, [&] { for (vec2 p : { vec2(-0.10f, 0.08f), vec2(0.09f, 0.10f), vec2(0.f, -0.02f), vec2(-0.11f, -0.10f), vec2(0.11f, -0.09f) }) { for (int i = 0; i < 5; i++) { float a = float(i) * 1.257f; m.punkt(vec3(p + vec2(std::cos(a), std::sin(a)) * 0.034f, 0.085f), 0.019f, hex(0xD8503C)); } m.punkt(vec3(p, 0.095f), 0.015f, GLANZ); } });
    m.hoch = 14.f;
}
void ding::bauplan(Modell& m) {
    m.duenn = true;
    Pigment bl(0x2E5E9C, 0x3A6EB0, 0.35f, 0.05f), ru(0xD8E0EC, 0xC0CCDE, 0.3f); vec3 w = hex(0xE8F2FF);
    m.verzug = [](vec3 p) { return p + vec3(0, 0, 0.10f * p.x * p.x - 0.04f); }; m.platte(eck(-0.86f, -0.64f, 0.86f, 0.64f), -0.015f, 0.015f, bl, 3.f); const float z = 0.017f;
    auto L = [&](std::initializer_list<vec2> p, float d = 0.024f, bool zu = false) { m.linie2(p, z, d, w, zu); };
    for (int i = 0; i < 9; i++) m.linie2({ { -0.78f, -0.56f + 0.14f * float(i) }, { 0.78f, -0.56f + 0.14f * float(i) } }, z, 0.009f, hex(0x6E9CD0)); for (int i = 0; i < 11; i++) m.linie2({ { -0.76f + 0.152f * float(i), -0.58f }, { -0.76f + 0.152f * float(i), 0.58f } }, z, 0.009f, hex(0x6E9CD0));
    // Halle mit Saegezahndach, Schornstein und dem Kessel darunter
    L({ { -0.62f, -0.18f }, { -0.62f, 0.12f }, { -0.42f, 0.30f }, { -0.42f, 0.12f }, { -0.20f, 0.30f }, { -0.20f, 0.12f }, { 0.02f, 0.30f }, { 0.02f, 0.12f }, { 0.24f, 0.30f }, { 0.24f, -0.18f } }, 0.032f, true); L({ { 0.32f, -0.18f }, { 0.35f, 0.50f }, { 0.47f, 0.50f }, { 0.50f, -0.18f } }, 0.030f, true); L({ { -0.72f, -0.18f }, { 0.68f, -0.18f } }, 0.036f); for (int i = 0; i < 3; i++) L({ { -0.52f + 0.20f * float(i), -0.10f }, { -0.40f + 0.20f * float(i), -0.10f }, { -0.40f + 0.20f * float(i), 0.04f }, { -0.52f + 0.20f * float(i), 0.04f } }, 0.018f, true);
    m.linie(raum(kreis({ -0.18f, -0.38f }, 0.17f, 0.13f, 14), z), 0.036f, hex(0xF2684A), true, true); m.linie2({ { -0.18f, -0.25f }, { -0.18f, -0.18f } }, z, 0.026f, hex(0xF2684A)); m.text("?", { -0.18f, -0.38f, z }, 0.15f, hex(0xF6A088), 0.03f); m.text("HALLE ROT", { 0.42f, -0.36f, z + 0.02f }, 0.095f, w, 0.018f); L({ { 0.12f, -0.47f }, { 0.72f, -0.47f } }, 0.014f); L({ { -0.62f, 0.44f }, { 0.24f, 0.44f } }, 0.014f); L({ { -0.62f, 0.40f }, { -0.62f, 0.48f } }, 0.014f); L({ { 0.24f, 0.40f }, { 0.24f, 0.48f } }, 0.014f); m.text("42 m", { -0.19f, 0.51f, z }, 0.075f, w, 0.014f);
    m.verzug = {}; for (float s : { -1.f, 1.f }) { m.mit(versetzt(vec3(s * 0.92f, 0, 0.09f)), [&] { m.dreh({ { 0.f, -0.66f }, { 0.055f, -0.66f }, { 0.10f, -0.65f }, { 0.10f, 0.65f }, { 0.055f, 0.66f }, { 0.f, 0.64f } }, ru, true); for (float y : { -0.665f, 0.665f }) { Weg sp; for (int i = 0; i < 14; i++) { float a = float(i) * 0.75f, R = 0.10f - 0.0065f * float(i); sp.push_back({ std::sin(a) * R, y, std::cos(a) * R }); } m.linie(sp, 0.016f, hex(0x4A78B4), false, true, { 0, y > 0 ? 1.f : -1.f, 0 }); } m.linie({ { -s * 0.03f, -0.60f, 0.10f }, { -s * 0.03f, 0.60f, 0.10f } }, 0.03f, GLANZ); }); }
    m.schau = gedreht(-10, 0, 3); m.hoch = 12.f;
}
void ding::teller(Modell& m) {
    Pigment po(0xF2EEE4, 0xDCDAE0, 0.3f, 0.03f); vec3 bl = hex(0x3E68A8);
    m.verzug = [](vec3 p) { float a = std::atan2(p.x, p.z), R = std::hypot(p.x, p.z); float k = std::exp(-(a - 0.75f) * (a - 0.75f) * 90.f) * smooth01(0.80f, 1.f, R); return p * vec3(1.f - 0.11f * k, 1, 1.f - 0.11f * k); };      // Ecke ab
    m.dreh({ { 0.f, -0.10f }, { 0.48f, -0.10f }, { 0.52f, -0.13f }, { 0.58f, -0.09f }, { 0.96f, 0.10f }, { 1.f, 0.13f }, { 0.97f, 0.15f }, { 0.66f, 0.03f }, { 0.58f, -0.03f }, { 0.f, -0.045f } }, po);
    m.linie(reif(0.955f, 0.165f, 0, 0, 26), 0.045f, bl, true, true, { 0, 1, 0 }); m.linie(reif(0.68f, 0.06f, 0, 0, 22), 0.022f, bl, true, true, { 0, 1, 0 });
    for (int i = 0; i < 14; i++) { float a = float(i) / 14.f * 2.f * PI; auto q = [&](float w, float R) { return vec3(std::sin(a + w) * R, 0.06f + (R - 0.68f) * 0.40f + 0.015f, std::cos(a + w) * R); }; for (float s : { -1.f, 1.f }) m.linie({ q(0, 0.75f), q(s * 0.10f, 0.82f), q(s * 0.03f, 0.89f) }, 0.032f, i % 2 ? bl : hex(0xC8503E), false, true, { 0, 1, 0 }); m.punkt(q(0, 0.83f), 0.022f, hex(0xF0C03A), { 0, 1, 0 }); }
    for (int i = 0; i < 5; i++) { float a = 2.0f + 0.35f * float(i); m.linie({ { std::sin(a) * 0.30f, -0.03f, std::cos(a) * 0.30f }, { std::sin(a + 0.3f) * 0.42f, -0.03f, std::cos(a + 0.3f) * 0.42f }, { std::sin(a + 0.7f) * 0.36f, -0.03f, std::cos(a + 0.7f) * 0.36f } }, 0.05f, hex(0xE0A04A), false, true, { 0, 1, 0 }); }      // Suppenrest
    // Loeffel
    Pigment loe(0xB4BECE, 0x98A2B6, 0.35f, 0.06f); m.fein(0.04f, 0.16f, [&] { m.mit(versetzt(vec3(-0.17f, 0.035f, 0.20f)) * gedreht(0, -40, 0), [&] { m.kugel({ 0, 0, 0 }, { 0.15f, 0.05f, 0.21f }, loe); }); m.rohr({ { -0.05f, 0.05f, 0.05f }, { 0.08f, 0.10f, -0.10f }, { 0.40f, 0.17f, -0.48f }, { 0.64f, 0.23f, -0.76f } }, 0.034f, 0.046f, loe); });
    m.linie({ { -0.24f, 0.09f, 0.14f }, { -0.16f, 0.10f, 0.12f }, { -0.10f, 0.09f, 0.18f } }, 0.028f, GLANZ, false, true, { 0, 1, 0 }); m.linie({ { 0.04f, 0.085f, -0.03f }, { 0.58f, 0.235f, -0.65f } }, 0.018f, GLANZ, false, true, { 0, 1, 0 }); m.linie({ { -0.22f, -0.02f, 0.24f }, { -0.06f, -0.02f, 0.26f }, { 0.10f, -0.01f, 0.08f } }, 0.03f, hex(0xA8A4B8), false, true, { 0, 1, 0 });
    m.hoch = 42.f;
}
void ding::wagenrad(Modell& m) {
    Pigment ei(0x74788E, 0x5E6278, 0.35f, 0.08f), rost(0xA85E3C, 0x8A4A34); auto ring = [&](float ri, float ra, float z, const Pigment& p, const Ton& t) { m.mit(gedreht(90, 0, 0), [&] { m.dreh({ { ri, -z }, { ra, -z }, { ra, z }, { ri, z }, { ri, -z } }, p, false, t); }); };
    ring(0.93f, 1.0f, 0.105f, ei, [rost](float u, float v, vec3 c) { return noise2(u * 14.f, v * 5.f, 2u) > 0.62f ? misch(c, rost.main, 0.7f) : c; }); ring(0.76f, 0.93f, 0.085f, HOLZ, {});
    for (int i = 0; i < 10; i++) { float a = float(i) / 10.f * 2.f * PI + 0.2f; bool neu = i == 3; m.mit(gedreht(0, 0, a * 180.f / PI), [&] { m.fein(0.055f, 0.3f, [&] { m.rohr({ { 0, 0.18f, 0 }, { 0, 0.48f, 0 }, { 0, 0.79f, 0 } }, 0.070f, 0.052f, neu ? Pigment(0xF0CC8A, 0xE0B872, 0.3f, 0.05f) : HOLZ); }); m.linie({ { -0.025f, 0.24f, 0.065f }, { -0.02f, 0.75f, 0.052f } }, 0.020f, neu ? GLANZ : hex(0xE0AC70)); }); }      // eine Speiche ist neu
    for (int i = 0; i < 5; i++) { float a = float(i) / 5.f * 2.f * PI + 0.5f; vec3 d(std::cos(a), std::sin(a), 0); m.linie({ d * 0.77f + vec3(0, 0, 0.09f), d * 0.92f + vec3(0, 0, 0.09f) }, 0.022f, hex(0x5E3E28)); }
    m.linie(raum(kreis({ 0, 0 }, 0.775f, 0.775f, 22), 0.088f), 0.022f, hex(0x6A462C), true, true); m.linie(raum(kreis({ 0, 0 }, 0.965f, 0.965f, 24), 0.108f), 0.030f, hex(0xB4BAD0), true, true); for (int i = 0; i < 10; i++) { float a = float(i) / 10.f * 2.f * PI; m.punkt({ std::cos(a) * 0.85f, std::sin(a) * 0.85f, 0.092f }, 0.026f, hex(0xB4BAD0)); }
    m.mit(gedreht(90, 0, 0), [&] { m.dreh({ { 0.f, -0.17f }, { 0.17f, -0.17f }, { 0.22f, -0.08f }, { 0.22f, 0.08f }, { 0.17f, 0.17f }, { 0.14f, 0.19f } }, Pigment(0x9A6A40, 0x84582F, 0.35f)); m.dreh({ { 0.14f, 0.18f }, { 0.13f, 0.27f }, { 0.09f, 0.29f }, { 0.f, 0.29f } }, ei); }); m.linie(raum(kreis({ 0, 0 }, 0.195f, 0.195f, 12), 0.15f), 0.030f, hex(0xB4BAD0), true, true); m.linie(raum(kreis({ 0, 0 }, 0.08f, 0.08f, 10), 0.295f), 0.020f, hex(0xD0D6E8), true, true);
    m.schau = gedreht(0, -12, 0); m.hoch = 8.f;
}
void ding::wasserhahn(Modell& m) {
    Pigment ch(0xB8C2D2, 0x98A4BA, 0.35f, 0.07f);
    m.mit(versetzt(vec3(0, 0.05f, -0.62f)) * gedreht(90, 0, 0), [&] { m.dreh({ { 0.f, -0.16f }, { 0.34f, -0.16f }, { 0.36f, -0.12f }, { 0.26f, -0.03f }, { 0.17f, 0.f }, { 0.16f, 0.34f } }, ch); });      // Wandrosette
    m.rohr({ { 0, 0.05f, -0.34f }, { 0, 0.05f, 0.02f }, { 0, 0.07f, 0.34f }, { 0, 0.02f, 0.62f }, { 0, -0.18f, 0.76f }, { 0, -0.42f, 0.78f } }, 0.175f, 0.135f, ch); m.mit(versetzt(vec3(0, -0.48f, 0.78f)), [&] { m.dreh({ { 0.f, -0.06f }, { 0.15f, -0.06f }, { 0.175f, -0.03f }, { 0.175f, 0.06f }, { 0.14f, 0.09f } }, MESSING); });
    m.mit(versetzt(vec3(0, 0.05f, -0.02f)), [&] { m.dreh({ { 0.20f, 0.02f }, { 0.22f, 0.14f }, { 0.19f, 0.22f }, { 0.19f, 0.30f }, { 0.13f, 0.34f }, { 0.075f, 0.38f }, { 0.075f, 0.58f } }, ch); });
    // Kreuzgriff mit rotem Punkt
    m.mit(versetzt(vec3(0, 0.68f, -0.02f)) * gedreht(0, 32, 0), [&] { for (int i = 0; i < 4; i++) m.mit(gedreht(0, 90.f * float(i), 0), [&] { m.rohr({ { 0, 0, 0.06f }, { 0, 0.01f, 0.38f } }, 0.065f, 0.082f, ch); m.kugel({ 0, 0.01f, 0.42f }, vec3(0.098f), ch); }); m.dreh({ { 0.f, -0.10f }, { 0.13f, -0.08f }, { 0.155f, 0.f }, { 0.13f, 0.09f }, { 0.f, 0.12f } }, ch); m.dreh({ { 0.10f, 0.115f }, { 0.08f, 0.145f }, { 0.f, 0.155f } }, Pigment(0xD0402E, 0xB83428, 0.3f)); });
    m.linie({ { -0.09f, 0.18f, 0.12f }, { -0.09f, 0.18f, 0.36f }, { -0.08f, 0.12f, 0.64f }, { -0.07f, -0.10f, 0.86f }, { -0.06f, -0.36f, 0.89f } }, 0.04f, GLANZ, false, true, { -.5f, .5f, .7f }); m.linie({ { -0.12f, 0.12f, 0.17f }, { -0.11f, 0.32f, 0.16f } }, 0.035f, GLANZ);
    m.linie({ { 0.11f, 0.0f, 0.20f }, { 0.11f, -0.04f, 0.50f }, { 0.10f, -0.22f, 0.66f } }, 0.03f, hex(0x5E6884), false, true, { .8f, -.3f, .4f }); for (int i = 0; i < 3; i++) m.linie({ { -0.14f + 0.05f * float(i), -0.02f - 0.05f * float(i), 0.52f + 0.07f * float(i) }, { -0.13f + 0.05f * float(i), -0.10f - 0.05f * float(i), 0.60f + 0.05f * float(i) } }, 0.026f, hex(0x7EB0A0));      // Kalk
    // ein Tropfen haengt immer dran
    m.fein(0.045f, 0.12f, [&] { m.mit(versetzt(vec3(0, -0.76f, 0.78f)), [&] { m.dreh({ { 0.f, -0.10f }, { 0.06f, -0.08f }, { 0.08f, -0.02f }, { 0.05f, 0.07f }, { 0.f, 0.17f } }, Pigment(0x5EB4E8, 0x86CCF4, 0.3f, 0.04f)); }); }); m.punkt({ -0.025f, -0.77f, 0.865f }, 0.020f, GLANZ);
    m.schau = gedreht(0, 62, 0); m.hoch = 13.f;
}
void ding::hundeleine(Modell& m) {
    Pigment le(0xC8442E, 0xAE3828, 0.3f, 0.07f), rau(0x8A5636, 0x74462C, 0.3f);
    // aufgewickelt, Handschlaufe oben, Karabiner unten
    Weg w; for (int i = 0; i <= 54; i++) { float a = float(i) / 18.f * 2.f * PI, q = float(i) / 54.f; w.push_back({ std::cos(a) * (0.42f + 0.27f * q) - 0.08f, 0.05f + std::sin(a) * (0.30f + 0.25f * q), -0.12f + 0.26f * q + 0.03f * std::sin(a * 2.f) }); } 
    Weg an = w; an.push_back({ 0.62f, 0.28f, 0.16f }); an.push_back({ 0.56f, 0.58f, 0.16f }); m.rohr(an, 0.042f, 0.042f, le); m.rohr({ { 0.56f, 0.56f, 0.16f }, { 0.36f, 0.78f, 0.14f }, { 0.30f, 1.04f, 0.10f }, { 0.52f, 1.16f, 0.08f }, { 0.76f, 1.02f, 0.10f }, { 0.74f, 0.76f, 0.14f }, { 0.58f, 0.57f, 0.16f } }, 0.056f, 0.056f, rau);
    m.fein(0.045f, 0.12f, [&] { m.rohr({ { 0.57f, 0.42f, 0.16f }, { 0.565f, 0.58f, 0.16f } }, 0.085f, 0.085f, MESSING); });
    m.rohr({ { 0.34f, 0.05f, -0.12f }, { 0.32f, -0.32f, 0.08f }, { 0.12f, -0.52f, 0.22f }, { -0.16f, -0.66f, 0.24f } }, 0.042f, 0.042f, le); for (int i = 0; i < 26; i++) { size_t k = size_t(i * 2 + 1); vec3 p = w[k], d = glm::normalize(w[k + 1] - w[k - 1]); m.linie({ p - d * 0.03f + vec3(0, 0, 0.046f), p + d * 0.03f + vec3(0, 0, 0.046f) }, 0.018f, hex(0xF6D8B0)); }
    // Karabiner
    m.mit(versetzt(vec3(-0.20f, -0.68f, 0.24f)) * gedreht(0, 0, -62), [&] { m.fein(0.045f, 0.14f, [&] { m.dreh({ { 0.f, 0.08f }, { 0.07f, 0.06f }, { 0.085f, -0.02f }, { 0.05f, -0.10f } }, MESSING); m.rohr({ { 0, -0.08f, 0 }, { -0.12f, -0.18f, 0 }, { -0.14f, -0.36f, 0 }, { -0.02f, -0.50f, 0 }, { 0.12f, -0.42f, 0 }, { 0.13f, -0.32f, 0 } }, 0.042f, 0.036f, MESSING); m.rohr({ { 0.02f, -0.09f, 0 }, { 0.13f, -0.20f, 0 }, { 0.13f, -0.34f, 0 } }, 0.028f, 0.028f, STAHL); }); m.linie({ { -0.15f, -0.20f, 0.045f }, { -0.165f, -0.34f, 0.045f } }, 0.02f, GLANZ); });
    // Marke mit dem Namen des Hundes
    m.linie({ { -0.60f, 0.02f, 0.14f }, { -0.66f, -0.16f, 0.16f } }, 0.022f, hex(0xD8DEE8)); m.mit(versetzt(vec3(-0.70f, -0.40f, 0.16f)) * gedreht(0, 0, -6), [&] { Umriss kn; static const vec2 K[] = { { -0.36f, 0.f }, { -0.42f, 0.13f }, { -0.30f, 0.19f }, { -0.22f, 0.11f }, { 0.22f, 0.11f }, { 0.30f, 0.19f }, { 0.42f, 0.13f }, { 0.36f, 0.f }, { 0.42f, -0.13f }, { 0.30f, -0.19f }, { 0.22f, -0.11f }, { -0.22f, -0.11f }, { -0.30f, -0.19f }, { -0.42f, -0.13f } }; for (vec2 p : K) kn.push_back(p); m.fein(0.045f, 0.18f, [&] { m.platte(kn, -0.025f, 0.025f, MESSING, 5.f); }); m.linie2(kn, 0.025f, 0.020f, hex(0xF8E4A4), true); m.text("Sicherung", { 0, 0, 0.03f }, 0.105f, hex(0x4A3420), 0.020f); });
    m.hoch = 10.f;
}

void ding::schere(Modell& m) {      // offene Schere mit roten Griffen, dahinter die Klebeflasche
    Pigment stahl(0xB9C2CC, 0x8792A0, 0.35f, 0.07f), rot(0xC93B2C, 0xA02E24, 0.3f), kleb(0xE9E2CF, 0xCFC6AE, 0.3f), kappe(0xE07A26, 0xB85E1C, 0.3f);
    for (int s = -1; s <= 1; s += 2) m.mit(versetzt(vec3(-0.18f, 0, 0.06f * float(s))) * gedreht(0, 0, 24.f * float(s)), [&] {
        m.platte({ { -0.07f, -0.10f }, { 0.08f, -0.10f }, { 0.07f, 0.55f }, { 0.f, 0.98f }, { -0.05f, 0.60f } }, -0.025f, 0.025f, stahl, 80.f);
        Weg g; for (int i = 0; i <= 16; i++) { const float a = float(i) / 16.f * 2.f * PI; g.push_back({ -0.10f * float(s) + 0.20f * std::sin(a), -0.62f + 0.30f * std::cos(a), 0 }); } m.rohr(g, 0.065f, 0.065f, rot, true); m.rohr({ { 0, -0.05f, 0 }, { -0.04f * float(s), -0.34f, 0 } }, 0.075f, 0.065f, rot);
    });
    m.kugel({ -0.18f, 0, 0.12f }, vec3(0.07f), stahl);
    m.mit(versetzt(vec3(0.62f, -0.30f, -0.05f)) * gedreht(0, 0, -7), [&] { m.dreh({ { 0.25f, -0.60f }, { 0.27f, 0.20f }, { 0.20f, 0.36f }, { 0.08f, 0.42f }, { 0.f, 0.42f } }, kleb); m.dreh({ { 0.10f, 0.40f }, { 0.09f, 0.55f }, { 0.035f, 0.80f }, { 0.f, 0.80f } }, kappe); m.linie({ { -0.16f, -0.05f, 0.25f }, { 0.f, 0.02f, 0.28f }, { 0.16f, -0.04f, 0.25f } }, 0.05f, hex(0x3C5FA8)); m.linie({ { -0.12f, -0.20f, 0.26f }, { 0.12f, -0.19f, 0.26f } }, 0.03f, hex(0x3C5FA8)); });
    m.hoch = 10.f;
}
void ding::marker(Modell& m) {
    Pigment huelle(0xF0D23A, 0xD8B32A, 0.3f), dunkel(0x2A2730, 0x3A3644, 0.3f), filz(0xE7F04A, 0xC9D23A, 0.3f);
    m.mit(gedreht(0, 0, -52), [&] { m.dreh({ { 0.f, -0.90f }, { 0.20f, -0.88f }, { 0.22f, 0.30f }, { 0.17f, 0.46f }, { 0.f, 0.46f } }, huelle, true); m.dreh({ { 0.16f, 0.44f }, { 0.11f, 0.62f }, { 0.f, 0.62f } }, dunkel); m.quader({ 0, 0.72f, 0 }, { 0.075f, 0.11f, 0.05f }, filz); m.linie({ { -0.05f, -0.60f, 0.225f }, { -0.05f, 0.12f, 0.225f } }, 0.05f, hex(0x2A2730)); });
    m.hoch = 10.f;
}
