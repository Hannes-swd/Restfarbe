// x -60..-38: der Schlafplatz unter der Bahn. Feuertonne, Matratze, Kiste als Tisch.
#include "world/Szene.h"

void baueBahnbogen(Szene& s) { bauePlanschild(s, -47.4f, 911);
    Bau b(s.geo, 7, 101); Rng& r = b.r; const float Z = -3.2f, H = 4.35f; const Flaeche F = Flaeche::front(Z);
    Loecher L; for (float m : { -73.f, -67.f, -61.f, -55.f, -49.f, -43.f }) L.push_back({ m - 2.3f, 0, m + 2.3f, 3.55f, 1 });
    const float x0 = -79.f, x1 = -39.4f;
    ZiegelStil st; st.lang = 0.33f; st.hoch = 0.112f; st.dick = 0.094f; st.luecken = 0.26f; st.blass = 0.14f; st.russ = 0.30f;
    st.ton = [](float x, float y, vec3 c) {      // Wasserfahnen und Russ unter dem Gesims
        float f = noise1(x * 1.7f, 3u), k = smooth01(1.6f, 4.3f, y); if (f > 0.62f) c = misch(c, hex(0x8C98A8), 0.45f * k * (f - 0.62f) * 2.6f); if (f < 0.32f) c *= 1.f - 0.45f * k; return c; };
    b.wand(F, x0, 0, x1, H, L, farbe::Bruecke, st);
    for (const Loch& l : L) {
        b.sturz(F, l, 0.50f, Pigment(0xCC7058, 0x8E4E62, 0.32f, 0.14f), 0.12f);
        b.leibung(F, l, 4.7f, farbe::BrueckeInnen, 0.12f);
        // Bogenkante als Umriss
        const int N = 9; for (int i = 0; i < N; i++) { float a0 = PI * float(i) / N, a1 = PI * float(i + 1) / N, R = l.halb(); vec2 m(l.mitte(), l.y1 - R); for (float k : { R, R + 0.53f }) b.linie(F.p(m.x + std::cos(a0) * k, m.y + std::sin(a0) * k, 0.03f), F.p(m.x + std::cos(a1) * k, m.y + std::sin(a1) * k, 0.03f), k == R ? 0.045f : 0.028f, k == R ? hex(0xD8B4A8) : hex(0xA08A9C), k == R ? 0.85f : 0.6f); }
        b.linie(F.p(l.x0, 0, .03f), F.p(l.x0, 1.3f, .03f), 0.04f, hex(0xC8A8A0)); b.linie(F.p(l.x1, 0, .03f), F.p(l.x1, 1.3f, .03f), 0.04f, hex(0xC8A8A0));
        // Kaempferstein
        for (float x : { l.x0 - 0.35f, l.x1 + 0.35f }) { Hatch h; h.dichte = 60; h.lang = 0.5f; h.dick = 0.07f; h.winkel = 0; b.kiste(F.p(x, 1.22f, 0.04f), { 0.38f, 0.10f, 0.09f }, 0, farbe::Stein, h, farbe::Strich, 0.03f); }
    }
    // Gesims, Gelaender, Gleisbett
    Hatch hg; hg.dichte = 26; hg.lang = 0.9f; hg.dick = 0.10f; hg.winkel = 0; hg.streu = 3;
    for (float x = x0; x < x1 - 0.1f; x += 3.3f) { float w = std::min(3.3f, x1 + 0.15f - x); b.kiste({ x + w * 0.5f, H + 0.13f, Z - 0.02f }, { w * 0.5f, 0.15f, 0.22f }, 0, farbe::Stein, hg, farbe::Strich, 0.035f); }
    for (float x = x0; x < x1; x += 0.36f) if (!r.chance(0.06f)) b.strich(F.p(x, H - 0.20f, 0.05f), F.p(x + 0.02f, H - 0.02f, 0.05f), 0.14f, { 0, 0, 1 }, farbe::Bruecke.pick(r) * 1.1f, 0.9f);       // Zahnfries
    b.linie(F.p(x0, H - 0.24f, .04f), F.p(x1, H - 0.24f, .04f), 0.03f, hex(0x8A7488), 0.6f);
    for (float x = x0 + 0.5f; x < x1; x += 1.5f) { b.linie({ x, H + 0.28f, Z }, { x + r.sym(0.02f), H + 1.02f, Z }, 0.040f, hex(0x9AA0BC), 0.85f); }
    for (float y : { 0.62f, 1.0f }) b.linie({ x0, H + y, Z }, { x1, H + y, Z }, y > 0.9f ? 0.045f : 0.028f, hex(0x9AA0BC), 0.82f);
    b.viereck({ x0, H + 0.2f, Z }, { x1, H + 0.2f, Z }, { x1, H + 0.2f, Z - 4.7f }, { x0, H + 0.2f, Z - 4.7f }, { 0, 1, 0 }, hex(0x5A5470));
    // rechte Stirnseite des Viadukts
    { Flaeche f; f.o = { x1, 0, Z }; f.u = { 0, 0, -1 }; f.v = { 0, 1, 0 }; f.n = { 1, 0, 0 }; b.wand(f, 0, 0, 4.7f, H, {}, farbe::BrueckeInnen, st); b.linie({ x1, 0, Z }, { x1, H, Z }, 0.05f, hex(0xD0B0A8)); }
    // Eisensteg, auf dem die Bahn nach hinten wegbiegt
    for (float x = -39.2f; x < -31.5f; x += 1.3f) for (float d : { 0.f, -2.2f }) {
        vec3 a(x, gleisY(x) - 0.1f, gleisZ(x) + 1.1f + d), c(x + 1.3f, gleisY(x + 1.3f) - 0.1f, gleisZ(x + 1.3f) + 1.1f + d); vec3 t(0, 0.62f, 0); b.linie(a, c, 0.09f, farbe::Eisen.main * 1.2f, 0.9f); b.linie(a - t, c - t, 0.09f, farbe::Eisen.main * 1.1f, 0.9f); b.linie(a, c - t, 0.05f, farbe::Rost.main, 0.8f); b.linie(a - t, a, 0.05f, farbe::Eisen.main, 0.8f); b.viereck(a - t, c - t, c, a, { 0, 0, 1 }, hex(0x4A4460));
    }
    // Signal auf der Bruecke
    { const float x = -41.4f; b.zone = 0; b.rolle({ x, H, Z + 0.05f }, { x, 6.35f, Z + 0.05f }, 0.05f, 0.04f, farbe::Eisen, 90, 0.04f, hex(0x9AA0BC), false, false); Hatch h; h.dichte = 160; h.lang = 0.3f; h.dick = 0.05f; h.winkel = 88; b.kiste({ x, 5.92f, Z + 0.10f }, { 0.17f, 0.36f, 0.10f }, 0, Pigment(0x3C3A50, 0x4A4A6A), h, hex(0x9AA0BC), 0.028f);
      Leuchte& l = s.leuchte({ x, 6.05f, Z + 0.6f }, 3.4f, { 1.3f, 0.16f, 0.12f }, 0, 24); l.zug = 0.8f; for (int i = 0; i < 5; i++) { float y = 6.05f + 0.05f * float(i - 2); float k = 0.11f * std::sqrt(1.f - 0.18f * float((i - 2) * (i - 2))); s.glow(r, { x - k, y, Z + 0.24f }, { x + k, y, Z + 0.24f }, 0.06f, hex(0xFF4A38), 1.f); } s.hof(r, { x, 6.05f, Z + 0.2f }, 0.62f, hex(0xFF5A40), hex(0x8E2038), 34, 0.72f); b.zone = 7; }

    // ===== Bogen -61: zugenagelt, davor Betonkloetze. Hier geht es nicht weiter.
    { const Loch& l = L[2]; Flaeche f = Flaeche::front(Z - 0.35f); b.koerper(f, l.x0, 0, l.x1, 3.55f, {}, hex(0x4A4058)); const Pigment br(0x8C6E5C, 0x5C5470, 0.35f, 0.18f);
      for (float x = l.x0 + 0.12f; x < l.x1; x += 0.27f) { float h = l.oben(x) - r.range(0.f, 0.16f); if (r.chance(0.10f)) h *= r.range(0.3f, 0.6f); b.brett(f.p(x, 0.02f), f.p(x + r.sym(0.05f), h), 0.24f, { 0, 0, 1 }, br, hex(0xB09A90)); }
      b.brett(f.p(l.x0 + 0.1f, 0.75f, 0.05f), f.p(l.x1 - 0.1f, 0.95f, 0.05f), 0.20f, { 0, 0, 1 }, br, hex(0xC0A89A)); b.brett(f.p(l.x0 + 0.1f, 2.35f, 0.05f), f.p(l.x1 - 0.2f, 2.05f, 0.05f), 0.20f, { 0, 0, 1 }, br, hex(0xC0A89A));
      zettel(b, f, -61.95f, 1.28f, 1.80f, 0.82f, Pigment(0xE4DCCE, 0xC4B4AC, 0.3f), 5); schrift3d(b, "BETRETEN", f.p(-61.05f, 1.74f, 0.09f), 0.24f, hex(0xB8322C), 0.05f, 1.1f, Kind::Text); schrift3d(b, "VERBOTEN", f.p(-61.05f, 1.40f, 0.09f), 0.24f, hex(0xB8322C), 0.05f, 1.1f, Kind::Text);
      Hatch h; h.dichte = 34; h.lang = 0.6f; h.dick = 0.09f; h.winkel = 12; for (int i = 0; i < 4; i++) b.kiste({ -63.9f - 0.25f * float(i & 1), 0.34f, -2.6f + 1.25f * float(i) }, { 0.42f, 0.34f, 0.55f }, r.sym(9), farbe::Stein, h, farbe::Strich, 0.035f);
      b.kiste({ -64.1f, 1.02f, -0.6f }, { 0.40f, 0.33f, 0.55f }, 14, farbe::Stein, h, farbe::Strich, 0.035f);
      b.knaeuel({ -65.6f, 0.4f, -1.2f }, { 1.6f, 0.7f, 2.6f }, Pigment(0x7E7488, 0x9A5A48, 0.4f, 0.2f), 420, 0.35f, 0.10f);
      for (int i = 0; i < 7; i++) b.strich({ -63.50f + 0.0f, 0.12f + 0.0f, -2.9f + 0.62f * float(i) }, { -63.47f, 0.56f, -2.55f + 0.62f * float(i) }, 0.14f, { 1, 0, 0.2f }, i & 1 ? hex(0xD8D2CC) : hex(0xC0483A), 0.85f); }

    // ===== Bogen -55: Schlafplatz
    { Flaeche f = Flaeche::front(Z - 2.3f); const Loch& l = L[3]; ZiegelStil si = st; si.luecken = 0.32f; si.ton = nullptr; b.wand(f, l.x0, 0, l.x1, 3.55f, {}, Pigment(0x9C5A50, 0x5A466A, 0.36f, 0.14f), si);
      // eigene Kreidezeichnungen an der Rueckwand
      vec3 w = hex(0xE6DFDA), o = hex(0xE8924A); Flaeche k = f; k.o.z += 0.05f; auto li = [&](float a, float c, float d, float e, vec3 col, float dk = 0.035f) { b.linie(k.p(a, c), k.p(d, e), dk, col, 0.85f); };
      b.ring(k.p(-56.05f, 2.35f), { 1, 0, 0 }, { 0, 1, 0 }, 0.26f, 0.045f, o, 0.9f); for (int i = 0; i < 9; i++) { float a = 2 * PI * float(i) / 9.f; li(-56.05f + std::cos(a) * 0.33f, 2.35f + std::sin(a) * 0.33f, -56.05f + std::cos(a) * 0.5f, 2.35f + std::sin(a) * 0.5f, o, 0.03f); }
      b.ring(k.p(-54.95f, 2.15f), { 1, 0, 0 }, { 0, 1, 0 }, 0.30f, 0.04f, w); li(-55.08f, 2.23f, -55.03f, 2.20f, w); li(-54.88f, 2.20f, -54.82f, 2.24f, w); b.ring(k.p(-54.95f, 2.13f), { 1, 0, 0 }, { 0, 1, 0 }, 0.15f, 0.03f, w, 0.85f, 200, 340); for (int i = 0; i < 5; i++) li(-55.18f + 0.1f * float(i), 2.42f, -55.24f + 0.13f * float(i), 2.60f, w, 0.028f);
      li(-54.3f, 1.55f, -54.3f, 2.1f, w); li(-54.3f, 2.1f, -53.95f, 2.4f, w); li(-53.95f, 2.4f, -53.6f, 2.1f, w); li(-53.6f, 2.1f, -53.6f, 1.55f, w); li(-54.3f, 1.55f, -53.6f, 1.55f, w); li(-54.02f, 1.55f, -54.02f, 1.85f, o); li(-53.86f, 1.55f, -53.86f, 1.85f, o); li(-54.3f, 2.1f, -53.6f, 2.1f, w);
      for (int i = 0; i < 11; i++) li(-57.0f + 0.08f * float(i % 6) + (i > 5 ? 0.6f : 0.f), 1.55f, -57.0f + 0.08f * float(i % 6) + (i > 5 ? 0.6f : 0.f), 1.80f, w, 0.022f); li(-57.05f, 1.6f, -56.55f, 1.76f, w, 0.022f);     // Tage zaehlen
      // Leine mit Blaettern
      b.zone = 0; vec3 la(-57.1f, 2.05f, Z - 0.5f), lb(-52.9f, 2.15f, Z - 0.6f); b.kabel(la, lb, 0.16f, 0.018f, hex(0xB8B0B8), 0.8f);
      for (int i = 0; i < 4; i++) { float t = 0.17f + 0.2f * float(i), y = lerp(la.y, lb.y, t) - 0.64f * t * (1 - t); Flaeche z = Flaeche::front(Z - 0.52f); if (i == 2) continue; zettel(b, z, lerp(la.x, lb.x, t) - 0.18f, y - 0.44f, 0.36f, 0.42f, Pigment(0xCDBFA8, 0xB39A86, 0.3f), i == 0 ? 3 : i); }
      b.zone = 7; }
    // Matratze mit Streifen, Decke, zusammengerollter Mantel als Kissen
    { b.zone = 0; const vec3 m(-55.15f, 0.0f, -2.95f); Hatch h; h.dichte = 70; h.lang = 0.5f; h.dick = 0.06f; h.winkel = 4;
      for (int i = 0; i < 3; i++) b.kiste({ m.x - 0.72f + 0.72f * float(i), 0.05f, m.z }, { 0.35f, 0.05f, 0.42f }, r.sym(3), farbe::Holz, h, hex(0xB89A80), 0.022f);
      Sdf q; q.box({ 0, 0.21f, 0 }, { 1.05f, 0.105f, 0.44f }, 0.07f, 0, 0.03f); q.ball({ -0.3f, 0.33f, 0.1f }, { 0.3f, 0.04f, 0.25f }, 0, 0.06f).cut(); b.form(q, { Pigment(0xB5AABA, 0x8894B8, 0.3f, 0.1f) }, 0.05f, 330, 0.24f, 0.045f, stelle(m), [](vec3, vec3 n) { return n.y > 0.5f ? vec3(0, 0, 1) : vec3(0, 1, 0); });
      for (int i = 0; i < 15; i++) { float x = m.x - 1.0f + 0.143f * float(i); b.strich({ x, 0.12f, m.z + 0.455f }, { x + r.sym(0.02f), 0.30f, m.z + 0.45f }, 0.03f, { 0, 0, 1 }, hex(0x5468A8), 0.85f); b.strich({ x, 0.325f, m.z + 0.42f }, { x, 0.33f, m.z - 0.4f }, 0.03f, { 0, 1, 0 }, hex(0x5468A8), 0.8f); }
      b.linie(m + vec3(-1.05f, 0.31f, 0.44f), m + vec3(1.05f, 0.31f, 0.44f), 0.03f, farbe::Strich); b.linie(m + vec3(-1.05f, 0.12f, 0.44f), m + vec3(1.05f, 0.12f, 0.44f), 0.03f, farbe::Strich * 0.7f);
      Sdf d; d.box({ 0.42f, 0.36f, 0.02f }, { 0.62f, 0.05f, 0.46f }, 0.05f, 0, 0.05f, { 0, 4, 3 }); d.ball({ 0.95f, 0.38f, 0.05f }, { 0.22f, 0.11f, 0.42f }, 0, 0.10f); d.ball({ 0.1f, 0.42f, -0.05f }, { 0.35f, 0.06f, 0.3f }, 0, 0.1f); d.box({ 0.55f, 0.2f, 0.47f }, { 0.42f, 0.16f, 0.03f }, 0.03f, 0, 0.06f, { 6, 0, 4 });
      b.form(d, { Pigment(0x5E8A5A, 0x3E6A6E, 0.35f, 0.12f) }, 0.05f, 520, 0.18f, 0.045f, stelle(m)); for (int i = 0; i < 4; i++) b.strich(m + vec3(0.05f + 0.28f * float(i), 0.36f, 0.50f), m + vec3(0.09f + 0.28f * float(i), 0.05f, 0.53f), 0.04f, { 0, 0, 1 }, hex(0xC8B45A), 0.8f);
      Sdf p; p.cone({ -0.95f, 0.40f, -0.25f }, { -0.72f, 0.41f, 0.28f }, 0.13f, 0.12f, 0, 0.04f); p.cone({ -0.75f, 0.36f, -0.2f }, { -0.58f, 0.36f, 0.2f }, 0.08f, 0.08f, 0, 0.05f); b.form(p, { Pigment(0x9A6E4C, 0x6E4E56, 0.35f, 0.12f) }, 0.04f, 700, 0.14f, 0.035f, stelle(m));
      // Buecherstapel mit Kerze, Tasse, Karton
      h.dichte = 160; h.lang = 0.2f; h.dick = 0.035f; h.winkel = 2; const uint32_t bf[4] = { 0x8A4A44, 0x4A6A9A, 0xB0924A, 0x5A7A5E }; for (int i = 0; i < 4; i++) b.kiste({ -56.75f + r.sym(0.02f), 0.05f + 0.08f * float(i), -2.75f }, { 0.17f, 0.036f, 0.12f }, r.sym(12), Pigment(bf[i]), h, hex(bf[i]) + 0.15f, 0.018f);
      b.rolle({ -56.77f, 0.32f, -2.75f }, { -56.77f, 0.46f, -2.75f }, 0.03f, 0.028f, Pigment(0xE8DEC8), 900, 0.02f, hex(0xF0E8D8)); Leuchte& l = s.leuchte({ -56.77f, 0.75f, -2.35f }, 3.2f, { 1.1f, 0.62f, 0.26f }, 18.5f, 6.5f, 0.35f); l.zug = 0.8f;
      s.glow(r, { -56.77f, 0.46f, -2.73f }, { -56.76f, 0.60f, -2.73f }, 0.045f, hex(0xFFE6A0), 1.05f); s.hof(r, { -56.77f, 0.54f, -2.7f }, 0.40f, hex(0xFFC060), hex(0xB85A2A), 26, 0.65f);
      h.dichte = 40; h.lang = 0.35f; h.dick = 0.07f; h.winkel = 80; b.kiste({ -53.55f, 0.30f, -3.35f }, { 0.36f, 0.30f, 0.28f }, 14, farbe::Pappe, h, hex(0xD6B48C), 0.028f); b.kiste({ -53.42f, 0.76f, -3.35f }, { 0.28f, 0.16f, 0.24f }, -8, farbe::Pappe, h, hex(0xD6B48C), 0.028f);
      schrift3d(b, "RESTE", { -53.52f, 0.24f, -3.06f }, 0.13f, hex(0x4A3A3A), 0.026f); }
    // Feuertonne vor dem Pfeiler
    { b.zone = 0; const vec3 p(-52.1f, 0, -2.35f); tonne(b, p, 0.31f, 0.88f, Pigment(0x9A5638, 0x5E4048, 0.4f, 0.18f)); for (int i = 0; i < 8; i++) { float a = glm::radians(20.f + 20.f * float(i)); vec3 q = p + vec3(std::cos(a) * 0.32f, 0.30f + 0.2f * float(i % 2), std::sin(a) * 0.32f); vec3 n(std::cos(a), 0, std::sin(a)); b.strich(q, q + vec3(0, 0.09f, 0), 0.05f, n, hex(0xFF9A40), 1.f, Kind::Glow, 0.f, 1.f); }
      Leuchte& l = s.leuchte(p + vec3(0.05f, 1.25f, 0.45f), 8.2f, { 2.0f, 0.98f, 0.38f }, 0, 24, 0.34f); l.zug = 2.f; s.strahlen(r, p + vec3(0, 1.25f, -0.1f), 1.25f, hex(0xFFB04A), hex(0xA83A26), 60, 0.7f); s.spiegel(r, { p.x, 0, -1.9f }, 1.0f, 3.8f, hex(0xE07A30), 34, 0.62f);
      Leuchte& l2 = s.leuchte(p + vec3(-1.2f, 1.6f, -1.1f), 4.6f, { 0.95f, 0.42f, 0.16f }, 0, 24, 0.40f); l2.zug = 1.2f;      // Widerschein im Gewoelbe
      for (int i = 0; i < 6; i++) b.brett({ p.x + 0.55f + 0.05f * float(i), 0.05f + 0.045f * float(i % 3), -2.85f + r.sym(0.1f) }, { p.x + 1.15f + r.sym(0.08f), 0.06f + 0.05f * float(i % 3), -2.75f + r.sym(0.2f) }, 0.07f, { 0, 0.7f, 0.7f }, farbe::Holz, hex(0xC8A070)); b.zone = 7; }

    // ===== Bogen -49: Kunstplatz. Kiste als Tisch, Eimer als Hocker, dahinter offen
    { b.zone = 0; const float x = -50.45f, z = -2.55f; Hatch h; h.dichte = 60; h.lang = 0.7f; h.dick = 0.07f; h.winkel = 1; h.streu = 3; b.kiste({ x, 0.33f, z }, { 0.52f, 0.33f, 0.34f }, 3, farbe::Holz, h, hex(0xDDB48A), 0.034f);
      for (float y : { 0.22f, 0.44f }) b.linie({ x - 0.5f, y, z + 0.36f }, { x + 0.5f, y + 0.01f, z + 0.35f }, 0.026f, hex(0x5A4046), 0.8f); b.brett({ x - 0.46f, 0.02f, z + 0.355f }, { x - 0.46f, 0.64f, z + 0.355f }, 0.08f, { 0, 0, 1 }, farbe::Holz, hex(0xDDB48A)); b.brett({ x + 0.46f, 0.02f, z + 0.335f }, { x + 0.46f, 0.64f, z + 0.335f }, 0.08f, { 0, 0, 1 }, farbe::Holz, hex(0xDDB48A));
      Flaeche t = Flaeche::boden(0.67f); zettel(b, t, x - 0.34f, -z - 0.24f, 0.56f, 0.42f, Pigment(0xD8CCB8, 0xBCA894, 0.3f), 3);
      const uint32_t kr[6] = { 0x3A3440, 0xF0ECE4, 0xB4532F, 0x3A3440, 0xF0ECE4, 0xD8553C }; for (int i = 0; i < 6; i++) { float a = r.range(-0.5f, 0.5f); vec3 q(x + 0.30f + 0.05f * float(i % 3), 0.70f, z - 0.1f + 0.07f * float(i)); b.strich(q, q + vec3(std::cos(a), 0, std::sin(a)) * 0.13f, 0.035f, { 0, 1, 0.3f }, hex(kr[i]), 1.f); }
      b.rolle({ x - 0.38f, 0.68f, z - 0.18f }, { x - 0.38f, 0.83f, z - 0.18f }, 0.055f, 0.06f, Pigment(0x9AB0C0, 0x7A90B0), 500, 0.025f, hex(0xD0DCEA)); for (int i = 0; i < 4; i++) b.strich({ x - 0.40f + 0.02f * float(i), 0.80f, z - 0.18f }, { x - 0.44f + 0.05f * float(i), 0.98f, z - 0.18f }, 0.022f, { 0, 0, 1 }, hex(kr[(i + 1) % 6]) + 0.1f, 0.95f);
      b.rolle({ x + 0.92f, 0.0f, z + 0.2f }, { x + 0.92f, 0.42f, z + 0.2f }, 0.15f, 0.19f, Pigment(0x6A84A8, 0x8A8AA0), 200, 0.04f, hex(0xB8C8DC));
      // Baulampe am Kabel ueber dem Tisch
      vec3 la(x + 0.15f, 2.15f, -3.0f); b.kabel({ -51.3f, 2.75f, Z + 0.05f }, la + vec3(0, 0.22f, 0), 0.12f, 0.022f, hex(0x9A94A8), 0.8f); b.rolle(la + vec3(0, 0.02f, 0), la + vec3(0, 0.18f, 0), 0.16f, 0.05f, Pigment(0xC87A3A, 0x8A5040), 260, 0.04f, hex(0xE8B080), true);
      s.leuchte(la + vec3(0, -0.15f, 0.35f), 4.6f, { 1.25f, 0.86f, 0.46f }, 17.f, 8.f); for (int i = 0; i < 4; i++) s.glow(r, la + vec3(-0.08f + 0.05f * float(i), 0.0f, 0.03f), la + vec3(-0.09f + 0.06f * float(i), -0.12f, 0.03f), 0.06f, hex(0xFFE2A0), 1.05f); s.hof(r, la + vec3(0, -0.06f, 0), 0.75f, hex(0xFFD080), hex(0xC06A30), 44, 0.66f, 1.2f);
      b.zone = 7;
      // im Bogen: Paletten, Einkaufswagen, Zaun
      for (int k = 0; k < 4; k++) { float y = 0.07f + 0.16f * float(k); for (int i = 0; i < 3; i++) b.brett({ -48.4f + r.sym(0.03f), y, -4.35f - 0.35f * float(i) }, { -47.0f + r.sym(0.03f), y, -4.35f - 0.35f * float(i) }, 0.09f, { 0, 0, 1 }, farbe::HolzAlt, hex(0xB4A090)); }
      Flaeche zf = Flaeche::front(-7.6f); for (float zx = -51.6f; zx < -40.6f; zx += 0.42f) { b.strich(zf.p(zx, 0.1f), zf.p(zx + 1.5f, 2.1f), 0.018f, zf.n, hex(0x8A92B4), 0.62f, Kind::Line, 0); b.strich(zf.p(zx + 1.5f, 0.1f), zf.p(zx, 2.1f), 0.018f, zf.n, hex(0x8A92B4), 0.62f, Kind::Line, 0); } for (float zx = -51.6f; zx < -40.f; zx += 2.2f) b.rolle({ zx, 0, -7.65f }, { zx, 2.2f, -7.65f }, 0.045f, 0.045f, farbe::Eisen, 60, 0.05f, hex(0xA0A6C0), false, false); b.linie(zf.p(-51.6f, 2.12f), zf.p(-40.4f, 2.12f), 0.035f, hex(0xA0A6C0)); }
    // ===== Pfeiler -46: Lampe, Rohr, Nummer. Hier haengt spaeter ein Bild.
    { b.rohr({ { -45.62f, H, Z + 0.12f }, { -45.62f, 0.35f, Z + 0.12f }, { -45.45f, 0.12f, Z + 0.35f } }, 0.065f, farbe::Rost, hex(0xE0A080));
      b.zone = 0; vec3 la(-46.05f, 3.42f, Z + 0.42f); b.bogen({ la.x, 3.35f, Z }, { la.x, 3.75f, Z + 0.1f }, la + vec3(0, 0.16f, 0), 0.04f, { 0, 0, 1 }, hex(0xA0A6C0), 0.9f); b.rolle(la, la + vec3(0, 0.14f, 0), 0.21f, 0.06f, farbe::Eisen, 260, 0.04f, hex(0xB8BCD0), true);
      Leuchte& l = s.leuchte(la + vec3(0, -0.2f, 0.45f), 6.8f, { 1.35f, 0.92f, 0.52f }, 17.4f, 7.6f, 1.6f); l.zug = 1.3f; for (int i = 0; i < 5; i++) s.glow(r, la + vec3(-0.12f + 0.06f * float(i), -0.02f, 0.05f), la + vec3(-0.13f + 0.065f * float(i), -0.13f, 0.05f), 0.06f, hex(0xFFE4A8), 1.05f); s.hof(r, la + vec3(0, -0.08f, 0), 1.0f, hex(0xFFD890), hex(0xC87038), 60, 0.70f, 1.3f); s.spiegel(r, { la.x, 0, -1.7f }, 0.6f, 3.4f, hex(0xE09A50), 20, 0.5f); b.zone = 7;
      schrift3d(b, "17", F.p(-52.0f, 2.62f, 0.05f), 0.42f, hex(0xD8D0C8), 0.06f, 0.8f); schrift3d(b, "18", F.p(-46.35f, 3.72f, 0.05f), 0.34f, hex(0xD8D0C8), 0.05f, 0.8f); }
    // Bogen -43: alte Loren-Raeder, Buesche, Plakatreste; davor bleibt Platz fuer die Verkaufsdecke
    { Flaeche f = Flaeche::front(Z); zettel(b, f, -40.55f, 1.55f, 0.62f, 0.85f, Pigment(0xB8AC9C, 0x8A8498, 0.35f), 0); zettel(b, f, -40.35f, 0.85f, 0.55f, 0.66f, Pigment(0xC87A5A, 0x9A5A5A, 0.35f), 1);
      b.knaeuel({ -41.2f, 0.45f, -6.6f }, { 1.0f, 0.75f, 0.5f }, Pigment(0x5E7A56, 0x4E5A6E, 0.35f, 0.2f), 240, 0.35f, 0.05f); b.knaeuel({ -45.0f, 0.3f, -6.9f }, { 0.8f, 0.5f, 0.4f }, Pigment(0x6E7A56, 0x4E5A6E, 0.35f, 0.2f), 140, 0.3f, 0.05f);
      b.ring({ -42.9f, 0.52f, -5.6f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.5f, 0.07f, farbe::Rost.main, 0.9f); b.ring({ -42.9f, 0.52f, -5.6f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.12f, 0.06f, farbe::Rost.main, 0.9f); for (int i = 0; i < 6; i++) { float a = PI * float(i) / 3.f + 0.2f; b.linie({ -42.9f + std::cos(a) * 0.12f, 0.52f + std::sin(a) * 0.12f, -5.6f }, { -42.9f + std::cos(a) * 0.48f, 0.52f + std::sin(a) * 0.48f, -5.6f }, 0.045f, farbe::Rost.main * 0.9f); } }
    // Gasse bei -38: Tonnen, Treppe zum Bahndamm (Versteck)
    { b.zone = 7; muelltonne(b, { -38.78f, 0, -2.25f }, 6, Pigment(0x4A6A5A, 0x3E5068, 0.35f, 0.12f)); muelltonne(b, { -37.0f, 0, -2.3f }, -8, Pigment(0x5A6078, 0x4A4A68, 0.35f, 0.12f)); b.knaeuel({ -36.35f, 0.25f, -2.6f }, { 0.35f, 0.28f, 0.3f }, Pigment(0x3E3C50, 0x5A5870, 0.3f, 0.1f), 90, 0.28f, 0.07f);
      Hatch h; h.dichte = 30; h.lang = 0.7f; h.dick = 0.09f; h.winkel = 2; for (int i = 0; i < 9; i++) b.kiste({ -37.4f, 0.15f + 0.30f * float(i), -5.4f - 0.42f * float(i) }, { 1.35f, 0.15f, 0.24f }, 0, farbe::SteinDunkel, h, hex(0xA8A4B8), 0.028f);
      b.linie({ -38.7f, 1.1f, -5.2f }, { -38.7f, 3.6f, -8.8f }, 0.045f, hex(0xA0A6C0)); for (int i = 0; i < 5; i++) b.linie({ -38.7f, 0.2f + 0.6f * float(i), -5.2f - 0.88f * float(i) }, { -38.7f, 1.1f + 0.6f * float(i), -5.2f - 0.88f * float(i) }, 0.035f, hex(0x8A90AC)); }
    laterne(s, b, -40.2f, -2.0f, 3.95f, 0.85f);
    laterne(s, b, -58.6f, -2.0f, 3.95f, -0.8f, true, { 0.9f, 0.7f, 0.5f });
}
