#include "world/Gegenstand.h"
#include "world/Gegenstand_Modell.h"
#include <map>

const std::vector<DingPlan>& dingPlaene() {
    using namespace ding;
    static const std::vector<DingPlan> P{
        { { "brief", "Brief mit rotem Rand", 0.22f }, brief, false, false }, { { "suppe", "Suppentopf", 0.34f }, suppe, false, false }, { { "foto", "Altes Foto", 0.15f }, foto, false, false },
        { { "brille", "Geklebte Brille", 0.15f }, brille, false, false }, { { "klinke", "Türklinke aus Messing", 0.24f }, klinke, false, false }, { { "schraube", "Dicke Schraube", 0.09f }, schraube, false, false },
        { { "horn", "Sirenenhorn", 0.55f }, horn, false, false }, { { "schluessel", "Alter Schlüssel", 0.12f }, schluessel, false, false }, { { "uhr", "Taschenuhr", 0.11f }, uhr, false, false },
        { { "quittung", "Quittung", 0.15f }, quittung, false, false }, { { "spraydose", "Sprühdose", 0.20f }, spraydose, false, true }, { { "mietvertrag", "Mietvertrag", 0.30f }, mietvertrag, false, false },
        { { "kanne", "Thermoskanne", 0.31f }, kanne, false, false }, { { "kopfhoerer", "Kaputte Kopfhörer", 0.22f }, kopfhoerer, false, false }, { { "fahrrad", "Kinderfahrrad", 1.25f }, fahrrad, true, false },
        { { "kronkorken", "Kronkorken", 0.075f }, kronkorken, false, false }, { { "nagel", "Krummer Nagel", 0.11f }, nagel, false, false }, { { "visitenkarte", "Visitenkarte", 0.09f }, visitenkarte, false, false },
        { { "plakat", "Plakat", 0.60f }, plakat, false, false }, { { "muetze", "Strickmütze", 0.27f }, muetze, false, false }, { { "jacke", "Arbeitsjacke", 0.85f }, jacke, false, false },
        { { "mantel", "Geflickter Mantel", 1.20f }, mantel, false, false }, { { "hut", "Filzhut", 0.34f }, hut, false, false }, { { "lichterkette", "Lichterkette", 1.10f }, lichterkette, false, false },
        { { "schild", "Ladenschild", 0.75f }, schild, false, false }, { { "palette", "Farbpalette", 0.40f }, palette, false, false }, { { "kreide", "Ölkreide", 0.085f }, kreide, false, true },
        { { "mischkreide", "Mischkreide", 0.10f }, mischkreide, false, true }, { { "papier", "Zeichenpapier", 0.38f }, papier, false, false }, { { "pinsel", "Pinsel", 0.26f }, pinsel, false, false },
        { { "radierer", "Radiergummi", 0.065f }, radierer, false, false }, { { "geld", "Geld", 0.17f }, geld, false, false }, { { "lampe", "Stehlampe", 1.60f }, lampe, true, false },
        { { "staffelei", "Staffelei", 1.75f }, staffelei, true, false }, { { "regal", "Farbenregal", 1.80f }, regal, true, false }, { { "ofen", "Kleiner Ofen", 1.70f }, ofen, true, false },
        { { "sofa", "Altes Sofa", 1.80f }, sofa, true, false }, { { "bauplan", "Bauplan", 0.60f }, bauplan, false, false }, { { "kassette", "Musikkassette", 0.11f }, kassette, false, false },
        { { "teller", "Teller mit Löffel", 0.25f }, teller, false, false }, { { "wagenrad", "Wagenrad", 0.70f }, wagenrad, false, false }, { { "wasserhahn", "Wasserhahn", 0.20f }, wasserhahn, false, false },
        { { "hundeleine", "Hundeleine", 0.40f }, hundeleine, false, false }, { { "kamera", "Alte Kamera", 0.22f }, kamera, false, false },
        { { "schere", "Schere und Kleber", 0.24f }, schere, false, false }, { { "marker", "Marker", 0.14f }, marker, false, false } };
    return P;
}
const std::vector<DingInfo>& dinge() {
    static const std::vector<DingInfo> D = [] { std::vector<DingInfo> d; for (auto& p : dingPlaene()) d.push_back(p.info); return d; }();
    return D;
}
int dingIndex(const std::string& id) {
    static const std::map<std::string, int> M = [] { std::map<std::string, int> m; int i = 0; for (auto& d : dinge()) m[d.id] = i++; return m; }();
    auto it = M.find(id); return it == M.end() ? -1 : it->second;
}

