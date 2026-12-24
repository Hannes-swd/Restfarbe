// Collage: Fotos und Papier ausschneiden, uebereinanderlegen, festkleben. Gemalt wird danach ganz normal weiter.
#include "ui/App.h"
#include "ui/Wissen.h"
#include <GLFW/glfw3.h>
static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f);

void App::starteCollage() { lw_.strichEnde(); zieh_ = 0; lupe_ = 1; lupeMitte_ = vec2(.5f); colArt_ = 0; colWahl_ = -1; colZieh_ = 0; colZeit_ = 0; colRand_.clear(); for (int i = 0; i < MATERIALIEN; i++) if (!matTex_[i]) matTex_[i] = fotoTextur(material(i)); wechsel(Schirm::Collage); }
void App::colSchneide(const FotoBild& b) { colQuelle_ = b; r_.dropTexture(colQTex_); colQTex_ = fotoTextur(b); colArt_ = 1; colRand_.clear(); colZieh_ = 0; }
void App::colDazu(FotoBild b, float gross) {
    if (b.leer()) { hinweis("Das Stück ist zu klein. Umrande etwas mehr."); return; }
    ColTeil t; t.s.b = std::move(b); t.s.roh = t.s.b; t.s.gross = gross; const float n = float(col_.size()); t.s.m = vec2(float(lw_.w()), float(lw_.h())) * .5f + vec2(38.f * std::sin(n * 2.1f), 30.f * std::cos(n * 1.7f)); t.s.dreh = .05f * std::sin(n * 3.3f + 1.f); t.tex = fotoTextur(t.s.b);
    col_.push_back(std::move(t)); colWahl_ = int(col_.size()) - 1; colArt_ = 0; ton_.spiele(Klang::Reissen, 0, .5f);
}
void App::colKleben() {
    if (col_.empty()) return; const float je = std::clamp(colZeit_ / float(col_.size()), 1.f, 14.f);
    for (auto& t : col_) { FotoBild l; l.w = lw_.w(); l.h = lw_.h(); l.px.assign(size_t(l.w) * size_t(l.h) * 4, 0); legeAuf(l, t.s); lw_.kleben(l.px, je); colMuell_.push_back(t.tex); }
    col_.clear(); colDrin_ = true; colWahl_ = -1; colZeit_ = 0; ton_.spiele(Klang::Bestaetigen, 0, .7f); int a, b, c, d; if (lw_.dirty(a, b, c, d)) r_.updateTexture(lwTex_, lw_.w(), lw_.h(), lw_.rgba().data(), a, b, c, d);
}

