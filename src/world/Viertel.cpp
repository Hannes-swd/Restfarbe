// Das Viertel zusammensetzen, beleuchten und zeichnen
#include "world/Szene.h"
#include <map>

vec3 Viertel::ort(Punkt p) {
    switch (p) {
    case Punkt::Schlafplatz: return { -55.f, 0, -1.4f };
    case Punkt::Kunstplatz: return { -50.5f, 0, -1.4f };
    case Punkt::DeckeBruecke: return { -44.f, 0, -1.4f };
    case Punkt::BrzoskaTuer: return { -27.f, 0, -1.4f };
    case Punkt::Waescherei: return { -5.f, 0, -1.4f };
    case Punkt::Automat: return { 12.f, 0, -1.4f };
    case Punkt::DeckeWerktor: return { 17.f, 0, -1.4f };
    case Punkt::Adomeit: return { 23.f, 0, -1.2f };
    case Punkt::TomekHof: return { 40.f, 0, -1.4f };
    case Punkt::Wagen: return { 47.f, 0, -1.4f };
    case Punkt::Kanal: return { 66.f, 0, -1.4f };
    case Punkt::Ausfahrt: return { 86.f, 0, -0.6f };
    default: return vec3(0);
    }
}
const std::vector<vec3>& Viertel::verstecke() {
    static const std::vector<vec3> v{ { -38.f, 0, -1.75f }, { -17.f, 0, -1.75f }, { 8.5f, 0, -1.75f }, { 31.f, 0, -1.75f }, { 44.f, 0, -1.75f }, { 61.f, 0, -1.75f }, { 73.f, 0, -1.75f } };
    return v;
}

// Bild so gross wie moeglich in ein Feld einpassen
static Rahmen passe(vec3 mitte, vec3 u, vec3 v, float maxB, float maxH, float sv) {
    sv = glm::clamp(sv, 0.2f, 5.f); float b = maxB, h = b / sv; if (h > maxH) { h = maxH; b = h * sv; }
    Rahmen r; vec3 U = u * (b * 0.5f), V = v * (h * 0.5f); r.ecke[0] = mitte - U + V; r.ecke[1] = mitte + U + V; r.ecke[2] = mitte + U - V; r.ecke[3] = mitte - U - V; r.normale = glm::normalize(glm::cross(u, v)); return r;
}
Rahmen Viertel::deckenPlatz(float x, int i, float sv) {
    // lehnt schraeg an einer Kiste, damit man es von der Strasse aus sieht
    float w = glm::radians(24.f); vec3 v(0, std::cos(w), -std::sin(w)), fuss(x + 0.92f * float(i - 1), 0.05f, -1.86f); sv = glm::clamp(sv, 0.2f, 5.f); float b = 0.80f, h = b / sv; if (h > 0.62f) h = 0.62f;
    return passe(fuss + v * (h * 0.5f) + vec3(0, 0, 0.02f), { 1, 0, 0 }, v, 0.80f, 0.62f, sv);
}
Rahmen Viertel::wagenHaken(float x, int i, float sv) { return passe({ x + 0.98f * float(i % 3 - 1), i < 3 ? 2.08f : 1.42f, -2.70f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.88f, 0.60f, sv); }
Rahmen Viertel::wandPlatz(int i, float sv) {
    struct P { vec3 m; float b, h; };
    static const P p[7] = { { { -22.09f, 2.62f, -3.13f }, 0.90f, 0.90f }, { { -0.75f, 2.05f, -3.13f }, 1.05f, 1.05f }, { { 43.0f, 1.85f, -3.02f }, 0.95f, 0.95f }, { { 25.75f, 1.80f, -2.94f }, 0.90f, 0.90f }, { { 78.55f, 2.10f, -3.12f }, 1.35f, 1.20f }, { { 82.7f, 1.35f, -2.93f }, 1.30f, 1.15f }, { { -46.15f, 2.12f, -3.12f }, 0.86f, 1.00f } };
    const P& q = p[glm::clamp(i, 0, 6)]; return passe(q.m, { 1, 0, 0 }, { 0, 1, 0 }, q.b, q.h, sv);
}
// Wandtiefe je 10 cm, aus den gebauten Haeusern gemessen: so passt es immer zu dem, was man sieht
constexpr int WX = 1500, WY = 42; static std::vector<float> wandZ;
static void messeWaende(const std::vector<SolidVertex>& s) {
    wandZ.assign(size_t(WX) * WY, -99.f);
    for (size_t i = 0; i + 2 < s.size(); i += 3) {
        const vec3 a = s[i].p, b = s[i + 1].p, c = s[i + 2].p; if (std::min({ a.z, b.z, c.z }) < -5.5f || std::min({ a.y, b.y, c.y }) > 4.2f) continue; const float d = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y); if (std::abs(d) < 1e-6f) continue;
        const int x0 = std::max(0, int((std::min({ a.x, b.x, c.x }) + 60) * 10)), x1 = std::min(WX - 1, int((std::max({ a.x, b.x, c.x }) + 60) * 10)), y0 = std::max(0, int(std::min({ a.y, b.y, c.y }) * 10)), y1 = std::min(WY - 1, int(std::max({ a.y, b.y, c.y }) * 10));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const float px = (float(x) + .5f) * .1f - 60, py = (float(y) + .5f) * .1f, u = ((px - a.x) * (c.y - a.y) - (c.x - a.x) * (py - a.y)) / d, v = ((b.x - a.x) * (py - a.y) - (px - a.x) * (b.y - a.y)) / d; if (u < -.01f || v < -.01f || u + v > 1.01f) continue; float& q = wandZ[size_t(y) * WX + size_t(x)]; q = std::max(q, a.z + u * (b.z - a.z) + v * (c.z - a.z)); }
    }
}
bool Viertel::freieWand(float x, float& z, float& y) {
    if (wandZ.empty()) return false; const int m = int((x + 60) * 10), bh = int(SPRUEH_B * 5), hh = int(SPRUEH_H * 5); if (m - bh < 0 || m + bh >= WX) return false;
    for (int my = 9; my <= 21; my++) {      // so tief wie moeglich: unter den Fenstern ist fast immer Platz
        std::vector<float> t; size_t luft = 0; for (int j = my - hh; j <= my + hh; j++) for (int i = m - bh; i <= m + bh; i++) { const float q = wandZ[size_t(j) * WX + size_t(i)]; if (q < -4.2f) luft++; else t.push_back(q); }
        if (luft * 25 > t.size()) continue; std::sort(t.begin(), t.end()); const float lo = t[t.size() / 4], hi = t[t.size() - 1 - t.size() / 33]; if (hi - lo > .30f || hi > -1.9f) continue; z = hi; y = float(my) * .1f; return true;
    }
    return false;
}
void Viertel::wagen(Renderer& r, float x, int a) { if (!d_) return; const mat4 m = glm::translate(mat4(1), vec3(x, 0, 0)); r.drawModel(d_->wagen[glm::clamp(a, 0, 2)], &m, 1); }
int Viertel::striche() const { return d_ ? d_->striche : 0; }
int Viertel::dreiecke() const { return d_ ? d_->dreiecke : 0; }