namespace {
struct Fertig { GpuGeo welt, gross; mat4 mass{ 1 }, schau{ 1 }; float abstand = 6, hoch = 14; uint32_t benutzt = 0; };
constexpr float BILDWINKEL = 24.f; constexpr int BILD = 512;

void untermalen(Geo& g, float hell, float deck) {      // der Koerper bekommt fast die Farbe der Kreide: zwischen den Strichen bleibt nichts Schwarzes
    for (SolidVertex& s : g.solids) { vec3 c = vec3(float(s.rgba & 255u), float((s.rgba >> 8) & 255u), float((s.rgba >> 16) & 255u)) / 255.f; s.rgba = packRgba(c * hell * (0.86f + 0.14f * s.n.y), deck); }
}
Fertig baue(Renderer& r, int ding, vec3 farbe, const std::vector<Tupfer>& bunt) {
    const DingPlan& pl = dingPlaene()[size_t(ding)]; Modell m(uint32_t(ding) * 101u + 7u); m.farbe = farbe; pl.bau(m); if (!bunt.empty()) { Malgeo q; q.g = std::move(m.g); q.fertig(m.marken); for (auto& t : bunt) tupfe(q, t); m.g = std::move(q.g); } Fertig f;
    vec3 lo(1e9f), hi(-1e9f); for (auto& s : m.g.solids) { lo = glm::min(lo, s.p); hi = glm::max(hi, s.p); } vec3 mi = (lo + hi) * 0.5f, gr = hi - lo;
    float k = pl.info.groesse / std::max({ gr.x, gr.y, gr.z }); f.mass = glm::scale(mat4(1), vec3(k)) * versetzt(pl.steht ? -vec3(mi.x, lo.y, mi.z) : -mi);
    // Der Strichshader hebt jeden Strich 4 bis 16 mm ab. Auf der Strasse gut, bei kleinen Dingen steht dann alles ab: vorher hineinruecken
    Geo welt = m.g; float kl = pl.info.groesse;
    if (kl < 0.65f) {
        bool duenn = m.duenn; float rein = (duenn ? 0.004f : 0.010f) / k, koerper = duenn ? 0.f : std::min(0.005f, 0.02f * kl) / k;
        std::erase_if(welt.strokes, [](const Stroke& s) { return s.flags == SCHMALSEITE; });
        for (Stroke& s : welt.strokes) { vec3 d = s.n * (Kind(s.kind) == Kind::Text ? -0.010f / k : rein); s.a -= d; s.b -= d; s.c -= d; }
        for (SolidVertex& s : welt.solids) s.p -= s.n * koerper;
    }
    // Grosses Bild: um die Mitte der Haltung drehen, Abstand so, dass beim Drehen nichts anstoesst
    std::vector<vec3> pt; for (auto& s : m.g.strokes) { pt.push_back(vec3(m.schau * vec4(s.a, 1))); pt.push_back(vec3(m.schau * vec4(s.c, 1))); } for (auto& s : m.g.solids) pt.push_back(vec3(m.schau * vec4(s.p, 1)));
    lo = vec3(1e9f); hi = vec3(-1e9f); for (vec3 p : pt) { lo = glm::min(lo, p); hi = glm::max(hi, p); } mi = (lo + hi) * 0.5f;
    size_t sprung = std::max<size_t>(1, pt.size() / 5000), menge = 0; for (size_t i = 0; i < pt.size(); i += sprung) pt[menge++] = pt[i]; pt.resize(menge); float si[8], co[8]; for (int a = 0; a < 8; a++) { si[a] = std::sin(float(a) * PI / 4.f); co[a] = std::cos(float(a) * PI / 4.f); }
    float tn = std::tan(glm::radians(BILDWINKEL * 0.5f)) * 0.95f, best = 1e9f, by = 0, h = glm::radians(m.hoch), ch = std::cos(h), sh = std::sin(h);
    for (int i = -8; i <= 8; i++) {
        float y0 = float(i) * 0.04f, d = 0; for (vec3 p : pt) { vec3 q = p - mi; float R = std::hypot(q.x, q.z) + 0.03f, y = q.y - y0; for (int a = 0; a < 8; a++) { float X = R * si[a], Z = R * co[a]; float Y = y * ch - Z * sh, D = y * sh + Z * ch; d = std::max({ d, std::abs(X) / tn + D, (std::abs(Y) + 0.03f) / tn + D }); } }
        if (d < best) { best = d; by = y0; }
    }
    f.abstand = best; f.hoch = m.hoch; f.schau = versetzt(vec3(0, -by, 0)) * versetzt(-mi) * m.schau;
    untermalen(welt, 0.72f, kl < 0.65f ? 0.42f : 0.26f); untermalen(m.g, 0.86f, 0.95f); f.welt = r.upload(welt); f.gross = r.upload(m.g); return f;
}
}

