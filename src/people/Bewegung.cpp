#include "people/Modell.h"
// Alles prozedural: Gang aus der gelaufenen Strecke, Arme und Beine mit Zwei-Knochen-Rechnung.

static float bogen(float g) { return glm::radians(g); }
static mat3 rahmen(vec3 d, vec3 q) {
    d = glm::normalize(d); q -= d * glm::dot(d, q); float l = glm::length(q);
    if (l < 1e-4f) { q = std::abs(d.x) < 0.9f ? vec3(1, 0, 0) : vec3(0, 1, 0); q -= d * glm::dot(d, q); l = glm::length(q); }
    q /= l; return mat3(d, q, glm::cross(d, q));
}
static mat3 um(vec3 achse, float grad) { return mat3(glm::rotate(mat4(1), bogen(grad), glm::normalize(achse))); }
static mat3 slerp3(const mat3& a, const mat3& b, float t) { return t <= 0 ? a : t >= 1 ? b : glm::mat3_cast(glm::slerp(glm::quat_cast(a), glm::quat_cast(b), t)); }
static float welle(float x, uint32_t s) { return noise1(x + 100.f, s) * 2.f - 1.f; }      // -1..1

struct ArmZiel { vec3 p{ 0 }, pol{ 0, -0.3f, -1 }, f{ 0, -1, 0 }, n{ 0 }; float faust = 18; };
static ArmZiel mix(const ArmZiel& a, const ArmZiel& b, float t) { ArmZiel r; r.p = glm::mix(a.p, b.p, t); r.pol = glm::mix(a.pol, b.pol, t); r.f = glm::mix(a.f, b.f, t); r.n = glm::mix(a.n, b.n, t); r.faust = lerp(a.faust, b.faust, t); return r; }

struct Steller {
    const Entwurf& e; const Skelett& s; const Masse& m; const Gang& g; const FigurZustand& z; const Ausdruck& a; Haltung& h;
    float t, G;      // Zeit (pro Person verschoben), Groesse relativ zu 1.70 m
    ArmZiel arm[2];  // 0 = links (+x), 1 = rechts

    void fk(int b, const mat3& lokal) { int v = s.vater[b]; h.P[b] = h.P[v] + h.W[v] * (s.p[b] - s.p[v]); h.W[b] = h.W[v] * lokal; }
    vec3 an(int b, vec3 bind) const { return h.P[b] + h.W[b] * (bind - s.p[b]); }

    // o, u: Knochen; ende: Bindepunkt am Ende; dreht so, dass das Gelenk nach "pol" zeigt
    vec3 glied(int o, int u, vec3 ende, vec3 ziel, vec3 pol, float vorn) {
        vec3 b1 = s.p[u] - s.p[o], b2 = ende - s.p[u]; float l1 = glm::length(b1), l2 = glm::length(b2);
        vec3 v = ziel - h.P[o]; float d = glm::length(v); vec3 r = d > 1e-5f ? v / d : vec3(0, -1, 0); d = std::clamp(d, std::abs(l1 - l2) + 0.02f, (l1 + l2) * 0.9995f);
        pol -= r * glm::dot(pol, r); float pl = glm::length(pol); pol = pl > 1e-4f ? pol / pl : glm::normalize(glm::cross(r, vec3(1, 0, 0.1f)));
        float x = (l1 * l1 - l2 * l2 + d * d) / (2 * d), y = std::sqrt(std::max(0.f, l1 * l1 - x * x));
        vec3 gel = h.P[o] + r * x + pol * y, end = h.P[o] + r * d;
        vec3 h1 = glm::cross(pol, r), h0 = glm::cross(vec3(0, 0, vorn), glm::normalize(ende - s.p[o]));
        h.W[o] = rahmen(gel - h.P[o], h1) * glm::transpose(rahmen(b1, h0)); h.P[u] = gel; h.W[u] = rahmen(end - gel, h1) * glm::transpose(rahmen(b2, h0));
        return end;
    }
    void setzeArm(int i) {
        int o = i ? OarmR : OarmL; float x = i ? -1.f : 1.f; const ArmZiel& q = arm[i]; int v = s.vater[o]; h.P[o] = h.P[v] + h.W[v] * (s.p[o] - s.p[v]);
        h.P[o + 2] = glied(o, o + 1, s.p[o + 2], q.p, q.pol, -1.f);
        vec3 f0 = glm::normalize(s.p[o + 2] - s.p[o + 1]), n0(-x, 0, 0);
        // Handgelenk: hoechstens etwa 70 Grad gegen den Unterarm knicken
        vec3 ua = glm::normalize(h.P[o + 2] - h.P[o + 1]), f = glm::normalize(q.f + vec3(1e-5f)); float c = glm::dot(ua, f); if (c < 0.30f) { vec3 s1 = f - ua * c; float l = glm::length(s1); f = l > 1e-3f ? glm::normalize(ua * 0.30f + s1 / l * 0.954f) : ua; }
        h.W[o + 2] = rahmen(f, q.n) * glm::transpose(rahmen(f0, n0));
        h.P[o + 3] = h.P[o + 2] + h.W[o + 2] * (s.p[o + 3] - s.p[o + 2]); h.W[o + 3] = h.W[o + 2] * um(glm::cross(f0, n0), q.faust);
    }
    // Arm aus Winkeln: vor = Schwung nach vorn, ab = Abstand vom Koerper, beuge = Ellbogen
    ArmZiel winkel(int i, float vor, float ab, float beuge, float faust = 20) const {
        int o = i ? OarmR : OarmL; float x = i ? -1.f : 1.f, l1 = glm::length(s.p[o + 1] - s.p[o]), l2 = glm::length(s.p[o + 2] - s.p[o + 1]);
        auto ri = [&](float v, float q) { return h.W[Brust] * glm::normalize(vec3(x * std::sin(bogen(q)), -std::cos(bogen(q)) * std::cos(bogen(v)), std::cos(bogen(q)) * std::sin(bogen(v)))); };
        vec3 u = ri(vor, ab), f = ri(vor + beuge, ab * 0.45f), S = h.P[Brust] + h.W[Brust] * (s.p[o] - s.p[Brust]);
        ArmZiel r; r.p = S + u * l1 + f * l2; r.pol = u - f + vec3(0, 0, -0.08f); r.f = f; r.n = h.W[Brust] * vec3(-x, 0, 0.12f); r.faust = faust; return r;
    }
    ArmZiel ziel(vec3 p, vec3 pol, vec3 f, vec3 n, float faust) const { ArmZiel r; r.p = p; r.pol = pol; r.f = f; r.n = n; r.faust = faust; return r; }

