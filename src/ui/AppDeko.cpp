// Atelier schmuecken: unten liegt alles, was man hat. Anklicken, an die Wand halten, loslassen.
#include "ui/App.h"
#include "ui/Ordner.h"
#include "gfx/Png.h"
#include <GLFW/glfw3.h>
#include <filesystem>
static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), GRUEN = hex(0x9BD37A), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f);
static const vec4 LADE(40, 812, 1840, 250);
static const char* RAHMEN[] = { "ohne Rahmen", "Holz", "weiß", "schwarz", "Gold" };

const Topf* App::topfVon(int id) const { for (auto& t : s_.toepfe) if (t.id == id) return &t; return nullptr; }
unsigned App::dekoFoto(const std::string& n, float* sv) {
    auto it = dekoFotos_.find(n); if (it == dekoFotos_.end()) { FotoBild b; if (!readPng(savePath("fotos/" + n), b.w, b.h, b.px)) b = {}; b = verkleinern(b, 720); it = dekoFotos_.emplace(n, std::make_pair(fotoTextur(b), b.leer() ? 1.f : float(b.w) / float(b.h))).first; }
    if (sv) *sv = it->second.second; return it->second.first;
}
float App::dekoSeiten(const Deko& d) { float s = 1; if (d.art == Deko::FOTO) dekoFoto(d.datei, &s); else if (const Werk* b = d.art == Deko::BILD ? s_.werk(d.id) : nullptr) s = b->seiten(); return s; }

