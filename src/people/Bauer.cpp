#include "people/Modell.h"

mat3 dreh(float nick, float gier, float roll) {
    mat4 m = glm::rotate(mat4(1), glm::radians(gier), vec3(0, 1, 0)) * glm::rotate(mat4(1), glm::radians(nick), vec3(1, 0, 0)) * glm::rotate(mat4(1), glm::radians(roll), vec3(0, 0, 1));
    return mat3(m);
}

vec3 haft(const Sdf& s, vec3 p) {
    for (int i = 0; i < 5; i++) { float d = s.eval(p); if (std::abs(d) < 2e-4f) break; p -= s.normal(p) * d; }
    return p;
}

ScatterStyle stil(float dichte, float len, float breite, float druck, float curl, std::function<vec3(vec3, vec3)> richtung) {
    ScatterStyle st; st.density = dichte; st.len = len; st.width = breite; st.press = druck; st.curl = curl; st.dir = std::move(richtung); return st;
}
ScatterStyle stil(float dichte, float len, float breite, float druck, float curl, vec3 d) {
    return stil(dichte, len, breite, druck, curl, [d](vec3, vec3) { return d; });
}

// Faltenwurf: senkrechte helle und dunkle Bahnen, unten und innen dunkler
Maler stoff(uint32_t saat, float tiefe, float bahnen) {
    return [=](vec3 p, vec3 n, vec3 c) {
        float w = std::atan2(p.x, p.z + 0.02f);
        float f = noise2(w * bahnen + 40.f, p.y * 1.6f + 7.f, saat);
        float k = 1.f - tiefe * 0.5f + tiefe * f + 0.10f * n.y;
        if (n.y < -0.35f) k *= 0.72f;
        vec3 o = c * k;
        if (f < 0.35f) o = glm::mix(o, o * vec3(0.80f, 0.82f, 1.25f), 0.6f);   // Schatten werden kuehl, nicht grau
        return glm::clamp(o, vec3(0), vec3(1));
    };
}

void skelett(Entwurf& e) {
    Skelett& s = e.s; const Masse& m = e.m;
    auto set = [&](int k, vec3 p, int v) { s.p[k] = p; s.vater[k] = v; };
    float t = m.schulterH - m.huefte;
    set(Huefte, { 0, m.huefte, 0 }, -1); set(Bauch, { 0, m.huefte + t * 0.30f, 0 }, Huefte); set(Brust, { 0, m.huefte + t * 0.62f, 0 }, Bauch);
    set(Hals, { 0, m.schulterH + 0.01f, m.kopf.z * 0.35f }, Brust);
    set(Kopf, m.kopf + vec3(0, -0.115f, -0.03f) * m.k, Hals);
    float a = glm::radians(m.armAb);
    for (int i = 0; i < 2; i++) {
        float x = i ? -1.f : 1.f; int o = i ? OarmR : OarmL, b = i ? BeinR : BeinL;
        vec3 sch(x * m.schulterB, m.schulterH - 0.045f, 0), d1(x * std::sin(a), -std::cos(a), 0), d2 = glm::normalize(vec3(x * std::sin(a * 0.7f), -std::cos(a * 0.7f), 0.10f));
        set(o, sch, Brust); set(o + 1, sch + d1 * m.armO, o); set(o + 2, sch + d1 * m.armO + d2 * m.armU, o + 1); set(o + 3, s.p[o + 2] + d2 * (0.082f * m.hand), o + 2);
        float knie = m.knoechel + (m.huefte - m.knoechel) * 0.49f;
        set(b, { x * m.beinB, m.huefte - 0.02f, 0 }, Huefte); set(b + 1, { x * m.beinB, knie, 0.012f }, b); set(b + 2, { x * m.beinB, m.knoechel, -0.01f }, b + 1);
    }
    for (int i = 0; i < 8; i++) {
        float w = (float(i) + 0.5f) * PI / 4.f; vec3 o(std::sin(w), 0, std::cos(w));
        set(Rock + i, vec3(o.x * m.rockR * 0.9f, m.rockOben, o.z * m.rockR * 0.65f), Huefte);
        set(RockU + i, vec3(o.x * m.rockR * 1.05f, m.rockMitte, o.z * m.rockR * 0.8f), Rock + i);
    }
    s.n = Extra;
}
int anhaengen(Entwurf& e, int vater, vec3 p, Anhang::Art art, float staerke) {
    int k = e.s.n++; e.s.p[k] = p; e.s.vater[k] = vater; e.anhang.push_back({ k, art, staerke }); return k;
}