    // Rumpf: Grundhaltung der Person + Zusatz
    void rumpf(vec3 huefte, vec3 hr, vec3 bauch, vec3 brust, vec3 kopf, float kopfMax) {
        h.P[Huefte] = huefte; h.W[Huefte] = dreh(hr.x, hr.y, hr.z);
        fk(Bauch, dreh(g.ruecken + bauch.x, bauch.y, bauch.z)); fk(Brust, dreh(g.brust + brust.x, brust.y, brust.z));
        float y = std::remainder(z.yaw, 360.f), zu = std::abs(y) > 125 ? 0.f : std::clamp(-y * 0.62f, -kopfMax, kopfMax);       // Theatertrick: Gesicht etwas zum Publikum
        h.kopfZu = zu;
        fk(Hals, dreh(g.halsVor + kopf.x * 0.4f, (kopf.y + zu) * 0.42f, kopf.z * 0.4f)); fk(Kopf, dreh(g.kopfHoch + kopf.x * 0.6f, (kopf.y + zu) * 0.58f, kopf.z * 0.6f));
    }
    void bein(int i, vec3 kn, float nick, float aus, vec3 pol) {
        int o = i ? BeinR : BeinL; float x = i ? -1.f : 1.f; h.P[o] = h.P[Huefte] + h.W[Huefte] * (s.p[o] - s.p[Huefte]);
        h.P[o + 2] = glied(o, o + 1, s.p[o + 2], kn, pol, 1.f); h.W[o + 2] = dreh(0, x * aus, 0) * dreh(nick, 0, 0);
    }
    // Knoechel, wenn der Fuss um Ballen (nick > 0) oder Ferse (nick < 0) abrollt
    vec3 abrollen(float x, float zc, float nick) const {
        float w = bogen(nick), kn = m.knoechel, p = nick > 0 ? 0.095f * G : -0.050f * G;
        return { x, kn * std::cos(w) + p * std::sin(w), zc + p + kn * std::sin(w) - p * std::cos(w) };
    }
    float beinLang() const { return glm::length(s.p[WadeL] - s.p[BeinL]) + glm::length(s.p[FussL] - s.p[WadeL]); }