void App::starteDeko() {
    s_.dekoStart(); notizen_.clear(); dekoHalt_ = dekoWahl_ = -1; dekoSeite_ = 0; for (auto& [n, t] : dekoFotos_) r_.dropTexture(t.first); dekoFotos_.clear(); for (auto& [n, t] : topfMini_) r_.dropTexture(t); topfMini_.clear(); fotosLaden();
    for (auto& t : s_.toepfe) if (!t.status && !t.fuer) { unsigned alt = 0; std::swap(alt, hwTex_); topfMini_[t.id] = topfBild(t); hwTex_ = alt; } dekoX_ = std::clamp(s_.ich.pos.x, raumInfo(Raum::Atelier).x0 + 4.f, raumInfo(Raum::Atelier).x1 - 4.f); wechsel(Schirm::Deko);
}
void App::dekoWelt(std::vector<Stroke>& dyn) {
    const float x0 = raumInfo(Raum::Atelier).x0; for (int i = 0; i < int(s_.deko.size()); i++) {
        const Deko& d = s_.deko[size_t(i)]; if (i == dekoHalt_ && !dekoZeig_) continue; const bool an = schirm_ == Schirm::Deko && (i == dekoHalt_ || i == dekoWahl_ || i == dekoUeber_); auto rand = [&](const vec3* e, float b, vec3 f, float raus, float vor, float glut) { const vec3 m = (e[0] + e[2]) * .5f; for (int k = 0; k < 4; k++) { vec3 a = e[k], c = e[(k + 1) % 4]; auto weg = [&](vec3 p) { const vec3 q = glm::normalize(p - m); return p + q * raus * 1.41f + vec3(0, 0, vor); }; a = weg(a); c = weg(c); const vec3 u = glm::normalize(c - a) * b * .4f; for (int j = 0; j < (glut > 0 ? 1 : 2); j++) dyn.push_back(makeStroke(a - u, (a + c) * .5f + vec3(0, 0, .002f), c + u, b * (j ? .35f : 1.f), { 0, 0, 1 }, j ? glm::mix(f, vec3(1), .35f) : f, 1.f, float(i * 7 + k), glut > 0 ? Kind::Glow : Kind::Line, 0, 0, glut)); } };
        if (d.art == Deko::TOPF) {
            const Topf* t = topfVon(d.id); if (!t || t->status) continue; const vec3 p(x0 + d.p.x, d.p.y, d.p.z); topfZeichnen(*t, glm::scale(glm::rotate(glm::translate(mat4(1), p), glm::radians(d.dreh), vec3(0, 1, 0)), vec3(d.gross))); const float hb = std::max(.10f, t->breit() * d.gross * .5f) + .05f;
            if (d.platz == 3) { for (int k = 0; k < 5; k++) { const float z = -2.97f + (d.p.z + 2.97f + hb - .04f) * (float(k) + .5f) / 5.f; dyn.push_back(makeStroke(p + vec3(-hb, -.012f, z - p.z), p + vec3(0, -.010f, z - p.z), p + vec3(hb, -.012f, z - p.z), .075f, { 0, 1, 0 }, hex(k & 1 ? 0xC0905C : 0xA87850), 1.f, float(k + i * 5), Kind::Fill)); } const float vz = d.p.z + hb - .03f; for (int j = 0; j < 2; j++) dyn.push_back(makeStroke({ p.x - hb, p.y - .03f + .026f * float(j), vz }, { p.x, p.y - .03f + .026f * float(j), vz + .002f }, { p.x + hb, p.y - .03f + .026f * float(j), vz }, j ? .016f : .05f, { 0, 0, 1 }, hex(j ? 0xF0C890 : 0x94685A), 1.f, float(j + i), Kind::Line)); for (float s : { -.7f, .7f }) dyn.push_back(makeStroke({ p.x + hb * s, p.y - .05f, vz - .03f }, { p.x + hb * s, p.y - .10f, -2.88f }, { p.x + hb * s, p.y - .19f, -2.93f }, .035f, { 0, 0, 1 }, hex(0x7A5044), 1.f, s, Kind::Line)); }
            if (an) { const float h = t->hoch * d.gross; const vec3 e[4] = { p + vec3(-hb, h, 0), p + vec3(hb, h, 0), p + vec3(hb, 0, 0), p + vec3(-hb, 0, 0) }; rand(e, .018f, GELB, .03f, hb, .8f); } continue;
        }
        if (d.art == Deko::BILD) if (const Werk* b = s_.werk(d.id); !b || b->status != WerkStatus::Eigen) continue;
        const float sv = dekoSeiten(d); const unsigned tex = d.art == Deko::FOTO ? dekoFoto(d.datei) : werkTextur(d.id); if (!tex) continue; const Rahmen r = dekoRahmen(d, sv, i); r_.drawPicture(tex, r.ecke, r.normale); static const uint32_t F[] = { 0, 0xA8703C, 0xF0ECE0, 0x2A2630, 0xE0B040 }; const float b = std::clamp(d.gross * .055f, .022f, .07f);
        if (d.rahmen > 0) rand(r.ecke, b, hex(F[std::clamp(d.rahmen, 0, 4)]), b * .3f, .008f, 0); if (an) rand(r.ecke, .02f, GELB, d.rahmen ? b + .02f : .03f, .012f, .8f);
    }
}
int App::dekoTreffer(vec3 a, vec3 d0) {      // was vorn ist, zuerst
    int best = -1; float bz = -1e9f; for (int i = 0; i < int(s_.deko.size()); i++) { const Deko& d = s_.deko[size_t(i)]; float z; bool drin = false; if (d.art == Deko::TOPF) { const Topf* t = topfVon(d.id); if (!t || t->status) continue; z = d.p.z; const vec3 q = a + d0 * ((z - a.z) / d0.z) - d.p; const float hb = std::max(.10f, t->breit() * d.gross * .5f); drin = std::abs(q.x) < hb && q.y > -.04f && q.y < t->hoch * d.gross + .04f; } else { if (d.art == Deko::BILD) if (const Werk* b = s_.werk(d.id); !b || b->status != WerkStatus::Eigen) continue; z = -2.905f + .0025f * float(i); const vec3 q = a + d0 * ((z - a.z) / d0.z); const vec2 h = dekoMass(d, dekoSeiten(d)) * .5f; const float w = -glm::radians(d.dreh); const vec2 v(q.x - d.p.x, q.y - d.p.y), u(v.x * std::cos(w) - v.y * std::sin(w), v.x * std::sin(w) + v.y * std::cos(w)); drin = std::abs(u.x) < h.x && std::abs(u.y) < h.y; } if (drin && z > bz) { bz = z; best = i; } } return best;
}
void App::sDeko(float dt) {
    const float x0 = raumInfo(Raum::Atelier).x0; const vec2 m = ui_.maus(); auto h = [&](int k) { return e_ && e_->halt[k] ? 1.f : 0.f; }; const bool lade = ui_.ueber(LADE) || m.y > 1040 || ui_.ueber({ 40, 740, 700, 66 }) || ui_.ueber({ 1400, 740, 480, 66 });
    const float fahr = h(GLFW_KEY_D) + h(GLFW_KEY_RIGHT) - h(GLFW_KEY_A) - h(GLFW_KEY_LEFT) + (m.y < 730 && m.y > 0 ? (m.x > 1870 ? 1.f : m.x < 50 && m.x >= 0 ? -1.f : 0.f) : 0.f); dekoX_ = std::clamp(dekoX_ + fahr * dt * 5.f, x0 + 4.05f, raumInfo(Raum::Atelier).x1 - 4.05f);
    // Strahl von der Maus in den Raum
    const float s = std::min(float(w_) / 1920.f, float(h_) / 1080.f); const vec2 px = m * s + vec2(float(w_) - 1920 * s, float(h_) - 1080 * s) * .5f, q(px.x / float(w_) * 2 - 1, 1 - px.y / float(h_) * 2); const mat4 iv = glm::inverse(vp_); const vec4 n4 = iv * vec4(q, -.5f, 1), f4 = iv * vec4(q, .9f, 1); vec3 a = vec3(n4) / n4.w, b = vec3(f4) / f4.w; a.x -= x0; b.x -= x0; const vec3 d0 = glm::normalize(b - a); const vec3 wand = a + d0 * ((-2.9f - a.z) / std::min(-1e-4f, d0.z));
    auto setze = [&](Deko& d) { if (d.art == Deko::TOPF) { if (const Topf* t = topfVon(d.id)) dekoTopf(d, *t, a + vec3(dekoGriff_.x, dekoGriff_.y, 0), d0, s_.atelier); } else dekoAnWand(d, dekoSeiten(d), vec2(wand) + dekoGriff_); };
    auto passe = [&](Deko& d) { if (d.art == Deko::TOPF) { const Topf* t = topfVon(d.id); if (t && d.platz == 3) { const vec3 p = d.p + vec3(0, t->hoch * d.gross * .5f, 0); dekoTopf(d, *t, { p.x, p.y, 5 }, { 0, 0, -1 }, 0); } else if (t) d.p.x = std::clamp(d.p.x, t->breit() * d.gross * .5f - .15f, 12.15f - t->breit() * d.gross * .5f); } else dekoAnWand(d, dekoSeiten(d), vec2(d.p)); };
    auto weg = [&](int i) { s_.deko.erase(s_.deko.begin() + i); dekoHalt_ = dekoWahl_ = dekoUeber_ = -1; s_.setzeVars(); ton_.spiele(Klang::Wischen, 0, .6f); };
    dekoUeber_ = !lade && dekoHalt_ < 0 ? dekoTreffer(a, d0) : -1; const int z = dekoHalt_ >= 0 ? dekoHalt_ : dekoWahl_; dekoZeig_ = !lade;
    // Knoepfe fuer das gewaehlte Stueck
    ui_.papier({ 40, 740, 700, 66 }, DUNKEL, 81, 7); static const char* T[] = { "Bilder", "Getöpfertes", "Fotos" }; float x = 70; for (int i = 0; i < 3; i++) { const float w = ui_.textBreite(T[i], 34); if (ui_.knopf({ x, 748, w + 10, 52 }, T[i], 34, dekoReiter_ == i ? GELB : MATT * 1.2f)) { dekoReiter_ = i; dekoSeite_ = 0; ton_.spiele(Klang::Auswahl); } x += w + 56; }
    ui_.papier(LADE, DUNKEL, 82, 10); int entf = -1; if (z >= 0 && z < int(s_.deko.size())) {
        Deko& d = s_.deko[size_t(z)]; const bool topf = d.art == Deko::TOPF; float gr = 0, dr = 0; int ra = 0; ui_.papier({ 1400, 610, 480, 196 }, DUNKEL, 83, 8); ui_.text({ 1430, 656 }, topf ? "Dein Topf" : d.art == Deko::FOTO ? "Dein Foto" : s_.werk(d.id) ? s_.werk(d.id)->titel : "", 28, GELB);
        if (ui_.knopf({ 1430, 676, 130, 46 }, "Größer", 27, HELL)) gr = 1; if (ui_.knopf({ 1570, 676, 130, 46 }, "Kleiner", 27, HELL)) gr = -1; if (ui_.knopf({ 1710, 676, 150, 46 }, "Weglegen", 27, ROT) || taste(GLFW_KEY_DELETE)) entf = z;
        if (ui_.knopf({ 1430, 736, 60, 46 }, "Q", 27, HELL)) dr = 1; if (ui_.knopf({ 1490, 736, 60, 46 }, "E", 27, HELL)) dr = -1; ui_.text({ 1552, 768 }, topf ? "drehen" : "schief", 23, MATT * 1.3f); if (!topf && ui_.knopf({ 1650, 736, 220, 46 }, RAHMEN[std::clamp(d.rahmen, 0, 4)], 25, HELL)) ra = 1;
        if (!lade && e_ && e_->rad != 0) gr = e_->rad > 0 ? 1.f : -1.f; if (taste(GLFW_KEY_R) && !topf) ra = 1; const float dreh = h(GLFW_KEY_Q) - h(GLFW_KEY_E); const bool neu = gr != 0 || dr != 0 || dreh != 0; if (ra) { d.rahmen = (d.rahmen + 1) % 5; ton_.spiele(Klang::Auswahl); }
        if (neu) { d.gross = std::clamp(d.gross * (gr > 0 ? 1.12f : gr < 0 ? 1 / 1.12f : 1.f), topf ? .18f : .22f, topf ? .95f : 2.2f); const float g = d.dreh + dr * (topf ? 20.f : 3.f) + dreh * dt * (topf ? 120.f : 28.f); d.dreh = topf ? std::fmod(g, 360.f) : std::clamp(g, -45.f, 45.f); if (dekoHalt_ != z) passe(d); }
    }
    if (entf >= 0) { weg(entf); return; }
    // Die Lade
    struct Ding { int id; std::string datei, name; unsigned tex; float sv; }; std::vector<Ding> l; if (dekoReiter_ == 0) { for (auto it = s_.werke.rbegin(); it != s_.werke.rend(); ++it) if (it->status == WerkStatus::Eigen) l.push_back({ it->id, "", it->titel, 0, it->seiten() }); } else if (dekoReiter_ == 1) { for (auto& t : s_.toepfe) if (!t.status && !t.fuer) l.push_back({ t.id, "", "", topfMini_.count(t.id) ? topfMini_[t.id] : 0u, 1 }); } else for (auto it = fotos_.rbegin(); it != fotos_.rend(); ++it) l.push_back({ 0, std::filesystem::path(it->pfad).filename().string(), "", 0, 1 });
    const int je = 7, seiten = std::max(1, (int(l.size()) + je - 1) / je); if (lade && ui_.ueber(LADE) && ui_.rad() != 0) dekoSeite_ -= ui_.rad() > 0 ? 1 : -1; dekoSeite_ = std::clamp(dekoSeite_, 0, seiten - 1); static const char* LEER[] = { "Noch keine Bilder in der Mappe. Mal eins.", "Noch nichts Getöpfertes frei. Bei Tomek in der Werkstatt steht die Töpferscheibe.", "Noch keine Fotos. Mit der Kamera vom Werksautomaten drückst du K und machst eins." }; if (l.empty()) ui_.text({ 100, 930 }, LEER[dekoReiter_], 28, MATT * 1.3f);
    bool genommen = false; for (int k = 0; k < je; k++) {
        const int i = dekoSeite_ * je + k; if (i >= int(l.size())) break; Ding& g = l[size_t(i)]; const vec4 r(110 + 238.f * float(k), 838, 206, 156); if (dekoReiter_ == 0) g.tex = werkTextur(g.id); else if (dekoReiter_ == 2) g.tex = dekoFoto(g.datei, &g.sv); int schon = -1; for (int j = 0; j < int(s_.deko.size()); j++) { const Deko& d = s_.deko[size_t(j)]; if (d.art == dekoReiter_ && (dekoReiter_ == 2 ? d.datei == g.datei : d.id == g.id)) schon = j; }
        const bool ue = ui_.ueber({ r.x - 6, r.y - 6, r.z + 12, r.w + 50 }); if (!g.tex) { ui_.text({ r.x + 103, r.y + 84 }, "nicht lesbar", 22, MATT, Links::Mitte); continue; } bildRahmen(g.tex, r, g.sv, ue || (schon >= 0 && schon == z)); const std::string n = schon >= 0 ? (dekoReiter_ == 1 ? "steht schon" : "hängt schon") : g.name; ui_.text({ r.x + 103, r.y + 192 }, n, std::min(21.f, 21.f * 214.f / std::max(1.f, ui_.textBreite(n, 21))), schon >= 0 ? GRUEN : HELL, Links::Mitte);
        if (ue && ui_.geklickt() && schirmZeit_ > .15f) {
            if (dekoHalt_ >= 0 && dekoNeu_) { s_.deko.erase(s_.deko.begin() + dekoHalt_); if (schon > dekoHalt_) schon--; } dekoHalt_ = -1; genommen = true; dekoGriff_ = vec2(0); dekoStartM_ = m;
            if (schon < 0) { if (s_.deko.size() >= 60) { hinweis("Mehr passt hier nicht rein."); break; } Deko d; d.art = dekoReiter_; d.id = g.id; d.datei = g.datei; d.gross = dekoReiter_ == 1 ? .42f : dekoReiter_ == 2 ? .60f : .82f; d.rahmen = dekoReiter_ == 2 ? 2 : 0; s_.deko.push_back(d); schon = int(s_.deko.size()) - 1; dekoNeu_ = true; } else dekoNeu_ = false;
            dekoHalt_ = schon; dekoWahl_ = -1; ton_.spiele(Klang::Auswahl); break; }
    }
    if (seiten > 1) { if (dekoSeite_ > 0 && ui_.knopf({ 52, 890, 48, 60 }, "<", 44, HELL)) dekoSeite_--; if (dekoSeite_ + 1 < seiten && ui_.knopf({ 1800, 890, 60, 60 }, ">", 44, HELL)) dekoSeite_++; }
    // Halten und hinhaengen
    if (dekoHalt_ >= 0 && !genommen) {
        if (!lade) setze(s_.deko[size_t(dekoHalt_)]); const bool los = e_ && e_->los && glm::length(m - dekoStartM_) > 24;
        if ((e_ && e_->rechts) || (lade && ui_.ueber(LADE) && (los || ui_.geklickt()) && m.y > 830)) { weg(dekoHalt_); return; }
        if (!lade && (los || ui_.geklickt())) { Deko d = s_.deko[size_t(dekoHalt_)]; s_.deko.erase(s_.deko.begin() + dekoHalt_); s_.deko.push_back(d); dekoHalt_ = -1; dekoWahl_ = int(s_.deko.size()) - 1; s_.setzeVars(); ton_.spiele(Klang::Bestaetigen, 0, .8f); }
        else if (e_ && e_->los && !dekoNeu_ && !lade && glm::length(m - dekoStartM_) <= 24) { dekoWahl_ = dekoHalt_; dekoHalt_ = -1; }      // nur angetippt: ausgewaehlt
    } else if (!lade && !genommen && ui_.geklickt() && !(z >= 0 && ui_.ueber({ 1400, 610, 480, 196 }))) {
        if (dekoUeber_ >= 0) { dekoHalt_ = dekoUeber_; dekoWahl_ = -1; dekoNeu_ = false; dekoStartM_ = m; const Deko& d = s_.deko[size_t(dekoHalt_)]; if (d.art == Deko::TOPF) { const vec3 k = a + d0 * ((d.p.z - a.z) / d0.z); const Topf* t = topfVon(d.id); const vec3 mitte = d.p + vec3(0, d.platz == 1 ? 0.f : t ? t->hoch * d.gross * .5f : 0.f, 0); dekoGriff_ = d.platz == 1 ? vec2(d.p.x - k.x, d.p.y - k.y) : vec2(mitte.x - k.x, d.platz == 2 ? 0.f : mitte.y - k.y); } else dekoGriff_ = vec2(d.p) - vec2(wand); } else dekoWahl_ = -1;
    }
    { const std::string t = dekoHalt_ >= 0 ? "Klick, wo es hin soll. Mausrad: größer oder kleiner. Rechtsklick: doch nicht." : "Nimm etwas aus der Lade oder klick an, was schon hängt. A und D: weiter schauen."; const float br = ui_.textBreite(t, 25); ui_.papier({ 960 - br * .5f - 28, 34, br + 56, 54 }, DUNKEL, 84, 7); ui_.text({ 960, 70 }, t, 25, HELL, Links::Mitte); ui_.papier({ 1640, 34, 180, 72 }, DUNKEL, 85, 7); }
    if (ui_.knopf({ 1670, 38, 140, 62 }, "Fertig", 38, GRUEN) || taste(GLFW_KEY_ESCAPE)) { if (dekoHalt_ >= 0 && dekoNeu_) s_.deko.erase(s_.deko.begin() + dekoHalt_); dekoHalt_ = dekoWahl_ = dekoUeber_ = -1; s_.dekoAufraeumen(); sichern(); wechsel(Schirm::Welt); }
}