void App::sCollage(float dt) {
    for (unsigned& t : colMuell_) r_.dropTexture(t);      // erst jetzt: im letzten Bild wurden sie noch gezeichnet
    colMuell_.clear(); const vec2 m = ui_.maus(); colZeit_ += dt; const bool frei = schirmZeit_ > .15f;
    if (colArt_ == 1) {        // Ausschneiden
        const vec4 r = einpassen({ 380, 100, 1160, 820 }, float(colQuelle_.w) / float(colQuelle_.h)); ui_.bild(colQTex_, r); ui_.rahmen({ r.x - 5, r.y - 5, r.z + 10, r.w + 10 }, 4, MATT, .7f);
        ui_.text({ 960, 62 }, "Schneide aus, was du brauchst: Maus gedrückt halten und umranden.", 30, GELB, Links::Mitte);
        if (!colZieh_ && ui_.geklickt() && frei && ui_.ueber(r)) { colZieh_ = 1; colRand_.assign(1, m); }
        if (colZieh_) {
            const vec2 q = glm::clamp(m, vec2(r.x, r.y), vec2(r.x + r.z, r.y + r.w)); if (glm::length(q - colRand_.back()) > 4 && colRand_.size() < 3000) { colRand_.push_back(q); if (colRand_.size() % 9 == 0) ton_.spiele(Klang::Nadel, q.x / 960 - 1, .35f); }
            if (!ui_.gedrueckt()) { colZieh_ = 0; std::vector<vec2> p; for (vec2 a : colRand_) p.push_back((a - vec2(r.x, r.y)) / vec2(r.z, r.w)); colRand_.clear(); const float blatt = float(lw_.w()) / 1160.f, bild = float(colQuelle_.w) / r.z; colDazu(ausschneiden(colQuelle_, p), blatt / bild * .8f); return; }
            if (colRand_.size() > 1) { std::vector<vec2> p; const size_t n = std::max<size_t>(1, colRand_.size() / 200); for (size_t i = 0; i < colRand_.size(); i += n) p.push_back(colRand_[i]); p.push_back(m); if (p.size() > 2) { ui_.kurve(p, 7, DUNKEL, .8f); ui_.kurve(p, 3.5f, HELL, 1); } ui_.linie(m, colRand_.front(), 2.5f, GELB, .8f, 0); }
        }
        ui_.symbol("schere", m + vec2(22, 20), 40, HELL);
        if (!colZieh_ && ui_.knopf({ 1590, 860, 290, 56 }, "Ganz nehmen", 32, HELL)) { colDazu(ausschneiden(colQuelle_, { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }), std::min(float(lw_.w()) * .6f / float(colQuelle_.w), float(lw_.h()) * .6f / float(colQuelle_.h))); return; }
        if (!colZieh_ && (ui_.knopf({ 1590, 940, 290, 56 }, "Doch nicht", 30, MATT * 1.25f) || taste(GLFW_KEY_ESCAPE))) colArt_ = 0;
        return;
    }
    const vec4 r = einpassen({ 380, 90, 1160, 850 }, float(lw_.w()) / float(lw_.h())); const float sk = r.z / float(lw_.w()); const vec2 o(r.x, r.y), blatt = (m - o) / sk;
    ui_.text({ 960, 58 }, col_.empty() ? "Hol dir links ein Foto oder Papier und schneid etwas aus." : "Ziehen: verschieben   Mausrad: Größe   Q und E: drehen", 27, col_.empty() ? GELB : MATT * 1.3f, Links::Mitte);
    ui_.ausschnitt(r); ui_.bild(lwTex_, r);
    int ueber = -1; for (size_t i = 0; i < col_.size(); i++) if (trifft(col_[i].s, blatt)) ueber = int(i);
    if (!ui_.ueber(r)) ueber = -1;
    for (auto& t : col_) { vec2 e[4]; ecken(t.s, e); for (vec2& q : e) q = o + q * sk; if (t.s.spiegel) { std::swap(e[0], e[1]); std::swap(e[3], e[2]); } ui_.bildFrei(t.tex, e, 1.f); }
    if (colWahl_ >= 0 && colWahl_ < int(col_.size())) { vec2 e[4]; ecken(col_[size_t(colWahl_)].s, e); for (int k = 0; k < 4; k++) ui_.linie(o + e[k] * sk, o + e[(k + 1) % 4] * sk, 3, GELB, .8f, 0); }
    ui_.ausschnitt(vec4(0)); ui_.rahmen({ r.x - 5, r.y - 5, r.z + 10, r.w + 10 }, 4, MATT, .7f);
    if (ui_.geklickt() && frei && ui_.ueber(r)) { colWahl_ = ueber; if (ueber >= 0) { colZieh_ = 1; colGriff_ = blatt - col_[size_t(ueber)].s.m; ton_.spiele(Klang::Auswahl, 0, .4f); } }
    if (!ui_.gedrueckt()) colZieh_ = 0;
    if (colWahl_ >= int(col_.size())) colWahl_ = -1;
    if (colWahl_ >= 0) {
        Schnipsel& s = col_[size_t(colWahl_)].s; if (colZieh_) s.m = glm::clamp(blatt - colGriff_, vec2(0), vec2(float(lw_.w()), float(lw_.h())));
        if (ui_.rad() != 0) s.gross = std::clamp(s.gross * (ui_.rad() > 0 ? 1.08f : .926f), 24.f / float(std::max(s.b.w, s.b.h)), 3.f * float(lw_.w()) / float(s.b.w));
        if (e_) s.dreh += (float(e_->halt[GLFW_KEY_E]) - float(e_->halt[GLFW_KEY_Q])) * 1.7f * dt;
    }
    // Links: woraus man schneidet
    ui_.text({ 60, 120 }, "Woraus?", 34, HELL);
    if (ui_.knopf({ 60, 146, 280, 56 }, "Aus einem Foto", 31, GELB)) { albumZurueck_ = Schirm::Collage; fotosLaden(); fotoWahl_ = -1; wechsel(Schirm::Album); return; }
    for (int i = 0; i < MATERIALIEN; i++) { const vec4 f(60 + 150.f * float(i % 2), 240 + 170.f * float(i / 2), 132, 99); const bool ue = ui_.ueber({ f.x, f.y, f.z, 140 }); ui_.bild(matTex_[i], f); ui_.rahmen({ f.x - 3, f.y - 3, f.z + 6, f.w + 6 }, ue ? 5.f : 2.f, ue ? GELB : MATT, .8f); ui_.text({ f.x + 66, f.y + 126 }, materialName(i), 18, ue ? GELB : MATT * 1.2f, Links::Mitte); if (ue && ui_.geklickt() && frei) { colSchneide(material(i)); return; } }
    ui_.text({ 60, 800 }, col_.empty() ? "" : std::to_string(col_.size()) + (col_.size() == 1 ? " Teil liegt lose" : " Teile liegen lose"), 24, MATT * 1.25f);
    // Rechts: was man mit dem gewaehlten Teil macht
    if (colWahl_ >= 0) {
        const size_t i = size_t(colWahl_); auto neuTex = [&](ColTeil& t) { colMuell_.push_back(t.tex); t.tex = fotoTextur(t.s.b); };
        ui_.text({ 1590, 120 }, "Dieses Teil", 34, HELL); float y = 146; auto k = [&](const char* t, vec3 c) { const bool j = ui_.knopf({ 1590, y, 290, 48 }, t, 28, c); y += 58; return j; };
        if (k("Nach vorn", HELL) && i + 1 < col_.size()) { std::swap(col_[i], col_[i + 1]); colWahl_++; } else if (k("Nach hinten", HELL) && i > 0) { std::swap(col_[i], col_[i - 1]); colWahl_--; }
        else if (k("Spiegeln", HELL)) col_[i].s.spiegel = !col_[i].s.spiegel;
        else if (k(("Farbe: " + std::string(filterName(Filter(col_[i].s.filter)))).c_str(), HELL)) { schnipselFilter(col_[i].s, (col_[i].s.filter + 1) % int(Filter::ANZAHL)); neuTex(col_[i]); }
        else if (k("Noch mal dasselbe", HELL)) { ColTeil t; t.s = col_[i].s; t.s.m += vec2(40, 34); t.tex = fotoTextur(t.s.b); col_.push_back(std::move(t)); colWahl_ = int(col_.size()) - 1; }
        else if (k("Wegwerfen", ROT) || taste(GLFW_KEY_DELETE) || taste(GLFW_KEY_BACKSPACE)) { colMuell_.push_back(col_[i].tex); col_.erase(col_.begin() + colWahl_); colWahl_ = -1; }
    }
    if (!col_.empty() && ui_.knopf({ 1590, 866, 290, 56 }, "Alles festkleben", 32, GELB)) colKleben();
    if (ui_.knopf({ 1590, 944, 290, 62 }, "Weitermalen", 36, col_.empty() ? GELB : HELL) || taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_ESCAPE)) { colKleben(); wechsel(Schirm::Atelier); return; }
    ui_.text({ 960, 1052 }, "Festgeklebtes kannst du bemalen und markieren. Rückgängig geht beim Malen mit Z.", 22, MATT, Links::Mitte);
}