Wahl rumpfWahl(const Entwurf& e) {
    const Skelett* s = &e.s; const Masse* m = &e.m;
    return [s, m](vec3 p) -> int {
        float y = p.y + (hashF(uint32_t(int(p.x * 900) * 7 + int(p.z * 900) * 131 + int(p.y * 900) * 17)) - 0.5f) * 0.02f;
        if (m->rock && y < m->rockOben - 0.02f) {
            float w = std::atan2(p.x, p.z); if (w < 0) w += 2 * PI;
            int i = std::min(7, int(w / (PI / 4.f)));
            return (y < m->rockMitte ? RockU : Rock) + i;
        }
        if (y > s->p[Brust].y) return Brust;
        return y > s->p[Bauch].y ? Bauch : Huefte;
    };
}

void saeule(Sdf& s, vec3 u, vec3 o, vec2 ru, vec2 ro, int mat, float blend) {
    float xu = std::max(0.f, ru.x - ru.y), xo = std::max(0.f, ro.x - ro.y);
    s.cone(u + vec3(xu, 0, 0), o + vec3(xo, 0, 0), ru.y, ro.y, mat, blend).cone(u - vec3(xu, 0, 0), o - vec3(xo, 0, 0), ru.y, ro.y, mat, 0.05f);
    if (xu > ru.y * 0.7f || xo > ro.y * 0.7f) s.cone(u, o, ru.y, ro.y, mat, 0.04f);
}

void Bauer::teil(const Sdf& s, int bone, float cell, const ScatterStyle& st, const Maler& malen, const Wahl& wahl, const Sdf* unter, const mat4& platz) {
    Geo t; ScatterStyle sd = st; if (st.underpaint == 1.f) { sd.underpaint = 1.45f; sd.density *= 1.18f; }
    const float spar = &h >= e.kopf.data() && &h < e.kopf.data() + e.kopf.size() ? e.sparKopf : e.sparLeib; sd.density *= spar; sd.width /= std::sqrt(spar);
    buildSdf(s, e.mats, cell, sd, bone, e.zone, r.next(), t, platz);
    if (st.underpaint > 1.6f) {      // Haut und Haar: erst breit grundieren, dann fein darueber
        ScatterStyle g = st; g.density *= spar; g.width *= 1.75f / std::sqrt(spar); g.len *= 1.5f; g.density *= 0.42f; Geo u; buildSdf(s, e.mats, cell * 1.4f, g, bone, e.zone, r.next(), u, platz); t.strokes.insert(t.strokes.end(), u.strokes.begin(), u.strokes.end());
        if (st.underpaint > 1.68f && bone == Kopf) for (Stroke& k : t.strokes) {      // weichere Normalen, damit Nase und Lippen nicht russig werden
            k.n = glm::normalize(k.n * 0.60f + glm::normalize(k.b - (e.m.kopf - vec3(0, 0.03f, 0.05f))) * 0.40f + vec3(0, 0.10f, 0.06f));
            if (k.n.y < -0.12f && k.b.y > e.m.kopf.y - 0.076f * e.m.k && k.b.z > e.m.kopf.z + 0.10f * e.m.k) { k.n.y = -0.12f; k.n = glm::normalize(k.n); }      // unter der Nase kein Schnurrbart aus Schatten
        }
    }
    if (wahl) for (SolidVertex& v : t.solids) v.bone = uint8_t(wahl(v.p));
    const bool rock = wahl && e.m.rock; float saumY = 1e9f; if (rock) for (const SolidVertex& v : t.solids) saumY = std::min(saumY, v.p.y);
    if (rock) {      // Mantel, Kittel, Schuerze: unten offen und vorn ab der Huefte ungeknoepft
        std::vector<SolidVertex> neu; neu.reserve(t.solids.size());
        auto bahn = [](int k) { return k >= Rock && k < RockU + 8 ? (k - Rock) % 8 : -1; };
        for (size_t i = 0; i + 2 < t.solids.size(); i += 3) {
            const SolidVertex* v = &t.solids[i]; if (std::max({ v[0].p.y, v[1].p.y, v[2].p.y }) < saumY + 0.012f) continue;
            if ((v[0].p.y + v[1].p.y + v[2].p.y) / 3.f < saumY + 0.05f && glm::normalize(v[0].n + v[1].n + v[2].n).y < -0.72f) continue;
            int a = bahn(v[0].bone), b = bahn(v[1].bone), c = bahn(v[2].bone); bool l = a == 0 || b == 0 || c == 0, q = a == 7 || b == 7 || c == 7;
            if (l && q && (v[0].p.y + v[1].p.y + v[2].p.y) / 3.f < e.m.rockOben - 0.07f) continue;
            neu.insert(neu.end(), v, v + 3);
            if ((v[0].bone != v[1].bone || v[1].bone != v[2].bone) && (a >= 0 || b >= 0 || c >= 0)) {
                Naht x; for (int j = 0; j < 3; j++) { x.p[j] = v[j].p; x.bone[j] = v[j].bone; } x.lang = std::max({ glm::length(v[0].p - v[1].p), glm::length(v[1].p - v[2].p), glm::length(v[2].p - v[0].p) });
                vec3 m = (v[0].p + v[1].p + v[2].p) / 3.f; x.n = glm::normalize(v[0].n + v[1].n + v[2].n); int mi = 0; s.eval(m, &mi); x.farbe = e.mats[size_t(mi)].pick(r); if (malen) x.farbe = malen(m, x.n, x.farbe); h.naehte.push_back(x);
            }
        }
        t.solids.swap(neu);
    }
    float kl = std::clamp(st.len * 0.85f, 0.022f, 0.10f), kd = 1700.f * std::pow(0.09f / kl, 1.4f) * kantenMal, kp = std::min(1.f, kd / std::max(1.f, st.density));
    std::vector<Stroke>& out = h.geo.strokes; out.reserve(out.size() + t.strokes.size());
    for (Stroke& k : t.strokes) {
        vec3 mitte = (k.a + 2.f * k.b + k.c) * 0.25f;
        if (unter && unter->eval(mitte) < -0.02f) continue;
        if (rock && mitte.y < saumY + 0.05f && k.n.y < -0.6f) continue;
        if (wahl) k.bone = uint8_t(wahl(mitte));
        vec3 c(float(k.rgba & 255) / 255.f, float((k.rgba >> 8) & 255) / 255.f, float((k.rgba >> 16) & 255) / 255.f);
        if (r.chance(kp)) {
            vec3 hell = glm::mix(glm::clamp(c * 1.25f + 0.10f, vec3(0), vec3(1)), e.umriss, e.umrissMix);
            h.kanten.push_back({ mitte, k.n, hell, kl * r.range(0.7f, 1.4f), std::clamp(st.width * 0.62f, 0.0065f, 0.015f), k.bone });
        }
        if (malen) k.rgba = packRgba(malen(mitte, k.n, c));
        out.push_back(k);
        if (rock && k.bone >= RockU && k.bone < RockU + 8 && r.chance(0.34f)) {      // Futter: dunkle breite Striche auf der Innenseite
            Stroke f = k; f.n = -k.n; f.width *= 1.7f; vec3 q(float(k.rgba & 255) / 255.f, float((k.rgba >> 8) & 255) / 255.f, float((k.rgba >> 16) & 255) / 255.f); f.rgba = packRgba(glm::mix(q * 0.62f, vec3(0.20f, 0.17f, 0.27f), 0.35f)); out.push_back(f);
        }
    }
    h.geo.solids.insert(h.geo.solids.end(), t.solids.begin(), t.solids.end());
}