bool Viertel::init(Renderer& r) {
    d_ = std::make_shared<WeltDaten>(); WeltDaten& d = *d_; Szene s; s.geo.strokes.reserve(360000); s.geo.solids.reserve(500000);
    baueStrasse(s); baueBahnbogen(s); baueMietshaus(s); baueWaescherei(s); baueWerktor(s); baueSchrott(s); baueKanal(s); baueAusfahrt(s); baueFerne(s);
    messeWaende(s.geo.solids);
    // In Stuecke teilen: vorn etwa 10 m breit, hinten breiter
    auto ebene = [](float z) { return z > -9.f ? 0 : z > -21.f ? 1 : z > -36.f ? 2 : 3; }; const float breite[4] = { 10.f, 15.f, 24.f, 40.f };
    std::map<std::pair<int, int>, Geo> st; std::map<std::pair<int, int>, float> tief;
    auto fach = [&](vec3 m) { int e = ebene(m.z); std::pair<int, int> k(-e, int(std::floor(m.x / breite[e]))); auto it = tief.find(k); if (it == tief.end()) tief[k] = m.z; else it->second = std::min(it->second, m.z); return k; };
    for (const Stroke& q : s.geo.strokes) st[fach((q.a + q.c) * 0.5f)].strokes.push_back(q);
    for (size_t i = 0; i + 2 < s.geo.solids.size(); i += 3) { Geo& g = st[fach((s.geo.solids[i].p + s.geo.solids[i + 1].p + s.geo.solids[i + 2].p) / 3.f)]; for (size_t k = 0; k < 3; k++) g.solids.push_back(s.geo.solids[i + k]); }
    for (auto& [k, g] : st) { Teil t; t.g = r.upload(g); t.zHinten = tief[k] - 1.f; d.teile.push_back(t); }        // vordere Ebenen zuerst: spart Fuellarbeit
    d.striche = int(s.geo.strokes.size()); d.dreiecke = int(s.geo.solids.size() / 3);
    for (int i = 0; i < 3; i++) { Geo g; baueWagen(g, i); d.wagen[i] = r.upload(g); d.striche += int(g.strokes.size()); }
    { Geo g; bauePlane(g); d.plane = r.upload(g); d.striche += int(g.strokes.size()); } { Geo g; baueDecke(g); d.decke = r.upload(g); d.striche += int(g.strokes.size()); }
    d.schein = std::move(s.schein); d.leuchten = std::move(s.leuchten); d.bullaugen = std::move(s.bullaugen); d.pfuetzen = std::move(s.pfuetzen); d.waesche = std::move(s.waesche); d.kamine = std::move(s.kamine); d.dampf = std::move(s.dampf);
    return !d.teile.empty();
}