    // -------- Stehen --------
    void stehen(vec3 bauch, vec3 brust, vec3 kopf, float hoehe = 1.f, float kopfMax = 34) {
        float atem = std::sin(t * 1.55f), gew = welle(t * 0.16f, e.saat);      // Gewicht wandert langsam
        float hx = gew * 0.020f * G, hy = m.huefte * hoehe - 0.006f - std::abs(gew) * 0.006f;
        rumpf({ hx, hy, 0 }, vec3(0, gew * 2.f, gew * 1.6f), bauch + vec3(atem * 0.35f, 0, -gew * 1.8f), brust + vec3(-atem * 0.9f, 0, -gew * 0.8f), kopf + vec3(atem * 0.4f + a[Ausdruck::Nick], welle(t * 0.23f, e.saat + 3) * 6.f * e.f.lebhaft, a[Ausdruck::Neig] + welle(t * 0.19f, e.saat + 5) * 2.5f), kopfMax);
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; bein(i, { x * (m.beinB + g.spur * 0.32f), m.knoechel, (i ? 0.018f : -0.022f) * G }, 0, g.auswaerts, { x * 0.25f, 0, 1 }); }
        hocke = 0;
    }
    float hocke = 0;

    // -------- Gang --------
    void gehen(bool rennen) {
        float L = rennen ? g.rennL * (e.wer == Wer::Brzoska || e.wer == Wer::Juri ? 1.f : G) : g.L, duty = rennen ? 0.36f : g.duty, hub = rennen ? 0.20f * G : g.hub, ph = z.schritt / L; ph -= std::floor(ph);
        float w = ph * 2 * PI, c = std::cos(w), si = std::sin(w); vec3 kn[2]; float nick[2]; float hy = m.huefte * (rennen ? 0.95f : 0.985f), lmax = beinLang() * 0.985f;
        for (int i = 0; i < 2; i++) {
            float u = ph + (i ? 0.5f : 0.f); u -= std::floor(u); float x = (i ? -1.f : 1.f) * std::max(0.012f, m.beinB * 0.35f + g.spur * 0.5f), weg = L * duty, zc, y = 0, n;
            float ab = 34.f + (e.wer == Wer::Kiki ? 14.f : 0.f), auf = 17.f; if (e.wer == Wer::Brzoska) { ab = 14; auf = 3; } if (rennen) { ab = 50; auf = 6; }
            if (u < duty) { float q = u / duty; zc = weg * (0.5f - q); n = q < 0.18f ? -auf * (1 - smooth01(0, 0.18f, q)) : ab * smooth01(0.55f, 1.f, q) * smooth01(0.4f, 1.f, q); }
            else {      // Schwung: gleiche Geschwindigkeit am Anfang und Ende, sonst ruckt der Fuss
                float q = (u - duty) / (1 - duty), k = -(1 - duty) / duty, q2 = q * q, q3 = q2 * q; float her = (2 * q3 - 3 * q2 + 1) * -0.5f + (q3 - 2 * q2 + q) * k + (-2 * q3 + 3 * q2) * 0.5f + (q3 - q2) * k;
                zc = weg * her; y = hub * std::pow(std::sin(PI * q), 1.3f); n = lerp(ab, -auf, smooth01(0.05f, 0.92f, q)) + (rennen ? 25.f * std::sin(PI * std::min(1.f, q * 1.6f)) : 0.f);
            }
            kn[i] = abrollen(x, zc, n); kn[i].y += y; nick[i] = n;
            float dz = kn[i].z - (rennen ? 0.02f : 0.f), rr = lmax * lmax - dz * dz, grenze = kn[i].y + std::sqrt(std::max(0.05f, rr)) + 0.02f; float kk = 0.03f, hh = clamp01(0.5f + 0.5f * (hy - grenze) / kk); if (y < hub * 0.6f) hy = lerp(hy, grenze, hh) - kk * hh * (1 - hh);
        }
        float flug = duty < 0.5f ? std::pow(std::max(0.f, std::cos(2 * (w - PI * 2 * (duty * 0.5f + 0.25f)))), 1.5f) : 0.f;       // Mitte der Flugphase
        hy += duty < 0.5f ? flug * (rennen ? 0.05f * G : g.wippen) : -g.wippen * (0.5f + 0.5f * std::cos(2 * w - 0.4f));
        float st = rennen ? 1.35f : 1.f, lean = rennen ? 13.f : g.neigung;
        rumpf({ si * 0.017f * G * (1 + g.hueftRoll * 0.15f), hy, -0.01f }, vec3(lean * 0.5f, -c * g.dreh * 0.7f * st, si * g.hueftRoll), vec3(lean * 0.5f + 1.2f * std::cos(2 * w), c * g.dreh * 0.6f, -si * g.hueftRoll * 0.8f), vec3(lean * 0.4f, c * g.dreh * 1.1f * st, -si * g.hueftRoll * 0.5f),
            vec3(-lean * 0.9f + g.kopfNick * std::cos(2 * w + 0.6f) + a[Ausdruck::Nick] * 0.6f, -c * g.dreh * 0.8f, si * g.hueftRoll * 0.4f + a[Ausdruck::Neig] * 0.5f), rennen ? 10.f : 20.f);
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; bein(i, kn[i], nick[i], g.auswaerts, { x * (0.12f + g.auswaerts * 0.008f), 0.05f, 1 }); }
        schwung = c; gang = 1; hocke = 0; phase = ph;
    }
    float schwung = 0, gang = 0, phase = 0;

    // Wie jede Person ihre Arme haelt, wenn sie nichts tut
    void ruhe(bool rennen = false) {
        float A = gang > 0 ? g.armSchwung * (rennen ? 1.9f : 1.f) : 0.f, B = rennen ? 78.f : g.armBeuge, S = m.schulterH, H = m.huefte;
        for (int i = 0; i < 2; i++) { float v = (i ? 1.f : -1.f) * schwung * A + (gang > 0 ? 2.f : 1.f); arm[i] = winkel(i, v, 9.f + (e.wer == Wer::Tomek ? 7.f : 0.f), B + std::max(0.f, v) * 0.5f + (gang > 0 ? 0.f : 6.f * (1 + 0.15f * std::sin(t * 1.5f + float(i)))), rennen ? 62.f : 24.f); }
        if (rennen) { if (e.wer == Wer::Brzoska) arm[0] = winkel(0, 20 - schwung * 14, 24, 40, 80); return; }
        auto B_ = [&](float x, float y, float zz) { return an(Brust, { x, y, zz }); }; auto H_ = [&](float x, float y, float zz) { return an(Huefte, { x, y, zz }); };
        switch (e.wer) {
        case Wer::Ich:
            if (gang == 0) { arm[1] = ziel(B_(-0.088f, S - 0.155f, 0.175f), { -0.8f, -0.8f, -0.3f }, { 0.75f, 0.60f, -0.10f }, { 0.3f, -0.2f, -1.f }, 70); arm[0] = ziel(H_(0.178f, H + 0.035f, 0.110f), { 0.9f, -0.1f, -0.8f }, { -0.30f, -0.95f, 0.25f }, { -1, 0.2f, -0.2f }, 25); }
            else arm[1] = ziel(B_(-0.088f, S - 0.155f, 0.175f), { -0.8f, -0.8f, -0.3f }, { 0.75f, 0.60f, -0.10f }, { 0.3f, -0.2f, -1.f }, 70);
            break;
        case Wer::Brzoska:
            arm[0] = winkel(0, 4 - schwung * A * 0.4f, 21, 8, 88);        // traegt das Netz
            if (gang == 0) arm[1] = ziel(H_(-0.272f, H + 0.095f, 0.055f), { -1, 0.1f, -0.75f }, { 0.55f, -0.55f, 0.55f }, { 0.7f, 0.2f, -0.3f }, 72);
            else arm[1] = winkel(1, 3 + schwung * A, 29, B + 6, 30);      // ums Kleid herum
            break;
        case Wer::Nilay:
            if (gang == 0) { arm[1] = ziel(B_(-0.105f, S - 0.215f, 0.160f), { -0.9f, -0.7f, -0.4f }, { 0.35f, 0.85f, -0.05f }, { 0.4f, 0, -1 }, 78); arm[0] = ziel(H_(0.182f, H + 0.075f, 0.030f), { 1, 0.15f, -0.7f }, { -0.45f, -0.70f, 0.50f }, { -0.8f, 0.1f, -0.3f }, 45); }
            break;
        case Wer::Tomek: for (int i = 0; i < 2; i++) { arm[i] = winkel(i, (i ? 1.f : -1.f) * schwung * A + 5, 15, B + 6, 34); arm[i].n = h.W[Brust] * vec3(i ? 0.8f : -0.8f, 0, -0.6f); } break;      // Handruecken nach vorn, wie ein Baer
        case Wer::Wuttke:
            arm[0] = ziel(B_(0.055f, S - 0.330f, 0.245f), { 0.8f, -0.9f, -0.35f }, { -0.90f, 0.30f, 0.20f }, { 0.05f, 0.36f, -0.93f }, 30);
            if (gang == 0) arm[1] = winkel(1, 2, 11, 9, 40);
            break;
        case Wer::Kiki: for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; arm[i] = ziel(B_(x * 0.118f, S - 0.385f, 0.150f), { x, -0.5f, -0.5f }, { -x * 0.95f, -0.25f, 0.05f }, { -x * 0.1f, 0.2f, -1 }, 15); } break;      // Haende in der Bauchtasche
        case Wer::Adomeit:
            arm[0] = ziel(H_(0.045f, H + 0.105f, -0.185f), { 1, -0.2f, -0.35f }, { -0.85f, -0.35f, -0.15f }, { 0.1f, 0.1f, -1 }, 35);
            if (gang == 0) arm[1] = ziel(H_(-0.040f, H + 0.085f, -0.205f), { -1, -0.2f, -0.35f }, { 0.85f, -0.40f, -0.10f }, { 0.1f, 0.1f, -1 }, 60);
            break;
        case Wer::Sandmann:
            arm[0] = ziel(B_(0.215f, S - 0.44f, 0.085f), { 0.7f, -0.3f, -0.9f }, { -0.10f, -0.62f, 0.75f }, { -1, 0.0f, 0.0f }, 48);
            if (gang == 0) arm[1] = ziel(H_(-0.158f, H - 0.010f, 0.095f), { -0.9f, 0.1f, -0.8f }, { 0.30f, -0.93f, 0.20f }, { 1, 0.1f, -0.2f }, 20);
            break;
        case Wer::Juri: for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; arm[i] = ziel(B_(x * 0.090f, S - 0.130f, 0.125f), { x * 0.9f, -0.8f, 0.1f }, { -x * 0.55f, 0.75f, 0.05f }, { 0, -0.1f, -1 }, 85); } break;     // Haende an den Traegern
        default: break;
        }
    }
    vec3 schulter(int i) const { int o = i ? OarmR : OarmL; return an(Brust, s.p[o]); }

    void reden() {
        ruhe(); float r = a[Ausdruck::Rede], q = t * g.tempo * 1.25f, l = m.armO + m.armU;
        float w[2] = { 0.75f, 1.f };      // welche Hand wie viel mitredet
        switch (e.wer) { case Wer::Brzoska: w[0] = 0.08f; break; case Wer::Wuttke: w[0] = 0.0f; w[1] = 0.7f; break; case Wer::Sandmann: w[0] = 0.f; w[1] = 0.85f; break; case Wer::Kiki: w[0] = 0.25f; break; case Wer::Adomeit: w[0] = 0.f; w[1] = 0.8f; break; case Wer::Tomek: w[0] = 0.12f; w[1] = 0.45f; break; default: break; }
        for (int i = 0; i < 2; i++) {
            float x = i ? -1.f : 1.f; uint32_t sa = e.saat + 31u * uint32_t(i); vec3 S = schulter(i);
            float schlag = std::pow(std::abs(std::sin(q * 1.9f + float(i) * 1.1f)), 3.f);        // Betonung
            vec3 p = S + h.W[Brust] * (vec3(x * (0.10f + 0.16f * welle(q * 0.7f, sa)), -0.48f + 0.20f * welle(q * 0.8f, sa + 1) - 0.09f * schlag, 0.58f + 0.10f * welle(q * 0.6f, sa + 2)) * l);
            ArmZiel z2 = ziel(p, { x * 0.8f, -0.8f, -0.4f }, h.W[Brust] * vec3(-x * 0.25f, 0.30f + 0.4f * welle(q * 0.6f, sa + 3), 0.9f), h.W[Brust] * vec3(-x * 0.6f, 0.75f + 0.4f * welle(q * 0.5f, sa + 4), -0.1f), 14 + 24 * noise1(q * 0.7f, sa + 5));
            if (e.wer == Wer::Adomeit) { z2.f = { 0.1f, 0.75f, 0.6f }; z2.n = { 0.8f, 0, 0.5f }; z2.faust = 40; } if (e.wer == Wer::Wuttke) { z2.n = { 0.4f, 0.9f, 0 }; z2.faust = 12; }
            if (e.wer == Wer::Sandmann) { z2.n = { 0.6f, 0.7f, -0.2f }; z2.faust = 8; }
            if (a[Ausdruck::Zorn] > 0.5f) { z2.faust = lerp(z2.faust, 88, a[Ausdruck::Zorn]); z2.p.y -= 0.05f * schlag; }
            arm[i] = mix(arm[i], z2, w[i] * smooth01(0.02f, 0.9f, r));
        }
    }

    // -------- Sitzen auf dem Boden --------
    void sitzen(float bk, float br, vec3 kopf) {
        float L = beinLang(), hy = m.rock ? 0.075f + 0.32f * m.rockR : 0.125f * G, weit = 0.70f; if (e.wer == Wer::Juri) weit = 0.96f; if (e.wer == Wer::Brzoska) weit = 0.90f; if (e.wer == Wer::Tomek) weit = 0.78f;
        float at = std::sin(t * 1.4f); vec3 hu(0, hy, -0.13f * G);
        rumpf(hu, vec3(-5, 0, 0), vec3(bk + at * 0.4f, 0, 0), vec3(br - at * 0.8f, 0, 0), kopf + vec3(a[Ausdruck::Nick], welle(t * 0.2f, e.saat) * 6.f, a[Ausdruck::Neig]), 32);
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; float zz = hu.z + std::sqrt(std::max(0.01f, weit * weit * L * L - (hy - m.knoechel) * (hy - m.knoechel))) - (i ? 0.05f * G : 0.f); bein(i, { x * (m.beinB + 0.045f), m.knoechel + (weit > 0.85f ? 0.02f : 0.f), zz }, weit > 0.85f ? -48.f : -4.f, 12, { x * 0.30f, 1, 0.15f }); }
        hocke = 1;
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; vec3 K = h.P[i ? WadeR : WadeL]; vec3 o(x * 0.02f, 0.055f * G + (m.rock ? 0.03f : 0.f), i ? 0.02f : -0.04f); if (weit > 0.85f) o += vec3(0, 0.02f, -0.06f); arm[i] = ziel(K + o + vec3(0, 0.02f, -0.03f), { x * 0.9f, -0.5f, -0.6f }, { -x * 0.25f, -0.35f, 0.9f }, { -x * 0.2f, -1, -0.2f }, 30); }
    }
    void betteln() {
        float zit = std::sin(t * 9.f) * 0.0025f * smooth01(-0.2f, 0.4f, welle(t * 0.5f, 5));      // friert ein bisschen
        sitzen(7, 9, vec3(-9 + 5 * welle(t * 0.25f, 9), 0, 7));
        float bieten = 0.02f * std::sin(t * 1.1f); vec3 c = h.P[Brust] + vec3(0, -0.095f * G + zit, 0.335f * G + bieten);
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; arm[i] = ziel(c + vec3(x * 0.122f, -0.025f, -0.075f), { x, -0.9f, -0.1f }, { -x * 0.40f, -0.05f, 0.9f }, { -x * 0.75f, 0.75f, 0 }, 32); }
        h.requisit = 1; kappe = c + vec3(0, 0.005f, 0.035f);
    }
    vec3 kappe{ 0 };

    void zeichnen() {
        float ruck = smooth01(0.30f, 0.5f, noise1(t * 0.45f, e.saat + 50)), hochS = smooth01(0.72f, 0.8f, noise1(t * 0.33f, e.saat + 51));     // mal schraffieren, mal aufschauen
        stehen(vec3(4, 0, 0), vec3(7, 0, 0), vec3(lerp(17, -4, hochS), lerp(-6, 14, hochS), 4));
        float k = std::min(1.1f, G); vec3 N = glm::normalize(vec3(-0.10f, 0.62f, -0.78f)), f(-1, 0.05f, 0); f = glm::normalize(f - N * glm::dot(f, N)); vec3 da = glm::cross(N, f);
        vec3 hl = an(Brust, vec3(0.155f * k, s.p[Brust].y - 0.02f, 0.34f * k)); arm[0] = ziel(hl, { 0.9f, -0.8f, -0.3f }, f, N, 16);
        vec3 mitte = hl + (f * 0.085f - da * 0.10f) * m.hand + N * 0.038f * m.hand;
        float sch = t * 6.5f; vec2 o(0.055f * std::sin(t * 0.7f) + ruck * 0.045f * std::sin(sch), 0.055f * std::sin(t * 0.53f + 1.f) + ruck * 0.022f * std::sin(sch + 0.8f)); o *= 1.f - 0.6f * hochS;
        vec3 pt = mitte + f * o.x + da * (0.05f + o.y) + N * (0.012f + 0.05f * hochS); vec3 fr = glm::normalize(-N * 0.80f + vec3(0.45f, 0, 0.30f));
        arm[1] = ziel(pt - fr * 0.185f * m.hand, { -1, -0.45f, -0.35f }, fr, glm::normalize(vec3(0.75f, -0.25f, -0.5f)), 26); h.requisit = 2;
    }
    void verstecken() {
        float at = std::sin(t * 3.4f), sp = welle(t * 0.35f, e.saat + 8); float hy = m.huefte * 0.66f;
        rumpf({ 0, hy, -0.05f * G }, vec3(4, 0, 0), vec3(13, sp * 6, 0), vec3(9 + at * 0.7f, sp * 6, 0), vec3(4, sp * 34, sp * -4), 18);
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; bein(i, { x * (m.beinB + 0.050f), m.knoechel, (i ? 0.075f : -0.02f) * G }, 0, 18, { x * 0.55f, 0.1f, 1 }); }
        hocke = 0.35f;
        for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; arm[i] = ziel(vec3(x * (m.schulterB + 0.105f * G), h.P[Brust].y - 0.115f * G, -0.125f * G), { x * 0.9f, -0.8f, 0.3f }, { x * 0.35f, 0.75f, -0.5f }, { 0, 0.15f, -1 }, -4); }
    }
    void betrachten() {
        float n = 3.f * welle(t * 0.4f, e.saat + 3);
        stehen(vec3(8, 0, 0), vec3(8, 0, 0), vec3(4 + n, 0, 7), 0.99f); ruhe();
        vec3 kinn = an(Kopf, m.kopf + vec3(-0.022f, -0.178f, 0.075f) * m.k); arm[1] = ziel(kinn + vec3(-0.028f, -0.100f, 0.028f) * m.hand, { -0.55f, -1, 0.15f }, { 0.22f, 0.95f, -0.12f }, { 0.35f, 0.15f, -1 }, 62);
        if (e.wer != Wer::Wuttke && e.wer != Wer::Brzoska && e.wer != Wer::Sandmann) arm[0] = ziel(an(Brust, vec3(-m.schulterB * 0.30f, m.schulterH - 0.30f * G, 0.185f * G)), { 1, -0.7f, 0.1f }, { -0.95f, -0.05f, 0.1f }, { 0, 0.4f, -1 }, 35);
    }
    void winken() {
        stehen(vec3(0), vec3(-2, 0, 3), vec3(-3, 0, 5)); ruhe(); float l = m.armO + m.armU, w = std::sin(t * 8.5f);
        arm[1] = ziel(schulter(1) + vec3(-0.42f + 0.10f * w, 0.60f, 0.12f) * l, { -0.9f, -0.6f, -0.1f }, { -0.10f + 0.42f * w, 1, 0.05f }, { 0, 0.05f, 1 }, -2);
    }
    void arbeiten() {
        float k = G, S = m.schulterH; auto B_ = [&](float x, float y, float zz) { return an(Brust, { x, y, zz }); };
        switch (e.wer) {
        case Wer::Brzoska: {      // ruehrt im Topf
            stehen(vec3(5, 0, 0), vec3(4, 0, 0), vec3(10, 0, 4)); ruhe(); float w = t * 2.6f; arm[1] = ziel(B_(-0.05f + 0.05f * std::cos(w), S - 0.30f, 0.33f + 0.05f * std::sin(w)), { -1, -0.2f, -0.3f }, { 0.2f, -0.55f, 0.7f }, { 0.8f, -0.3f, -0.3f }, 80); break; }
        case Wer::Nilay: {        // faltet Waesche
            float w = 0.5f + 0.5f * std::sin(t * 3.1f); stehen(vec3(5, 0, 0), vec3(5, 0, 0), vec3(13, 0, -4)); for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; arm[i] = ziel(B_(x * lerp(0.045f, 0.215f, w), S - 0.30f + 0.07f * w, 0.31f), { x, -0.7f, -0.4f }, { -x * 0.35f, -0.1f, 0.9f }, { -x * 0.9f, 0.3f, 0 }, 55); } break; }
        case Wer::Tomek: {        // haemmert
            float w = std::pow(0.5f + 0.5f * std::sin(t * 4.2f), 2.f); stehen(vec3(9, 0, 0), vec3(8, -w * 9, 0), vec3(8, w * 6, 0), 0.97f); arm[1] = ziel(B_(-0.20f, lerp(S - 0.42f, S + 0.10f, w), lerp(0.46f, 0.24f, w)), { -1, -0.5f, -0.5f }, { 0.1f, lerp(-0.35f, 0.75f, w), 0.8f }, { 1, 0, 0 }, 86); arm[0] = ziel(B_(0.10f, S - 0.52f, 0.42f), { 1, -0.4f, -0.4f }, { -0.45f, -0.55f, 0.65f }, { -0.8f, -0.3f, -0.3f }, 40); break; }
        case Wer::Wuttke: {       // schreibt eine Quittung
            stehen(vec3(0), vec3(2, 0, 0), vec3(14, 4, 0)); ruhe(); arm[0].p = B_(0.045f, S - 0.27f, 0.285f); float w = t * 7; arm[1] = ziel(B_(-0.10f + 0.045f * std::sin(t * 0.9f) + 0.007f * std::sin(w), S - 0.215f + 0.007f * std::cos(w * 1.3f), 0.235f), { -1, -0.7f, -0.1f }, { 0.60f, -0.45f, 0.62f }, { 0.5f, -0.6f, -0.5f }, 52); break; }
        case Wer::Kiki: {         // sprueht an eine Wand vor sich
            float w = t * 1.7f; stehen(vec3(-2, 0, 0), vec3(0, 5 * std::sin(w), 0), vec3(-4, 0, -4)); ruhe(); arm[1] = ziel(schulter(1) + vec3(0.02f + 0.17f * std::sin(w), 0.08f + 0.15f * std::sin(w * 1.7f + 1), 0.43f), { -0.8f, -0.9f, 0 }, { 0.05f, 0.25f, 0.95f }, { 1, 0, 0 }, 74); break; }
        case Wer::Adomeit: {      // schaut auf seine Taschenuhr
            stehen(vec3(0), vec3(3, 0, 0), vec3(15, -6, 0)); ruhe(); arm[1] = ziel(B_(-0.035f, S - 0.27f + 0.004f * std::sin(t * 2), 0.245f), { -0.9f, -0.8f, -0.2f }, { 0.65f, 0.15f, 0.72f }, { 0.1f, 0.85f, -0.45f }, 34); break; }
        case Wer::Sandmann: {     // tippt auf ihr Telefon
            stehen(vec3(0), vec3(2, 0, 0), vec3(12, -5, 3)); ruhe(); arm[1] = ziel(B_(-0.055f, S - 0.20f, 0.265f), { -0.8f, -0.9f, -0.1f }, { 0.45f, 0.62f, 0.6f }, { 0.35f, 0.55f, -0.7f }, 38 + 8 * std::sin(t * 6)); break; }
        case Wer::Juri: {         // zaehlt Kronkorken in der Hand
            stehen(vec3(4, 0, 0), vec3(5, 0, 0), vec3(15, 0, 5)); arm[0] = ziel(B_(0.045f, S - 0.20f, 0.205f), { 1, -0.8f, 0 }, { -0.70f, 0.05f, 0.65f }, { 0, 1, -0.1f }, 24); float w = std::abs(std::sin(t * 2.6f)); arm[1] = ziel(B_(-0.055f, S - 0.13f + 0.045f * w, 0.215f), { -1, -0.7f, 0 }, { 0.60f, -0.55f, 0.40f }, { 0.5f, -0.6f, -0.4f }, 50); break; }
        default: {                // Ich: raeumt und wischt
            float w = std::sin(t * 2.8f); stehen(vec3(12, 0, 0), vec3(10, w * 7, 0), vec3(8, 0, 0), 0.95f); arm[1] = ziel(B_(-0.12f + 0.12f * w, S - 0.42f, 0.36f), { -1, -0.4f, -0.4f }, { 0.15f, -0.45f, 0.85f }, { 0.2f, -0.9f, 0.2f }, 12); arm[0] = ziel(B_(0.17f, S - 0.40f, 0.31f), { 1, -0.4f, -0.4f }, { -0.25f, -0.45f, 0.8f }, { -0.4f, -0.8f, 0 }, 20); break; }
        }
        (void)k;
    }
    void lampe() {
        float sw = welle(t * 0.35f, e.saat + 12) * 8.f + (gang > 0 ? schwung * 4.f : 0.f); mat3 Y = dreh(0, sw, 0); float l = m.armO + m.armU;
        arm[1] = ziel(schulter(1) + Y * (vec3(-0.06f, -0.52f, 0.56f) * l), { -0.35f, -0.9f, -0.5f }, Y * vec3(0, -0.96f, -0.24f), Y * vec3(1, 0, 0), 86);
    }

    void schirm() { mat3 Y = dreh(0, 0, 0); const float l = m.armO + m.armU; arm[1] = ziel(schulter(1) + Y * (vec3(.10f, -.26f, .52f) * l), { -0.5f, -0.9f, -0.3f }, vec3(0, .15f, 1), vec3(1, 0, 0), 86); }

    // Stoffbahnen: die Beine schieben sie, sonst haengen und schwingen sie
    void stoff() {
        const mat3& Hw = h.W[Huefte]; mat3 Hi = glm::transpose(Hw);
        for (int i = 0; i < 8; i++) {
            float w = (float(i) + 0.5f) * PI / 4.f; vec3 o(std::sin(w), 0, std::cos(w)), ax = glm::cross(vec3(0, -1, 0), o); int B = o.x > 0 ? BeinL : BeinR, A = o.x > 0 ? BeinR : BeinL;
            auto schub = [&](int b, int von, int bis) { vec3 d = Hi * glm::normalize(h.P[bis] - h.P[von]); (void)b; return glm::degrees(std::atan2(glm::dot(d, o), std::max(0.05f, -d.y))); };
            float a1 = schub(B, B, B + 1), a2 = schub(A, A, A + 1) * (1.f - std::abs(o.x)) * 0.8f, al = std::max({ a1, a2, 0.f }) * 0.80f + std::min(0.f, a1) * 0.22f;
            float u1 = schub(B, B, B + 2), ul = std::max(u1, 0.f) * 0.75f + std::min(0.f, u1) * 0.15f;
            float wind = 1.3f * std::sin(t * 1.3f + float(i) * 0.9f), lag = gang * 4.5f * std::sin(phase * 4 * PI - 1.2f + float(i) * 0.8f);
            mat3 W1 = Hw * um(ax, std::clamp(al + wind * 0.5f + lag * 0.4f, -9.f, 60.f)), W2 = Hw * um(ax, std::clamp(lerp(al, ul, 0.55f) + wind + lag - gang * o.z * 5.f, -12.f, 62.f));
            if (hocke > 0) {
                mat3 S1 = o.z > 0 ? h.W[B] * um(vec3(0, 0, 1), o.x * 14.f) : Hw * um(ax, 62.f - 20.f * std::abs(o.x)), S2 = o.z > 0 ? slerp3(h.W[B], h.W[B + 1], e.wer == Wer::Brzoska || e.wer == Wer::Juri ? 0.2f : 0.45f) * um(vec3(0, 0, 1), o.x * 20.f) : Hw * um(ax, 82.f);
                W1 = slerp3(W1, S1, hocke); W2 = slerp3(W2, S2, hocke);
            }
            if (!m.rock) W1 = W2 = Hw;
            h.P[Rock + i] = h.P[Huefte] + Hw * (s.p[Rock + i] - s.p[Huefte]); h.W[Rock + i] = W1; h.P[RockU + i] = h.P[Rock + i] + W1 * (s.p[RockU + i] - s.p[Rock + i]); h.W[RockU + i] = W2;
        }
    }
    void anhang() {
        for (const Anhang& q : e.anhang) {
            int v = s.vater[q.kn]; h.P[q.kn] = h.P[v] + h.W[v] * (s.p[q.kn] - s.p[v]); float k = float(q.kn) * 1.7f, sw = q.staerke * (gang * 7.f * std::sin(phase * 4 * PI + k) + 1.6f * std::sin(t * 1.6f + k)), quer = q.staerke * (gang * 4.f * std::sin(phase * 2 * PI + k) + 1.1f * std::sin(t * 1.1f + k * 2));
            const mat3& E = h.W[v];
            if (q.art == Anhang::Pendel) {
                vec3 vo = (v == HandL || v == HandR ? h.W[Huefte] : E) * vec3(0, 0, 1); float gi = glm::degrees(std::atan2(vo.x, vo.z)); float lang = v == HandL ? 0.34f : 0.f, tief = lang > 0 ? clamp01((lang - h.P[q.kn].y) / lang) : 0.f;
                h.W[q.kn] = dreh(0, gi, 0) * dreh(sw, 0, quer + 85.f * tief); if (v == Brust) h.W[q.kn] = slerp3(h.W[q.kn], E, hocke * 0.6f);
            } else if (q.art == Anhang::Schal) h.W[q.kn] = slerp3(E, dreh(0, glm::degrees(std::atan2(E[2].x, E[2].z)), 0), 0.45f) * dreh(-5.f - std::abs(sw) * 1.1f - hocke * 10.f, 0, quer);
            else { float x = s.p[q.kn].x; h.W[q.kn] = std::abs(x) > 0.03f ? E * dreh(sw * 0.5f, 0, (x > 0 ? 1.f : -1.f) * (4.f + std::abs(sw) * 1.2f)) : E * dreh(sw * 1.3f, 0, quer * 1.4f); }
        }
    }
};

