// Tageszeiten und der Himmel aus breiten Seitenstrichen
#include "world/Szene.h"

struct Schluessel { float h; uint32_t zenit, mitte, rand, gluehen; vec3 ambOben, ambUnten, sonne, richtung; uint32_t nebel; float dichte, druck, sterne; };
static const Schluessel K[] = {
    {  0.0f, 0x101A48, 0x1C2A64, 0x54468C, 0x6A4C8C, { .21f,.23f,.43f }, { .13f,.12f,.21f }, { .10f,.13f,.25f }, { -.5f,.6f,.6f }, 0x1B2048, .0130f, .60f, 1.0f },
    {  3.0f, 0x0E1640, 0x18245A, 0x483E80, 0x5C4684, { .20f,.22f,.41f }, { .12f,.11f,.20f }, { .09f,.12f,.23f }, { -.3f,.6f,.6f }, 0x191D42, .0130f, .60f, 1.0f },
    {  5.8f, 0x1E2C62, 0x4A4488, 0xA8648C, 0xE8787C, { .26f,.27f,.42f }, { .16f,.14f,.22f }, { .10f,.09f,.12f }, { .7f,.3f,.6f }, 0x34325C, .0150f, .66f, 0.5f },
    {  7.3f, 0x46568A, 0x8A7CA8, 0xE09CA0, 0xFFA87A, { .42f,.45f,.60f }, { .29f,.27f,.34f }, { .34f,.24f,.22f }, { .8f,.4f,.6f }, 0x6A6488, .0165f, .74f, 0.0f },
    {  9.5f, 0x5C6C8A, 0x8790A4, 0xB9ACB0, 0xD8B09A, { .54f,.57f,.66f }, { .38f,.37f,.41f }, { .32f,.29f,.26f }, { .5f,.7f,.6f }, 0x7E8298, .0125f, .78f, 0.0f },
    { 13.0f, 0x6C7686, 0x90969C, 0xAEACA6, 0xBEB4A4, { .60f,.61f,.65f }, { .43f,.42f,.43f }, { .30f,.29f,.27f }, { .1f,.9f,.6f }, 0x868890, .0110f, .78f, 0.0f },
    { 16.3f, 0x66708A, 0x9A90A0, 0xC8A888, 0xD8AA80, { .55f,.54f,.62f }, { .40f,.37f,.40f }, { .38f,.29f,.20f }, { -.6f,.6f,.6f }, 0x86808E, .0115f, .78f, 0.0f },
    { 18.3f, 0x524A8C, 0xB45E7C, 0xFF9A48, 0xF08850, { .42f,.36f,.52f }, { .31f,.24f,.30f }, { .52f,.27f,.10f }, { -.9f,.25f,.5f }, 0x74486A, .0135f, .80f, 0.0f },
    { 20.0f, 0x2E3074, 0x6C4088, 0xCC6444, 0xB05C60, { .28f,.26f,.44f }, { .18f,.15f,.24f }, { .18f,.10f,.10f }, { -.9f,.3f,.5f }, 0x40305C, .0140f, .72f, 0.3f },
    { 21.6f, 0x121C4C, 0x222E6A, 0x66488C, 0x7A5088, { .22f,.23f,.44f }, { .14f,.12f,.22f }, { .11f,.14f,.26f }, { -.6f,.6f,.6f }, 0x1F234E, .0130f, .62f, 0.9f },
    { 24.0f, 0x101A48, 0x1C2A64, 0x54468C, 0x6A4C8C, { .21f,.23f,.43f }, { .13f,.12f,.21f }, { .10f,.13f,.25f }, { -.5f,.6f,.6f }, 0x1B2048, .0130f, .60f, 1.0f },
};