void Bauer::linie(const Sdf* s, int bone, const std::vector<vec3>& pts, float breite, vec3 farbe, float druck, Kind art, float heben, const Wahl& wahl, vec3 n0) {
    int n = int(pts.size()); if (n < 2) return;
    auto an = [&](float t) {      // Catmull-Rom durch alle Punkte
        t = std::clamp(t, 0.f, float(n - 1)); int i = std::min(int(t), n - 2); float u = t - float(i);
        vec3 p1 = pts[size_t(i)], p2 = pts[size_t(i + 1)], p0 = i > 0 ? pts[size_t(i - 1)] : p1 * 2.f - p2, p3 = i + 2 < n ? pts[size_t(i + 2)] : p2 * 2.f - p1;
        vec3 p = 0.5f * (2.f * p1 + (p2 - p0) * u + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * u * u + (3.f * p1 - p0 - 3.f * p2 + p3) * u * u * u);
        return s ? haft(*s, p) : p;
    };
    float lang = 0; vec3 q = an(0); for (int i = 1; i <= n * 3; i++) { vec3 w = an(float(i) / float(n * 3) * float(n - 1)); lang += glm::length(w - q); q = w; }
    int teile = std::max({ 1, n / 2, int(lang / std::max(0.05f, breite * 9.f)) });
    float dt = float(n - 1) / float(teile), ueber = teile > 1 ? dt * 0.22f : 0.f;
    for (int i = 0; i < teile; i++) {
        float t0 = float(i) * dt - ueber, t1 = float(i + 1) * dt + ueber;
        vec3 a = an(t0), c = an(t1), m = an((t0 + t1) * 0.5f), b = m * 2.f - (a + c) * 0.5f, nn = s ? s->normal(m) : n0;
        Stroke k = makeStroke(a + nn * heben, b + nn * heben, c + nn * heben, breite * r.range(0.88f, 1.15f), nn, glm::clamp(farbe * (1.f + r.sym(0.06f)), vec3(0), vec3(1)), druck * r.range(0.92f, 1.08f), r.f() * 100.f, art, e.zone, wahl ? wahl(m) : bone);
        h.geo.strokes.push_back(k);
    }
}