void stelle(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, Haltung& h) {
    if (e.wer == Wer::Hund) { stelleHund(e, z, a, h); return; }
    Steller q{ e, e.s, e.m, e.g, z, a, h, z.zeit + float(e.wer) * 7.3f, e.m.groesse / 1.70f };
    bool fensterlehne = e.wer == Wer::Brzoska && z.hoch > 0.05f && (z.tun == Tun::Stehen || z.tun == Tun::Reden);
    switch (z.tun) {
    case Tun::Gehen: q.gehen(false); q.ruhe(); break;
    case Tun::Rennen: q.gehen(true); q.ruhe(true); break;
    case Tun::Sitzen: q.sitzen(6, 8, vec3(2, 0, 0)); break;
    case Tun::Betteln: q.betteln(); break;
    case Tun::Reden: { float r = a[Ausdruck::Rede]; q.stehen(vec3(1.5f * r, 0, 0), vec3(0, 3 * welle(q.t * 0.6f, e.saat + 21) * r, 0), vec3(2.6f * std::sin(q.t * 3.1f * e.g.tempo) * r, 5 * welle(q.t * 0.5f, e.saat + 22) * r, 3 * welle(q.t * 0.4f, e.saat + 23) * r)); q.reden(); break; }
    case Tun::Zeichnen: q.zeichnen(); break;
    case Tun::Verstecken: q.verstecken(); break;
    case Tun::Betrachten: q.betrachten(); break;
    case Tun::Winken: q.winken(); break;
    case Tun::Arbeiten: q.arbeiten(); break;
    default: q.stehen(vec3(0), vec3(0), vec3(0)); q.ruhe(); break;
    }
    if (fensterlehne) {      // lehnt mit verschraenkten Armen auf dem Fensterkissen
        q.stehen(vec3(12, 0, 0), vec3(8, 0, 0), vec3(-6, 0, 3)); float y = 0.82f; for (int i = 0; i < 2; i++) { float x = i ? -1.f : 1.f; q.arm[i] = q.ziel({ -x * 0.045f, y + (i ? 0.035f : 0.f), 0.335f + (i ? 0.02f : 0.f) }, { x, -0.9f, -0.2f }, { -x, -0.05f, 0.05f }, { 0, -1, -0.1f }, 22); }
        float r = a[Ausdruck::Rede]; if (z.tun == Tun::Reden) q.arm[1] = mix(q.arm[1], q.ziel(vec3(-0.17f, y + 0.20f + 0.05f * std::sin(q.t * 3), 0.40f), { -1, -0.8f, 0 }, { 0.1f, 0.8f, 0.5f }, { 0.7f, 0.2f, 0.5f }, 25), smooth01(0.2f, 0.9f, r));
    }
    if (z.lampe && z.tun != Tun::Winken && z.tun != Tun::Betteln && z.tun != Tun::Zeichnen) q.lampe(); else if (z.schirm && z.tun != Tun::Winken && z.tun != Tun::Betteln && z.tun != Tun::Zeichnen && z.tun != Tun::Arbeiten) q.schirm();
    for (int i = 0; i < 2; i++) q.setzeArm(i);
    q.stoff(); q.anhang();
    if (h.requisit == 1) { h.P[KN_MAX - 1] = q.kappe; h.W[KN_MAX - 1] = dreh(9, 0, 3); }
}

