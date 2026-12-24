// Die acht Innenraeume: Tabelle, Aufbau, Licht, Zeichnen. Einrichtung in Raum_Wohnen.cpp und Raum_Gross.cpp, Bewegung in Raum_Bewegung.cpp
#include "world/Raum_Bau.h"

static const RaumInfo TABELLE[int(Raum::ANZAHL)] = {
    { "strasse", "Straße", -60, 90, 0, 0, 0, true },
    { "kueche", "Brzoskas Küche", 200, 210, 200.8f, -27.f, 1, false },
    { "waschraum", "Waschraum", 240, 252, 240.8f, -5.f, 2, false },
    { "werkstatt", "Tomeks Werkstatt", 280, 291, 280.8f, 41.6f, 4, false },
    { "pforte", "Pförtnerhaus", 320, 328, 320.8f, 26.f, 3, false },
    { "halle", "Halle Rot", 360, 380, 360.8f, 21.2f, 3, false },
    { "hof", "Hinterhof", 400, 416, 400.8f, -17.5f, 1, true },
    { "halle9", "Halle 9", 440, 454, 440.8f, 73.6f, 5, false },
    { "atelier", "Dein Atelier", 480, 492, 480.8f, -40.8f, 7, false },
    { "laden", "Kleiderladen", 520, 530, 520.8f, 1.2f, 2, false },
    { "stadt", "Innenstadt", 560, 600, 561.2f, 86.f, 6, true },
    { "kaufhaus", "Kaufhaus Ehmke", 640, 654, 640.8f, 569.55f, 6, false },
    { "kopierladen", "Kopierladen", 690, 699, 690.8f, 591.5f, 6, false },
};
const RaumInfo& raumInfo(Raum r) { return TABELLE[glm::clamp(int(r), 0, int(Raum::ANZAHL) - 1)]; }
Raum raumVonX(float x) {
    if (x < 150.f) return Raum::Strasse;
    int best = 1; float weit = 1e9f; for (int i = 1; i < int(Raum::ANZAHL); i++) { float d = std::max({ TABELLE[i].x0 - x, x - TABELLE[i].x1, 0.f }); if (d < weit) { weit = d; best = i; } }
    return Raum(best);
}
Raum raumVonId(const std::string& id) { for (int i = 0; i < int(Raum::ANZAHL); i++) if (id == TABELLE[i].id) return Raum(i); return Raum::Strasse; }

int Raeume::wandZahl(Raum r) { return int(raum::plaetze(r).size()); }
Rahmen Raeume::wand(Raum r, int i, float sv) {
    const auto& p = raum::plaetze(r); Rahmen q{}; q.normale = { 0, 0, 1 }; if (p.empty()) return q;
    const raum::Platz& w = p[size_t(glm::clamp(i, 0, int(p.size()) - 1))]; sv = glm::clamp(sv, .2f, 5.f); float b = w.b, h = b / sv; if (h > w.h) { h = w.h; b = h * sv; }
    vec3 m(raumInfo(r).x0 + w.x, w.y, -2.90f), U(b * .5f, 0, 0), V(0, h * .5f, 0); q.ecke[0] = m - U + V; q.ecke[1] = m + U + V; q.ecke[2] = m + U - V; q.ecke[3] = m - U - V; return q;
}