Stimmung stimmung(float h, float regen) {
    h = std::fmod(h + 48.f, 24.f); const int N = int(sizeof K / sizeof K[0]); int i = 0; while (i + 2 < N && K[i + 1].h <= h) i++;
    const Schluessel &a = K[i], &b = K[i + 1]; float t = smooth01(a.h, b.h, h);
    auto m = [&](uint32_t p, uint32_t q) { return misch(hex(p), hex(q), t); };
    Stimmung s; s.zenit = m(a.zenit, b.zenit); s.mitte = m(a.mitte, b.mitte); s.rand = m(a.rand, b.rand); s.gluehen = m(a.gluehen, b.gluehen);
    s.ambOben = misch(a.ambOben, b.ambOben, t); s.ambUnten = misch(a.ambUnten, b.ambUnten, t); s.sonne = misch(a.sonne, b.sonne, t); s.sonnenRichtung = glm::normalize(misch(a.richtung, b.richtung, t));
    s.nebel = m(a.nebel, b.nebel); s.dichte = lerp(a.dichte, b.dichte, t); s.druck = lerp(a.druck, b.druck, t); s.sterne = lerp(a.sterne, b.sterne, t);
    if (regen > 0) {        // Regen nimmt Farbe und Sonne weg
        auto grau = [&](vec3 c, float k) { return misch(c, vec3(luma(c)) * vec3(0.90f, 0.98f, 1.14f), 0.62f * regen) * lerp(1.f, k, regen); };
        s.zenit = grau(s.zenit, .72f); s.mitte = grau(s.mitte, .72f); s.rand = grau(s.rand, .66f); s.gluehen = grau(s.gluehen, .66f); s.nebel = grau(s.nebel, .86f);
        s.ambOben *= lerp(1.f, .84f, regen); s.ambUnten *= lerp(1.f, .90f, regen); s.sonne *= 1.f - .8f * regen; s.dichte *= 1.f + .7f * regen; s.sterne *= 1.f - regen;
    }
    return s;
}

