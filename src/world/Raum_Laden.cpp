// Der Kleiderladen neben der Waescherei: alles, was nie jemand abgeholt hat. Nilay hat keine Zeit, darum steht da nur eine Kasse.
#include "world/Raum_Bau.h"

namespace raum {
static const vec3 N(0, 0, 1);
static Pigment ton(int nr) { static const uint32_t a[] = { 0xA6713F, 0x4E78A8, 0xF2C22E, 0x9A2F5C, 0x3E6E9A, 0xB86A3A }, c[] = { 0x7A4A34, 0x35507E, 0xD9922A, 0x6A2452, 0x2E4E7E, 0x8A4A3A }; return Pigment(a[nr], c[nr], .35f, .12f); }

// Ein Stueck auf dem Buegel. haken = Mitte der Stange
void kleid(Bau& b, vec3 h, int nr, float g) {
    Rng& r = b.r; const Pigment p = ton(nr); const float lang[] = { 1.0f, .62f, .92f, .66f, .60f, 1.12f }, saum[] = { .30f, .23f, .33f, .20f, .25f, .20f }; const float L = lang[nr] * g, S = .21f * g, U = saum[nr] * g; const vec3 o = h - vec3(0, .15f * g, 0);
    b.bogen(h + vec3(-.02f, -.02f, 0) * g, h + vec3(.02f, .05f, 0) * g, h + vec3(0, -.10f, 0) * g, .014f, N, hex(0xD8D0C0), 1.f); b.strich(o + vec3(-S, -.04f * g, 0), o + vec3(0, .06f * g, 0), .024f, N, hex(0xC89860), 1.f, Kind::Line, 0); b.strich(o + vec3(0, .06f * g, 0), o + vec3(S, -.04f * g, 0), .024f, N, hex(0xC89860), 1.f, Kind::Line, 0);
    auto q = [&](float u, float v, float z) { float w = lerp(S, U, smooth01(0, 1, v)); return o + vec3(u * w, .02f * g - .06f * g * std::abs(u) * (1 - v) - L * v, z + .035f * std::cos(u * 1.5f)); };
    const bool latz = nr == 5; const int n = 17;
    if (!latz) for (float s : { -1.f, 1.f }) for (int k = 0; k < 4; k++) { vec3 a = o + vec3(s * (S - .01f), -.05f * g, .01f * float(k)), c = o + vec3(s * (S + .085f * g + .012f * float(k)), -.56f * g, .02f); b.strich(a, c, .062f * g, N, p.pick(r) * (.82f + .06f * float(k)), 1.05f, Kind::Fill, .01f); }     // Aermel
    for (int k = 0; k < 3; k++) for (int i = 0; i < n; i++) { float u = lerp(-1.f, 1.f, (float(i) + .5f) / float(n)), v0 = latz ? (std::abs(u) < .55f ? .10f : .34f) : 0.f; float a = lerp(v0, 1.f, float(k) / 3.f), c = lerp(v0, 1.f, float(k + 1) / 3.f) + .02f; if (latz && k == 2 && std::abs(u) < .09f) continue; b.strich(q(u, a, .05f), q(u, c, .05f), 2.7f * std::max(S, U) / float(n), N, p.pick(r) * (.86f + .2f * std::cos(u * 7.f + float(nr))), 1.1f, Kind::Fill, .01f); }
    if (nr == 4) for (int i = 0; i < 6; i++) { float v = .10f + .15f * float(i); b.strich(q(-.98f, v, .075f), q(.98f, v, .075f), .042f * g, N, hex(0xF4EAD6), 1.1f, Kind::Line, .02f); for (float s : { -1.f, 1.f }) if (i < 5) { vec3 m = o + vec3(s * (S + .03f + .016f * float(i)) , -.12f * g - .09f * g * float(i), .06f); b.strich(m - vec3(.045f, 0, 0) * g, m + vec3(.045f, 0, 0) * g, .036f * g, N, hex(0xF4EAD6), 1.f, Kind::Line, 0); } }
    vec3 naht = nr == 2 ? hex(0x8A4A1E) : nr == 3 ? hex(0xE8C070) : hex(0xE8D4A4);
    if (nr != 4 && !latz) { b.strich(q(.03f, .02f, .08f), q(.03f, .97f, .08f), .014f, N, hex(0x2A2030), 1.f, Kind::Line, .006f); for (int i = 0; i < 4; i++) { vec3 m = q(-.10f, .18f + .18f * float(i), .085f); b.strich(m - vec3(.012f, 0, 0), m + vec3(.012f, 0, 0), .026f * g, N, naht, 1.1f, Kind::Line, 0); } }
    if (nr != 4) for (float s : { -.55f, .55f }) { float v = latz ? .48f : .66f; b.zug({ q(s - .26f, v, .085f), q(s - .24f, v + .13f, .085f), q(s + .24f, v + .13f, .085f), q(s + .26f, v, .085f) }, .012f, naht, 1.f, N, true); }
    if (latz) { for (float s : { -.42f, .42f }) b.strich(q(s, .12f, .08f), o + vec3(s * S * .8f, .02f, .05f), .035f * g, N, p.main, 1.1f, Kind::Line, 0); b.strich(q(-.5f, .11f, .09f), q(.5f, .11f, .09f), .014f, N, naht, 1.f, Kind::Line, 0); }
    if (nr == 3) for (int i = 0; i < 3; i++) for (float s : { -.42f, .36f }) b.strich(q(s + .06f * float(i), -.02f, .10f), q(s * 1.1f + .06f * float(i), s < 0 ? .72f : .50f, .11f), .034f * g, N, hex(i == 1 ? 0x2FA39A : 0x268A8C), 1.1f, Kind::Line, .02f);
    // Nummernzettel aus der Waescherei
    vec3 z = o + vec3(S * .7f, -.02f, .11f); b.strich(z, z - vec3(-.02f, .07f, 0), .008f, N, hex(0xE8E0D0), 1.f, Kind::Line, 0); b.strich(z + vec3(-.02f, -.10f, .01f), z + vec3(.06f, -.10f, .01f), .055f * g, N, hex(0xF8F0D8), 1.1f, Kind::Line, 0);
}
// Hut auf einem Holzkopf. m = Mitte der Kopfoberkante
void hut(Bau& b, vec3 m, int nr) {
    const vec3 X(1, 0, 0), Y(0, 1, 0); b.rolle(m - vec3(0, .30f, 0), m - vec3(0, .16f, 0), .035f, .035f, Pigment(0xB88A58, 0x8E6A5C, .3f), 120, .03f, hex(0xE8C090)); b.knaeuel(m - vec3(0, .08f, 0), { .088f, .115f, .088f }, Pigment(0xD0A070, 0xA87850, .3f, .06f), 70, .08f, .035f, 1.05f); (void)X; (void)Y;
    static const uint32_t a[] = { 0, 0xB8463E, 0x4C5E54, 0x3A9A96, 0x7C6248 }, c[] = { 0, 0x8A2E3C, 0x344448, 0x2A7074, 0x584238 }; Pigment p(a[nr], c[nr], .35f, .08f);
    if (nr == 1) { b.knaeuel(m + vec3(0, .035f, .02f), { .115f, .10f, .11f }, p, 130, .07f, .03f, 1.1f); for (int i = 0; i < 11; i++) { float x = -.10f + .02f * float(i); b.strich(m + vec3(x, -.055f, .14f), m + vec3(x, .005f, .14f), .017f, N, hex(0xD8685A), 1.1f, Kind::Line, 0); } }
    if (nr == 2) { b.knaeuel(m + vec3(0, .06f, 0), { .095f, .075f, .09f }, p, 120, .08f, .03f, 1.1f); for (int k = 0; k < 4; k++) b.bogen(m + vec3(-.19f, .0f, .06f + .02f * float(k)), m + vec3(0, -.03f, .12f + .02f * float(k)), m + vec3(.19f, .0f, .06f + .02f * float(k)), .03f, N, p.pick(b.r), 1.1f); b.strich(m + vec3(-.095f, .02f, .13f), m + vec3(.095f, .02f, .13f), .026f, N, hex(0xC8503E), 1.1f, Kind::Line, .004f); b.strich(m + vec3(.08f, .02f, .14f), m + vec3(.13f, .16f, .12f), .024f, N, hex(0x5AA0C8), 1.1f, Kind::Line, .01f); }
    if (nr == 3) { b.knaeuel(m + vec3(0, .015f, .01f), { .108f, .085f, .105f }, p, 130, .08f, .03f, 1.1f); for (int i = 0; i < 12; i++) { vec3 q = m + vec3(-.08f + .04f * float(i % 5), .07f - .035f * float(i / 5) - .01f * float(i % 2), .135f); b.strich(q, q + vec3(.006f, 0, 0), .018f, N, hex(0xF8EEDC), 1.2f, Kind::Line, 0); } for (float s : { .5f, 1.f }) b.strich(m + vec3(.09f, -.03f, .06f), m + vec3(.09f + .07f * s, -.16f, .06f), .036f, N, p.main, 1.1f, Kind::Line, .01f); }
    if (nr == 4) { b.knaeuel(m + vec3(0, .03f, 0), { .13f, .055f, .12f }, p, 130, .08f, .03f, 1.1f); for (int k = 0; k < 3; k++) b.bogen(m + vec3(-.09f, -.012f, .13f + .02f * float(k)), m + vec3(0, -.03f, .18f + .02f * float(k)), m + vec3(.09f, -.012f, .13f + .02f * float(k)), .028f, N, p.main * .85f, 1.1f); }
}

void laden(RaumSzene& s, const RaumInfo& in) {
    Bau b(s.geo, 2, 7401); Rng& r = b.r; const float o = in.x0, L = o - WAND, R = in.x1 + WAND, H = 3.1f; const Flaeche F = Flaeche::front(ZH);
    const Pigment wand(0xB8748A, 0x94607E, .3f, .08f), tief(0x3E6660, 0x34505A, .35f, .1f), holz(0xC09058, 0x946850, .3f, .1f);
    schale(b, in, H, {}, wand, Pigment(0xA0647E, 0x80546E, .3f, .08f), Pigment(0xD8B8B0, 0xB898A0, .3f, .05f), Pigment(0xB08454), Pigment(0x9A6A74, 0x74506A, .3f, .1f));
    feld(b, F, L, .95f, R, H, wand, .6f, .10f, 87, {}, 1.9f, false); feld(b, F, L, .02f, R, .95f, tief, .5f, .09f, 89, {}, 1.9f, false); b.linie(F.p(L, .97f, .02f), F.p(R, .97f, .02f), .05f, hex(0xF0C878));
    dielen(b, L, R, .30f, Pigment(0xC89860, 0xA07858, .3f, .1f), hex(0x6A4A40)); teppich(b, o + 2.3f, o + 5.2f, -1.9f, -.4f, { 0x3E6660, 0xE8C070, 0xB04A58, 0xF0E4CC });
    tuer(b, o + .8f, 2.05f, Pigment(0x3E7A74, 0x305A64, .3f, .08f), hex(0xF0D8A0), true);
    // Stange an Rohren von der Decke, mit leeren Buegeln am Ende
    for (float x : { 1.65f, 5.55f }) b.rolle({ o + x, 1.80f, -2.45f }, { o + x, H, -2.45f }, .022f, .022f, farbe::Eisen, 60, .04f, hex(0xD8D0C0), false, false); b.rolle({ o + 1.55f, 1.80f, -2.45f }, { o + 5.65f, 1.80f, -2.45f }, .024f, .024f, farbe::Eisen, 60, .06f, hex(0xE8E0D0), false, false);
    for (float x : { 1.78f, 5.36f, 5.46f }) { vec3 h(o + x, 1.78f, -2.42f); b.strich(h + vec3(-.13f, -.19f, 0), h + vec3(0, -.09f, 0), .02f, N, hex(0xC89860), 1.f, Kind::Line, 0); b.strich(h + vec3(0, -.09f, 0), h + vec3(.13f, -.19f, 0), .02f, N, hex(0xC89860), 1.f, Kind::Line, 0); }
    b.zone = 0; schrift3d(b, "LIEGEN GEBLIEBEN", { o + 3.6f, 2.42f, ZH + .05f }, .27f, hex(0xF8E8C8), .045f, 1.1f, Kind::Text); schrift3d(b, "GEWASCHEN UND NOCH GUT", { o + 3.6f, 2.18f, ZH + .05f }, .11f, hex(0xF0C878), .022f, 1.1f, Kind::Text); b.zone = 2;
    // Hutregal, darunter der Tisch mit Kasse und Faerbetoepfen
    kasten(b, { o + 6.98f, 1.18f, -2.75f }, { 1.30f, .025f, .20f }, holz); for (float x : { 5.95f, 8.0f }) kasten(b, { o + x, 1.08f, -2.85f }, { .025f, .10f, .10f }, holz, 90);
    tisch(b, { o + 6.95f, 0, -2.45f }, { .95f, .78f, .34f }, holz); b.zone = 0;
    { vec3 k(o + 6.35f, .81f, -2.30f); kasten(b, k + vec3(0, .08f, 0), { .15f, .08f, .10f }, Pigment(0xC8483C, 0x963848, .3f)); b.strich(k + vec3(-.05f, .165f, .02f), k + vec3(.05f, .165f, .02f), .02f, N, hex(0x1A1420), 1.f, Kind::Line, 0); schrift3d(b, "KASSE", k + vec3(0, .05f, .115f), .075f, hex(0xF8F0D8), .016f, 1.1f, Kind::Text);
      const uint32_t t[] = { 0xC8402E, 0xF0B828, 0x4E8A4E, 0x34509A, 0x7E4AA6 }; for (int i = 0; i < 5; i++) { vec3 q(o + 6.72f + .22f * float(i), .81f, -2.38f + .08f * float(i % 2)); dose(b, q, .075f, .13f, Pigment(0xD8D4CC, 0xA8A8B8, .3f)); b.ring(q + vec3(0, .13f, .02f), vec3(1, 0, 0), vec3(0, .35f, .9f), .045f, .05f, hex(t[i]), 1.1f, 0, 360, 6); b.strich(q + vec3(-.03f, .12f, .078f), q + vec3(-.025f, .04f, .08f), .022f, N, hex(t[i]), 1.1f, Kind::Line, 0); }
      Flaeche f = Flaeche::front(-2.08f); zettel(b, f, o + 6.45f, .30f, .95f, .36f, Pigment(0xF8F0D8, 0xE0D0B8, .2f), 5); schrift3d(b, "BITTE EHRLICH ZAHLEN", f.p(o + 6.92f, .50f, .08f), .075f, hex(0x34406A), .016f, 1.1f, Kind::Text); schrift3d(b, "ICH BIN NEBENAN. NILAY", f.p(o + 6.92f, .37f, .08f), .060f, hex(0xB03040), .014f, 1.1f, Kind::Text); }
    // Spiegel: schraeg angelehnt, ein Sprung in der Ecke
    { const float x = o + 9.05f; Flaeche f = Flaeche::front(ZH + .10f); feld(b, f, x - .48f, .10f, x + .48f, 2.20f, Pigment(0xA8C4CC, 0x8098B4, .3f, .06f), .5f, .08f, 68); for (float d : { -.30f, -.16f, .20f }) b.strich(f.p(x + d - .10f, .5f, .04f), f.p(x + d + .16f, 1.7f, .04f), .05f, N, hex(0xE8F4F4), .8f, Kind::Line, .01f); for (int k = 0; k < 2; k++) b.zug({ f.p(x - .50f, .08f, .05f), f.p(x + .50f, .08f, .05f), f.p(x + .50f, 2.22f, .05f), f.p(x - .50f, 2.22f, .05f) }, k ? .03f : .08f, k ? hex(0xF8E0A0) : hex(0xC8963C), 1.1f, N, true); b.zug({ f.p(x + .48f, 1.86f, .06f), f.p(x + .30f, 1.94f, .06f), f.p(x + .34f, 2.06f, .06f), f.p(x + .16f, 2.20f, .06f) }, .012f, hex(0x34405A), 1.f); }
    // Umkleide aus einem alten Laken neben der Tuer, Schuhe darunter
    { const float x0 = o + 9.75f, x1 = R - .05f; for (int i = 0; i < 9; i++) { float x = lerp(x0, x1, float(i) / 8.f); b.strich({ x, 2.15f, -2.2f }, { x + .02f, .22f, -2.2f + .05f * std::sin(float(i) * 2.f) }, .085f, N, Pigment(0xE8D8C0, 0xB8A0A8, .4f).pick(r), 1.05f, Kind::Fill, .01f); } b.linie({ x0 - .1f, 2.18f, -2.2f }, { x1, 2.18f, -2.2f }, .03f, hex(0xD8D0C0)); }
    for (int i = 0; i < 4; i++) { const uint32_t c[] = { 0x6A4438, 0x3A5A8A, 0xB04A4A, 0x4A6A4A }; vec3 q(o + 2.2f + .85f * float(i), .06f, -2.55f); for (float d : { -.07f, .07f }) { kasten(b, q + vec3(d, 0, .02f), { .045f, .05f, .11f }, Pigment(c[i], 0x3A2C34, .3f)); kasten(b, q + vec3(d, .07f, -.05f), { .042f, .05f, .045f }, Pigment(c[i], 0x3A2C34, .3f)); } } b.zone = 2;
    haengelampe(s, b, { o + 1.72f, 2.62f, -1.3f }, H, .24f, Pigment(0x3E8A80, 0x2E6A70, .3f), { 1.55f, 1.18f, .80f }, 6.8f, .38f); haengelampe(s, b, { o + 6.1f, 2.62f, -1.3f }, H, .24f, Pigment(0x3E8A80, 0x2E6A70, .3f), { 1.55f, 1.18f, .80f }, 6.8f, .38f);
}
}
