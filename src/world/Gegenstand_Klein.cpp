// Was in eine Hand passt: Papier, Metall, Farbe
#include "world/Gegenstand_Modell.h"

static const Pigment PAPIER(0xEFE6D2, 0xDCD0B8, 0.3f, 0.05f), WEISS(0xF4F0E8, 0xDDD8DC, 0.3f, 0.04f), MESSING(0xC99A3E, 0xE4BE62, 0.35f, 0.10f), STAHL(0x9CA6B6, 0x7C8498, 0.35f, 0.08f), HOLZ(0xB07A48, 0x8E5C36, 0.3f, 0.10f);
static const vec3 TINTE = hex(0x2C3452), ROT = hex(0xC23A2C), GLANZ = hex(0xFFF8E6), DUNKEL = hex(0x3A2C34);

static vec3 radial(float a, float R, float z) { return vec3(std::sin(a) * R, std::cos(a) * R, z); }      // Zifferblattwinkel: 0 oben, im Uhrzeigersinn

void ding::brief(Modell& m) {
    m.duenn = true;
    // schon einmal geoeffnet und wieder zugesteckt: rechts oben steht das Schreiben heraus
    m.mit(versetzt(vec3(0.10f, 0.20f, 0.f)) * gedreht(0, 0, -3.f), [&] { m.platte(eck(-0.86f, -0.4f, 0.82f, 0.66f), -0.012f, 0.012f, WEISS, 8.f); for (int i = 0; i < 3; i++) m.linie2({ { -0.7f, 0.60f - 0.07f * float(i) }, { 0.35f - 0.3f * float(i & 1), 0.60f - 0.07f * float(i) } }, 0.012f, 0.022f, hex(0x7A7E96)); });
    m.platte(eck(-1.f, -0.66f, 1.f, 0.60f), -0.045f, 0.045f, PAPIER, 12.f);
    Umriss rand = eck(-0.945f, -0.605f, 0.945f, 0.545f); m.linie2(rand, 0.045f, 0.115f, ROT, true); m.linie2(rand, 0.045f, 0.07f, ROT * 1.12f, true);
    m.text("Hausverwaltung", { -0.42f, 0.40f, 0.045f }, 0.095f, TINTE);
    m.linie2({ { -0.82f, 0.31f }, { -0.02f, 0.31f } }, 0.045f, 0.018f, TINTE);
    m.platte(eck(-0.80f, -0.44f, 0.30f, 0.08f, 0.05f), 0.045f, 0.055f, Pigment(0xD2DDE4, 0xBCCBD8, 0.3f, 0.04f), 30.f); m.linie2(eck(-0.80f, -0.44f, 0.30f, 0.08f, 0.05f), 0.055f, 0.022f, hex(0x8C94A8), true);
    m.text("Frau", { -0.58f, -0.05f, 0.055f }, 0.11f, TINTE); m.text("H. Brzoska", { -0.27f, -0.27f, 0.055f }, 0.13f, TINTE);
    m.platte(eck(0.50f, 0.10f, 0.82f, 0.46f), 0.045f, 0.055f, Pigment(0x6E92B4, 0x4E76A0, 0.4f), 60.f); m.linie2(eck(0.50f, 0.10f, 0.82f, 0.46f), 0.055f, 0.03f, hex(0xF8F2E2), true); m.punkt({ 0.66f, 0.30f, 0.06f }, 0.07f, hex(0xF2D27A));
    for (int i = 0; i < 3; i++) m.linie2({ { 0.26f, 0.40f - 0.10f * float(i) }, { 0.40f, 0.43f - 0.10f * float(i) }, { 0.54f, 0.39f - 0.10f * float(i) }, { 0.66f, 0.42f - 0.10f * float(i) } }, 0.055f, 0.020f, TINTE, false, true);
    m.mit(versetzt(vec3(0.60f, -0.32f, 0.045f)) * gedreht(0, 0, 9), [&] { m.linie2(eck(-0.29f, -0.11f, 0.29f, 0.11f), 0.f, 0.03f, ROT, true); m.text("EILT!", { 0, 0, 0 }, 0.13f, ROT, 0.026f); });
    vec3 falz = hex(0xA89A84); m.linie({ { -0.9f, 0.52f, -0.06f }, { 0, -0.12f, -0.06f }, { 0.9f, 0.52f, -0.06f } }, 0.03f, falz, false, false, vec3(0, 0, -1)); m.linie({ { -0.9f, -0.58f, -0.06f }, { -0.2f, 0.f, -0.06f } }, 0.022f, falz, false, false, vec3(0, 0, -1)); m.linie({ { 0.9f, -0.58f, -0.06f }, { 0.2f, 0.f, -0.06f } }, 0.022f, falz, false, false, vec3(0, 0, -1));
    m.schau = gedreht(-6, 0, 4);
}
void ding::suppe(Modell& m) {
    vec3 beule(0.44f, -0.12f, 0.57f); m.verzug = [beule](vec3 p) { float d = glm::length((p - beule) / vec3(1.3f, 1.f, 1.3f)); if (p.y > 0.30f) return p; float k = 1.f - smooth01(0.f, 0.36f, d); return p - glm::normalize(vec3(beule.x, 0, beule.z)) * (0.115f * k); };
    Pigment email(0xC0452F, 0xA2352A, 0.3f, 0.07f), innen(0xE9E2D4, 0xCFC8C4, 0.3f, 0.04f), blau(0x33425E, 0x4A5C80, 0.3f);
    m.teil("Topf außen"); m.dreh({ { 0.f, -0.56f }, { 0.60f, -0.56f }, { 0.69f, -0.50f }, { 0.72f, -0.40f }, { 0.73f, 0.30f } }, email);
    m.teil("Rand"); m.dreh({ { 0.73f, 0.30f }, { 0.79f, 0.32f }, { 0.79f, 0.36f }, { 0.70f, 0.37f } }, blau); m.teil("Innen"); m.dreh({ { 0.70f, 0.37f }, { 0.68f, 0.16f } }, innen);
    m.teil(""); m.dreh({ { 0.69f, 0.19f }, { 0.f, 0.205f } }, Pigment(0xE09A3C, 0xC97A2C, 0.35f, 0.08f), false, [](float u, float v, vec3 c) { float n = noise2(u * 9.f, v * 5.f, 4u); return n > 0.62f ? misch(c, hex(0xF6CF74), 0.6f) : c; });
    for (int i = 0; i < 9; i++) { float a = 2.4f * float(i) + 0.4f, R = 0.14f + 0.05f * float(i); vec3 p(std::sin(a) * R, 0.215f, std::cos(a) * R); if (i % 3 == 0) m.kugel(p, { 0.085f, 0.04f, 0.075f }, Pigment(0xF2701E, 0xD9561A)); else if (i % 3 == 1) m.kugel(p, { 0.075f, 0.035f, 0.085f }, Pigment(0xF0E2B0, 0xD8C488)); else m.kugel(p, { 0.10f, 0.04f, 0.06f }, Pigment(0xA84A3C, 0x8C3630)); }
    for (int i = 0; i < 14; i++) { float a = 1.7f * float(i), R = 0.12f + 0.036f * float(i); vec3 p(std::sin(a) * R, 0.235f, std::cos(a) * R); m.linie({ p, p + vec3(m.r.sym(0.07f), 0, m.r.sym(0.07f)) }, 0.026f, hex(0x5E9A3C), false, true, { 0, 1, 0 }); }
    for (float s : { -1.f, 1.f }) { m.teil(s < 0 ? "Linker Henkel" : "Rechter Henkel"); m.rohr({ { s * 0.72f, 0.14f, -0.17f }, { s * 0.90f, 0.16f, -0.16f }, { s * 0.98f, 0.17f, 0.f }, { s * 0.90f, 0.16f, 0.16f }, { s * 0.72f, 0.14f, 0.17f } }, 0.048f, 0.048f, blau); }
    // Kelle
    m.teil("Kelle"); m.rohr({ { -0.10f, 0.22f, -0.12f }, { -0.30f, 0.55f, -0.36f }, { -0.44f, 0.95f, -0.52f }, { -0.56f, 1.06f, -0.62f }, { -0.66f, 0.98f, -0.70f } }, 0.042f, 0.032f, STAHL); m.teil("Kelle", true); m.linie({ { -0.15f, 0.34f, -0.13f }, { -0.42f, 0.95f, -0.46f } }, 0.016f, GLANZ);
    // Beule: Schatten oben, Licht unten; abgeplatzte Stellen
    auto an = [](float w, float y, float R = 0.735f) { return vec3(std::sin(w) * R, y, std::cos(w) * R); };
    m.teil("Topf außen", true); m.linie({ an(0.34f, 0.02f), an(0.50f, 0.14f), an(0.70f, 0.15f), an(0.92f, 0.03f) }, 0.035f, hex(0x8E2C24), false, true, { .6f, 0, .8f }, 0.75f); m.linie({ an(0.36f, -0.26f), an(0.55f, -0.37f), an(0.78f, -0.36f), an(0.94f, -0.24f) }, 0.04f, hex(0xF08A66), false, true, { .6f, 0, .8f });
    for (int i = 0; i < 5; i++) { float w = -0.9f + 1.31f * float(i), y = i % 2 ? -0.42f : 0.20f; vec3 p = an(w, y); m.punkt(p, 0.05f - 0.006f * float(i), hex(0x39405C), p * vec3(1, 0, 1)); m.punkt(p + vec3(0.02f, 0.045f, 0), 0.022f, hex(0xEDE4D6), p * vec3(1, 0, 1)); }
    m.linie({ an(-0.75f, 0.18f), an(-0.72f, -0.30f) }, 0.05f, hex(0xF7A583), false, true, { -.6f, 0, .8f });
    m.teil(""); m.dampf({ 0.20f, 0.42f, 0.05f }, 0.62f); m.hoch = 27.f;
}
void ding::foto(Modell& m) {
    m.duenn = true;
    m.verzug = [](vec3 p) { float k = std::max(0.f, p.x * 0.7f + p.y - 1.05f); return p + vec3(-0.25f * k, -0.25f * k, 0.9f * k + 0.05f * p.x * p.x); };
    Umriss u; const float X = 1.f, Y = 0.74f; auto kante = [&](vec2 a, vec2 c, int n) { vec2 q = glm::normalize(vec2(c.y - a.y, a.x - c.x)); for (int i = 0; i < n; i++) { u.push_back(glm::mix(a, c, float(i) / float(n)) + q * (i % 2 ? 0.022f : -0.006f)); } };   // Buettenrand
    kante({ -X, -Y }, { X, -Y }, 30); kante({ X, -Y }, { X, Y }, 22); kante({ X, Y }, { -X, Y }, 30); kante({ -X, Y }, { -X, -Y }, 22);
    m.platte(u, -0.02f, 0.02f, Pigment(0xF0E6CC, 0xE0D2B2, 0.3f, 0.04f), 5.f);
    m.fein(0.045f, 0.22f, [&] { m.platte(eck(-0.86f, -0.60f, 0.86f, 0.60f), 0.02f, 0.032f, Pigment(0xC8A878, 0xB89468, 0.3f, 0.05f), 3.f, {}, [](float x, float y, vec3 c) { return y < -0.34f ? misch(c, hex(0x7E5C3C), 0.75f) : misch(c, hex(0xE8D2A4), clamp01(y * 0.9f + 0.4f - std::abs(x) * 0.25f)); }); });
    const float z = 0.034f; vec3 br = hex(0x8E6A48), tief = hex(0x4A3226), hell = hex(0xF2E0BC);
    // Werk im Hintergrund: Saegezahndach und Schornstein
    m.fein(0.04f, 0.2f, [&] { m.platte({ { -0.84f, -0.36f }, { 0.84f, -0.36f }, { 0.84f, 0.02f }, { 0.62f, 0.20f }, { 0.62f, 0.02f }, { 0.34f, 0.20f }, { 0.34f, 0.02f }, { 0.06f, 0.20f }, { 0.06f, 0.02f }, { -0.22f, 0.20f }, { -0.22f, 0.02f }, { -0.50f, 0.20f }, { -0.50f, 0.02f }, { -0.84f, 0.02f } }, z, z + 0.006f, Pigment(0xA07C54, 0x8E6A46, 0.3f, 0.06f), 90.f); m.platte({ { 0.58f, 0.f }, { 0.74f, 0.f }, { 0.71f, 0.50f }, { 0.61f, 0.50f } }, z + 0.004f, z + 0.012f, Pigment(0x7E5A3C, 0x6E4C34, 0.3f), 90.f); });
    m.linie2({ { 0.66f, 0.53f }, { 0.52f, 0.57f }, { 0.36f, 0.50f }, { 0.20f, 0.55f } }, z + 0.01f, 0.05f, hell, false, true);
    // Zwei Leute von frueher, sie mit Kopftuch und Schuerze, er mit Muetze
    auto mensch = [&](float x, float h, vec3 kleid, bool frau) {
        m.fein(0.045f, 0.16f, [&] { float b = frau ? 0.21f : 0.19f; m.platte({ { x - b, -0.56f }, { x + b, -0.56f }, { x + b * 0.86f, h - 0.20f }, { x + b * 0.55f, h - 0.10f }, { x - b * 0.55f, h - 0.10f }, { x - b * 0.86f, h - 0.20f } }, z + 0.012f, z + 0.03f, pig(kleid, kleid * 0.84f), 80.f); m.platte(kreis({ x, h + 0.03f }, 0.105f, 0.125f), z + 0.012f, z + 0.036f, Pigment(0xF0D8B0, 0xE0C294, 0.3f, 0.03f), 40.f); });
        if (frau) { m.linie2({ { x - 0.11f, h - 0.02f }, { x - 0.10f, h + 0.12f }, { x, h + 0.175f }, { x + 0.10f, h + 0.12f }, { x + 0.11f, h - 0.02f } }, z + 0.04f, 0.06f, hex(0xA2472F), false, true); m.fein(0.04f, 0.16f, [&] { m.platte(eck(x - 0.12f, -0.54f, x + 0.12f, h - 0.24f), z + 0.03f, z + 0.038f, Pigment(0xF4E8CC, 0xE4D2AC, 0.3f), 85.f); }); }
        else { m.linie2({ { x - 0.11f, h + 0.10f }, { x, h + 0.15f }, { x + 0.11f, h + 0.10f } }, z + 0.04f, 0.085f, tief, false, true); m.linie2({ { x - 0.09f, h + 0.075f }, { x + 0.16f, h + 0.065f } }, z + 0.045f, 0.03f, tief); for (int i = 0; i < 3; i++) m.punkt({ x, h - 0.22f - 0.13f * float(i), z + 0.04f }, 0.018f, hell); }
        for (float s : { -1.f, 1.f }) m.punkt({ x + s * 0.042f, h + 0.045f, z + 0.04f }, 0.016f, tief); m.linie2({ { x - 0.045f, h - 0.02f }, { x, h - 0.042f }, { x + 0.045f, h - 0.02f } }, z + 0.04f, 0.018f, hex(0x8E3E2E), false, true);
    };
    mensch(-0.42f, 0.10f, hex(0xB87A58), true); mensch(0.10f, 0.26f, br * 0.85f, false);
    m.linie2({ { -0.23f, -0.12f }, { -0.14f, -0.24f }, { -0.07f, -0.14f } }, z + 0.04f, 0.055f, br, false, true);
    m.linie({ { -0.95f, 0.30f, 0.05f }, { -0.60f, 0.12f, 0.05f }, { -0.45f, -0.35f, 0.055f }, { -0.30f, -0.70f, 0.05f } }, 0.018f, hex(0xFFF6E0), false, true);      // geknickt, oft in der Hand gehabt
    m.schau = gedreht(-6, 0, -5);
}
void ding::brille(Modell& m) {
    Pigment horn(0x7A4326, 0x9C5C30, 0.35f, 0.12f), glas(0xBFDCE6, 0xA6C8DA, 0.35f, 0.05f), band(0xF6F0E0, 0xE2D8C6, 0.3f, 0.04f);
    auto rand = [](float s, float k) { Umriss u; for (int i = 0; i < 18; i++) { float a = float(i) / 18.f * 2.f * PI, c = std::cos(a), n = std::sin(a); float q = std::pow(std::pow(std::abs(c), 2.7f) + std::pow(std::abs(n), 2.7f), -1.f / 2.7f); u.push_back({ s * 0.52f + c * q * 0.40f * k, n * q * 0.33f * k }); } return u; };
    for (float s : { -1.f, 1.f }) {
        m.fein(0.055f, 0.26f, [&] { m.platte(rand(s, 1.f), -0.045f, 0.045f, glas, 55.f); });
        m.rohr(raum(rand(s, 1.02f), 0.f), 0.068f, 0.068f, horn, true);
        for (int i = 0; i < 3; i++) m.linie2({ { s * 0.52f - 0.24f + 0.11f * float(i), -0.12f + 0.06f * float(i) }, { s * 0.52f - 0.05f + 0.10f * float(i), 0.17f } }, 0.05f, 0.032f, GLANZ);
        m.linie2({ { s * 0.52f - 0.13f, -0.20f }, { s * 0.52f + 0.03f, -0.235f }, { s * 0.52f + 0.19f, -0.17f } }, 0.05f, 0.022f, hex(0x7FA6BE), false, true);      // dickes Glas
        m.rohr({ { s * 0.93f, 0.14f, -0.02f }, { s * 1.0f, 0.15f, -0.12f }, { s * 0.99f, 0.14f, -0.75f }, { s * 0.97f, 0.08f, -1.15f }, { s * 0.95f, -0.16f, -1.40f } }, 0.058f, 0.046f, horn);
        m.punkt({ s * 0.94f, 0.15f, 0.07f }, 0.03f, hex(0xF0D88A));
    }
    m.rohr({ { -0.15f, 0.09f, 0.f }, { 0.f, 0.15f, 0.03f }, { 0.15f, 0.09f, 0.f } }, 0.06f, 0.06f, horn);
    // Klebeband um den Steg, dick gewickelt, ein Ende steht ab
    m.fein(0.05f, 0.14f, [&] { m.rohr({ { -0.10f, 0.105f, 0.01f }, { 0.f, 0.14f, 0.03f }, { 0.10f, 0.105f, 0.01f } }, 0.115f, 0.115f, band); m.viereck({ 0.05f, 0.0f, 0.13f }, { 0.17f, -0.03f, 0.15f }, { 0.19f, -0.16f, 0.20f }, { 0.06f, -0.13f, 0.17f }, band); });
    for (float x : { -0.09f, 0.f, 0.08f }) m.linie({ { x - 0.015f, 0.25f, 0.05f }, { x, 0.14f, 0.155f }, { x + 0.02f, 0.03f, 0.10f } }, 0.018f, hex(0xB0A48E), false, true);
    m.fein(0.05f, 0.14f, [&] { m.rohr({ { 0.995f, 0.145f, -0.42f }, { 0.995f, 0.145f, -0.62f } }, 0.095f, 0.095f, band); });
    m.schau = gedreht(0, 0, 0); m.hoch = 17.f;
}
void ding::klinke(Modell& m) {
    Umriss sch; for (vec2 p : kreis({ 0, 0.78f }, 0.23f, 0.22f, 10, 0, 180)) sch.push_back(p); for (vec2 p : kreis({ 0, -0.78f }, 0.23f, 0.22f, 10, 180, 360)) sch.push_back(p);
    m.platte(sch, -0.05f, 0.05f, MESSING, 88.f); m.linie2(sch, 0.05f, 0.04f, hex(0xF6DC90), true); m.linie2([&] { Umriss k; for (vec2 p : sch) k.push_back(p * vec2(0.68f, 0.92f)); return k; }(), 0.05f, 0.018f, hex(0x7E5620), true);
    // Rosette, Hals und Griff
    m.mit(versetzt(vec3(0, 0.30f, 0.05f)) * gedreht(90, 0, 0), [&] { m.dreh({ { 0.19f, 0.f }, { 0.18f, 0.05f }, { 0.12f, 0.08f }, { 0.095f, 0.14f }, { 0.095f, 0.30f } }, MESSING); });
    m.rohr({ { 0, 0.30f, 0.28f }, { 0.02f, 0.30f, 0.42f }, { 0.15f, 0.31f, 0.49f }, { 0.50f, 0.34f, 0.47f }, { 0.85f, 0.31f, 0.44f }, { 1.08f, 0.22f, 0.42f }, { 1.20f, 0.13f, 0.41f } }, 0.10f, 0.088f, MESSING);
    m.kugel({ 1.21f, 0.12f, 0.41f }, vec3(0.115f), MESSING);
    m.linie({ { 0.14f, 0.40f, 0.53f }, { 0.50f, 0.43f, 0.51f }, { 0.86f, 0.40f, 0.48f }, { 1.07f, 0.31f, 0.46f } }, 0.045f, hex(0xFFF0BE), false, true, { 0, .8f, .6f }); m.linie({ { 0.16f, 0.235f, 0.54f }, { 0.52f, 0.25f, 0.53f }, { 0.90f, 0.22f, 0.50f } }, 0.03f, hex(0x86591E), false, true, { 0, -.5f, .8f });
    // Schluesselloch, Schrauben, blank gegriffen
    m.punkt({ 0, -0.20f, 0.055f }, 0.075f, DUNKEL); m.linie2({ { 0, -0.22f }, { 0, -0.42f } }, 0.058f, 0.075f, DUNKEL); m.linie2({ { -0.085f, -0.16f }, { 0, -0.105f }, { 0.085f, -0.16f } }, 0.056f, 0.022f, hex(0xF6DC90), false, true);
    for (float y : { 0.84f, -0.84f }) { m.punkt({ 0, y, 0.056f }, 0.06f, hex(0xF0D080)); m.linie2({ { -0.04f, y - 0.025f }, { 0.04f, y + 0.025f } }, 0.062f, 0.02f, hex(0x6A4420)); }
    m.fein(0.04f, 0.2f, [&] { m.quader({ 0, 0.30f, -0.24f }, { 0.055f, 0.055f, 0.20f }, STAHL); });
    m.linie2({ { -0.12f, -0.62f }, { -0.11f, 0.0f } }, 0.055f, 0.03f, hex(0xF8E4A4)); for (int i = 0; i < 4; i++) m.linie2({ { 0.09f, -0.60f + 0.05f * float(i) }, { 0.15f, -0.52f + 0.05f * float(i) } }, 0.055f, 0.02f, hex(0x5E8E78));      // Gruenspan
    m.schau = gedreht(4, -14, 0);
}
void ding::schraube(Modell& m) {
    Pigment kopf(0xA8B2C2, 0x8A94AA, 0.35f, 0.08f), rost(0xB0623A, 0x8C4A32, 0.4f); Ton t = [rost](float u, float v, vec3 c) { return noise2(u * 7.f, v * 9.f, 11u) > 0.70f ? misch(c, rost.main, 0.65f) : c; };
    m.dreh({ { 0.f, -1.05f }, { 0.10f, -0.94f }, { 0.20f, -0.78f }, { 0.215f, -0.70f }, { 0.215f, 0.44f } }, STAHL, false, t);
    m.dreh({ { 0.215f, 0.44f }, { 0.30f, 0.46f }, { 0.56f, 0.56f }, { 0.58f, 0.62f }, { 0.56f, 0.74f }, { 0.42f, 0.86f }, { 0.20f, 0.92f }, { 0.f, 0.935f } }, kopf, false, t);
    Weg h; for (int i = 0; i <= 8 * 12; i++) { float a = float(i) / 12.f * 2.f * PI, y = 0.34f - 1.12f * float(i) / 96.f, R = 0.245f * (1.f - 0.35f * smooth01(0.80f, 1.f, float(i) / 96.f)); h.push_back(vec3(std::sin(a) * R, y, std::cos(a) * R)); }
    m.rohr(h, 0.052f, 0.040f, Pigment(0xC4CCD8, 0xA2ACBE, 0.35f, 0.07f), false, true);
    for (int i = 0; i < 8; i++) { float y = 0.30f - 0.14f * float(i); m.linie({ { -0.27f, y - 0.02f, 0.10f }, { 0.f, y - 0.07f, 0.29f }, { 0.26f, y - 0.11f, 0.10f } }, 0.018f, hex(0x4C5470), false, true); }
    auto kuppe = [](float x, float z) { float R = std::hypot(x, z); return vec3(x, (R < 0.20f ? 0.935f - 0.08f * R : R < 0.42f ? 0.92f - 0.273f * (R - 0.20f) : 0.86f - 0.86f * (R - 0.42f)) + 0.016f, z); };
    m.fein(0.04f, 0.25f, [&] { m.haut([=](float u, float v) { return kuppe(lerp(-0.53f, 0.53f, u), lerp(0.075f, -0.075f, v)); }, 12, 1, Pigment(0x363A52, 0x2E3248, 0.3f)); }); for (float s : { -1.f, 1.f }) { Weg w; for (int i = 0; i < 9; i++) w.push_back(kuppe(-0.53f + 0.1325f * float(i), s * 0.09f)); m.linie(w, 0.026f, s < 0 ? hex(0x5E6680) : hex(0xEEF2F8), false, true, { 0, 1, 0 }); }
    m.linie({ { -0.50f, 0.62f, 0.28f }, { -0.30f, 0.62f, 0.50f }, { 0.f, 0.62f, 0.585f } }, 0.045f, GLANZ, false, true);
    m.schau = gedreht(28, 0, 32); m.hoch = 16.f;
}
void ding::horn(Modell& m) {
    Pigment rot(0xB8442E, 0x98362A, 0.35f, 0.09f), innen(0x8A3A2E, 0x74302C, 0.35f, 0.08f), gelb(0xE2B23C, 0xC8942E, 0.3f); Ton alt = [](float u, float v, vec3 c) { return noise2(u * 10.f, v * 12.f, 3u) > 0.73f ? misch(c, hex(0x9AA2B4), 0.7f) : c; };
    // Trichter nach vorn (+z)
    m.mit(gedreht(90, 0, 0), [&] {
        m.dreh({ { 0.16f, -0.86f }, { 0.17f, -0.50f }, { 0.21f, -0.15f }, { 0.30f, 0.18f }, { 0.44f, 0.46f }, { 0.62f, 0.66f }, { 0.74f, 0.74f } }, rot, false, alt); m.dreh({ { 0.74f, 0.74f }, { 0.77f, 0.77f }, { 0.74f, 0.80f }, { 0.69f, 0.78f } }, gelb); m.dreh({ { 0.69f, 0.78f }, { 0.56f, 0.66f }, { 0.38f, 0.44f }, { 0.25f, 0.18f }, { 0.17f, -0.10f }, { 0.f, -0.12f } }, innen);
        m.dreh({ { 0.f, -1.12f }, { 0.24f, -1.10f }, { 0.27f, -1.04f }, { 0.27f, -0.82f }, { 0.22f, -0.78f }, { 0.16f, -0.78f } }, gelb); m.dreh({ { 0.18f, -0.42f }, { 0.225f, -0.40f }, { 0.225f, -0.30f }, { 0.20f, -0.28f } }, gelb);
    });
    for (float R : { 0.62f, 0.46f, 0.32f }) m.linie(raum(kreis({ 0, 0 }, R, R, 16, 20, 160), 0.12f + R * 0.95f), 0.028f, hex(0xD8664A), false, true);
    // Halter und Druckluftstutzen
    m.rohr({ { 0, -0.20f, -0.36f }, { 0, -0.62f, -0.36f } }, 0.07f, 0.07f, STAHL); m.quader({ 0, -0.68f, -0.36f }, { 0.34f, 0.05f, 0.26f }, STAHL, hex(0xD4DCE8), 0.026f);
    for (float x : { -0.24f, 0.24f }) m.punkt({ x, -0.615f, -0.36f }, 0.05f, hex(0x4A5068), { 0, 1, 0 });
    m.rohr({ { 0, 0.24f, -0.95f }, { 0, 0.44f, -0.95f }, { 0, 0.56f, -1.04f }, { 0, 0.60f, -1.24f } }, 0.065f, 0.065f, Pigment(0x5E6880, 0x4A5068)); m.mit(versetzt(vec3(0, 0.36f, -0.95f)), [&] { m.dreh({ { 0.07f, -0.06f }, { 0.11f, -0.05f }, { 0.11f, 0.05f }, { 0.07f, 0.06f } }, MESSING); });
    m.schau = gedreht(0, -38, 0); m.hoch = 12.f;
}
void ding::schluessel(Modell& m) {
    Pigment e(0xA88A5C, 0x86704E, 0.4f, 0.10f); vec3 li = hex(0xF0DCAC);
    m.rohr(raum(kreis({ 0, 0.68f }, 0.30f, 0.27f, 18), 0.f), 0.072f, 0.072f, e, true); for (float s : { -1.f, 1.f }) m.rohr({ { s * 0.05f, 0.46f, 0 }, { s * 0.14f, 0.60f, 0 }, { s * 0.05f, 0.72f, 0 }, { 0, 0.64f, 0 } }, 0.04f, 0.035f, e);
    m.dreh({ { 0.f, -1.0f }, { 0.07f, -0.99f }, { 0.085f, -0.96f }, { 0.085f, 0.28f }, { 0.14f, 0.30f }, { 0.14f, 0.36f }, { 0.10f, 0.38f }, { 0.13f, 0.41f }, { 0.13f, 0.45f }, { 0.f, 0.47f } }, e, true);
    m.platte({ { 0.05f, -0.90f }, { 0.44f, -0.90f }, { 0.44f, -0.79f }, { 0.30f, -0.79f }, { 0.30f, -0.72f }, { 0.46f, -0.72f }, { 0.46f, -0.60f }, { 0.34f, -0.60f }, { 0.34f, -0.53f }, { 0.44f, -0.53f }, { 0.44f, -0.44f }, { 0.05f, -0.44f } }, -0.045f, 0.045f, e, 90.f); m.linie2({ { 0.07f, -0.45f }, { 0.43f, -0.45f } }, 0.045f, 0.028f, li);
    m.linie({ { -0.035f, -0.92f, 0.08f }, { -0.035f, 0.26f, 0.08f } }, 0.03f, li); m.linie(raum(kreis({ 0, 0.68f }, 0.31f, 0.28f, 10, 60, 170), 0.065f), 0.03f, li, false, true);
    // Pappschild an einer Schnur
    m.linie({ { -0.27f, 0.60f, 0.06f }, { -0.46f, 0.42f, 0.09f }, { -0.50f, 0.24f, 0.07f } }, 0.028f, hex(0xE8DCC0), false, true); m.linie({ { -0.29f, 0.70f, -0.06f }, { -0.54f, 0.46f, 0.02f }, { -0.52f, 0.24f, 0.05f } }, 0.028f, hex(0xCFC0A0), false, true);
    m.mit(versetzt(vec3(-0.56f, -0.16f, 0.05f)) * gedreht(0, 0, -8), [&] { Umriss k{ { -0.26f, -0.42f }, { 0.26f, -0.42f }, { 0.26f, 0.32f }, { 0.13f, 0.44f }, { -0.13f, 0.44f }, { -0.26f, 0.32f } }; m.platte(k, -0.02f, 0.02f, Pigment(0xE2C594, 0xCDAE7C, 0.3f, 0.06f), 70.f); m.linie2(k, 0.02f, 0.022f, hex(0x8A6A44), true); m.punkt({ 0, 0.31f, 0.024f }, 0.05f, hex(0x6A4C34)); m.text("Halle", { 0, 0.07f, 0.02f }, 0.13f, TINTE); m.text("Rot", { 0, -0.17f, 0.02f }, 0.19f, ROT); });
    m.schau = gedreht(0, 0, -20);
}
void ding::uhr(Modell& m) {
    Pigment blatt(0xF6EFDC, 0xE8DEC4, 0.3f, 0.03f);
    m.mit(versetzt(vec3(0, -0.22f, 0)) * gedreht(90, 0, 0), [&] { m.dreh({ { 0.f, -0.17f }, { 0.50f, -0.15f }, { 0.70f, -0.09f }, { 0.78f, 0.f }, { 0.77f, 0.07f }, { 0.70f, 0.12f }, { 0.64f, 0.11f } }, MESSING); m.dreh({ { 0.64f, 0.095f }, { 0.f, 0.10f } }, blatt); });
    m.mit(versetzt(vec3(0, -0.22f, 0.10f)), [&] {
        for (int i = 0; i < 60; i += 5) { float a = float(i) / 30.f * PI; if (i % 15) m.linie({ radial(a, 0.50f, 0), radial(a, 0.59f, 0) }, 0.034f, TINTE); }
        m.text("12", { 0, 0.49f, 0 }, 0.17f, TINTE, 0.028f); m.text("3", { 0.51f, 0, 0 }, 0.17f, TINTE, 0.028f); m.text("6", { 0, -0.50f, 0 }, 0.17f, TINTE, 0.028f); m.text("9", { -0.51f, 0, 0 }, 0.17f, TINTE, 0.028f);
        float mi = 2.f * PI * 10.f / 60.f, st = 2.f * PI * (4.f + 10.f / 60.f) / 12.f;      // zehn nach vier, wie die Uhr am Werk
        m.linie({ radial(st + PI, 0.08f, 0.02f), radial(st, 0.32f, 0.02f) }, 0.065f, hex(0x23263C)); m.linie({ radial(mi + PI, 0.10f, 0.03f), radial(mi, 0.47f, 0.03f) }, 0.045f, hex(0x23263C)); m.punkt({ 0, 0, 0.035f }, 0.05f, ROT);
        m.linie({ { -0.42f, -0.40f, 0.03f }, { -0.22f, -0.20f, 0.03f }, { -0.26f, -0.02f, 0.03f }, { -0.08f, 0.16f, 0.03f } }, 0.014f, hex(0x8E9AB0), false, false); m.linie({ { -0.22f, -0.20f, 0.03f }, { -0.02f, -0.30f, 0.03f } }, 0.012f, hex(0x8E9AB0));      // Sprung im Glas
        m.linie(raum(kreis({ 0, 0 }, 0.72f, 0.72f, 14, 95, 170), 0.03f), 0.05f, hex(0xFFF2C2), false, true);
    });
    m.mit(versetzt(vec3(0, 0.56f, 0)), [&] { m.dreh({ { 0.07f, -0.06f }, { 0.07f, 0.03f }, { 0.12f, 0.04f }, { 0.12f, 0.16f }, { 0.f, 0.18f } }, MESSING, true); }); m.rohr(raum(kreis({ 0, 0.74f }, 0.20f, 0.17f, 14), 0.f), 0.035f, 0.035f, MESSING, true);
    { vec2 p(0.22f, 0.80f); for (int i = 0; i < 12; i++) { float w = glm::radians(26.f - 10.5f * float(i)); vec2 d(std::cos(w), std::sin(w)); m.mit(versetzt(vec3(p + d * 0.06f, 0.02f)) * gedreht(0, 0, glm::degrees(w)) * gedreht(i % 2 ? 72.f : 0.f, 0, 0), [&] { m.rohr(raum(kreis({ 0, 0 }, 0.092f, 0.060f, 8), 0.f), 0.022f, 0.022f, MESSING, true); }); p += d * 0.115f; } }
    m.schau = gedreht(0, 0, 0);
}
void ding::quittung(Modell& m) {
    m.duenn = true;
    m.verzug = [](vec3 p) { return p + vec3(0, 0, 0.10f * p.y * p.y + 0.05f * std::sin(p.x * 2.4f)); };
    Umriss u{ { -0.72f, -1.f }, { 0.72f, -1.f } }; for (int i = 0; i <= 18; i++) u.push_back({ 0.72f - 1.44f * float(i) / 18.f, 0.98f + (i % 2 ? 0.035f : -0.02f) });
    m.platte(u, -0.02f, 0.02f, Pigment(0xF4E39E, 0xE6D080, 0.3f, 0.04f), 4.f);
    m.text("QUITTUNG", { 0, 0.74f, 0.09f }, 0.165f, hex(0x34406E), 0.030f); m.linie2({ { -0.60f, 0.58f }, { 0.60f, 0.58f } }, 0.03f, 0.024f, hex(0x34406E)); m.text("Nr. 48", { 0.36f, 0.47f, 0.045f }, 0.09f, ROT);
    m.text("Standgebühr", { -0.14f, 0.27f, 0.03f }, 0.105f, TINTE); m.text("5,00 €", { 0.18f, 0.02f, 0.03f }, 0.20f, TINTE, 0.034f);
    for (float y : { 0.17f, -0.12f, -0.30f, -0.48f }) m.linie2({ { -0.60f, y }, { 0.60f, y } }, 0.03f, 0.014f, hex(0x8A8AA6)); m.text("Danke. Bis morgen.", { -0.04f, -0.22f, 0.03f }, 0.08f, TINTE);
    m.linie2({ { -0.52f, -0.66f }, { -0.42f, -0.54f }, { -0.36f, -0.70f }, { -0.26f, -0.56f }, { -0.18f, -0.68f }, { -0.06f, -0.60f }, { 0.06f, -0.66f }, { 0.22f, -0.60f } }, 0.075f, 0.026f, hex(0x2E48A8), false, true);      // schwungvolle Unterschrift
    m.mit(versetzt(vec3(0.36f, -0.68f, 0.095f)) * gedreht(0, 0, 14), [&] { m.linie(raum(kreis({ 0, 0 }, 0.23f, 0.23f, 14), 0.015f), 0.03f, ROT, true, true); m.text("48", { 0, 0, 0.02f }, 0.15f, ROT, 0.028f); });
    m.schau = gedreht(-8, 0, 5);
}
void ding::spraydose(Modell& m) {
    vec3 f = m.farbe; Pigment fa = pig(f * 0.95f, glm::clamp(f * 0.78f, vec3(0), vec3(1)), 0.3f, 0.06f), alu(0xC8CEDA, 0xA6AEC0, 0.35f, 0.05f); vec3 dk = luma(f) > 0.45f ? hex(0x2C2A3E) : hex(0xF4EEE0);
    m.dreh({ { 0.f, -0.98f }, { 0.34f, -0.98f }, { 0.38f, -0.95f }, { 0.38f, -0.89f }, { 0.35f, -0.87f } }, alu);
    m.dreh({ { 0.35f, -0.87f }, { 0.36f, -0.70f } }, alu); m.dreh({ { 0.36f, -0.70f }, { 0.36f, 0.34f } }, fa, true); m.dreh({ { 0.36f, 0.34f }, { 0.36f, 0.42f }, { 0.375f, 0.44f }, { 0.37f, 0.48f }, { 0.30f, 0.57f }, { 0.20f, 0.63f }, { 0.13f, 0.65f } }, alu);
    m.dreh({ { 0.12f, 0.64f }, { 0.13f, 0.68f }, { 0.13f, 0.80f }, { 0.10f, 0.88f }, { 0.f, 0.90f } }, pig(f, f * 0.85f)); m.punkt({ 0, 0.79f, 0.13f }, 0.03f, dk);
    // Etikett: ein grosser Spritzer
    auto rund = [](float x, float y, float R) { float a = x / 0.36f; return vec3(std::sin(a) * R, y, std::cos(a) * R); };
    for (int i = 0; i < 9; i++) { float a = float(i) * 0.698f, R = i % 2 ? 0.20f : 0.29f; m.linie({ rund(0, -0.14f, 0.375f), rund(std::cos(a) * R * 0.5f, -0.14f + std::sin(a) * R * 0.5f, 0.375f), rund(std::cos(a) * R, -0.14f + std::sin(a) * R, 0.375f) }, 0.075f, dk); m.punkt(rund(std::cos(a) * R, -0.14f + std::sin(a) * R, 0.375f), 0.045f, dk, rund(std::cos(a) * R, 0, 1.f)); }
    m.punkt(rund(0, -0.14f, 0.385f), 0.17f, dk); m.punkt(rund(0, -0.14f, 0.415f), 0.085f, misch(f, vec3(1), 0.15f)); m.linie({ rund(0.02f, -0.30f, 0.376f), rund(0.02f, -0.55f, 0.376f) }, 0.05f, dk);
    for (float y : { -0.60f, 0.24f }) { Weg w; for (int i = 0; i < 24; i++) { float a = float(i) / 24.f * 2.f * PI; w.push_back({ std::sin(a) * 0.365f, y, std::cos(a) * 0.365f }); } m.linie(w, 0.035f, dk, true, true); }
    m.linie({ { -0.22f, -0.66f, 0.29f }, { -0.22f, 0.32f, 0.29f } }, 0.05f, misch(f, vec3(1), 0.65f), false, true, { -.6f, 0, .8f });
    // Farbnase: laeuft vom Kopf herunter
    m.linie({ { 0.05f, 0.80f, 0.13f }, { 0.10f, 0.66f, 0.17f }, { 0.17f, 0.56f, 0.28f }, { 0.20f, 0.44f, 0.33f }, { 0.20f, 0.37f, 0.34f } }, 0.055f, f, false, true); m.punkt({ 0.20f, 0.36f, 0.345f }, 0.04f, f);
    m.schau = gedreht(0, 0, -12); m.hoch = 16.f;
}
void ding::mietvertrag(Modell& m) {
    m.duenn = true;
    for (int i = 3; i >= 1; i--) m.mit(versetzt(vec3(0.03f * float(i), -0.025f * float(i), -0.035f * float(i))) * gedreht(0, 0, -1.6f * float(i)), [&] { m.platte(eck(-0.70f, -1.f, 0.70f, 1.f), -0.012f, 0.012f, i % 2 ? Pigment(0xE2DACA, 0xD0C6B6, 0.3f) : PAPIER, 6.f); });
    m.verzug = [](vec3 p) { float k = std::max(0.f, p.x - p.y - 1.42f); return p + vec3(-0.35f * k, 0.35f * k, 1.1f * k); };
    m.platte(eck(-0.70f, -1.f, 0.70f, 1.f), -0.012f, 0.014f, WEISS, 6.f); const float z = 0.016f;
    m.text("MIETVERTRAG", { 0, 0.78f, z }, 0.135f, TINTE, 0.026f); m.linie2({ { -0.54f, 0.67f }, { 0.54f, 0.67f } }, z, 0.022f, TINTE); m.text("Bogen 18", { 0, 0.50f, z }, 0.17f, ROT, 0.03f);
    for (int k = 0; k < 3; k++) { float y = 0.27f - 0.27f * float(k); m.text(std::to_string(k + 1) + ".", { -0.52f, y, z }, 0.12f, TINTE); for (int i = 0; i < 3; i++) m.linie2({ { -0.38f, y + 0.03f - 0.075f * float(i) }, { i == 2 ? 0.10f + 0.12f * float(k) : 0.54f, y + 0.03f - 0.075f * float(i) } }, z, 0.022f, hex(0x7C8098)); }
    m.linie2({ { -0.55f, -0.76f }, { -0.05f, -0.76f } }, z, 0.016f, TINTE); m.linie2({ { -0.52f, -0.72f }, { -0.42f, -0.58f }, { -0.36f, -0.74f }, { -0.26f, -0.62f }, { -0.18f, -0.72f }, { -0.06f, -0.64f } }, z, 0.028f, hex(0x2E48A8), false, true);
    // Siegel
    m.mit(versetzt(vec3(0.34f, -0.62f, z)), [&] { m.fein(0.045f, 0.12f, [&] { m.platte([&] { Umriss s; for (int i = 0; i < 22; i++) { float a = float(i) / 22.f * 2.f * PI, R = i % 2 ? 0.215f : 0.18f; s.push_back({ std::cos(a) * R, std::sin(a) * R }); } return s; }(), 0.f, 0.05f, Pigment(0xC23A2C, 0xA22C28, 0.3f), 30.f); }); m.linie(raum(kreis({ 0, 0 }, 0.12f, 0.12f, 12), 0.05f), 0.022f, hex(0xF08C74), true, true); });
    m.linie2({ { -0.60f, 0.86f }, { -0.50f, 0.94f } }, z + 0.01f, 0.03f, hex(0x9AA2B4));      // Klammer
    m.schau = gedreht(-7, 0, 5);
}
void ding::kronkorken(Modell& m) {
    auto deckel = [&](Pigment p, vec3 zeichen, int art, float knick) {
        auto P = [knick](float R0, float y0, float R1, float y1, float zack) { return [=](float u, float v) { float a = u * 2.f * PI, k = std::cos(a * 21.f) * zack * v, R = lerp(R0, R1, v) + k; vec3 q(std::sin(a) * R, lerp(y0, y1, v), std::cos(a) * R); q.y += knick * std::max(0.f, q.x - 0.1f) * std::max(0.f, q.x - 0.1f); return q; }; };
        m.fein(0.045f, 0.16f, [&] { m.haut(P(0.79f, -0.20f, 0.60f, 0.08f, 0.f), 84, 1, p, true, true); });
        auto kr = [&](float u, float v) { float a = u * 2.f * PI, z = std::cos(a * 21.f) * 0.045f * (1.f - v), R = lerp(0.80f, 0.64f, v) + z; vec3 q(std::sin(a) * R, lerp(-0.20f, 0.10f, v), std::cos(a) * R); q.y += knick * std::max(0.f, q.x - 0.1f) * std::max(0.f, q.x - 0.1f); return q; };
        m.fein(0.05f, 0.22f, [&] { m.haut(kr, 126, 1, p, true, true); });
        auto ob = [&](float u, float v) { float a = u * 2.f * PI, R = lerp(0.64f, 0.f, v); vec3 q(std::sin(a) * R, 0.10f + 0.07f * smooth01(0.f, 0.25f, v), std::cos(a) * R); q.y += knick * std::max(0.f, q.x - 0.1f) * std::max(0.f, q.x - 0.1f); return q; }; m.haut(ob, 30, 5, p, false, true);
        for (int i = 0; i < 21; i++) { float a = (float(i) + 0.5f) / 21.f * 2.f * PI; auto q = [&](float R, float y) { vec3 s(std::sin(a) * R, y, std::cos(a) * R); s.y += knick * std::max(0.f, s.x - 0.1f) * std::max(0.f, s.x - 0.1f); return s; }; m.linie({ q(0.765f, -0.20f), q(0.63f, 0.08f) }, 0.024f, p.main * 0.52f, false, true, q(1.f, 0.3f)); }
        const vec3 up(0, 1, 0); auto s = [&](float a, float R) { return vec3(std::sin(a) * R, 0.185f + knick * std::max(0.f, std::sin(a) * R - 0.1f) * std::max(0.f, std::sin(a) * R - 0.1f), -std::cos(a) * R); };
        if (art == 0) for (int i = 0; i < 5; i++) { float a = float(i) * 2.f * PI / 5.f; m.linie({ s(a, 0.42f), s(a + 0.5f, 0.12f) }, 0.12f, zeichen, false, true, up); m.linie({ s(a, 0.42f), s(a - 0.5f, 0.12f) }, 0.12f, zeichen, false, true, up); m.linie({ s(a, 0.30f), s(a + PI, 0.10f) }, 0.13f, zeichen, false, true, up); }
        else if (art == 1) { Weg w; for (int i = 0; i < 16; i++) w.push_back(s(float(i) / 16.f * 2.f * PI, 0.36f)); m.linie(w, 0.09f, zeichen, true, true, up); m.punkt(s(0, 0), 0.14f, zeichen, up); }
        else { m.linie({ s(2.4f, 0.42f), s(0, 0.05f), s(-0.6f, 0.42f) }, 0.12f, zeichen, false, true, up); m.linie({ s(-2.4f, 0.42f), s(0, 0.05f), s(0.6f, 0.42f) }, 0.12f, zeichen, false, true, up); }
    };
    m.mit(versetzt(vec3(0.02f, 0, 0.30f)), [&] { deckel(Pigment(0xC8402E, 0xAC3228, 0.3f, 0.06f), hex(0xF6E2A8), 0, 0.35f); });
    m.mit(versetzt(vec3(-0.95f, 0.02f, -0.75f)) * gedreht(4, 40, 0), [&] { deckel(Pigment(0x3E78A8, 0x2E608E, 0.3f, 0.06f), hex(0xF2EEE2), 1, 0.f); });
    m.mit(versetzt(vec3(0.80f, 0.20f, -0.80f)) * gedreht(0, 20, 14), [&] { deckel(Pigment(0xE0B23E, 0xC6942E, 0.3f, 0.06f), hex(0x3A5E3E), 2, 0.f); });
    m.hoch = 40.f;
}
void ding::nagel(Modell& m) {
    Pigment e(0x8E96A8, 0x747C92, 0.35f, 0.08f); Ton t = [](float u, float v, vec3 c) { return noise2(u * 5.f, v * 14.f, 5u) > 0.60f ? misch(c, hex(0xB4643A), 0.6f) : c; };
    m.fein(0.045f, 0.30f, [&] { m.rohr({ { 0.f, 0.90f, 0 }, { 0.f, 0.35f, 0 }, { 0.05f, -0.10f, 0 }, { 0.22f, -0.50f, 0 }, { 0.46f, -0.80f, 0 } }, 0.058f, 0.052f, e, false, true, t); m.rohr({ { 0.45f, -0.79f, 0 }, { 0.70f, -1.05f, 0 } }, 0.053f, 0.003f, e, false, false); });
    m.dreh({ { 0.055f, 0.86f }, { 0.20f, 0.90f }, { 0.22f, 0.93f }, { 0.20f, 0.98f }, { 0.f, 1.0f } }, Pigment(0xAAB2C2, 0x8E96AA, 0.35f)); m.linie({ { -0.19f, 0.935f, 0.11f }, { 0.f, 0.935f, 0.22f }, { 0.19f, 0.935f, 0.11f } }, 0.03f, GLANZ, false, true);
    for (int i = 0; i < 4; i++) m.linie({ { -0.05f, 0.80f - 0.055f * float(i), 0.035f }, { 0.f, 0.79f - 0.055f * float(i), 0.062f }, { 0.05f, 0.80f - 0.055f * float(i), 0.035f } }, 0.016f, hex(0x4A5068), false, true);
    m.linie({ { -0.025f, 0.55f, 0.055f }, { -0.02f, 0.20f, 0.055f }, { 0.04f, -0.15f, 0.055f }, { 0.20f, -0.52f, 0.055f }, { 0.44f, -0.81f, 0.05f } }, 0.022f, hex(0xE6ECF4), false, true);
    m.schau = gedreht(16, 0, 38); m.hoch = 16.f;
}
void ding::visitenkarte(Modell& m) {
    m.duenn = true;
    m.platte(eck(-1.f, -0.60f, 1.f, 0.60f), -0.022f, 0.022f, Pigment(0xF8F4EA, 0xEAE4DA, 0.3f, 0.03f), 3.f); const float z = 0.024f; vec3 gold = hex(0xC89A4A), g = hex(0x3C4258);
    m.linie2(eck(-0.93f, -0.53f, 0.93f, 0.53f), z, 0.022f, gold, true);
    // Haus als Zeichen: drei gerade Tuerme
    m.fein(0.035f, 0.2f, [&] { float h[3] = { 0.30f, 0.46f, 0.22f }; for (int i = 0; i < 3; i++) m.platte(eck(-0.80f + 0.13f * float(i), -0.02f, -0.70f + 0.13f * float(i), -0.02f + h[i]), z, z + 0.01f, pig(gold, gold * 0.85f), 90.f); });
    m.text("Dr. Valerie", { 0.20f, 0.30f, z }, 0.13f, g, 0.020f); m.text("SANDMANN", { 0.20f, 0.08f, z }, 0.185f, g, 0.030f);
    m.linie2({ { -0.80f, -0.14f }, { 0.80f, -0.14f } }, z, 0.018f, gold); m.text("Häuser und Hallen", { 0.f, -0.29f, z }, 0.115f, hex(0x5A5E76)); for (int i = 0; i < 9; i++) m.linie2({ { -0.42f + 0.10f * float(i), -0.44f }, { -0.36f + 0.10f * float(i), -0.44f } }, z, 0.028f, hex(0x8C90A4));
    m.schau = gedreht(-8, 0, 6);
}
void ding::plakat(Modell& m) {
    m.duenn = true;
    m.verzug = [](vec3 p) { float k = std::max(0.f, -p.x - p.y - 1.40f); return p + vec3(0.25f * k, 0.25f * k, 1.0f * k + 0.05f * std::sin(p.y * 3.f)); };
    m.platte(eck(-0.72f, -1.f, 0.72f, 1.f), -0.018f, 0.018f, Pigment(0xF4E8CC, 0xE6D6B4, 0.3f, 0.04f), 5.f); const float z = 0.03f;
    // Sonne aus dem Schornstein: alle Farben des Werks
    static const uint32_t F[] = { 0xC23A2C, 0xE8792A, 0xF0BE36, 0x4E9A5A, 0x3E86B0, 0x6A4C9C }; for (int i = 0; i < 6; i++) { float R = 0.60f - 0.075f * float(i); m.linie(raum(kreis({ 0, -0.05f }, R, R, 18, 0, 180), 0.022f), 0.095f, hex(F[i]), false, true); }
    m.fein(0.045f, 0.22f, [&] { m.platte({ { -0.62f, -0.42f }, { 0.62f, -0.42f }, { 0.62f, -0.10f }, { 0.42f, 0.04f }, { 0.42f, -0.10f }, { 0.20f, 0.04f }, { 0.20f, -0.10f }, { -0.16f, -0.10f }, { -0.16f, 0.04f }, { -0.38f, -0.10f }, { -0.38f, 0.04f }, { -0.62f, -0.10f } }, z + 0.01f, z + 0.02f, Pigment(0x3C3A5A, 0x4C486E, 0.35f), 88.f); m.platte({ { -0.09f, -0.12f }, { 0.13f, -0.12f }, { 0.10f, 0.26f }, { -0.06f, 0.26f } }, z + 0.015f, z + 0.025f, Pigment(0x3C3A5A, 0x4C486E, 0.35f), 88.f); });
    for (int i = 0; i < 6; i++) if (i != 3) m.punkt({ -0.50f + 0.20f * float(i), -0.27f, z + 0.03f }, 0.045f, hex(0xF6D468));
    m.text("KOMMT", { 0, 0.77f, 0.035f }, 0.23f, ROT, 0.045f); m.text("ALLE!", { 0, -0.62f, 0.035f }, 0.27f, ROT, 0.052f); m.text("Farbwerk, Halle Rot", { 0, -0.86f, 0.04f }, 0.09f, TINTE, 0.020f);
    Pigment tesa(0xE8DDB0, 0xD8CA94, 0.3f, 0.04f); for (float s : { -1.f, 1.f }) m.mit(versetzt(vec3(s * 0.66f, 0.94f, 0.02f)) * gedreht(0, 0, s * -42.f), [&] { m.fein(0.05f, 0.16f, [&] { m.platte(eck(-0.17f, -0.065f, 0.17f, 0.065f), 0.02f, 0.035f, tesa, 0.f); }); });
    m.schau = gedreht(-5, 0, -3);
}
void ding::kreide(Modell& m) {
    vec3 f = m.farbe; Pigment fa = pig(glm::clamp(f, vec3(0), vec3(1)), f * 0.84f, 0.3f, 0.06f); bool dunkel = luma(f) < 0.35f; Pigment pa = dunkel ? Pigment(0xE8DCC4, 0xD6C8AE, 0.3f, 0.04f) : Pigment(0x4A4460, 0x5A5272, 0.3f, 0.06f);
    m.dreh({ { 0.f, -0.98f }, { 0.22f, -0.97f }, { 0.25f, -0.93f }, { 0.25f, -0.78f } }, fa, false); m.dreh({ { 0.265f, -0.80f }, { 0.265f, 0.30f } }, pa, true); auto spitze = [](float a, float R) { float k = 1.f - R / 0.25f; vec3 p(std::sin(a) * R, 0.72f, std::cos(a) * R); p.y += 0.17f * std::sqrt(std::max(0.f, 1.f - (1.f - k) * (1.f - k))) - 0.75f * p.x; return p; };
    m.haut([=](float u, float v) { float a = u * 2.f * PI; vec3 o = spitze(a, 0.25f); o.y = lerp(0.28f, o.y, v); return o; }, 24, 3, fa, true, true);
    m.haut([=](float u, float v) { return spitze(u * 2.f * PI, lerp(0.25f, 0.f, v)); }, 24, 5, fa, false, true);      // schraeg abgemalt
    // Papier: abgerissener Rand, Streifen
    for (int i = 0; i < 16; i++) { float a = float(i) / 16.f * 2.f * PI, c = a + 0.40f, h = (i % 2 ? 0.05f : -0.03f); m.linie({ { std::sin(a) * 0.27f, 0.30f + h, std::cos(a) * 0.27f }, { std::sin(c) * 0.27f, 0.30f - h, std::cos(c) * 0.27f } }, 0.045f, dunkel ? hex(0xFFF6E2) : hex(0xF0E6D0), false, true, { std::sin(a), 0, std::cos(a) }); }
    for (float y : { -0.70f, -0.56f, 0.12f }) { Weg w; for (int i = 0; i < 16; i++) { float a = float(i) / 16.f * 2.f * PI; w.push_back({ std::sin(a) * 0.268f, y, std::cos(a) * 0.268f }); } m.linie(w, y < -0.6f ? 0.07f : 0.03f, glm::clamp(f, vec3(0), vec3(1)), true, true); }
    m.linie({ { -0.12f, 0.36f, 0.225f }, { -0.12f, 0.78f, 0.225f } }, 0.045f, misch(f, vec3(1), 0.6f), false, true, { -.5f, 0, .85f });
    m.linie({ { 0.03f, -0.36f, 0.27f }, { 0.10f, -0.22f, 0.25f }, { -0.08f, -0.14f, 0.26f }, { 0.04f, -0.02f, 0.27f } }, 0.045f, glm::clamp(f, vec3(0), vec3(1)), false, true);      // Schnoerkel als Marke
    m.schau = gedreht(12, 0, -38); m.hoch = 16.f;
}
void ding::mischkreide(Modell& m) {
    // selbst gerollt: krumm, marmoriert, in Zeitung und Schnur gewickelt
    vec3 f = glm::clamp(m.farbe, vec3(0), vec3(1)), h = misch(f, vec3(1), 0.38f), d = f * 0.62f; vec3 warm = glm::clamp(vec3(f.r + 0.16f, f.g * 0.92f + 0.04f, f.b * 0.80f), vec3(0), vec3(1)), kalt = glm::clamp(vec3(f.r * 0.80f, f.g * 0.94f + 0.03f, f.b + 0.16f), vec3(0), vec3(1));
    m.verzug = [](vec3 p) { float k = 1.f + 0.045f * std::sin(p.y * 6.f + 1.f) + 0.03f * std::sin(p.y * 13.f); return vec3(p.x * k + 0.07f * std::sin(p.y * 2.2f), p.y, p.z * k); };
    m.dreh({ { 0.f, -1.05f }, { 0.15f, -1.03f }, { 0.24f, -0.94f }, { 0.27f, -0.78f }, { 0.28f, 0.50f }, { 0.25f, 0.74f }, { 0.17f, 0.92f }, { 0.08f, 1.02f }, { 0.f, 1.04f } }, pig(f, misch(f, d, 0.4f), 0.35f, 0.05f), false, [=](float u, float v, vec3 c) { float s = std::sin(u * 2.f * PI + v * 17.f + 2.5f * noise2(u * 4.f, v * 6.f, 9u)); return s > 0.62f ? h : s < -0.72f ? d : s > 0.15f ? misch(c, warm, 0.6f) : s < -0.3f ? misch(c, kalt, 0.6f) : c; });
    for (int k = 0; k < 2; k++) { Weg w; for (int i = 0; i < 30; i++) { float v = float(i) / 29.f, a = v * 9.f + float(k) * PI; w.push_back({ std::sin(a) * 0.285f, lerp(0.16f, 0.66f, v), std::cos(a) * 0.285f }); } m.linie(w, 0.05f, k ? h : d, false, true); }
    // Zeitungspapier unten
    m.fein(0.06f, 0.3f, [&] { m.dreh({ { 0.300f, -0.68f }, { 0.310f, 0.02f } }, Pigment(0xE6DCC6, 0xD2C6B0, 0.3f, 0.04f), true); });
    for (int j = 0; j < 7; j++) for (int i = 0; i < 9; i++) { float a = float(i) / 9.f * 2.f * PI + 0.15f * float(j % 2), y = -0.66f + 0.09f * float(j); if (y > -0.40f && y < -0.22f) continue; auto q = [&](float w) { return vec3(std::sin(w) * 0.318f, y, std::cos(w) * 0.318f); }; m.linie({ q(a), q(a + 0.24f), q(a + 0.5f) }, 0.020f, hex(0x7A7684), false, true, q(a + 0.25f)); }
    for (int j = 0; j < 3; j++) { Weg w; for (int i = 0; i < 16; i++) { float a = float(i) / 16.f * 2.f * PI; w.push_back({ std::sin(a) * 0.325f, -0.36f + 0.045f * float(j) + 0.02f * std::sin(a), std::cos(a) * 0.325f }); } m.linie(w, 0.038f, hex(0xB4803E), true, true); }
    m.linie({ { 0, -0.31f, 0.35f }, { 0.13f, -0.20f, 0.40f }, { 0.19f, -0.34f, 0.38f }, { 0.02f, -0.32f, 0.36f }, { -0.15f, -0.20f, 0.39f }, { -0.18f, -0.36f, 0.37f }, { 0, -0.31f, 0.36f } }, 0.04f, hex(0xC8924A), false, true); m.linie({ { 0.02f, -0.32f, 0.36f }, { 0.09f, -0.52f, 0.38f } }, 0.034f, hex(0xC8924A)); m.linie({ { -0.02f, -0.32f, 0.36f }, { -0.08f, -0.55f, 0.38f } }, 0.034f, hex(0xC8924A));
    m.schau = gedreht(10, 0, -30); m.hoch = 16.f;
}
void ding::papier(Modell& m) {
    m.duenn = true;
    static const uint32_t F[] = { 0x9A7850, 0xD8C49C, 0xF0EAE0, 0xE6DCC8, 0xF6F2EA };
    for (int i = 0; i < 5; i++) {
        if (i == 4) m.verzug = [](vec3 p) { float k = std::max(0.f, p.x + p.y - 1.30f); return p + vec3(-0.45f * k, -0.45f * k, 1.0f * k); };
        m.mit(versetzt(vec3(0.f, 0.f, 0.055f * float(i))) * gedreht(0, 0, 8.f - 3.4f * float(i) + (i == 4 ? 4.f : 0.f)), [&] { m.platte(eck(-0.74f, -0.98f, 0.74f, 0.98f), -0.014f, 0.014f, pig(hex(F[i]), hex(F[i]) * 0.92f, 0.3f, 0.04f), 6.f + 20.f * float(i)); m.linie2(eck(-0.74f, -0.98f, 0.74f, 0.98f), 0.012f, 0.018f, hex(F[i]) * 0.72f, true); });
    }
    m.mit(versetzt(vec3(0, 0, 0.24f)) * gedreht(0, 0, -1.6f), [&] {      // oben eine angefangene Skizze: der Schornstein
        vec3 k = hex(0x5A5668); m.linie2({ { -0.42f, -0.52f }, { 0.44f, -0.50f } }, 0.f, 0.028f, k); m.linie2({ { 0.02f, -0.50f }, { 0.05f, 0.36f }, { 0.20f, 0.36f }, { 0.24f, -0.50f } }, 0.f, 0.030f, k); m.linie2({ { -0.40f, -0.51f }, { -0.40f, -0.16f }, { -0.18f, 0.f }, { -0.18f, -0.16f }, { 0.02f, 0.f } }, 0.f, 0.028f, k); m.linie2({ { 0.12f, 0.42f }, { 0.00f, 0.52f }, { -0.12f, 0.46f }, { -0.26f, 0.58f } }, 0.f, 0.034f, hex(0xC8603C), false, true); for (int i = 0; i < 4; i++) m.linie2({ { 0.07f + 0.04f * float(i), -0.44f }, { 0.08f + 0.035f * float(i), -0.10f } }, 0.f, 0.02f, k); });
    m.schau = gedreht(-10, 0, 0);
}
void ding::pinsel(Modell& m) {
    Pigment lack(0xB8402E, 0x9A3428, 0.3f, 0.08f), haar(0x8C5C36, 0x6E4428, 0.4f, 0.12f); vec3 bl = hex(0x3E7EC0);
    m.dreh({ { 0.f, -1.f }, { 0.035f, -0.99f }, { 0.045f, -0.95f }, { 0.06f, -0.60f }, { 0.095f, -0.10f }, { 0.10f, 0.06f }, { 0.08f, 0.20f } }, lack, true, [](float, float v, vec3 c) { return v < 0.10f ? hex(0xE8D8B0) : c; });
    m.dreh({ { 0.085f, 0.16f }, { 0.095f, 0.17f }, { 0.10f, 0.28f }, { 0.13f, 0.50f }, { 0.125f, 0.52f } }, Pigment(0xD4DAE4, 0xB0B8C8, 0.35f, 0.05f)); for (float y : { 0.25f, 0.30f, 0.44f }) { Weg w; for (int i = 0; i < 12; i++) { float a = float(i) / 12.f * 2.f * PI, R = 0.105f + (y - 0.25f) * 0.11f; w.push_back({ std::sin(a) * R, y, std::cos(a) * R }); } m.linie(w, 0.022f, hex(0x6E7690), true, true); }
    m.fein(0.04f, 0.30f, [&] { m.dreh({ { 0.12f, 0.50f }, { 0.155f, 0.62f }, { 0.155f, 0.74f }, { 0.11f, 0.88f }, { 0.04f, 0.98f }, { 0.f, 1.01f } }, haar, true, [bl](float u, float v, vec3 c) { return v > 0.36f + 0.12f * noise1(u * 12.f) ? misch(c, bl, 0.88f) : c; }); });
    for (int i = 0; i < 9; i++) { float a = float(i) * 0.7f; m.linie({ { std::sin(a) * 0.15f, 0.72f, std::cos(a) * 0.15f }, { std::sin(a) * 0.10f, 0.90f, std::cos(a) * 0.10f }, { std::sin(a) * 0.04f, 1.02f, std::cos(a) * 0.04f } }, 0.028f, i % 3 ? bl : hex(0x86B8E6), false, true, { std::sin(a), 0.3f, std::cos(a) }); }
    m.linie({ { -0.035f, -0.70f, 0.055f }, { -0.045f, -0.05f, 0.09f } }, 0.022f, hex(0xF4A088)); for (int i = 0; i < 4; i++) m.punkt({ 0.02f - 0.02f * float(i % 2), -0.42f + 0.13f * float(i), 0.09f }, 0.022f, i % 2 ? hex(0xE8C040) : bl);      // alte Kleckse
    m.schau = gedreht(6, 0, -40); m.hoch = 12.f;
}
void ding::radierer(Modell& m) {
    m.verzug = [](vec3 p) { float ab = std::max(0.f, p.x + p.y * 0.7f - 1.02f), k2 = std::max(0.f, -p.x - p.y - 1.18f); return vec3(p.x + p.y * 0.22f - ab * 0.7f + k2 * 0.4f, p.y - ab * 0.5f + k2 * 0.3f, p.z * (1.f - 0.10f * std::abs(p.x))); };
    Pigment ro(0xD8604A, 0xC24C3E, 0.3f, 0.06f), bl(0x4E78A8, 0x3E6490, 0.3f, 0.06f); auto K = [&](float x0, float x1, const Pigment& p) { m.quader({ (x0 + x1) * 0.5f, 0, 0 }, { (x1 - x0) * 0.5f, 0.42f, 0.24f }, p); };
    K(-1.f, 0.26f, ro); K(0.26f, 1.f, bl);
    m.linie2({ { 0.26f, -0.42f }, { 0.26f, 0.42f } }, 0.245f, 0.035f, hex(0xF2E2D0)); m.linie({ { 0.26f, 0.43f, 0.24f }, { 0.26f, 0.43f, -0.24f } }, 0.035f, hex(0xF2E2D0), false, true, { 0, 1, 0 });
    m.linie({ { -0.98f, 0.42f, 0.235f }, { 0.24f, 0.42f, 0.24f } }, 0.035f, hex(0xF29A82), false, true, { 0, .7f, .7f }); m.linie({ { 0.28f, 0.42f, 0.24f }, { 0.66f, 0.42f, 0.24f } }, 0.035f, hex(0x92B6DC), false, true, { 0, .7f, .7f });
    m.linie2({ { -0.40f, 0.02f }, { -0.30f, 0.14f }, { -0.17f, 0.10f }, { -0.38f, -0.20f }, { -0.42f, -0.20f }, { -0.63f, 0.10f }, { -0.50f, 0.15f }, { -0.40f, 0.02f } }, 0.25f, 0.035f, hex(0xFBE6D6), false, true);      // gekritzeltes Herz
    for (int i = 0; i < 7; i++) m.linie2({ { 0.60f + 0.05f * float(i), -0.30f + 0.03f * float(i) }, { 0.68f + 0.045f * float(i), 0.04f + 0.02f * float(i) } }, 0.25f, 0.024f, i % 2 ? hex(0x34405E) : hex(0x6E8CB0));      // Graphit an der Ecke
    m.verzug = {}; for (int i = 0; i < 9; i++) { vec3 p(0.72f + m.r.sym(0.45f), -0.43f, 0.45f + m.r.sym(0.22f)); m.fein(0.03f, 0.08f, [&] { m.rohr({ p, p + vec3(0.05f, 0.03f, 0.02f), p + vec3(0.11f, 0.f, m.r.sym(0.05f)) }, 0.024f, 0.012f, i % 3 ? Pigment(0x9A8C98, 0x7E7288) : ro); }); }
    m.schau = gedreht(0, 0, 0); m.hoch = 30.f;
}
void ding::geld(Modell& m) {
    m.duenn = true;
    struct S { const char* t; uint32_t a, b; float w; }; static const S N[] = { { "20", 0x5E8AB8, 0x7CA6CC, 24.f }, { "10", 0xC8604E, 0xDA8468, 2.f }, { "50", 0xD88E3C, 0xE6AC62, -20.f } };
    int i = 0; for (const S& s : N) {
        m.mit(versetzt(vec3(0, -0.45f, 0.05f * float(i))) * gedreht(0, 0, s.w) * versetzt(vec3(0, 0.62f, 0)), [&] {
            vec3 a = hex(s.a), hell = misch(a, hex(0xF8F0DC), 0.72f), d = a * 0.62f; m.platte(eck(-0.44f, -0.62f, 0.44f, 0.70f), -0.014f, 0.014f, pig(hell, misch(hell, a, 0.25f), 0.35f, 0.04f), 85.f); m.linie2(eck(-0.41f, -0.59f, 0.41f, 0.67f), 0.014f, 0.034f, a, true);
            m.text(s.t, { -0.17f, 0.50f, 0.014f }, 0.23f, d, 0.044f); m.linie(raum(kreis({ 0.08f, -0.02f }, 0.24f, 0.24f, 14), 0.014f), 0.05f, a, true, true); m.linie2({ { -0.05f, -0.14f }, { -0.05f, 0.03f }, { 0.08f, 0.13f }, { 0.21f, 0.03f }, { 0.21f, -0.14f } }, 0.014f, 0.045f, d, false, true); for (int k = 0; k < 3; k++) m.linie2({ { -0.32f, -0.36f - 0.07f * float(k) }, { 0.32f, -0.36f - 0.07f * float(k) } }, 0.014f, 0.022f, a); });
        i++;
    }
    auto muenze = [&](vec3 p, float R, const Pigment& au, const Pigment& in, const char* t, float kipp) { m.mit(versetzt(p) * gedreht(kipp, 0, 0) * gedreht(90, 0, 0), [&] { m.fein(0.045f, 0.18f, [&] { m.dreh({ { 0.f, -0.045f }, { R, -0.045f }, { R * 1.02f, 0.f }, { R, 0.045f }, { R * 0.70f, 0.045f } }, au); m.dreh({ { R * 0.70f, 0.045f }, { 0.f, 0.045f } }, in); }); }); m.mit(versetzt(p) * gedreht(kipp, 0, 0), [&] { m.linie(raum(kreis({ 0, 0 }, R * 0.90f, R * 0.90f, 14), 0.05f), 0.024f, in.main * 0.62f, true, true); m.text(t, { 0, 0, 0.05f }, R * 0.95f, hex(0x5C4420), R * 0.17f); }); };
    Pigment gold(0xD8AC4C, 0xBE8E38, 0.35f, 0.06f), silber(0xD2D6DE, 0xB2B8C6, 0.35f, 0.05f); muenze({ -0.42f, -0.62f, 0.30f }, 0.27f, silber, gold, "2", 0); muenze({ 0.10f, -0.74f, 0.38f }, 0.235f, gold, silber, "1", 0); muenze({ 0.50f, -0.62f, 0.30f }, 0.20f, gold, gold, "50", 0);
    m.schau = gedreht(-8, 0, 0);
}
void ding::kassette(Modell& m) {
    m.duenn = true;
    Pigment ge(0x5C6484, 0x4C5270, 0.35f, 0.07f), et(0xF4EAD0, 0xE4D6B4, 0.3f, 0.04f); const float d = 0.10f;
    m.platte(eck(-1.f, -0.63f, 1.f, 0.63f, 0.06f), -d, d, ge, 4.f); m.linie2(eck(-0.985f, -0.615f, 0.985f, 0.615f, 0.06f), d, 0.028f, hex(0x9CA6C8), true);
    m.fein(0.05f, 0.26f, [&] { m.platte({ { -0.66f, -0.63f }, { 0.66f, -0.63f }, { 0.58f, -0.36f }, { -0.58f, -0.36f } }, d, d + 0.045f, Pigment(0x6E7698, 0x5C6484, 0.35f), 2.f); m.platte(eck(-0.86f, -0.28f, 0.86f, 0.52f, 0.05f), d, d + 0.012f, et, 2.f); }); m.linie2({ { -0.66f, -0.62f }, { -0.58f, -0.36f }, { 0.58f, -0.36f }, { 0.66f, -0.62f } }, d + 0.045f, 0.022f, hex(0x9CA6C8));
    m.fein(0.045f, 0.24f, [&] { for (int i = 0; i < 2; i++) m.platte(eck(-0.855f, -0.27f + 0.10f * float(i), 0.855f, -0.18f + 0.10f * float(i)), d + 0.012f, d + 0.018f, i ? Pigment(0xE89A3C, 0xD88430, 0.3f) : Pigment(0xC8482E, 0xB03A2A, 0.3f), 0.f); m.platte(eck(-0.50f, -0.17f, 0.50f, 0.15f, 0.12f), d + 0.018f, d + 0.03f, Pigment(0x47405A, 0x564C68, 0.3f), 0.f); });
    for (float s : { -1.f, 1.f }) { m.mit(versetzt(vec3(s * 0.32f, -0.01f, d + 0.03f)), [&] { m.punkt({ 0, 0, 0 }, 0.125f, hex(0xF6F0E4)); m.punkt({ 0, 0, 0.02f }, 0.060f, hex(0x47405A)); for (int k = 0; k < 6; k++) { float a = float(k) * PI / 3.f + 0.2f * s; m.linie({ { std::cos(a) * 0.105f, std::sin(a) * 0.105f, 0.022f }, { std::cos(a) * 0.06f, std::sin(a) * 0.06f, 0.022f } }, 0.032f, hex(0x47405A)); } }); }
    m.fein(0.04f, 0.14f, [&] { m.platte(eck(-0.15f, -0.11f, 0.15f, 0.10f), d + 0.03f, d + 0.036f, Pigment(0x8A5A3E, 0x74482F, 0.3f), 0.f); });
    m.text("Für T.", { -0.12f, 0.33f, d + 0.012f }, 0.22f, hex(0x2E48A8), 0.036f); m.linie2({ { 0.52f, 0.26f }, { 0.62f, 0.40f }, { 0.74f, 0.36f }, { 0.52f, 0.19f }, { 0.33f, 0.37f }, { 0.44f, 0.41f }, { 0.52f, 0.26f } }, d + 0.016f, 0.036f, ROT, false, true);
    for (vec2 p : { vec2(-0.93f, 0.56f), vec2(0.93f, 0.56f), vec2(-0.93f, -0.56f), vec2(0.93f, -0.56f) }) m.punkt(vec3(p, d + 0.01f), 0.032f, hex(0xC4CADA)); for (float x : { -0.42f, -0.20f, 0.20f, 0.42f }) m.punkt({ x, -0.50f, d + 0.055f }, 0.04f, hex(0x343852));
    m.schau = gedreht(-6, 0, 7);
}
void ding::kamera(Modell& m) {      // alte Sucherkamera mit rotem Leder, die Ecke ist mit Klebeband geflickt
    const Pigment leder(0xA8402E, 0x8A3024, 0.35f, 0.08f), blech(0xC9CCD6, 0xAEB2C0, 0.3f, 0.05f), schwarz(0x2A2733, 0x3A3646, 0.3f, 0.06f), glas(0x3C5A94, 0x2A3C70, 0.35f, 0.08f);
    m.quader({ 0, -0.14f, 0 }, { 0.98f, 0.42f, 0.26f }, leder, hex(0x5E2018)); m.quader({ 0, 0.38f, 0 }, { 0.98f, 0.11f, 0.26f }, blech, hex(0x767A8A)); m.quader({ 0, 0.58f, 0 }, { 0.34f, 0.12f, 0.20f }, blech, hex(0x767A8A));
    m.mit(versetzt(vec3(0, -0.10f, 0.24f)) * gedreht(90, 0, 0), [&] { m.dreh({ { 0.44f, 0.f }, { 0.44f, 0.12f }, { 0.38f, 0.14f }, { 0.38f, 0.32f }, { 0.31f, 0.34f }, { 0.28f, 0.26f } }, schwarz); m.dreh({ { 0.29f, 0.25f }, { 0.18f, 0.29f }, { 0.f, 0.31f } }, glas); });
    m.linie(raum(kreis({ 0, -0.10f }, 0.41f, 0.41f, 22), 0.385f), 0.045f, hex(0xE8EAF2), true); m.linie(raum(kreis({ -0.01f, -0.09f }, 0.17f, 0.17f, 10, 100, 190), 0.60f), 0.055f, hex(0xDDEBFF)); m.punkt({ 0.09f, -0.19f, 0.60f }, 0.03f, hex(0xBFD4FF));
    m.quader({ 0, 0.59f, 0.21f }, { 0.20f, 0.065f, 0.02f }, glas, hex(0x23203A)); m.mit(versetzt(vec3(0.66f, 0.49f, 0)), [&] { m.dreh({ { 0.13f, 0.f }, { 0.13f, 0.09f }, { 0.f, 0.10f } }, Pigment(0xE8B23A, 0xD09828, 0.3f), true); }); m.mit(versetzt(vec3(-0.66f, 0.49f, 0)), [&] { m.dreh({ { 0.19f, 0.f }, { 0.19f, 0.08f }, { 0.f, 0.09f } }, schwarz, true); });
    m.mit(versetzt(vec3(0.80f, -0.42f, 0.275f)) * gedreht(0, 0, 38), [&] { m.platte(eck(-0.24f, -0.075f, 0.24f, 0.075f), 0.f, 0.015f, Pigment(0xE6DDBE, 0xD2C69E, 0.3f), 3.f); });
    m.rohr({ { -0.98f, 0.30f, 0 }, { -1.10f, 0.02f, 0.12f }, { -0.92f, -0.66f, 0.30f }, { 0.f, -0.86f, 0.36f }, { 0.92f, -0.66f, 0.30f }, { 1.10f, 0.02f, 0.12f }, { 0.98f, 0.30f, 0 } }, 0.035f, 0.035f, Pigment(0x7A5638, 0x5E4028, 0.3f));
    m.schau = gedreht(4, -20, -3);
}