// Der Himmel haengt weit hinten (z = -95) und wird jedes Bild neu eingefaerbt, die Striche selbst bleiben an ihrem Platz
void maleHimmel(float camX, const WeltZustand& w, const Stimmung& st, std::vector<Stroke>& s, std::vector<SolidVertex>&) {
    const float Z = -95.f, halb = 78.f;
    auto push = [&](vec3 a, vec3 b, vec3 c, float br, vec3 col, float druck, float seed, Kind k = Kind::Sky, float glow = 0.f) { s.push_back(makeStroke(a, b, c, br, vec3(0, 0, 1), col, druck, seed, k, 0, 0, glow)); };
    auto himmel = [&](float x, float y) {
        float t = clamp01((y - 8.5f) / 17.5f); vec3 c = t < 0.42f ? misch(st.rand, st.mitte, smooth01(0.f, 0.42f, t)) : misch(st.mitte, st.zenit, smooth01(0.42f, 0.98f, t));   // unten steht meist etwas davor
        float g = smooth01(15.f, 95.f, x) * smooth01(0.80f, 0.f, t); return misch(c, st.gluehen, g * 0.9f);
    };
    // Grundierung: wenige sehr breite, dunkle Striche, damit das Papier nicht hart durchschlaegt
    const float tag = smooth01(0.20f, 0.5f, st.ambOben.x); for (int j = 0; j < 7; j++) for (int i = int(std::floor((camX - halb) / 9.f)); i <= int(std::ceil((camX + halb) / 9.f)); i++) { float x = float(i) * 9.f, y = 1.f + 4.1f * float(j); push({ x - 11.f, y, Z - 2.f }, { x, y + .3f, Z - 2.f }, { x + 11.f, y, Z - 2.f }, 6.4f, himmel(x, y) * lerp(0.62f, 0.50f, tag), 1.7f, float(i * 7 + j)); }
    const float dx = 4.3f, dy = 1.25f;
    int i0 = int(std::floor((camX - halb) / dx)), i1 = int(std::ceil((camX + halb) / dx));
    for (int j = 0; j < 22; j++) for (int i = i0; i <= i1; i++) {
        uint32_t h = hashU(uint32_t(i + 5000) * 131u + uint32_t(j) * 7919u); auto f = [&](uint32_t k) { return hashF(h + k * 77u); };
        float x = (float(i) + f(1)) * dx, y = -1.f + (float(j) + f(2) * 1.3f) * dy, len = lerp(5.f, 13.f, f(3));
        float wolke = noise2(x * 0.035f + w.zeit * 0.004f, y * 0.16f, 71u), nei = lerp(-0.03f, 0.10f, noise2(x * 0.02f, y * 0.1f, 5u)) + (f(4) - 0.5f) * 0.05f;
        vec3 c = himmel(x, y + (f(5) - 0.5f) * 4.5f);
        float hell = smooth01(0.50f, 0.78f, wolke), dunkel = smooth01(0.46f, 0.22f, wolke);
        c = misch(c, misch(st.rand, vec3(luma(st.rand)) * 1.25f, 0.35f) * 1.10f, hell * 0.42f); c *= 1.f - 0.34f * dunkel; c *= 0.90f + 0.2f * f(6);
        float dr = st.druck * lerp(0.84f, 1.14f, f(7)) * (1.f - 0.16f * dunkel);
        vec3 a(x - len * 0.5f, y - len * nei * 0.5f, Z + f(8) * 1.5f), e(x + len * 0.5f, y + len * nei * 0.5f, a.z);
        push(a, (a + e) * 0.5f + vec3(0, (f(9) - 0.5f) * 1.2f, 0), e, lerp(1.1f, 2.3f, f(10)), c, dr, f(11) * 100.f);
    }
    // Sterne: kleine Kreuze und Punkte
    if (st.sterne > 0.05f) for (int i = 0; i < 90; i++) {
        float x = camX * 0.94f + lerp(-70.f, 70.f, hashF(uint32_t(i) * 31u + 3u)), y = lerp(7.f, 25.f, hashF(uint32_t(i) * 17u + 9u)), g = lerp(0.10f, 0.30f, std::pow(hashF(uint32_t(i) * 5u + 1u), 3.f));
        float fl = 0.7f + 0.3f * std::sin(w.zeit * (0.6f + float(i % 5) * 0.3f) + float(i)); vec3 p(x, y, Z + 3.f), c = misch(hex(0xDDE4FF), hex(0xFFE2B8), hashF(uint32_t(i)));
        push(p - vec3(g, 0, 0), p, p + vec3(g, 0, 0), g * 1.1f, c, st.sterne * fl, float(i)); if (i % 6 == 0) push(p - vec3(0, g * 1.7f, 0), p, p + vec3(0, g * 1.7f, 0), g * 0.5f, c, st.sterne * fl * 0.9f, float(i) + 0.5f);
    }
    // Mond: Kreide in Schichten, eine Seite im Schatten, darum ein gebrochener Ring
    float h = w.stunde < 6.f ? w.stunde + 24.f : w.stunde, mk = smooth01(18.6f, 20.4f, h) * (1.f - smooth01(29.0f, 30.0f, h)) * (1.f - 0.85f * w.regen);
    if (mk > 0.02f) {
        float bahn = (h - 18.5f) / 8.f; vec3 m(camX * 0.94f + lerp(-10.f, 26.f, bahn), 13.2f + 6.2f * std::sin(clamp01(bahn) * PI * 0.8f + 0.25f), Z + 5.f); const float R = 2.5f; vec3 hell = misch(hex(0xF6E2B0), hex(0xE9EEFF), smooth01(0.1f, 0.6f, bahn));
        for (int i = 0; i < 64; i++) {
            float y = lerp(-0.94f, 0.94f, (float(i % 16) + 0.5f) / 16.f), k = std::sqrt(1.f - y * y), a = -k, e = k; int sch = i / 16; Rng r(uint32_t(i) + 900u);
            if (sch == 1) e = lerp(-k, k, 0.7f); if (sch == 2) { a = lerp(-k, k, 0.15f); e = lerp(-k, k, 0.6f); } if (sch == 3) { a = lerp(-k, k, 0.62f); }
            vec3 c = sch == 3 ? misch(hell, st.zenit, 0.55f) : hell * (sch == 2 ? 0.86f : 1.f); vec3 p0 = m + vec3(a, y - 0.05f, 0.02f * float(sch)) * R, p1 = m + vec3(e, y + 0.07f, 0.02f * float(sch)) * R;
            push(p0, (p0 + p1) * 0.5f + vec3(0, r.sym(0.15f), 0), p1, R * 0.17f, c, mk * (sch == 0 ? 1.f : 0.75f), r.f() * 100.f);
        }
        const float kr[4][3] = { { -.35f,.30f,.24f }, { .15f,-.25f,.30f }, { -.2f,-.5f,.14f }, { .35f,.45f,.13f } };
        for (auto& c : kr) { vec3 q = m + vec3(c[0], c[1], 0.12f) * R; push(q - vec3(c[2] * R, 0, 0), q + vec3(0, 0.2f, 0), q + vec3(c[2] * R, 0, 0), R * 0.20f, misch(hell, st.mitte, 0.42f), mk * 0.7f, c[0] * 50.f + 60.f); }
        for (int i = 0; i < 74; i++) {
            Rng r(uint32_t(i) + 77u); float w0 = 2 * PI * float(i) / 37.f + r.sym(0.05f), ra = R * (i < 37 ? r.range(1.25f, 1.45f) : r.range(1.75f, 2.6f)), dw = 0.13f; auto q = [&](float a, float k) { return m + vec3(std::cos(a), std::sin(a), -0.2f) * ra * k; };
            push(q(w0 - dw, 1), q(w0, 1.012f), q(w0 + dw, 1), R * (i < 37 ? 0.12f : 0.16f), misch(hell, st.mitte, i < 37 ? 0.45f : 0.72f), mk * (i < 37 ? 0.52f : 0.36f), r.f() * 100.f);
        }
    }
}