void Viertel::licht(FrameInfo& f, float camX, const WeltZustand& w) const {
    if (!d_) return;
    WeltDaten& d = *d_; Stimmung st = stimmung(w.stunde, w.regen);
    f.ambTop = st.ambOben; f.ambBottom = st.ambUnten; f.sunCol = st.sonne; f.sunDir = st.sonnenRichtung; f.fogCol = st.nebel; f.fogDensity = st.dichte;
    for (int i = 0; i < 16; i++) f.zoneFill[i] = w.zoneFill[i];
    f.zoneFill[0] = 1.f;
    // Bildbreite aus der Kamera lesen, damit draw() weiss, was sichtbar ist
    float l = glm::length(vec3(f.viewProj[0][0], f.viewProj[1][0], f.viewProj[2][0])); if (l > 0.01f) d.blick = glm::clamp(1.f / l, 0.1f, 1.2f);

    const float tag = smooth01(0.30f, 0.55f, st.ambOben.x);       // was immer brennt, faellt bei Tag weniger auf
    struct W { float rang; Light l; }; std::vector<W> v;
    auto rein = [&](vec3 p, float R, vec3 c, float zug) { float dx = std::abs(p.x - camX) - R * 0.6f; if (dx > 13.f) return; Light li; li.pos = p; li.radius = R; li.col = c; v.push_back({ std::max(0.f, dx - 5.f) - zug * 1.5f, li }); };
    for (const Leuchte& u : d.leuchten) { if (u.radius <= 0.f) continue; float k = u.staerke(w.stunde, w.zeit); if (u.an <= 0.f && u.aus >= 24.f) k *= 1.f - 0.5f * tag; if (k > 0.02f) rein(u.pos, u.radius, u.col * k, u.zug); }
    if (w.zugX > -900.f) for (int i = 0; i < 4; i++) { float x = w.zugX - 4.f - 13.f * float(i); if (x < -39.f && x > -82.f) rein({ x, gleisY(x) + 0.4f, gleisZ(x) + 3.4f }, 5.5f, { 0.95f, 0.72f, 0.36f }, 0.4f); }      // der Zug wirft Licht auf die Boegen
    bool an = stimmung(w.stunde, 0).ambOben.x < 0.40f;
    if (w.wagenGekauft) {
        if (w.wagenAusbau == 0) rein({ w.wagenX, 2.25f, -1.9f }, 3.8f, vec3(1.0f, .72f, .40f) * (an ? 1.f : .45f), 1.2f);
        else for (float x : { -1.1f, 1.1f }) rein({ w.wagenX + x, 2.45f, -1.35f }, 5.2f, vec3(1.35f, .95f, .55f) * (an ? 1.f : .5f), 1.4f);
    }
    std::sort(v.begin(), v.end(), [](const W& a, const W& b) { return a.rang < b.rang; });
    for (size_t i = 0; i < v.size() && f.lights.size() < 28; i++) f.lights.push_back(v[i].l);
}

void Viertel::draw(Renderer& r, float camX, const WeltZustand& w) {
    if (!d_) return;
    WeltDaten& d = *d_; Stimmung st = stimmung(w.stunde, w.regen);
    auto sicht = [&](float x0, float x1, float z) { float h = (16.5f - z) * d.blick * 1.03f + 1.0f; return x1 > camX - h && x0 < camX + h; };
    if (w.wagenGekauft && sicht(w.wagenX - 3.f, w.wagenX + 3.f, -3.f)) { mat4 m = glm::translate(mat4(1), vec3(w.wagenX, 0, 0)); r.drawModel(d.wagen[glm::clamp(w.wagenAusbau, 0, 2)], &m, 1); }
    if (!w.wagenGekauft && sicht(44.f, 50.f, -3.f)) { mat4 m = glm::translate(mat4(1), vec3(47.f, 0, 0)); r.drawModel(d.plane, &m, 1); }
    if (w.decke && sicht(w.deckeX - 2.f, w.deckeX + 2.f, -2.f)) { mat4 m = glm::translate(mat4(1), vec3(w.deckeX, 0, 0)); r.drawModel(d.decke, &m, 1); }
    for (const Teil& t : d.teile) if (sicht(t.g.minX, t.g.maxX, t.zHinten)) r.drawStatic(t.g);

    // Alles, was gerade leuchtet
    d.strich.clear(); d.koerper.clear(); float nass = lerp(0.62f, 1.15f, w.regen);
    for (const Leuchte& u : d.leuchten) {
        if (!u.count) continue; float h = (15.5f - u.pos.z) * d.blick + u.radius * 0.3f + 2.f; if (std::abs(u.pos.x - camX) > h) continue;
        float k = u.staerke(w.stunde, w.zeit); if (k < 0.03f) continue;
        for (int i = u.first; i < u.first + u.count; i++) {
            Stroke q = d.schein[size_t(i)];
            if (q.flags) { q.flags = 0; q.press *= nass; auto sch = [&](vec3& p) { p.x += (camX - u.pos.x) * (p.z + 1.6f) / 17.1f; }; sch(q.a); sch(q.b); sch(q.c); }      // Spiegelungen wandern mit dem Blick
            q.press *= 0.25f + 0.75f * k; d.strich.push_back(q);
        }
    }
    maleHimmel(camX, w, st, d.strich, d.koerper);
    r.drawDynamic(d.strich, d.koerper);
}