bool Raeume::init(Renderer& r) {
    using W = const RaumZustand&; d_ = std::make_shared<RaumDaten>(); RaumDaten& d = *d_;
    auto rein = [&](Raum z, const std::function<void(RaumSzene&, const RaumInfo&)>& bau, std::function<bool(W)> da = {}) {
        Stueck t; bau(t.s, raumInfo(z)); t.g = r.upload(t.s.geo); t.s.geo = Geo(); t.da = std::move(da); d.teile[int(z)].push_back(std::move(t)); };
    rein(Raum::Kueche, raum::kueche); rein(Raum::Waschraum, raum::waschraum); rein(Raum::Werkstatt, raum::werkstatt); rein(Raum::Pforte, raum::pforte); rein(Raum::Hof, raum::hof); rein(Raum::Halle9, raum::halle9);
    rein(Raum::Halle, raum::halle); rein(Raum::Halle, raum::halleKaputt, [](W w) { return w.halle <= 0; }); rein(Raum::Halle, raum::halleSauber, [](W w) { return w.halle >= 1; }); rein(Raum::Halle, raum::halleAusstellung, [](W w) { return w.halle >= 2; });
    rein(Raum::Atelier, raum::atelier); rein(Raum::Laden, raum::laden); rein(Raum::Stadt, raum::stadt); rein(Raum::Kaufhaus, raum::kaufhaus); rein(Raum::Kaufhaus, raum::kaufhausAlt, [](W w) { return w.kaufhaus == 0; }); rein(Raum::Kaufhaus, raum::kaufhausNeu, [](W w) { return w.kaufhaus != 0; }); rein(Raum::Kopierladen, raum::kopierladen); rein(Raum::Stadt, raum::stadtBahn, [](W w) { return w.stunde > 5.f; }); rein(Raum::Werkstatt, raum::toepferscheibe, [](W w) { return w.scheibe != 0; });
    for (int k = 1; k < 6; k++) rein(Raum::Laden, [=](RaumSzene& s, const RaumInfo& i) { Bau b(s.geo, 0, 7300u + uint32_t(k)); raum::kleid(b, { i.x0 + 2.05f + .78f * float(k - 1), 1.78f, -2.45f }, k); }, [=](W w) { return !((w.kleider >> k) & 1); });
    for (int k = 1; k < 5; k++) rein(Raum::Laden, [=](RaumSzene& s, const RaumInfo& i) { Bau b(s.geo, 0, 7320u + uint32_t(k)); raum::hut(b, { i.x0 + 6.05f + .62f * float(k - 1), 1.50f, -2.72f }, k); }, [=](W w) { return !((w.kleider >> (8 + k)) & 1); });
    for (int k = 0; k < 6; k++) for (int an = 0; an < 2; an++) rein(Raum::Atelier, [=](RaumSzene& s, const RaumInfo& i) { raum::atelierTeil(s, i, 1 << k, an == 1); }, [=](W w) { return ((w.atelier >> k) & 1) == an; });
    return true;
}

static float tagKraft(const Stimmung& st) { return smooth01(.26f, .56f, st.ambOben.x); }