// Weicher Wechsel: Gelenke werden gemischt, nicht Punkte, damit keine Gliedmassen schrumpfen
void mische(const Skelett& s, Haltung& z, const Haltung& v, float t) {
    mat3 lok[KN_MAX]; vec3 w0 = glm::mix(v.P[0], z.P[0], t);
    for (int b = 0; b < s.n; b++) { int p = s.vater[b]; mat3 a = p < 0 ? v.W[b] : glm::transpose(v.W[p]) * v.W[b], c = p < 0 ? z.W[b] : glm::transpose(z.W[p]) * z.W[b]; lok[b] = slerp3(a, c, t); }
    for (int b = 0; b < s.n; b++) { int p = s.vater[b]; if (p < 0) { z.P[b] = w0; z.W[b] = lok[b]; } else { z.P[b] = z.P[p] + z.W[p] * (s.p[b] - s.p[p]); z.W[b] = z.W[p] * lok[b]; } }
}

// ================= HUND =================
void stelleHund(const Entwurf& e, const FigurZustand& z, const Ausdruck& a, Haltung& h) {
    const Skelett& s = e.s; float t = z.zeit + 3.f; const Gang g; Steller q{ e, s, e.m, g, z, a, h, t, 1.f };
    float lust = 0.5f + 0.5f * a[Ausdruck::Kurve], wedeln = std::sin(t * (6.f + 7.f * lust)) * (14.f + 22.f * lust);
    bool geht = z.tun == Tun::Gehen, rennt = z.tun == Tun::Rennen; bool sitzt = z.tun == Tun::Sitzen || z.tun == Tun::Betteln || z.tun == Tun::Winken || z.tun == Tun::Zeichnen; bool liegt = z.tun == Tun::Verstecken; bool riecht = z.tun == Tun::Arbeiten || z.tun == Tun::Betrachten;
    static const int be[4] = { HBeinVL, HBeinVR, HBeinHL, HBeinHR }; vec3 fu[4]; for (int i = 0; i < 4; i++) fu[i] = vec3(s.p[be[i] + 1].x, 0.0f, s.p[be[i] + 1].z);
    float y = 0, nick = 0, biege = 0, hals = 0, kopf = 0, ph = 0; vec3 wurz = s.p[HRumpf]; float at = std::sin(t * 3.2f), yw = std::remainder(z.yaw, 360.f), zu = std::abs(yw) > 125 ? 0.f : std::clamp(-yw * 0.5f, -30.f, 30.f);
    if (geht || rennt) {
        float L = rennt ? 0.95f : 0.46f, duty = rennt ? 0.34f : 0.56f, hub = rennt ? 0.075f : 0.042f; ph = z.schritt / L; ph -= std::floor(ph);
        for (int i = 0; i < 4; i++) { float off = rennt ? (i < 2 ? 0.f : 0.52f) + (i & 1 ? 0.06f : 0.f) : (i == 0 || i == 3 ? 0.f : 0.5f), u = ph + off; u -= std::floor(u); float weg = L * duty; if (u < duty) fu[i].z += weg * (0.5f - u / duty); else { float v = (u - duty) / (1 - duty); fu[i].z += weg * (smooth01(0, 1, v) - 0.5f); fu[i].y += hub * std::sin(PI * v); } }
        y = rennt ? 0.022f * std::sin(ph * 2 * PI) : 0.008f * std::cos(ph * 4 * PI); nick = rennt ? 9.f * std::cos(ph * 2 * PI) : 1.2f * std::cos(ph * 4 * PI); biege = rennt ? -12.f * std::cos(ph * 2 * PI) : 0; hals = rennt ? 8.f : 0; kopf = 2.f * std::cos(ph * 4 * PI); zu *= 0.4f;
    }
    if (sitzt) { wurz = { 0, 0.105f, -0.105f }; nick = -42; biege = 8; hals = 12; kopf = 22; fu[0].z = fu[1].z = 0.085f; fu[2] = { 0.075f, 0, -0.02f }; fu[3] = { -0.075f, 0, -0.02f }; if (z.tun == Tun::Winken || z.tun == Tun::Betteln) { fu[1] = vec3(-0.060f, 0.155f + 0.03f * std::sin(t * 6), 0.215f); } }
    if (liegt) { y = -0.115f; fu[0].z = fu[1].z = 0.20f; fu[2] = { 0.10f, 0, -0.08f }; fu[3] = { -0.10f, 0, -0.08f }; hals = 28; kopf = -24; wedeln *= 0.15f; }
    y += 0.012f; for (vec3& f : fu) f.y += liegt ? 0.048f : 0.012f;      // Pfoten stehen auf dem Kreideschatten, nicht darin
    if (riecht) { hals = 46 + 6 * std::sin(t * 1.3f); kopf = 2 + 4 * std::sin(t * 9); nick = 5; }
    float r = a[Ausdruck::Rede]; h.P[HRumpf] = wurz + vec3(0, y + at * 0.0012f, 0); h.W[HRumpf] = dreh(nick, 0, geht ? 2.f * std::sin(ph * 2 * PI) : 0.f);
    q.fk(HBrust, dreh(biege, 0, 0)); q.fk(HHals, dreh(hals - 10.f * r, zu * 0.4f + 6 * welle(t * 0.3f, 4), 0)); q.fk(HKopf, dreh(kopf - 8.f * r + a[Ausdruck::Nick] * 0.5f, zu * 0.6f + 10 * welle(t * 0.3f, 5), a[Ausdruck::Neig] * 1.8f + (z.tun == Tun::Betrachten ? 12.f : 0.f) + 5 * welle(t * 0.21f, 6)));
    q.fk(HKiefer, dreh(4.f + 22.f * z.sprechen + (rennt || lust > 0.8f ? 9.f + 3.f * std::sin(t * 9) : 0.f), 0, 0));
    float hu = rennt ? 16.f * std::sin(ph * 2 * PI) : geht ? 7.f * std::sin(ph * 4 * PI) : 1.5f * std::sin(t * 1.7f); q.fk(HOhrL, dreh(-hu * 0.4f - 14.f * a[Ausdruck::Traene], 0, -hu * 0.3f - 22.f * a[Ausdruck::Traene])); q.fk(HOhrR, dreh(hu * 0.6f, 0, -std::abs(hu) * 1.3f));
    float sw = lerp(-35.f, 8.f, clamp01(0.6f + 0.5f * a[Ausdruck::Kurve])); q.fk(HSchwanz1, dreh(sitzt ? -52.f : sw, 0, 0) * dreh(0, 0, wedeln * 0.7f)); q.fk(HSchwanz2, dreh(-10, 0, wedeln * 0.8f)); q.fk(HMarke, dreh(-(hals + nick + biege) + hu * 0.8f, 0, hu * 0.4f));
    for (int i = 0; i < 4; i++) { int o = be[i], v = s.vater[o]; h.P[o] = h.P[v] + h.W[v] * (s.p[o] - s.p[v]); q.glied(o, o + 1, vec3(s.p[o + 1].x, 0, s.p[o + 1].z), fu[i], { (i & 1 ? -0.2f : 0.2f), 0, i < 2 ? -1.f : (sitzt || liegt ? 1.f : -1.f) }, -1.f); if (!liegt && fu[i].y < 0.05f) { h.W[o + 1] = slerp3(h.W[o + 1], mat3(1), 0.55f * smooth01(0.05f, 0.02f, fu[i].y)); h.P[o + 1] = fu[i] - h.W[o + 1] * (vec3(s.p[o + 1].x, 0, s.p[o + 1].z) - s.p[o + 1]); } }
}