void Bauer::punkt(const Sdf* s, int bone, vec3 p, float radius, vec3 farbe, float heben, const Wahl& wahl, vec3 n) {
    if (s) { p = haft(*s, p); n = s->normal(p); }
    vec3 t = glm::cross(n, vec3(0, 1, 0)); t = glm::length(t) < 0.1f ? vec3(1, 0, 0) : glm::normalize(t);
    p += n * (heben + 0.012f);
    h.geo.strokes.push_back(makeStroke(p - t * 0.0006f, p, p + t * 0.0006f, radius * 2.f, n, farbe, 1.f, -11.f, Kind::Text, e.zone, wahl ? wahl(p) : bone));
}

static mat3 rahmenB(vec3 d, vec3 q) { q = glm::normalize(q - d * glm::dot(d, q)); return mat3(d, q, glm::cross(d, q)); }

// Grosse, ausdrucksstarke Haende: Handteller und Daumen an der Hand, vier Finger an einem eigenen Knochen
void Bauer::hand(int seite, int mat, const ScatterStyle& st, const Maler& malen, bool handschuh) {
    int o = seite > 0 ? OarmL : OarmR; float x = float(seite), k = e.m.hand, d = handschuh ? 1.28f : 1.f;
    vec3 f0 = glm::normalize(e.s.p[o + 2] - e.s.p[o + 1]);
    mat4 pl = glm::translate(mat4(1), e.s.p[o + 2]) * mat4(rahmenB(f0, vec3(-x, 0, 0)) * glm::transpose(rahmenB(vec3(0, -1, 0), vec3(-x, 0, 0))));
    Sdf t;
    t.cone({ 0, 0.03f * k, 0 }, { 0, -0.02f * k, 0 }, 0.021f * k * d, 0.024f * k * d, mat, 0.02f);
    t.ball({ 0, -0.047f * k, 0.002f * k }, vec3(0.0205f * d, 0.047f, 0.041f * d) * k, mat, 0.02f);
    t.cone({ -x * 0.004f * k, -0.028f * k, 0.028f * k }, { -x * 0.016f * k, -0.066f * k, 0.056f * k }, 0.0155f * k * d, 0.0128f * k * d, mat, 0.012f);
    t.cone({ -x * 0.016f * k, -0.066f * k, 0.056f * k }, { -x * 0.022f * k, -0.092f * k, 0.052f * k }, 0.0128f * k * d, 0.0112f * k * d, mat, 0.006f);
    teil(t, o + 2, 0.009f * k, st, malen, {}, nullptr, pl);
    Sdf fi; static const float len[4] = { 0.060f, 0.071f, 0.067f, 0.050f };
    for (int i = 0; i < 4; i++) {
        float z = (0.030f - 0.0205f * float(i)) * k * (handschuh ? 1.12f : 1.f), l = len[i] * k; vec3 a(0, -0.080f * k, z), m1(-x * 0.007f * k, -0.080f * k - l * 0.52f, z * 1.06f), m2(-x * 0.021f * k, -0.080f * k - l, z * 1.02f);
        fi.cone(a, m1, 0.0128f * k * d, 0.0118f * k * d, mat, 0.004f).cone(m1, m2, 0.0118f * k * d, 0.0100f * k * d, mat, 0.004f);
    }
    teil(fi, o + 3, 0.008f * k, st, malen, {}, nullptr, pl);
}