struct DingDaten {
    std::map<uint64_t, Fertig> fertig; std::map<int, unsigned> bilder; std::map<int, std::vector<Tupfer>> bunt; uint32_t zaehler = 0;
    Fertig& hol(Renderer& r, int ding, vec3 farbe) {
        bool gef = dingPlaene()[size_t(ding)].gefaerbt; uint64_t key = uint64_t(ding) << 32 | (gef ? packRgba(farbe) : 0u);
        auto it = fertig.find(key);
        if (it == fertig.end()) {
            int n = 0; auto alt = fertig.end(); for (auto i = fertig.begin(); i != fertig.end(); ++i) if (int(i->first >> 32) == ding) { n++; if (alt == fertig.end() || i->second.benutzt < alt->second.benutzt) alt = i; }
            if (n >= 40 && alt != fertig.end()) { r.release(alt->second.welt); r.release(alt->second.gross); fertig.erase(alt); }     // viele gemischte Farben: die aelteste vergessen
            it = fertig.emplace(key, baue(r, ding, farbe, bunt[ding])).first;
        }
        it->second.benutzt = ++zaehler; return it->second;
    }
};

bool Gegenstaende::init(Renderer&) { d_ = std::make_shared<DingDaten>(); return true; }      // gebaut wird erst, wenn man etwas sieht

void Gegenstaende::draw(Renderer& r, int ding, const mat4& platz, std::vector<Stroke>&, vec3 farbe) {
    if (!d_ || ding < 0 || ding >= int(dinge().size())) return;
    Fertig& f = d_->hol(r, ding, farbe); mat4 M = platz * f.mass; r.drawModel(f.welt, &M, 1);
}

Malgeo Gegenstaende::rohbau(int ding) const { if (ding < 0 || ding >= int(dinge().size())) return {}; Modell m(uint32_t(ding) * 101u + 7u); m.farbe = vec3(1); dingPlaene()[size_t(ding)].bau(m); untermalen(m.g, 0.86f, 0.95f); Malgeo q; q.g = std::move(m.g); q.fertig(m.marken); return q; }
void Gegenstaende::bemale(Renderer& r, int ding, const std::vector<Tupfer>& t) {
    if (!d_ || ding < 0) return; auto& alt = d_->bunt[ding]; if (alt.empty() && t.empty()) return; alt = t; for (auto i = d_->fertig.begin(); i != d_->fertig.end();) if (int(i->first >> 32) == ding) { r.release(i->second.welt); r.release(i->second.gross); i = d_->fertig.erase(i); } else ++i;
}

unsigned Gegenstaende::bild(Renderer& r, int ding, float dreh, float zeit, vec3 farbe) {
    if (!d_ || ding < 0 || ding >= int(dinge().size())) return 0;
    Fertig& f = d_->hol(r, ding, farbe);
    FrameInfo i; float h = glm::radians(f.hoch); i.cam = vec3(0, std::sin(h), std::cos(h)) * f.abstand; i.time = zeit; i.jitter = 0.35f; i.fogDensity = 0.f; for (float& z : i.zoneFill) z = 1.f;
    mat4 kopf(1); kopf[1][1] = -1.f;      // die Oberflaeche liest Texturen von oben
    i.viewProj = kopf * glm::perspective(glm::radians(BILDWINKEL), 1.f, 0.5f, 60.f) * glm::lookAt(i.cam, vec3(0), vec3(0, 1, 0));
    i.ambTop = vec3(.66f, .64f, .70f); i.ambBottom = vec3(.40f, .36f, .42f); i.sunDir = glm::normalize(vec3(-0.45f, 0.65f, 0.75f)); i.sunCol = vec3(.62f, .55f, .44f);
    i.lights.push_back({ vec3(2.6f, 0.4f, 1.0f), 6.f, vec3(.55f, .42f, .30f) });
    mat4 M = glm::rotate(mat4(1), glm::radians(dreh), vec3(0, 1, 0)) * f.schau;
    unsigned t = r.renderToTexture(i, BILD, BILD, [&] { r.drawModel(f.gross, &M, 1); }, true);
    unsigned& platz = d_->bilder[ding]; r.dropTexture(platz); platz = t; return t;
}