void Raeume::licht(FrameInfo& f, float camX, const RaumZustand& w) const {
    Raum r = raumVonX(camX); if (!d_ || r == Raum::Strasse) return;
    const Stimmung st = stimmung(w.stunde, w.regen); const float tag = tagKraft(st); const bool hof = r == Raum::Hof || r == Raum::Stadt;
    f.lights.clear(); f.sunDir = st.sonnenRichtung; f.fogCol = st.nebel;
    if (r == Raum::Stadt) { f.ambTop = st.ambOben * 1.18f; f.ambBottom = st.ambUnten * 1.25f; f.sunCol = st.sonne * 1.1f; f.fogDensity = st.dichte * .4f; }
    else if (hof) { f.ambTop = st.ambOben * 1.05f; f.ambBottom = st.ambUnten * 1.15f; f.sunCol = st.sonne; f.fogDensity = st.dichte * .55f; }
    else {
        // Drinnen: das Zimmer behaelt seine Waerme, vom Tag kommt nur ein Teil herein
        vec3 warm(.37f, .31f, .33f), unten(.31f, .25f, .27f); if (r == Raum::Waschraum) { warm = { .37f, .35f, .37f }; unten = { .30f, .28f, .31f }; } if (r == Raum::Kaufhaus) { warm = { .44f, .40f, .38f }; unten = { .36f, .32f, .33f }; } if (r == Raum::Kopierladen) { warm = { .36f, .37f, .43f }; unten = { .29f, .29f, .35f }; } if (r == Raum::Halle && w.halle <= 0) { warm = { .36f, .30f, .39f }; unten = { .29f, .23f, .29f }; }
        f.ambTop = warm + st.ambOben * .30f * tag; f.ambBottom = unten + st.ambUnten * .30f * tag; f.sunCol = st.sonne * .30f * tag; f.sunDir = glm::normalize(vec3(.3f, .7f, .6f)); f.fogDensity = 0.f;
    }
    for (int i = 0; i < 16; i++) f.zoneFill[i] = w.zoneFill[i];
    f.zoneFill[0] = 1.f; int z = raumInfo(r).zone; f.zoneFill[z] = lerp(.55f, 1.f, clamp01(w.zoneFill[z]));      // drinnen nie ganz Skizze: wer hereindarf, sieht schon mehr
    struct L { float rang; Light l; }; std::vector<L> v;
    auto rein = [&](vec3 p, float R, vec3 c, float zug) { if (R <= 0.f || std::max({ c.x, c.y, c.z }) < .02f) return; Light li; li.pos = p; li.radius = R; li.col = c; v.push_back({ std::max(0.f, std::abs(p.x - camX) - R * .6f) - zug, li }); };
    for (const Stueck& t : d_->teile[int(r)]) {
        if (t.da && !t.da(w)) continue;
        for (const Leuchte& u : t.s.leuchten) { float k = u.staerke(w.stunde, w.zeit); if (u.an <= 0.f && u.aus >= 24.f) k *= 1.f - (hof ? .7f : .42f) * tag; rein(u.pos, u.radius, u.col * k, u.zug); }
        for (const Feuer& u : t.s.feuer) if (!u.nurTonne || w.feuer) { float k = .75f + .25f * noise1(w.zeit * 7.f, 5u); rein(u.m + vec3(0, .5f * u.gr, .8f), 7.f * u.gr, vec3(1.9f, .95f, .38f) * k * (1.f - .35f * tag), 2.f); }
        for (const Funken& u : t.s.funken) { float k = noise1(w.zeit * 1.1f, 3u) > .42f ? noise1(w.zeit * 21.f, 9u) : 0.f; rein(u.m + vec3(.2f, .1f, .5f), 2.6f, vec3(1.6f, 1.1f, .5f) * k, 1.f); }
        for (const Ausblick& u : t.s.blicke) { float gr = std::sqrt((u.l.x1 - u.l.x0) * (u.l.y1 - u.l.y0)); rein({ u.l.mitte(), (u.l.y0 + u.l.y1) * .5f + .1f, -1.1f }, 2.6f + 1.8f * gr, (st.ambOben * lerp(.7f, 1.05f, tag) + st.sonne * .5f) * u.klar, .3f);
            if (r != Raum::Halle) rein({ u.l.mitte() + .7f, .75f, -.3f }, 2.3f, (misch(st.ambOben, vec3(1.f, .92f, .76f), .6f) * .9f) * tag * u.klar * (1.f - .7f * w.regen), .2f); }      // Tageslicht auf dem Boden
    }
    std::sort(v.begin(), v.end(), [](const L& a, const L& b) { return a.rang < b.rang; }); for (size_t i = 0; i < v.size() && i < 26; i++) f.lights.push_back(v[i].l);
}

void Raeume::draw(Renderer& r, float camX, const RaumZustand& w) {
    Raum z = raumVonX(camX); if (!d_ || z == Raum::Strasse) return;
    d_->strich.clear(); d_->koerper.clear(); const float tag = tagKraft(stimmung(w.stunde, w.regen));
    for (const Stueck& t : d_->teile[int(z)]) {
        if (t.da && !t.da(w)) continue;
        r.drawStatic(t.g);
        for (const Leuchte& u : t.s.leuchten) {
            float k = u.count ? u.staerke(w.stunde, w.zeit) : 0.f; if (k < .03f) continue; float ab = 1.f - (u.an <= 0.f && u.aus >= 24.f ? .25f * tag : 0.f);
            for (int i = u.first; i < u.first + u.count; i++) { Stroke q = t.s.schein[size_t(i)]; q.flags = 0; q.press *= (.25f + .75f * k) * ab; d_->strich.push_back(q); }
        }
    }
    r.drawDynamic(d_->strich, d_->koerper);
}

void Raeume::dynamisch(float camX, const RaumZustand& w, std::vector<Stroke>& s, std::vector<SolidVertex>& v) {
    Raum r = raumVonX(camX); if (!d_ || r == Raum::Strasse) return;
    const Stimmung st = stimmung(w.stunde, w.regen); for (const Stueck& t : d_->teile[int(r)]) if (!t.da || t.da(w)) raum::bewege(t.s, raumInfo(r), w, st, s, v);
}