void Bauer::schuh(int seite, int mat, int sohle, const ScatterStyle& st, float L, float B, float hoch, int art) {
    int f = seite > 0 ? FussL : FussR; vec3 A = e.s.p[f]; float h0 = e.m.knoechel, x = A.x;
    const float sh = art == 2 ? 0.014f : (art == 0 ? 0.022f : 0.018f);
    Sdf s; float z0 = A.z;
    if (art == 3) {        // Pumps: schmal, Spitze, Absatz
        s.cone({ x, 0.052f, z0 - 0.02f }, { x, 0.026f, z0 + L * 0.40f }, B * 0.46f, B * 0.36f, mat, 0.03f);
        s.cone({ x, 0.026f, z0 + L * 0.40f }, { x, 0.020f, z0 + L * 0.66f }, B * 0.38f, 0.012f, mat, 0.02f);
        s.cone({ x, 0.05f, z0 - 0.045f }, { x, 0.012f, z0 - 0.055f }, 0.022f, 0.012f, sohle, 0.01f);
    } else {
        s.box({ x, sh, z0 + L * 0.20f }, { B * 0.52f, sh, L * 0.52f }, sh * 0.8f, sohle, 0.005f);
        s.ball({ x, sh + B * 0.36f, z0 + L * 0.44f }, { B * 0.56f, B * 0.50f, L * 0.30f }, mat, 0.015f);
        s.cone({ x, sh + 0.035f, z0 - 0.015f }, { x, sh + 0.035f, z0 + L * 0.30f }, B * 0.46f, B * 0.42f, mat, 0.04f);
        if (art != 2) s.cone({ x, h0 * 0.8f, z0 - 0.008f }, { x, h0 + hoch, z0 - 0.004f }, B * 0.44f, B * (art == 4 ? 0.60f : 0.50f), mat, 0.04f);
        if (art == 2) s.ball({ x, sh + B * 0.80f, z0 + L * 0.42f }, vec3(0.034f), sohle, 0.004f);      // Bommel
        if (art == 1) s.ball({ x, sh + B * 0.22f, z0 + L * 0.62f }, { B * 0.44f, B * 0.24f, L * 0.13f }, sohle, 0.008f);   // Gummikappe
    }
    s.box({ x, -0.1f, z0 }, { 0.3f, 0.1f, 0.5f }, 0.f, sohle, 0.003f).cut();
    teil(s, f, 0.013f, st);
    vec3 dunkel = hex(0x17121C);
    if (art == 0 || art == 1) {     // Schnuerung
        vec3 sn = art == 1 ? hex(0xE9E2D2) : hex(0xC9B48C);
        for (int i = 0; i < 4; i++) { float t = float(i) / 3.f, y = lerp(sh + B * 0.72f, h0 + hoch * 0.6f, t), z = z0 + lerp(L * 0.34f, 0.07f, t);
            linie(&s, f, { { x - 0.026f, y, z }, { x, y + 0.006f, z + 0.012f }, { x + 0.026f, y - 0.004f, z } }, 0.009f, sn, 1.f, Kind::Line, 0.004f); }
    }
    if (art != 3) { std::vector<vec3> rand; for (int i = 0; i <= 10; i++) { float w = lerp(-2.4f, 2.4f, float(i) / 10.f); rand.push_back({ x + std::sin(w) * B * 0.56f, sh * 1.9f, z0 + L * 0.20f + std::cos(w) * L * 0.52f }); } linie(&s, f, rand, 0.008f, dunkel, 0.9f); }
}

void Gesichtsfeld::bau(const Sdf& haut, vec3 m, float radius) {
    mitte = m; r = radius; p.assign(size_t(N) * N, vec3(0)); n.assign(size_t(N) * N, vec3(0, 0, 1));
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        vec2 q(lerp(-r, r, float(x) / float(N - 1)), lerp(-r, r, float(y) / float(N - 1)));
        vec3 hit; size_t i = size_t(y) * N + x;
        vec2 z = q; bool ok = false;
        for (int v = 0; v < 24 && !ok; v++) { ok = haut.ray(m + vec3(z, r * 2.2f), vec3(0, 0, -1), r * 2.6f, hit); if (!ok) z *= 0.95f; }   // daneben: zum Rand zurueck
        p[i] = ok ? hit : m; n[i] = ok ? haut.normal(hit) : vec3(0, 0, 1);
    }
}
void Gesichtsfeld::auf(vec2 xy, vec3& punkt, vec3& normale) const {
    vec2 g = glm::clamp((xy / r * 0.5f + 0.5f) * float(N - 1), vec2(0), vec2(float(N) - 1.001f));
    int x = int(g.x), y = int(g.y); vec2 t = g - vec2(x, y);
    auto at = [&](const std::vector<vec3>& v) { size_t i = size_t(y) * N + size_t(x); return glm::mix(glm::mix(v[i], v[i + 1], t.x), glm::mix(v[i + N], v[i + N + 1], t.x), t.y); };
    punkt = at(p); normale = glm::normalize(at(n));
}
