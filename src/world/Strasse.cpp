// Boden: Gehweg, Bordstein, Pflaster mit alten Schienen, Pfuetzen, Kanaldeckel, Kleinkram
#include "world/Szene.h"

static int zoneBei(float x) { return x < -37 ? 7 : x < -14.2f ? 1 : x < 6 ? 2 : x < 34 ? 3 : x < 58 ? 4 : x < 80 ? 5 : 6; }

void baueStrasse(Szene& s) {
    Bau b(s.geo, 7, 4711); Rng& r = b.r; const vec3 oben(0, 1, 0);
    s.pfuetzen = { { -57.6f, 0.4f, 1.5f, 0.55f }, { -47.2f, 1.7f, 2.1f, 0.75f }, { -39.8f, -0.2f, 1.3f, 0.45f }, { -31.5f, 1.1f, 1.9f, 0.6f }, { -21.6f, 0.1f, 1.4f, 0.5f }, { -12.6f, 1.3f, 2.2f, 0.7f }, { -1.6f, 0.4f, 1.7f, 0.55f }, { 9.8f, 0.8f, 1.8f, 0.65f }, { 19.6f, 1.5f, 1.6f, 0.5f }, { 28.4f, 0.5f, 2.0f, 0.7f }, { 38.8f, 1.2f, 1.8f, 0.6f }, { 45.8f, 0.3f, 1.4f, 0.5f }, { 54.6f, 1.4f, 2.0f, 0.7f }, { 64.8f, 0.6f, 1.9f, 0.6f }, { 75.4f, 1.3f, 1.7f, 0.6f }, { 87.6f, 0.7f, 2.0f, 0.65f } };
    auto pf = [&](float x, float z, float rand) { for (const Pfuetze& p : s.pfuetzen) { float a = std::atan2(z - p.z, x - p.x), k = 1.f + 0.16f * std::sin(a * 3.f + p.x) + 0.1f * std::sin(a * 5.f + p.z * 3.f); vec2 d((x - p.x) / (p.rx * k), (z - p.z) / (p.rz * k)); if (glm::dot(d, d) < rand) return true; } return false; };
    // dunkler Grund
    for (float x = -78; x < 108; x += 2.f) { b.zone = zoneBei(x + 1); for (float z = -3.2f; z < 7.f; z += 1.7f) b.viereck({ x, -0.03f, z + 1.7f }, { x + 2, -0.03f, z + 1.7f }, { x + 2, -0.03f, z }, { x, -0.03f, z }, oben, z < -1.8f ? farbe::Gehweg.main : farbe::Pflaster.main * 0.8f); }

    // Gehwegplatten
    for (float x = -77; x < 107; x += 0.94f) {
        b.zone = zoneBei(x + 0.5f);
        for (int j = 0; j < 2; j++) {
            float z0 = -3.18f + 0.68f * float(j), z1 = z0 + 0.66f, dx = (j & 1) ? 0.47f : 0.f; vec3 ton = farbe::Gehweg.pick(r) * r.range(0.72f, 1.12f); if (r.chance(0.10f)) ton *= 0.6f;
            for (int i = 0; i < 6; i++) { float z = lerp(z0 + 0.05f, z1 - 0.05f, (float(i) + r.f()) / 6.f), a = x + dx + 0.03f, e = a + 0.9f; if (r.chance(0.08f)) continue; if (r.chance(0.3f)) e -= r.range(0.f, 0.5f); b.strich({ a, 0.005f, z }, { e, 0.005f, z + r.sym(0.05f) }, 0.12f, oben, ton * r.range(0.88f, 1.1f), 0.78f * r.range(0.8f, 1.1f)); }
            if (r.chance(0.75f)) b.linie({ x + dx, 0.01f, z0 }, { x + dx + r.sym(0.03f), 0.01f, z1 }, 0.022f, hex(0x9A98AC), 0.55f, oben);
        }
        if (r.chance(0.8f)) b.linie({ x, 0.01f, -2.51f }, { x + 0.94f, 0.01f, -2.51f }, 0.020f, hex(0x9A98AC), 0.45f, oben);
    }
    // Bordstein
    for (float x = -77; x < 107; x += 1.12f) {
        b.zone = zoneBei(x + 0.5f); vec3 c = farbe::Stein.pick(r); b.strich({ x + 0.02f, 0.02f, -1.80f }, { x + 1.12f, 0.02f, -1.80f }, 0.15f, oben, c, 0.9f); b.strich({ x + 0.02f, 0.015f, -1.70f }, { x + 1.1f, 0.015f, -1.70f }, 0.05f, vec3(0, 0, 1), c * 0.7f, 0.85f);
        b.linie({ x, 0.02f, -1.66f }, { x + 1.12f, 0.02f, -1.66f }, 0.030f, hex(0xA8A4B8), 0.62f, oben);
    }
    // vorn eine dunkle Grundierung, damit der untere Bildrand nicht leer bleibt
    for (int i = 0; i < 2300; i++) { float x = r.range(-77.f, 107.f), zz = r.range(1.0f, 6.6f), l = r.range(0.4f, 1.1f); if (pf(x, zz, 1.5f)) continue; b.zone = zoneBei(x); b.strich({ x - l, -0.02f, zz }, { x + l, -0.02f, zz + r.sym(0.08f) }, r.range(0.14f, 0.26f), oben, Pigment(0x4A4C6E, 0x5E5068, 0.35f, 0.14f).pick(r) * r.range(0.65f, 1.0f), 0.66f, Kind::Fill, 0.03f); }
    // Pflaster: ein Stein = ein Strich, nach vorn groesser und seltener
    auto weiche = [](float x) { float t = clamp01((x - 7.f) / 11.f); return lerp(2.45f, -3.2f, t * t * (3 - 2 * t)); };
    float z = -1.52f; const float lang = 0.38f;
    for (int j = 0; z < 6.4f; j++) {
        float dz = lerp(0.24f, 0.38f, clamp01((z + 1.5f) / 7.f)), vorn = smooth01(1.8f, 6.2f, z);
        for (float x = -77 + (j & 1 ? lang * 0.5f : 0.f); x < 107; x += lang) {
            float zz = z + 0.05f * std::sin(x * 0.7f + float(j)) + r.sym(0.02f), xm = x + lang * 0.5f; if (pf(xm, zz, 1.f)) continue;
            float gl = noise2(xm * 0.30f, zz * 0.6f, 17u), kl = noise2(xm * 1.3f, zz * 1.7f, 23u);
            if (kl < 0.20f + 0.20f * vorn || r.chance(0.05f)) continue;
            b.zone = zoneBei(xm); vec3 c = farbe::Pflaster.pick(r) * lerp(0.60f, 1.25f, gl) * lerp(1.f, 0.66f, vorn); if (r.chance(0.07f)) c = misch(c, hex(0xC9B8B0), 0.4f);
            b.strich({ x + 0.015f, 0.004f, zz }, { x + lang * 0.97f, 0.004f, zz + r.sym(0.02f) }, dz * r.range(0.62f, 0.80f), oben, c, lerp(0.86f, 0.62f, vorn) * r.range(0.75f, 1.1f), Kind::Fill, 0.05f);
        }
        z += dz;
    }
    // Schienen: laufen die Strasse entlang, eine Weiche biegt durch das Werktor ab
    auto schiene = [&](vec3 a, vec3 c) {
        vec3 q = glm::normalize(glm::cross(oben, c - a)) * 0.055f; b.zone = zoneBei((a.x + c.x) * 0.5f);
        b.strich(a + q, c + q, 0.055f, oben, hex(0x2C2838), 0.9f, Kind::Line, 0.f); b.strich(a, c, 0.060f, oben, Pigment(0xA6ACC2, 0x9C7A70, 0.3f, 0.12f).pick(r), 0.92f, Kind::Line, 0.f); if (r.chance(0.5f)) b.strich(a - q * 0.7f, misch(a, c, 0.6f) - q * 0.7f, 0.02f, oben, hex(0xD6DAEA), 0.7f, Kind::Line, 0.f);
    };
    for (float x = -36; x < 60; x += 1.9f) for (float zz : { 2.45f, 3.75f }) schiene({ x - 0.15f, 0.012f, zz + r.sym(0.01f) }, { x + 2.05f, 0.012f, zz + r.sym(0.01f) });
    for (float x = 7; x < 18; x += 0.9f) for (float o : { 0.f, 1.f }) { auto q = [&](float xx) { float e = 0.35f; vec3 d = glm::normalize(vec3(e, 0, weiche(xx + e) - weiche(xx))), n = glm::cross(oben, d); return vec3(xx, 0.012f, weiche(xx)) - n * (o * 1.25f) * (d.z < 0 ? 1.f : 1.f); }; schiene(q(x - 0.1f), q(x + 1.02f)); }
    // Pfuetzen: glattes Schwarz mit waagrechten Himmelsstrichen und einem hellen Rand
    for (const Pfuetze& p : s.pfuetzen) {
        b.zone = zoneBei(p.x); int n = int(p.rx * p.rz * 26.f);
        for (int i = 0; i < n; i++) { float zz = r.sym(0.82f), k = std::sqrt(1.f - zz * zz), m = r.sym(k * 0.6f), l = std::min(k * 0.95f - std::abs(m), r.range(0.12f, 0.5f)); if (l < 0.05f) continue; b.strich({ p.x + (m - l) * p.rx, 0.008f, p.z + zz * p.rz }, { p.x + (m + l) * p.rx, 0.008f, p.z + zz * p.rz }, 0.05f, oben, Pigment(0x6E88C0, 0xA08AB0, 0.3f, 0.15f).pick(r), r.range(0.45f, 0.85f)); }
        const int T = 13; vec3 v0{}; for (int i = 0; i <= T; i++) { float a = 2 * PI * float(i) / T, k = 1.f + 0.16f * std::sin(a * 3.f + p.x) + 0.1f * std::sin(a * 5.f + p.z * 3.f); vec3 v(p.x + std::cos(a) * p.rx * k, 0.01f, p.z + std::sin(a) * p.rz * k); if (i && !r.chance(0.22f)) b.linie(v0, v, 0.032f, hex(0xAEB6D4), 0.72f, oben); v0 = v; }
    }
    // Kanaldeckel
    for (vec2 d : { vec2(-33.4f, 0.2f), vec2(-3.2f, 1.75f), vec2(26.2f, -0.3f), vec2(51.4f, 0.6f), vec2(70.8f, 0.1f) }) {
        b.zone = zoneBei(d.x); vec3 m(d.x, 0.012f, d.y); vec3 c = hex(0x8A8EA8); b.ring(m, vec3(1, 0, 0), vec3(0, 0, -1), 0.42f, 0.045f, c, 0.85f); b.ring(m, vec3(1, 0, 0), vec3(0, 0, -1), 0.32f, 0.03f, c * 0.8f, 0.75f);
        for (int i = -2; i <= 2; i++) { float k = std::sqrt(0.30f * 0.30f - 0.0121f * float(i * i)); b.strich(m + vec3(-k, 0.002f, float(i) * 0.11f), m + vec3(k, 0.002f, float(i) * 0.11f), 0.05f, oben, c * 0.75f, 0.8f); }
    }
    // Papier, Laub, Scherben
    for (int i = 0; i < 420; i++) {
        float x = r.range(-68, 100), zz = r.chance(0.55f) ? r.range(-3.1f, -1.9f) : r.range(-1.6f, 4.5f); b.zone = zoneBei(x); vec3 p(x, 0.015f, zz); float w = r.range(0, PI), l = r.range(0.04f, 0.15f);
        b.strich(p - vec3(std::cos(w), 0, std::sin(w) * 0.6f) * l, p + vec3(std::cos(w), 0.02f, std::sin(w) * 0.6f) * l, r.range(0.03f, 0.07f), oben, (r.chance(0.5f) ? Pigment(0xC9C0B4, 0x8C6A4A, 0.5f, 0.2f) : Pigment(0x9A6A3C, 0x6E7A58, 0.4f, 0.2f)).pick(r), 0.85f, Kind::Fill, 0.2f);
    }
    // Hinterhof-Boden bis zum Bahndamm; am Kanal ist dort Wasser
    b.zone = 7;
    for (float x = -84; x < 58; x += 4.f) for (float zz = -3.2f; zz > -90.f; zz -= (zz > -20.f ? 4.2f : 14.f)) { float d = zz > -20.f ? 4.2f : 14.f; b.viereck({ x, -0.01f, zz }, { x + 4, -0.01f, zz }, { x + 4, -0.01f, zz - d }, { x, -0.01f, zz - d }, oben, hex(0x5A5470)); }
    for (int i = 0; i < 1500; i++) { float x = r.range(-80, 57), zz = -3.4f - 26.f * r.f() * r.f(); b.strich({ x, 0.01f, zz }, { x + r.range(0.5f, 1.8f), 0.01f, zz + r.sym(0.2f) }, r.range(0.10f, 0.24f), oben, Pigment(0x625C78, 0x5E6650, 0.35f, 0.2f).pick(r), 0.7f); }

    // Selten etwas ganz vorne: dunkle Pfosten, die beim Gehen vorbeiziehen
    b.zone = 0; const Pigment dk(0x34304A, 0x4A3E54, 0.3f, 0.1f);
    for (float x : { -68.8f, -36.2f, -12.9f, 9.4f, 33.0f, 57.0f, 79.6f }) {
        b.rolle({ x, 0, 3.0f }, { x, 1.02f, 3.0f }, 0.10f, 0.085f, dk, 90, 0.045f, hex(0x7A80A4)); Sdf k; k.ball({ x, 1.06f, 3.0f }, { 0.115f, 0.09f, 0.115f }, 0); b.form(k, { dk }, 0.035f, 500, 0.08f, 0.03f); b.ring({ x, 0.82f, 3.0f }, { 1, 0, 0 }, { 0, 0, 1 }, 0.10f, 0.035f, hex(0xB8B4C8), 0.8f, 0, 180);
    }
    // Oberleitung quer ueber die Strasse, mit einem Paar Schuhe
    struct { float x0, x1; } kab[] = { { -40.2f, -31.2f }, { -31.2f, -20.2f }, { 2.6f, 14.8f }, { 27.f, 36.f }, { 52.5f, 60.2f } };
    for (auto& k : kab) { b.kabel({ k.x0, 5.3f, -2.0f }, { k.x1, 5.2f, -2.0f }, 0.42f, 0.028f, hex(0x8088A8), 0.7f); b.kabel({ k.x0, 5.0f, -2.0f }, { k.x1, 4.95f, -2.0f }, 0.55f, 0.022f, hex(0x6A7090), 0.6f); }
    vec3 sch(-35.6f, 4.88f, -2.0f); b.strich(sch, sch + vec3(-0.07f, -0.35f, 0), 0.015f, { 0, 0, 1 }, hex(0xC8C4D0), 0.8f, Kind::Line); b.strich(sch, sch + vec3(0.08f, -0.42f, 0), 0.015f, { 0, 0, 1 }, hex(0xC8C4D0), 0.8f, Kind::Line);
    Sdf sh; sh.cone({ -35.68f, 4.50f, -2 }, { -35.86f, 4.42f, -2 }, 0.055f, 0.045f, 0).cone({ -35.68f, 4.50f, -2 }, { -35.67f, 4.60f, -2 }, 0.05f, 0.05f, 0).cone({ -35.52f, 4.42f, -2 }, { -35.35f, 4.36f, -2 }, 0.055f, 0.045f, 0).cone({ -35.52f, 4.42f, -2 }, { -35.51f, 4.52f, -2 }, 0.05f, 0.05f, 0); b.form(sh, { Pigment(0xD85A48, 0xE8E0DC, 0.3f) }, 0.03f, 1500, 0.07f, 0.03f);
}
