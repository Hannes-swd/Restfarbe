#include "core/Sprache.h"
#include "ui/App.h"
#include <map>
#include "ui/Wissen.h"
#include <GLFW/glfw3.h>
#include <ctime>

static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f);

static size_t utfBytes(const std::string& s, int zeichen) { size_t i = 0; while (i < s.size() && zeichen-- > 0) { i++; while (i < s.size() && (uint8_t(s[i]) & 0xC0) == 0x80) i++; } return i; }
static int utfLen(const std::string& s) { int n = 0; for (char c : s) n += (uint8_t(c) & 0xC0) != 0x80; return n; }

vec4 App::einpassen(vec4 r, float seiten) const { float w = r.z, h = w / seiten; if (h > r.w) { h = r.w; w = h * seiten; } return { r.x + (r.z - w) * .5f, r.y + (r.w - h) * .5f, w, h }; }
void App::bildRahmen(unsigned t, vec4 r, float seiten, bool aktiv) { vec4 b = einpassen(r, seiten); if (t) ui_.bild(t, b); ui_.rahmen({ b.x - 4, b.y - 4, b.z + 8, b.w + 8 }, aktiv ? 7.f : 3.f, aktiv ? GELB : MATT, aktiv ? 1.f : .7f); }
bool App::zurueckKnopf(const char* t) { return ui_.knopf({ 70, 990, 320, 56 }, t, 28, HELL) || taste(GLFW_KEY_ESCAPE); }

// ---------------------------------------------------------------- Titel
void App::sTitel() {
    static const uint32_t F[] = { 0xE2483A, 0xF08A3C, 0xF4C948, 0x7FB65A, 0x3FA79B, 0x4C78C8, 0x8B62B8, 0xE58AA0, 0xF1E9DA }; const char* wort[] = { "R", "e", "s", "t", "f", "a", "r", "b", "e" };
    float x = 150, y = 390; for (int i = 0; i < 9; i++) { float s = 210; vec3 c = hex(F[i]); float dy = 9.f * std::sin(float(i) * 1.9f); ui_.text({ x + 5, y + dy + 6 }, wort[i], s, c * .45f, Links::Links, .8f); ui_.text({ x, y + dy }, wort[i], s, c, Links::Links, 1.f); x += ui_.textBreite(wort[i], s) + 16; }
    ui_.text({ 160, 480 }, "Unterwerk. Jemand hat die Farbe mitgenommen.", 30, HELL);
    float ky = 620; auto k = [&](const char* t, bool an = true) { bool b = ui_.knopf({ 150, ky - 44, 640, 62 }, t, 40, an ? HELL : MATT * .6f, Links::Links, an); ky += 78; return b; };
    if (k("Weiterzeichnen", stand_)) { if (s_.laden(savePath(""))) { sachenNeu(); ton_.spiele(Klang::Bestaetigen); wechsel(Schirm::Welt); for (auto& [id, t] : tex_) r_.dropTexture(t); tex_.clear(); } else hinweis("Der Spielstand lässt sich nicht lesen."); return; }
    if (k(bestaetigen_ == 1 ? "Wirklich? Der alte Stand geht verloren." : "Neu anfangen")) {
        if (stand_ && bestaetigen_ == 0) bestaetigen_ = 1;
        else { for (auto& [id, t] : tex_) r_.dropTexture(t); tex_.clear(); for (int i = 1; i < 10000; i++) { char n[32]; std::snprintf(n, 32, "bild_%04d.rgb", i); if (std::remove(savePath(n).c_str()) != 0) break; } int runde = 0, alt = 1; { std::string t = readText(savePath("stand.txt")); auto zahl = [&](const char* k) { size_t q = t.find(std::string("\n") + k + " "); return q == std::string::npos ? 0 : std::atoi(t.c_str() + q + std::char_traits<char>::length(k) + 2); }; if (zahl("tag") >= 3) { runde = zahl("var runde") + 1; alt = std::max(1, zahl("var dreh")); } } s_.neuerDurchgang(uint32_t(std::time(nullptr)), runde, alt); sachenNeu(); for (auto& [id, t] : tex_) r_.dropTexture(t); tex_.clear(); kette_.clear(); kapitelNeu_ = 0; farbe_ = 0; notizen_.clear(); wechsel(Schirm::Welt); kam_ = s_.ich.pos + vec3(0, 2.1f, 0); if (s_.dialoge.hatKnoten("geschichte", runde && s_.dialoge.hatKnoten("geschichte", "einleitung_neu") ? "einleitung_neu" : "einleitung")) starteGespraech("geschichte", runde && s_.dialoge.hatKnoten("geschichte", "einleitung_neu") ? "einleitung_neu" : "einleitung"); else starteGespraech("erzaehler", "anfang"); }
        return;
    }
    if (k("Optionen")) { vorher_ = Schirm::Titel; wechsel(Schirm::Optionen); }
    if (k("Aufhören")) ende_ = true;
    // Sprache: beide stehen da, die gewaehlte leuchtet
    for (int i = 0; i < 2; i++) { const char* n[2] = { "Deutsch", "English" }; if (ui_.knopf({ 1530 + 180.f * float(i), 976, 160, 58 }, n[i], 32, opt_.sprache == i ? GELB : MATT)) sprachwahl(i); }
}

// ---------------------------------------------------------------- Unterwegs
void App::sHud(float dt) {
    ui_.papier({ 28, 28, 104 + ui_.textBreite(euro(s_.cent), 34), 68 }, DUNKEL, 31, 6); ui_.symbol("muenze", { 64, 62 }, 46, GELB); ui_.text({ 100, 76 }, euro(s_.cent), 34, HELL);
    if (geldZeig_ > 0) { geldZeig_ -= dt; ui_.text({ 146 + ui_.textBreite(euro(s_.cent), 34), 76 }, (geldDiff_ > 0 ? "+" : "") + euro(geldDiff_), 26, geldDiff_ > 0 ? hex(0x9BD37A) : ROT, Links::Links, clamp01(geldZeig_)); }
    if (!s_.satt) { ui_.symbol("suppe", { 62, 124 }, 34, s_.hunger >= 1 ? ROT : MATT); ui_.text({ 94, 134 }, s_.hunger >= 1 ? "Hunger" : "noch nichts gegessen", 20, s_.hunger >= 1 ? ROT : MATT); }
    // Der Tag als Bogen, auf dem Sonne und Mond laufen
    float t = clamp01((s_.stunde - 7.f) / 18.f); auto bog = [](float u) { return vec2(700 + 520 * u, 84 - 46 * std::sin(u * PI)); }; std::vector<vec2> rest, weg; for (int i = 0; i <= 12; i++) { float u = float(i) / 12.f; rest.push_back(bog(u)); if (u <= t) weg.push_back(bog(u)); } weg.push_back(bog(t)); ui_.kurve(rest, 3, MATT * .7f, .6f); if (weg.size() > 2) ui_.kurve(weg, 6, s_.phase() < 2 ? GELB : hex(0x8E9BE0), .9f);
    ui_.symbol(s_.phase() < 2 ? "sonne" : s_.phase() == 2 ? "daemmerung" : "mond", bog(t), 42, s_.phase() < 2 ? GELB : s_.phase() == 2 ? hex(0xF08A3C) : hex(0xC9D2F5)); ui_.papier({ 858, 94, 204, 50 }, DUNKEL, 33, 4); ui_.text({ 876, 127 }, "Tag " + std::to_string(s_.tag), 21, HELL * .85f); ui_.text({ 1046, 130 }, uhrzeit(), 32, GELB, Links::Rechts);
    { float b = ui_.textBreite(s_.rufWort(), 22); ui_.papier({ 1848 - b, 32, b + 44, 46 }, DUNKEL, 35, 5); ui_.text({ 1870, 63 }, s_.rufWort(), 22, HELL * .85f, Links::Rechts); }
    if (s_.spannung() > .1f && !s_.ich.versteckt) ui_.symbol("auge", { 960, 190 }, 40 + 26 * s_.spannung(), glm::mix(MATT, ROT, s_.spannung()));
    if (s_.ich.puste < .98f && s_.ich.tun == Tun::Rennen) { vec2 k = aufSchirm(s_.ich.pos + vec3(-.4f, 2.05f, 0)); ui_.linie(k, k + vec2(110 * s_.ich.puste, 0), 6, HELL, .8f); }
    zeigeZiele();
    // Was gerade geht
    auto m = s_.moeglich(); if (m.size() > 4) m.resize(4); static const int T[] = { GLFW_KEY_E, GLFW_KEY_Q, GLFW_KEY_F, GLFW_KEY_R }; static const char* N[] = { "E", "Q", "F", "R" };
    float ges = 0; for (auto& x : m) ges += ui_.textBreite(x.text, 28) + 130; float x = 960 - ges * .5f; if (!m.empty()) ui_.papier({ x - 24, 962, ges + 20, 76 }, DUNKEL, 77, 9);
    int tun = -1; for (size_t i = 0; i < m.size(); i++) { float b = ui_.textBreite(m[i].text, 28); vec3 c = m[i].wer > 0 && (m[i].tat == Tat::Reden || m[i].tat == Tat::Angebot) ? Figuren::kreide(Wer(m[i].wer)) : HELL; ui_.kreis({ x + 24, 1000 }, 22, 3.5f, c, .9f); ui_.text({ x + 24, 1010 }, N[i], 24, c, Links::Mitte); if (ui_.knopf({ x + 60, 970, b + 12, 58 }, m[i].text, 28, c) || taste(T[i])) tun = int(i); x += b + 130; }
    if (s_.tag == 1 && s_.stunde < 8.6f) { const char* h = "A D laufen    W S Tiefe    Umschalt rennen    E Q F R tun    Tab Skizzenbuch"; float b = ui_.textBreite(h, 22); ui_.papier({ 960 - b * .5f - 24, 896, b + 48, 50 }, DUNKEL, 37, 5); ui_.text({ 960, 930 }, h, 22, HELL * .85f, Links::Mitte); }
    if (s_.var.get("kamera")) { ui_.papier({ 1732, 92, 160, 50 }, DUNKEL, 39, 5); ui_.kreis({ 1762, 117 }, 17, 3, HELL, .9f); ui_.text({ 1762, 125 }, "K", 20, HELL, Links::Mitte); if (ui_.knopf({ 1788, 94, 100, 46 }, "Kamera", 21, HELL) || taste(GLFW_KEY_K)) { starteKamera(); return; } }
    if (tun >= 0) { tat(m[size_t(tun)]); return; }
    if (taste(GLFW_KEY_TAB)) { vorher_ = Schirm::Welt; wechsel(Schirm::Buch); } else if (taste(GLFW_KEY_ESCAPE)) wechsel(Schirm::Pause);
}

// ---------------------------------------------------------------- Reden
void App::rede(const std::string& wer, const std::string& text, float gezeigt, float druck) {
    Wer w = werVonId(wer); bool ich = wer == "ich", erz = w == Wer::ANZAHL; vec3 c = erz ? HELL : ich ? vec3(.95f, .92f, .86f) : Figuren::kreide(w); float br = 900, gr = 34;
    auto l = ui_.umbruch(text, gr, br); float breit = 0; for (auto& z : l) breit = std::max(breit, ui_.textBreite(z, gr)); float hoehe = float(l.size()) * 58 + (erz ? 40.f : 84.f); breit = std::max(breit, 320.f);
    bool links = erz ? true : (ich ? seite_ < 0 : partner_ < 0 && w < Wer::ANZAHL ? s_.leute[int(w)].pos.x < s_.ich.pos.x : seite_ > 0); float x = erz ? 960 - breit * .5f : links ? 130 : 1790 - breit, y = !erz ? 84.f : schirm_ == Schirm::Gespraech && g_.art() == Gespraech::Art::Zeile ? 985.f - hoehe : 90.f;
    ui_.papier({ x - 44, y, breit + 88, hoehe }, DUNKEL, uint32_t(text.size() * 31 + 7), 12); if (!erz) ui_.text({ x, y + 42 }, ich ? "Du" : s_.kennt(w) ? profil(w).name : "Jemand", 21, c * .72f);
    int rest = int(gezeigt); float ty = y + (erz ? 54.f : 96.f); for (auto& z : l) { int n = utfLen(z); if (rest <= 0) break; ui_.text({ x, ty }, rest >= n ? z : z.substr(0, utfBytes(z, rest)), gr, c, Links::Links, druck); rest -= n + 1; ty += 58; }
}

void App::antworten(const std::vector<std::string>& w, const std::vector<char>& an, float y0, int& treffer, const std::vector<std::string>& hin) {
    auto hw = [&](size_t i) { return i < hin.size() && !hin[i].empty(); };
    treffer = -1; std::vector<std::vector<std::string>> z; float h = 0, br = 0; for (auto& t : w) { z.push_back(ui_.umbruch(t, 29, 1180)); h += float(z.back().size()) * 46 + 16 + (hw(z.size() - 1) ? 30 : 0); if (hw(z.size() - 1)) br = std::max(br, ui_.textBreite(hin[z.size() - 1], 21)); for (auto& q : z.back()) br = std::max(br, ui_.textBreite(q, 29)); }
    float y = std::min(y0, 1040 - h), x = 380; ui_.papier({ x - 84, y - 26, br + 160, h + 40 }, DUNKEL, uint32_t(w.size() * 17 + 3), 12);
    for (size_t i = 0; i < w.size(); i++) {
        float zh = float(z[i].size()) * 46 + (hw(i) ? 30 : 0); vec4 r(x - 60, y - 4, br + 110, zh + 8); bool ue = ui_.ueber(r) && an[i]; if (ue) wahl_ = int(i); bool hier = wahl_ == int(i) && an[i]; vec3 c = !an[i] ? MATT * .7f : hier ? GELB : HELL;
        ui_.text({ x - 48, y + 34 }, std::to_string(i + 1), 21, hier ? GELB : MATT); for (size_t k = 0; k < z[i].size(); k++) ui_.text({ x, y + 34 + float(k) * 46 }, z[i][k], 29, c, Links::Links, hier ? 1.f : .9f); if (hw(i)) ui_.text({ x, y + zh - 2 }, hin[i], 21, hier ? hex(0xE8B06A) : MATT * 1.15f); if (hier && !hw(i)) ui_.linie({ x, y + zh - 1 }, { x + ui_.textBreite(z[i].back(), 29), y + zh + 1 }, 4, GELB, .8f);
        if (an[i] && ((ue && ui_.geklickt()) || taste(GLFW_KEY_1 + int(i)))) treffer = int(i); y += zh + 16;
    }
    int n = int(w.size()); if (taste(GLFW_KEY_DOWN) || taste(GLFW_KEY_S)) wahl_ = (wahl_ + 1) % n; if (taste(GLFW_KEY_UP) || taste(GLFW_KEY_W)) wahl_ = (wahl_ + n - 1) % n;
    if ((taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE)) && wahl_ < n && an[size_t(wahl_)] && schirmZeit_ > .15f) treffer = wahl_; if (treffer >= 0) ton_.spiele(Klang::Auswahl, 0, .7f);
}

void App::sGespraech(float dt) {
    if (!thema_.empty()) { float b = ui_.textBreite(thema_, 25); ui_.papier({ 960 - b * .5f - 26, 14, b + 52, 50 }, vec3(.13f, .10f, .07f), uint32_t(thema_.size() * 3), 5); ui_.text({ 960, 48 }, thema_, 25, GELB, Links::Mitte); }
    if (zeigDing_ >= 0) { bool li = partner_ > 0 ? seite_ > 0 : false; float x = li ? 1440.f : 90.f; ui_.papier({ x, 300, 390, 440 }, vec3(.10f, .085f, .125f), 77, 10); ui_.bild(zeigBild_, { x + 15, 310, 360, 360 }); ui_.text({ x + 195, 712 }, dinge()[size_t(zeigDing_)].name, 28, HELL, Links::Mitte); }
    if (const Werk* zb = zeigWerk_ > 0 && zeigDing_ < 0 ? s_.werk(zeigWerk_) : nullptr) { const float x = partner_ > 0 && seite_ > 0 ? 1390.f : 60.f; ui_.papier({ x, 290, 470, 430 }, vec3(.10f, .085f, .125f), 79, 10); bildRahmen(werkTextur(zb->id), { x + 25, 312, 420, 330 }, zb->seiten(), false); ui_.text({ x + 235, 698 }, zb->titel, 26, HELL, Links::Mitte); }
    if (zeigTopf_ > 0 && zeigDing_ < 0) { const float x = partner_ > 0 && seite_ > 0 ? 1440.f : 90.f; ui_.papier({ x, 300, 390, 440 }, vec3(.10f, .085f, .125f), 78, 10); ui_.bild(zeigBild_, { x + 15, 310, 360, 360 }); ui_.text({ x + 195, 712 }, "Von dir gemacht", 28, HELL, Links::Mitte); }
    if (g_.art() == Gespraech::Art::Zeile) {
        const DialogZeile z = g_.zeile(); int n = utfLen(z.text) + 6; bool fertig = gezeigt_ >= float(n); float vor = gezeigt_; gezeigt_ += dt * 46.f;
        sprechen_ = fertig ? 0.f : 1.f; if (!fertig && (silbe_ -= dt) < 0) { static const float TEMPO[] = { .105f, .115f, .080f, .130f, .135f, .095f, .120f, .110f, .095f, .1f, .125f, .075f, .110f, .078f, .128f, .100f, .125f, .090f }; Wer w = werVonId(z.wer); if (w != Wer::Hund) { silbe_ = TEMPO[int(w)] * (.9f + .3f * hashF(uint32_t(gezeigt_ * 10))); static const int ST[] = { 6, 1, 8 }; ton_.murmeln(w > Wer::Ehmke ? ST[int(w) - int(Wer::Zaehler)] : int(w), hashF(uint32_t(vor * 7))); } else silbe_ = .12f; }
        rede(z.wer, z.text, gezeigt_, 1); if (fertig && std::fmod(zeit_, 1.f) < .6f) ui_.symbol("pfeil_rechts", { 1800, 1010 }, 34, MATT);
        if (schirmZeit_ > .12f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER))) { if (!fertig) gezeigt_ = float(n); else { g_.weiter(); gespraechWeiter(); } }
    } else if (g_.art() == Gespraech::Art::Wahl) {
        sprechen_ = 0; const std::string wer = g_.zeile().wer; if (!zuletzt_.empty() && !wer.empty()) rede(wer, zuletzt_, 9999, .85f);
        std::vector<char> an(g_.wahlen().size(), 1); int t; antworten(g_.wahlen(), an, 780, t, g_.hinweise()); if (t >= 0) { g_.waehle(t); zuletzt_.clear(); gespraechWeiter(); }
    } else gespraechWeiter();
}

// ---------------------------------------------------------------- Malen
void App::sPapier() {
    ui_.text({ 960, 190 }, "Worauf?", 52, HELL, Links::Mitte); int nehmen = -1;
    for (int i = 0; i < int(Papier::ANZAHL); i++) {
        const PapierInfo& p = papierInfo(Papier(i)); bool da = s_.papier[i] > 0; float x = 95 + 296.f * float(i), b = 250, h = b * float(p.h) / float(p.w); vec4 r(x, 560 - h, b, h); bool ue = ui_.ueber({ x - 10, 300, b + 20, 420 }) && da;
        ui_.papier({ r.x, r.y - (ue ? 14.f : 0.f), r.z, r.w }, da ? p.farbe : p.farbe * .3f, uint32_t(i + 40), 4, (i - 2) * 1.4f); ui_.text({ x + b * .5f, 620 }, p.name, 28, ue ? GELB : da ? HELL : MATT * .7f, Links::Mitte); ui_.text({ x + b * .5f, 662 }, da ? std::to_string(s_.papier[i]) + " Stück" : "keins da", 21, MATT, Links::Mitte);
        if (da && ((ue && ui_.geklickt() && schirmZeit_ > .15f) || taste(GLFW_KEY_1 + i))) nehmen = i;
    }
    ui_.text({ 960, 800 }, "Karton findest du jeden Morgen. Mehr Papier und Farben gibt es am Werksautomaten beim Tor.", 24, MATT, Links::Mitte);
    if (nehmen >= 0) { colDrin_ = false; lw_.neu(Papier(nehmen), uint32_t(s_.naechsteId * 77 + s_.tag)); leinwandTextur(); titel_.clear(); while (farbe_ < int(s_.farben.size()) && !s_.farben[size_t(farbe_)]) farbe_ = (farbe_ + 1) % int(s_.farben.size()); ton_.spiele(Klang::Blaettern); wechsel(Schirm::Atelier); }
    else if (zurueckKnopf()) wechsel(Schirm::Welt);
}

void App::sGutachten(float dt) {
    (void)dt; vec4 r = einpassen({ 110, 110, 900, 760 }, float(lw_.w()) / float(lw_.h())); ui_.bild(lwTex_, r); ui_.rahmen({ r.x - 5, r.y - 5, r.z + 10, r.w + 10 }, 5, HELL, .8f);
    if (e_) { for (char c : e_->text) if (titel_.size() < 60 && c != '\n') titel_ += c; if (taste(GLFW_KEY_BACKSPACE) && !titel_.empty()) { while (titel_.size() > 1 && (uint8_t(titel_.back()) & 0xC0) == 0x80) titel_.pop_back(); titel_.pop_back(); } }
    ui_.text({ 1090, 170 }, titel_ + (std::fmod(zeit_, 1.f) < .55f ? "_" : ""), 42, GELB); ui_.text({ 1090, 214 }, "Tippe, um den Titel zu ändern.", 20, MATT);
    // Was das Bild ist: je staerker, desto groesser das Wort
    std::vector<std::pair<float, int>> z; for (int i = 0; i < ZUG_ANZAHL; i++) if (gut_.zug[size_t(i)] > .3f) z.push_back({ gut_.zug[size_t(i)], i }); std::sort(z.rbegin(), z.rend()); if (z.size() > 6) z.resize(6); float x = 1090, y = 320;
    for (auto& [s, i] : z) { static const std::map<int, uint32_t> C = { {Z_rot,0xE2483A},{Z_orange,0xF08A3C},{Z_gelb,0xF4C948},{Z_gruen,0x7FB65A},{Z_blau,0x6F97E0},{Z_violett,0xA97FD6},{Z_warm,0xEFA070},{Z_kalt,0x9CC4E8} }; float g = 24 + 40 * s, b = ui_.textBreite(zugWort(i), g); if (x + b > 1840) { x = 1090; y += 78; } ui_.text({ x, y }, zugWort(i), g, C.count(i) ? hex(C.at(i)) : HELL); x += b + 34; }
    y += 96; for (auto& n : gut_.notizen) { y += ui_.absatz({ 1090, y }, n, 27, 740, vec3(.82f, .78f, .74f)) + 14; if (y > 850) break; }
    if (ui_.knopf({ 1090, 910, 380, 66 }, "Behalten", 44, GELB) || taste(GLFW_KEY_ENTER)) { while (!titel_.empty() && titel_.back() == ' ') titel_.pop_back(); neuesWerk_ = s_.fertig(lw_, titel_); if (colDrin_) { s_.erlebnis("collage", neuesWerk_); colDrin_ = false; } ton_.spiele(Klang::Bestaetigen); if (nachtWand_ >= 0) wandFertig(); else if (malort_ >= 0) malortFertig(); wechsel(Schirm::Welt); }
    if (ui_.knopf({ 1480, 916, 180, 56 }, "Weitermalen", 28, HELL) || taste(GLFW_KEY_ESCAPE)) wechsel(Schirm::Atelier);
}

// ---------------------------------------------------------------- Ein Bild aussuchen
void App::sBildWahl() {
    std::vector<int> ids; for (auto it = s_.werke.rbegin(); it != s_.werke.rend(); ++it) if (it->status == WerkStatus::Eigen || (it->status == WerkStatus::Ausgelegt && zweck_ != Zweck::Auslegen)) ids.push_back(it->id);
    bool amWagen = s_.raum() == Raum::Stadt || (s_.wagen && std::abs(s_.wagenX - s_.ich.pos.x) < 2.6f); size_t platz = amWagen ? 6 : 3; if (zweck_ == Zweck::Haengen) { platz = 8; for (auto& w : s_.werke) platz -= w.status == WerkStatus::Wand && w.an < 0; } const bool mehrere = zweck_ == Zweck::Auslegen || zweck_ == Zweck::Haengen; const char* T = zweck_ == Zweck::Drucken ? "Welches Bild kommt auf die Postkarte?" : zweck_ == Zweck::Leihen ? "Welches Bild leihst du aus?" : zweck_ == Zweck::Versteigern ? "Welches Bild versteigerst du?" : zweck_ == Zweck::Brett ? "Welches Bild gibst du am Brett ab?" : zweck_ == Zweck::Haengen ? "Was hängst du in Halle Rot auf?" : zweck_ == Zweck::Zeigen ? "Welches Bild zeigst du?" : zweck_ == Zweck::Schenken ? "Welches Bild verschenkst du?" : zweck_ == Zweck::Liefern ? "Welches Bild lieferst du ab?" : amWagen ? "Was hängt am Wagen?" : "Was liegt auf der Decke?"; ui_.text({ 120, 110 }, T, 44, HELL);
    std::vector<Wunsch> wu; if (zweck_ == Zweck::Liefern) { std::string t; wu = s_.auftragWuensche(Wer(lieferWer_), &t); ui_.text({ 120, 156 }, t, 24, Figuren::kreide(Wer(lieferWer_))); }
    if (zweck_ == Zweck::Brett) if (int n = s_.var.get("brett_bild")) { wu = leseWuensche(vorlagen()[size_t(n - 1)].wunsch); ui_.text({ 120, 156 }, vorlagen()[size_t(n - 1)].text, 24, Figuren::kreide(vorlagen()[size_t(n - 1)].wer)); }
    if (zweck_ == Zweck::Drucken) ui_.text({ 120, 156 }, "Das Bild behältst du. Die Karten verkaufen sich fünf Tage lang von selbst.", 24, MATT * 1.25f);
    if (zweck_ == Zweck::Leihen) ui_.text({ 120, 156 }, "Es bleibt dein Bild und bringt jeden Morgen etwas Geld, sechs Tage lang.", 24, MATT * 1.25f);
    int reihen = (int(ids.size()) + 4) / 5; if (ui_.rad() != 0) scroll_ = std::clamp(scroll_ - int(ui_.rad()), 0, std::max(0, reihen - 2)); int klick = -1;
    for (int i = scroll_ * 5; i < std::min(int(ids.size()), scroll_ * 5 + 10); i++) {
        const Werk& b = *s_.werk(ids[size_t(i)]); int k = i - scroll_ * 5; vec4 r(120 + 345.f * float(k % 5), 210 + 372.f * float(k / 5), 300, 236); bool an = std::find(gewaehlt_.begin(), gewaehlt_.end(), b.id) != gewaehlt_.end(), ue = ui_.ueber({ r.x - 8, r.y - 8, r.z + 16, r.w + 80 });
        bildRahmen(werkTextur(b.id), r, b.seiten(), an || ue); ui_.text({ r.x + 150, r.y + 280 }, b.titel, 23, ue ? GELB : HELL, Links::Mitte); if (s_.haengt(b.id)) { ui_.papier({ r.x + 4, r.y + 4, 236, 36 }, DUNKEL, uint32_t(b.id), 3); ui_.text({ r.x + 122, r.y + 30 }, "hängt im Atelier", 21, hex(0x9BD37A), Links::Mitte); } if (zweck_ == Zweck::Liefern || zweck_ == Zweck::Brett) { bool ok = pruefeAuftrag(b.g, wu).erfuellt; ui_.symbol(ok ? "haken" : "kreuz", { r.x + 276, r.y + 24 }, 40, ok ? hex(0x9BD37A) : ROT); }
        if (zweck_ == Zweck::Auslegen && an) { bool akt = preisFeld_ == b.id; std::string t = b.wunschCent ? euro(b.wunschCent) : "Angebote"; vec4 pr(r.x + 40, r.y + 290, 220, 46); ui_.papier(pr, vec3(.93f, .85f, .62f), uint32_t(b.id), 4); ui_.text({ r.x + 150, r.y + 323 }, akt && !preisText_.empty() ? preisText_ + "_ €" : t, 25, vec3(.12f, .08f, .10f), Links::Mitte); if (akt) ui_.rahmen(pr, 4, GELB); if (ui_.ueber(pr)) { ue = false; if (ui_.geklickt()) { preisFeld_ = b.id; preisText_.clear(); } } }
        if (ue && ui_.geklickt() && schirmZeit_ > .15f) klick = b.id;
    }
    if (reihen > 2) ui_.text({ 1800, 1020 }, "Mausrad: mehr Bilder", 21, MATT, Links::Rechts);
    auto fertig = [&](int erg) { if (imGespraech_) fertigAktion(erg); else wechsel(Schirm::Welt); };
    if (zweck_ == Zweck::Auslegen) { ui_.text({ 120, 160 }, "Klick ein Bild an und tipp deinen Preis. 0 heißt: Die Leute machen ein Angebot.", 25, MATT * 1.25f); if (Werk* b = s_.werk(preisFeld_); b && e_) { bool neu = false; for (char c : e_->text) if (((c >= '0' && c <= '9') || (c == ',' && preisText_.find(',') == std::string::npos)) && preisText_.size() < 6) { preisText_ += c; neu = true; } if (taste(GLFW_KEY_BACKSPACE)) { if (!preisText_.empty()) preisText_.pop_back(); neu = true; } if (neu) { std::string t = preisText_; std::replace(t.begin(), t.end(), ',', '.'); b->wunschCent = int(std::atof(t.c_str()) * 100 + .5); } } }
    if (klick >= 0) {
        ton_.spiele(Klang::Blaettern); if (mehrere) { auto it = std::find(gewaehlt_.begin(), gewaehlt_.end(), klick); if (it != gewaehlt_.end()) gewaehlt_.erase(it); else if (gewaehlt_.size() < platz) { gewaehlt_.push_back(klick); preisFeld_ = klick; preisText_.clear(); if (Werk* b = s_.werk(klick); b && !b->wunschCent) b->wunschCent = s_.preisVorschlag(*b); } }
        else if (zweck_ == Zweck::Zeigen) { Wer w = Wer(partner_ > 0 ? partner_ : 1); reaktion_ = s_.reagiere(w, *s_.werk(klick), uint32_t(klick * 31 + s_.tag * 7 + int(zeit_))); handel_ = s_.handelStart(w, klick); handelText_.clear(); handelEnde_ = -1; preis_ = handel_.angebot * 5 / 4; preisText_.clear(); wechsel(Schirm::Handel); return; }
        else if (zweck_ == Zweck::Leihen) { bool ok = s_.leihe(Wer(lieferWer_), klick); hinweis(ok ? "Es hängt jetzt hier an der Wand." : "Dieses Bild will hier niemand haben.", ok ? hex(0x9BD37A) : ROT); fertig(1); return; }
        else if (zweck_ == Zweck::Drucken) { s_.drucke(klick); ereignisse(); const bool ok = s_.var.get("druck_rest") > 0; if (ok) s_.sagt(Wer::Pohl, "handel_ja"); hinweis(ok ? "Gedruckt. Das Geld kommt jeden Morgen." : "Das kostet 8 €. So viel hast du nicht.", ok ? hex(0x9BD37A) : ROT); wechsel(Schirm::Welt); return; }
        else if (zweck_ == Zweck::Brett) { bool ok = s_.liefereBrett(klick).erfuellt; ereignisse(); if (!ok) { hinweis("Das passt nicht zum Zettel.", ROT); return; } fertig(1); return; }
        else if (zweck_ == Zweck::Versteigern) { auktion_ = s_.auktionStart(klick); aukText_ = "Alle sind da. Erzähl ihnen, was an dem Bild gut ist."; wechsel(Schirm::Auktion); return; }
        else if (zweck_ == Zweck::Schenken) { std::string t = s_.werk(klick)->titel; s_.verschenke(Wer(partner_ > 0 ? partner_ : 1), klick); hinweis("„" + t + "“ verschenkt."); ton_.spiele(Klang::Freude, 0, .6f); fertig(1); return; }
        else { bool ok = s_.liefere(Wer(lieferWer_), klick).erfuellt; ereignisse(); fertig(ok ? 1 : 0); return; }
    }
    if (mehrere && ui_.knopf({ 1420, 985, 420, 64 }, std::string(zweck_ == Zweck::Haengen ? "Aufhängen (" : "Hinlegen (") + std::to_string(gewaehlt_.size()) + " von " + std::to_string(platz) + ")", 34, GELB, Links::Rechts, !gewaehlt_.empty())) { if (zweck_ == Zweck::Haengen) { s_.einpacken(); for (int id : gewaehlt_) if (Werk* b = s_.werk(id)) { b->status = WerkStatus::Wand; b->an = -1; } s_.setzeVars(); ton_.spiele(Klang::Bestaetigen); } else s_.auslegen(gewaehlt_); preisFeld_ = -1; fertig(1); return; }
    if (zurueckKnopf("Doch nicht")) fertig(zweck_ == Zweck::Liefern ? 2 : 0);
}

void App::sHandel() {
    Wer w = Wer(handel_.wer); const Werk* b = s_.werk(handel_.werk); const char* id = profil(w).id;
    auto spruch = [&](const char* a) { std::string t = s_.dialoge.spruch(id, a, uint32_t(handel_.werk * 13 + handel_.runde * 7 + s_.tag)); if (size_t p = t.find("{preis}"); p != std::string::npos) { std::string e = euro(handel_.angebot); if (t.compare(p + 7, 4, " €") == 0) t.replace(p, 11, e); else t.replace(p, 7, e); } return t; };
    bool will = handel_.angebot > 0 && reaktion_.gefallen > -.18f && reaktion_.art != "bild_nichts" && reaktion_.art != "bild_faul" && reaktion_.art != "bild_kopie";
    if (handelText_.empty()) handelText_ = reaktion_.text + (will ? " " + (handel_.zuarm ? spruch("handel_zuarm") + " " : std::string()) + spruch("handel_angebot") : handel_.satt ? " " + s_.sattSatz(w) : "");
    if (b) { vec4 r = seite_ > 0 ? vec4(1330, 330, 470, 370) : vec4(120, 330, 470, 370); bildRahmen(werkTextur(b->id), r, b->seiten(), false); }
    s_.leute[int(w)].miene = reaktion_.gefallen > .42f ? Miene::Staunen : reaktion_.gefallen > .1f ? Miene::Froh : Miene::Skeptisch; rede(handelText_.rfind("Du ", 0) == 0 ? "erzaehler" : id, handelText_, schirmZeit_ * 60 + (handel_.runde || handelEnde_ >= 0 ? 999.f : 0.f), 1);
    auto schluss = [&](int erg) { Person& p = s_.leute[int(w)]; p.modus = Person::Plan; p.angebotWerk = -1; ereignisse(); if (imGespraech_) fertigAktion(erg); else { partner_ = -1; wechsel(Schirm::Welt); } };
    if (handelEnde_ >= 0) { if (schirmZeit_ > .25f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER))) schluss(handelEnde_); return; }
    if (!will) { std::vector<std::string> t{ "Dann geschenkt.", "Ich packe es wieder ein." }; int k; antworten(t, { 1, 1 }, 760, k, { "Du bekommst nichts, aber die Person freut sich vielleicht.", "" }); if (k == 1) schluss(0); if (k == 0) { s_.verschenke(w, handel_.werk); handelText_ = spruch("handel_geschenk"); handelEnde_ = 2; schirmZeit_ = 0; } return; }
    // Richtig verhandeln: eigene Zahl eintippen, die Geduld im Blick behalten
    const int a = handel_.angebot; preis_ = std::clamp(preis_, 10, 99900); ui_.papier({ 330, 690, 1260, 340 }, DUNKEL, 63, 12);
    ui_.text({ 390, 750 }, "Angebot", 24, MATT); ui_.text({ 390, 810 }, euro(a), 52, GELB); ui_.text({ 700, 738 }, "Dein Preis (tippen)", 24, MATT);
    if (e_) { bool neu = false; for (char c : e_->text) if (((c >= '0' && c <= '9') || (c == ',' && preisText_.find(',') == std::string::npos)) && preisText_.size() < 6) { preisText_ += c; neu = true; } if (taste(GLFW_KEY_BACKSPACE)) { if (!preisText_.empty()) preisText_.pop_back(); neu = !preisText_.empty(); } if (neu) { std::string t = preisText_; std::replace(t.begin(), t.end(), ',', '.'); preis_ = int(std::atof(t.c_str()) * 100 + .5); } }
    int schritt = preis_ < 500 ? 25 : preis_ < 3000 ? 100 : 500; float rad = ui_.rad(); bool minus = ui_.knopf({ 700, 770, 50, 60 }, "-", 50, HELL) || taste(GLFW_KEY_LEFT) || rad < 0, plus = ui_.knopf({ 1040, 770, 50, 60 }, "+", 50, HELL) || taste(GLFW_KEY_RIGHT) || rad > 0; if (minus || plus) { preis_ = std::max(10, preis_ + (plus ? schritt : -schritt)); preisText_.clear(); }
    ui_.text({ 895, 814 }, preisText_.empty() ? euro(preis_) : preisText_ + "_ €", 56, HELL, Links::Mitte);
    ui_.text({ 1180, 750 }, handel_.letztes ? "Letztes Angebot!" : "Geduld", 24, handel_.letztes ? ROT : MATT); int ged = std::clamp(int(std::ceil(handel_.geduld * 5)), 0, 8); for (int i = 0; i < 6; i++) ui_.linie({ 1190 + 34.f * float(i), 812 }, { 1200 + 34.f * float(i), 772 }, 14, i < ged ? glm::mix(ROT, hex(0x9BD37A), clamp01(float(ged) / 5.f)) : MATT * .35f, .9f);
    int tun = -1; if (ui_.knopf({ 390, 850, 520, 56 }, preis_ <= a ? "Für " + euro(preis_) + " verkaufen" : euro(preis_) + " verlangen", 34, GELB) || taste(GLFW_KEY_ENTER)) tun = 0; if (ui_.knopf({ 980, 850, 540, 56 }, "Angebot annehmen: " + euro(a), 34, HELL) || taste(GLFW_KEY_E)) tun = 1;
    if (ui_.knopf({ 390, 930, 400, 50 }, "Bild erklären", 28, handel_.erklaert ? MATT * .6f : HELL, Links::Links, !handel_.erklaert)) tun = 2; if (ui_.knopf({ 800, 930, 300, 50 }, "Verschenken", 28, HELL)) tun = 3; if (ui_.knopf({ 1140, 930, 400, 50 }, "Nicht verkaufen", 28, HELL) || taste(GLFW_KEY_ESCAPE)) tun = 4;
    if (tun < 0 || schirmZeit_ < .2f) return; int f = tun == 1 ? a : preis_; preisText_.clear();
    if (tun == 4) { schluss(0); return; }
    if (tun == 2) handelText_ = s_.erklaere(handel_);
    else if (tun == 3) { s_.verschenke(w, handel_.werk); handelText_ = spruch("handel_geschenk"); handelEnde_ = 2; ton_.spiele(Klang::Freude, 0, .6f); }
    else if (f < a) { handelText_ = spruch("handel_billiger"); s_.verkaufe(w, handel_.werk, f); handelEnde_ = 1; }
    else { int vor = a; HandelAntwort r = s_.fordere(handel_, f); if (r == HandelAntwort::Ja) { handelText_ = spruch("handel_ja"); s_.verkaufe(w, handel_.werk, handel_.angebot); handelEnde_ = 1; } else if (r == HandelAntwort::Nein) { handelText_ = handel_.angebot > vor ? s_.teuerSatz(w, f) + " Aber " + euro(handel_.angebot) + " gehen." : s_.teuerSatz(w, f) + " Ich bleibe bei " + euro(handel_.angebot) + "."; } else { handelText_ = spruch("handel_beleidigt"); s_.vertrauenPlus(w, -5); handelEnde_ = 3; } }
    schirmZeit_ = 0;

}

// ---------------------------------------------------------------- Kaufen
void App::sAutomat() {
    ui_.papier({ 380, 50, 1160, 910 }, hex(0x2A2138), 5, 10); ui_.schraffur({ 400, 70, 1120, 870 }, hex(0x5A4684), 82, 17, 9, .5f); ui_.rahmen({ 392, 62, 1136, 886 }, 9, hex(0xA98BD8), .9f); ui_.papier({ 640, 84, 640, 74 }, hex(0x17131F), 8, 5); ui_.text({ 960, 138 }, "WERKSAUTOMAT  HALLE 3", 34, GELB, Links::Mitte);
    const auto& F = farbtoene(); auto kauf = [&](int preis) { if (!s_.kaufe(preis)) { hinweis("Dafür reicht es nicht."); ton_.spiele(Klang::Verlust, 0, .4f); return false; } ton_.spiele(Klang::Automat); return true; };
    for (size_t i = 0; i < F.size(); i++) { float x = 440 + 180.f * float(i % 6), y = 190 + 178.f * float(i / 6); vec4 r(x, y, 160, 160); bool da = s_.farben[i] != 0, ue = ui_.ueber(r) && !da; ui_.papier(r, hex(0x14101C), uint32_t(i + 90), 3); ui_.rahmen(r, ue ? 6.f : 3.f, ue ? GELB : MATT, .7f); vec3 c = da ? F[i].farbe * .35f : F[i].farbe; ui_.linie({ x + 38, y + 88 }, { x + 122, y + 42 }, 34, c * .7f, 1); ui_.linie({ x + 40, y + 80 }, { x + 122, y + 36 }, 20, c, 1); ui_.text({ x + 80, y + 122 }, F[i].name, 16, da ? MATT * .7f : HELL, Links::Mitte); ui_.text({ x + 80, y + 148 }, da ? "hast du" : euro(F[i].preisCent), 19, da ? MATT * .7f : GELB, Links::Mitte); if (ue && ui_.geklickt() && kauf(F[i].preisCent)) { s_.farben[i] = 1; farbe_ = int(i); ereignisse(); moment("kreide", F[i].name, "Eine neue Farbe.", 1, F[i].farbe); return; } }
    struct Ding { std::string n; const char* sy; int preis; int art; int nr; }; std::vector<Ding> D; for (int i = 1; i < int(Papier::ANZAHL); i++) D.push_back({ papierInfo(Papier(i)).name, "papier", papierInfo(Papier(i)).preisCent, 0, i }); D.push_back({ "Pinsel", "pinsel", 700, 1, int(Werkzeug::Pinsel) }); D.push_back({ "Radierer", "radierer", 200, 1, int(Werkzeug::Radierer) }); D.push_back({ "Erbsensuppe", "suppe", 150, 2, 0 }); D.push_back({ "Palette", "kreide", 1200, 3, 0 }); D.push_back({ "Kamera", "kamera", 1500, 4, 0 }); D.push_back({ "Marker", "marker", 400, 1, int(Werkzeug::Marker) }); D.push_back({ "Schere und Kleber", "schere", 2500, 5, 3 }); D.push_back({ "Sprühdose", "spray", 900, 6, 2 });
    for (size_t i = 0; i < D.size(); i++) { const float x = 426 + 153.f * float(i % 7), y = 546 + 142.f * float(i / 7); auto& d = D[i]; const vec4 r(x, y, 146, 134); const char* neu = d.art == 5 ? "schere" : "spray"; const bool zu = d.art >= 5 && s_.kapitel() < d.nr; bool da = (d.art == 1 && s_.werkzeug[d.nr]) || (d.art == 2 && s_.satt) || (d.art == 3 && s_.palette) || (d.art == 4 && s_.var.get("kamera")) || (d.art >= 5 && s_.var.get(neu)), ue = ui_.ueber(r) && !da && !zu; ui_.papier(r, hex(0x14101C), uint32_t(i + 190), 3); ui_.rahmen(r, ue ? 6.f : 3.f, ue ? GELB : MATT, .7f); ui_.symbol(d.sy, { x + 73, y + 46 }, 52, da || zu ? MATT * .6f : d.art == 0 ? glm::mix(papierInfo(Papier(d.nr)).farbe, vec3(.8f), .25f) : HELL); ui_.text({ x + 73, y + 96 }, d.n, std::min(18.f, 18.f * 134.f / std::max(1.f, ui_.textBreite(d.n, 18))), da || zu ? MATT * .7f : HELL, Links::Mitte); ui_.text({ x + 73, y + 123 }, zu && !da ? "ab Kapitel " + std::to_string(d.nr) : da ? std::string(d.art == 2 ? "satt" : "hast du") : euro(d.preis), 19, da ? MATT * .7f : GELB, Links::Mitte); if (ue && ui_.geklickt() && kauf(d.preis)) { if (d.art == 0) s_.papier[d.nr]++; else if (d.art == 1) s_.werkzeug[d.nr] = true; else if (d.art == 3) s_.palette = true; else if (d.art == 4) s_.var.set("kamera", 1); else if (d.art >= 5) s_.var.set(neu, 1); else { s_.satt = true; s_.hunger = 0; s_.var.set("gegessen", 1); } s_.setzeVars(); ereignisse(); moment(d.art == 0 ? "papier" : d.art == 1 ? d.sy : d.art == 2 ? "suppe" : d.art == 4 ? "kamera" : d.art == 5 ? "schere" : d.art == 6 ? "spraydose" : "palette", d.n, d.art == 0 ? "Besseres Papier macht Bilder wertvoller." : d.art == 1 ? "Ein neues Werkzeug zum Malen." : d.art == 2 ? "Warm. Du bist satt für heute." : d.art == 5 ? "Beim Malen steht jetzt unten links „Kleben“. Schneid Fotos und Papier aus und kleb sie übereinander." : d.art == 6 ? "Nachts ab 21 Uhr kannst du freie Wände besprühen. Lass dich nicht erwischen." : d.art == 4 ? "Drück draußen K. Deine Fotos kannst du beim Malen nachzeichnen." : "Jetzt kannst du beim Malen eigene Farben mischen.", 1); return; } }
    ui_.symbol("muenze", { 850, 868 }, 46, GELB); ui_.text({ 890, 882 }, euro(s_.cent), 36, HELL); geldZeig_ = 0; if (zurueckKnopf("Weggehen")) wechsel(Schirm::Welt);
}

void App::sKleidung() {      // links stehst du in den Sachen, rechts suchst du aus
    const auto& T = kleiderListe(); if (kWahl_ < 0 || kWahl_ >= int(T.size())) kWahl_ = s_.kleidung;
    auto hat = [&](const KleidTeil& t) { return t.hut ? s_.hutHat[t.nr] : s_.kleidungHat[t.nr]; };
    auto farbeVon = [&](const KleidTeil& t) { return t.hut ? s_.hutFarbe[t.nr] : s_.kleidFarbe[t.nr]; };
    auto probiere = [&](int i) { const KleidTeil& t = T[size_t(i)]; kWahl_ = i; (t.hut ? probeHut_ : probeKleid_) = t.nr; (t.hut ? probeHF_ : probeKF_) = farbeVon(t); };
    if (probeKleid_ < 0) { probeKleid_ = s_.kleidung; probeKF_ = s_.kleidFarbe[s_.kleidung]; } if (probeHut_ < 0) { probeHut_ = s_.hut; probeHF_ = s_.hutFarbe[s_.hut]; }
    if (T[size_t(kWahl_)].nr != (T[size_t(kWahl_)].hut ? probeHut_ : probeKleid_)) probiere(kWahl_);
    if (e_) { bool l = e_->halt[GLFW_KEY_A] || e_->halt[GLFW_KEY_LEFT], r = e_->halt[GLFW_KEY_D] || e_->halt[GLFW_KEY_RIGHT]; probeDreh_ += (float(r) - float(l)) * 150.f * bildDt_; }
    ui_.papier({ 1080, 40, 800, 1000 }, DUNKEL, 21, 12); ui_.text({ 1130, 108 }, "Anprobieren", 42, Figuren::kreide(Wer::Nilay)); ui_.text({ 1830, 108 }, euro(s_.cent), 30, GELB, Links::Rechts);
    float y = 172;
    for (int i = 0; i < int(T.size()); i++) {
        const KleidTeil& t = T[size_t(i)]; if (t.hut && t.nr == 0) y += 16; bool an = (t.hut ? s_.hut : s_.kleidung) == t.nr, wahl = i == kWahl_, da = hat(t); bool ue = ui_.ueber({ 1120, y - 32, 720, 46 });
        if (wahl) ui_.linie({ 1130, y + 10 }, { 1130 + ui_.textBreite(t.name, 29), y + 12 }, 4, GELB, .8f);
        ui_.text({ 1130, y }, t.name, 29, wahl ? GELB : ue ? HELL : HELL * .82f); ui_.text({ 1830, y }, an ? "trägst du" : da ? "gehört dir" : euro(t.preis), 24, da ? MATT : GELB, Links::Rechts);
        if (ue && ui_.geklickt() && schirmZeit_ > .15f) { probiere(i); ton_.spiele(Klang::Auswahl); } y += 50;
    }
    const KleidTeil& t = T[size_t(kWahl_)]; int& f = t.hut ? probeHF_ : probeKF_; const bool da = hat(t), leer = t.hut && t.nr == 0; y += 14; ui_.text({ 1130, y }, t.text, 24, HELL * .85f);
    if (t.mag != Wer::Ich) ui_.text({ 1130, y + 34 }, s_.kennt(t.mag) ? std::string(profil(t.mag).name) + " mag das und zahlt dir darin mehr." : "Jemand im Viertel mag das besonders.", 22, s_.kennt(t.mag) ? Figuren::kreide(t.mag) : MATT);
    if (!leer) for (int i = 0; i < STOFFFARBEN; i++) {      // Farbtopf
        vec2 m(1160 + 82 * float(i), y + 92); vec3 c = i ? stoffFarbe(i) : stoffUrton(t.hut, t.nr); ui_.scheibe(m, 25, c); ui_.kreis(m, 32, f == i ? 5.f : 2.f, f == i ? GELB : MATT * .6f);
        if (ui_.ueber({ m.x - 34, m.y - 34, 68, 68 }) && ui_.geklickt()) { f = i; ton_.spiele(Klang::Auswahl); }
    }
    y += 176; const bool an = (t.hut ? s_.hut : s_.kleidung) == t.nr, neuFarbe = da && !leer && f != farbeVon(t); int preis = da ? (neuFarbe ? 500 : 0) : t.preis; std::string was = !da ? "Kaufen: " + euro(preis) : neuFarbe ? "Färben: " + euro(preis) : an ? "Trägst du schon" : "Anziehen";
    auto nimm = [&](bool zahlt) { s_.nimmKleid(t.hut, t.nr, f, zahlt); ereignisse(); };
    if (ui_.knopf({ 1120, y - 40, 340, 60 }, was, 34, da && an && !neuFarbe ? MATT : GELB, Links::Links, !(da && an && !neuFarbe)) && schirmZeit_ > .15f) {
        if (preis && !s_.kaufe(preis)) hinweis("Dafür reicht es nicht.");
        else { nimm(true); ton_.spiele(Klang::Bestaetigen); if (preis) { moment("", t.name, neuFarbe ? "Frisch gefärbt. Die Finger sind auch bunt." : "Gehört jetzt dir. Steht dir gut."); mo_.danach = Schirm::Kleidung; return; } }
    }
    if (!da && s_.raum() == Raum::Laden && ui_.knopf({ 1500, y - 40, 340, 60 }, "Ohne zu zahlen mitnehmen", 25, MATT)) { nimm(false); hinweis("Niemand hat es gesehen. Aber Nilay zählt jeden Abend nach."); }
    ui_.text({ 480, 1020 }, "A D  drehen", 24, HELL * .8f, Links::Mitte);
    if (zurueckKnopf("Fertig")) { probeKleid_ = probeHut_ = -1; if (imGespraech_) fertigAktion(1); else wechsel(Schirm::Welt); }
}

void App::sWagen() {
    struct P { const char* n; float x; }; static const P O[] = { { "Bahnbogen", -46.5f }, { "vor dem Mietshaus", -31 }, { "neben der Wäscherei", -9.5f }, { "am Werktor", 19.5f }, { "Schrottplatz", 47 }, { "am Kanal", 63 } };
    ui_.papier({ 84, 96, 950, 740 }, DUNKEL, 41, 11); ui_.papier({ 1052, 270, 760, 370 }, DUNKEL, 43, 11); ui_.symbol("wagen", { 200, 190 }, 150, GELB); ui_.text({ 330, 200 }, "Dein Wagen", 54, HELL); ui_.text({ 130, 330 }, "Schieben kostet eine Stunde. Er bleibt stehen, bis du ihn wieder bewegst.", 25, MATT); float y = 410;
    for (auto& o : O) { bool hier = std::abs(o.x - s_.wagenX) < 1; if (hier) ui_.text({ 130, y }, std::string(o.n) + " (hier)", 34, GELB); else if (ui_.knopf({ 130, y - 38, 620, 56 }, o.n, 34, HELL)) { s_.einpacken(); s_.wagenX = o.x; s_.ich.pos.x = o.x - 1.8f; s_.stunde = std::min(24.6f, s_.stunde + 1); kam_.x = o.x; wechsel(Schirm::Welt); return; } y += 72; }
    ui_.text({ 1090, 330 }, "Ausbauen", 40, HELL); auto bau = [&](int st, const char* n, const char* t, int preis, float yy) { bool hat = s_.wagenAusbau >= st, geht = s_.wagenAusbau == st - 1; ui_.text({ 1090, yy + 40 }, t, 22, MATT); if (hat) ui_.text({ 1090, yy }, std::string(n) + "  ist dran", 32, GELB); else if (ui_.knopf({ 1090, yy - 38, 700, 56 }, std::string(n) + "  " + euro(preis), 32, HELL, Links::Links, geht)) { if (s_.kaufe(preis)) { int alt = s_.wagenAusbau; s_.wagenAusbau = st; s_.ruf = std::min(100.f, s_.ruf + 4); ereignisse(); moment(st == 1 ? "lichterkette" : "schild", n, st == 1 ? "Jetzt leuchtet dein Wagen. Mehr Leute kennen dich." : "Bunt und mit Namen. Mehr Leute kennen dich.", 2); mo_.alt = alt; } else hinweis("Dafür reicht es nicht."); } };
    bau(1, "Lichterkette", "Man sieht dich auch nachts.", 2500, 420); bau(2, "Bemalung und Schild", "Damit klar ist, wem er gehört.", 4500, 560); if (zurueckKnopf()) wechsel(Schirm::Welt);
}

// ---------------------------------------------------------------- Skizzenbuch
void App::sBuch(float dt) {
    (void)dt; static const char* S[] = { "Leute", "Mappe", "Zettel", "Tagebuch" }; float x = 120; for (int i = 0; i < 4; i++) { float b = ui_.textBreite(S[i], 46); if (ui_.knopf({ x, 40, b + 10, 66 }, S[i], 46, buchSeite_ == i ? GELB : MATT)) { buchSeite_ = i; buchWahl_ = -1; scroll_ = 0; ton_.spiele(Klang::Blaettern); } x += b + 80; }
    if (taste(GLFW_KEY_RIGHT) || taste(GLFW_KEY_D)) { buchSeite_ = (buchSeite_ + 1) % 4; buchWahl_ = -1; } if (taste(GLFW_KEY_LEFT) || taste(GLFW_KEY_A)) { buchSeite_ = (buchSeite_ + 3) % 4; buchWahl_ = -1; }
    if (buchSeite_ == 0) seiteFaeden(); else if (buchSeite_ == 1) seiteMappe(); else if (buchSeite_ == 2) seiteZettel(); else seiteTagebuch(); if (zurueckKnopf("Zuklappen") || taste(GLFW_KEY_TAB)) wechsel(Schirm::Welt);
}

void App::seiteFaeden() {      // nach Orten sortiert: so sieht man gleich, wo jemand zu finden ist. Faeden nur bei dem, den man anschaut
    struct Gruppe { const char* n; vec4 r; std::vector<Wer> w; }; const bool stadt = s_.var.get("war_stadt") != 0;
    std::vector<Gruppe> G = { { "Im Mietshaus", { 90, 130, 566, 400 }, { Wer::Brzoska, Wer::Juri } }, { "Wäscherei und Schrottplatz", { 674, 130, 566, 400 }, { Wer::Nilay, Wer::Tomek } }, { "Werktor und Kanal", { 90, 548, 500, 400 }, { Wer::Adomeit, Wer::Wuttke, Wer::Kiki } }, { "Hinter der Brücke", { 608, 548, 632, 400 }, { Wer::Sandmann } } };
    if (stadt) for (Wer w : { Wer::Vogt, Wer::Quint, Wer::Pohl, Wer::Mara, Wer::Ehmke }) G[3].w.push_back(w);
    vec2 P[WER_ANZAHL]{}; float R[WER_ANZAHL]{}, B[WER_ANZAHL]{}; bool E[WER_ANZAHL]{}; P[0] = { 1150, 72 }; R[0] = 50; for (auto& g : G) { const bool eng = g.w.size() > 4; const size_t sp = eng ? (g.w.size() + 1) / 2 : g.w.size();      // viele Leute: zwei Reihen
        const float b = (g.r.z - 24) / float(sp); for (size_t i = 0; i < g.w.size(); i++) { if (eng) { const int w = int(g.w[i]); E[w] = true; P[w] = { g.r.x + 12 + b * (float(i % sp) + .5f), g.r.y + (i < sp ? 116.f : 283.f) }; R[w] = 42; B[w] = b - 14; continue; } P[int(g.w[i])] = { g.r.x + 12 + b * (float(i) + .5f), g.r.y + 172 }; R[int(g.w[i])] = std::min(80.f, b * .43f); B[int(g.w[i])] = b - 18; } }
    int ue = -1; for (int i = 0; i < WER_ANZAHL; i++) if (R[i] > 0 && glm::length(ui_.maus() - P[i]) < R[i]) { ue = i; if (ui_.geklickt()) buchWahl_ = buchWahl_ == i ? -1 : i; }
    const int wahl = ue >= 0 ? ue : buchWahl_; const bool faden = wahl > 0 && s_.kennt(Wer(wahl)); const auto bez = beziehungen(s_); auto mit = [&](const Beziehung& b) { const int o = b.a == wahl ? b.b : b.b == wahl ? b.a : -1; return o > 0 && s_.kennt(Wer(o)) ? o : -1; };
    for (size_t i = 0; i < G.size(); i++) { ui_.papier(G[i].r, DUNKEL, uint32_t(i + 71), 9); ui_.text({ G[i].r.x + 34, G[i].r.y + 52 }, G[i].n, 32, GELB * .92f); }
    if (faden) for (auto& b : bez) if (const int o = mit(b); o > 0) { vec2 p = P[wahl], q = P[o]; const vec2 d = glm::normalize(q - p), n(-d.y, d.x); p += d * R[wahl]; q -= d * R[o]; const vec2 m = (p + q) * .5f + n * 22.f; if (b.kaputt) { ui_.kurve({ p, p + (m - p) * .75f }, 5, b.farbe, .6f); ui_.kurve({ q, q + (m - q) * .75f }, 5, b.farbe, .6f); } else ui_.kurve({ p, m, q }, 5, b.farbe, .6f); }
    auto passt = [&](const std::string& t, float gr, float b) { const float w = ui_.textBreite(t, gr); return w > b ? gr * b / w : gr; };
    for (int i = 0; i < WER_ANZAHL; i++) { if (R[i] <= 0) continue;
        const float q = R[i]; const vec2 p = P[i]; const bool k = i == 0 || s_.kennt(Wer(i)), an = i == wahl; const vec3 c = i == 0 ? HELL : Figuren::kreide(Wer(i));
        ui_.scheibe(p, q * .96f, k ? vec3(.13f, .11f, .17f) : vec3(.09f, .08f, .11f), .9f); if (k && portrait_[i]) ui_.bild(portrait_[i], { p.x - q, p.y - q, q * 2, q * 2 }, 2.f); else ui_.symbol("frage", p, E[i] ? 40.f : 62.f, MATT * .8f); ui_.kreis(p, q, an ? 9.f : 4.f, k ? c : MATT * .6f, .9f); if (i == 0) { ui_.text({ p.x - q - 18, p.y + 10 }, "Du", 30, an ? GELB : HELL, Links::Rechts); continue; }
        if (!k) { ui_.text({ p.x, p.y + q + (E[i] ? 32.f : 44.f) }, "Noch fremd", passt("Noch fremd", 23, B[i]), MATT * .7f, Links::Mitte); continue; }
        std::string nm = profil(Wer(i)).name; if (nm.rfind("Dr. ", 0) == 0) nm = nm.substr(4); const int v = s_.vertrauen(Wer(i)); ui_.text({ p.x, p.y + q + (E[i] ? 30.f : 44.f) }, nm, passt(nm, E[i] ? 24.f : 27.f, B[i]), c, Links::Mitte);
        const float l = std::min(130.f, B[i]), y0 = p.y + q + (E[i] ? 43.f : 74.f); ui_.linie({ p.x - l * .5f, y0 }, { p.x + l * .5f, y0 }, 4, MATT, .45f); if (std::abs(v) > 2) ui_.linie({ p.x - l * .5f, y0 }, { p.x - l * .5f + l * clamp01(float(std::abs(v)) / 85.f), y0 }, 13, v < 0 ? ROT : c, .95f); const std::string wort = tr(vertrauenWort(v)); trFertig(wort); const vec3 wf = v < -10 ? ROT : MATT * 1.35f; const size_t halb = wort.size() / 2, vor = wort.rfind(' ', halb), nach = wort.find(' ', halb), t = vor == std::string::npos || (nach != std::string::npos && nach - halb < halb - vor) ? nach : vor;      // schmale Spalte: zwei Zeilen statt winziger Schrift
        if (E[i]) ui_.text({ p.x, y0 + 26 }, wort, passt(wort, 20, B[i]), wf, Links::Mitte); else if (ui_.textBreite(wort, 22) <= B[i] || t == std::string::npos) ui_.text({ p.x, y0 + 38 }, wort, passt(wort, 22, B[i]), wf, Links::Mitte); else { const std::string z1 = wort.substr(0, t), z2 = wort.substr(t + 1); trFertig(z1); trFertig(z2); const float gr = std::min(passt(z1, 21, B[i]), passt(z2, 21, B[i])); ui_.text({ p.x, y0 + 36 }, z1, gr, wf, Links::Mitte); ui_.text({ p.x, y0 + 64 }, z2, gr, wf, Links::Mitte); }
    }
    if (faden) { std::map<int, int> zahl; for (auto& b : bez) if (const int o = mit(b); o > 0 && !zahl[o]++) { const float w = ui_.textBreite(b.wort, 23); const vec2 m(P[o].x, P[o].y - R[o] - 4); ui_.papier({ m.x - w * .5f - 14, m.y - 28, w + 28, 40 }, vec3(.17f, .145f, .22f), uint32_t(o * 9), 3); ui_.text(m + vec2(0, 2), b.wort, 23, b.farbe, Links::Mitte); } }
    const int z = wahl; float x = 1290, y = 220;
    if (z == 0) { ui_.text({ x, y }, "Du", 44, HELL); y += 60; y += ui_.absatz({ x, y }, s_.rufWort(), 27, 540, HELL * .9f) + 26; int vk = 0, vs = 0; for (auto& w : s_.werke) { vk += w.status == WerkStatus::Verkauft; vs += w.status == WerkStatus::Verschenkt; } ui_.absatz({ x, y }, std::to_string(s_.werke.size()) + " Bilder gemacht\n" + std::to_string(vk) + " verkauft\n" + std::to_string(vs) + " verschenkt\n" + std::to_string(s_.var.get("gemerkt")) + "-mal etwas richtig gemerkt", 27, 540, MATT * 1.25f); y += 214; const Stil st = s_.stil(); ui_.text({ x, y }, "Dein Stil", 34, GELB); y += 48; if (st.a < 0) ui_.absatz({ x, y }, st.zahl < 4 ? "Mal noch ein paar Bilder. Dann erkennt man, was typisch für dich ist." : "Deine Bilder sind alle ganz verschieden.", 25, 540, MATT * 1.2f); else { std::string t = s_.stilWort(); y += ui_.absatz({ x, y }, "So bist du: " + t + ".", 28, 540, HELL) + 18; ui_.linie({ x, y }, { x + 520, y }, 4, MATT, .5f); ui_.linie({ x, y }, { x + 520 * clamp01(st.staerke), y }, 16, GELB, .95f); y += 44; ui_.absatz({ x, y }, st.staerke > .3f ? "Die Leute erkennen dich an deinen Bildern. Was zu deinem Stil passt, ist mehr wert." : "Noch erkennt dich keiner daran. Bleib öfter bei dem, was du magst.", 24, 540, MATT * 1.2f); } }
    else if (z > 0 && s_.kennt(Wer(z))) { Wer w = Wer(z); vec3 c = Figuren::kreide(w); ui_.text({ x, y }, profil(w).name, 40, c); y += 54; y += ui_.absatz({ x, y }, profil(w).kurz, 25, 540, HELL * .9f) + 14; ui_.text({ x, y }, vertrauenWort(s_.vertrauen(w)), 28, s_.vertrauen(w) < -10 ? ROT : GELB); y += 56; y += ui_.absatz({ x, y }, std::string("Zu finden: ") + zuFinden(w), 23, 540, MATT * 1.2f) + 24; for (auto& b : bez) if (const int o = mit(b); o > 0) { ui_.text({ x, y }, std::string(profil(Wer(o)).name) + ": " + b.wort, 26, b.farbe); y += 44; } y += 10; for (auto& t : wissen(s_, w)) { ui_.linie({ x, y - 9 }, { x + 14, y - 10 }, 5, c, .9f); y += ui_.absatz({ x + 28, y }, t, 25, 510, HELL * .92f) + 14; if (y > 930) break; } }
    else if (z > 0) { ui_.text({ x, y }, "Noch nie gesprochen", 34, MATT); ui_.absatz({ x, y + 56 }, zuFinden(Wer(z)), 25, 540, MATT); } else ui_.absatz({ x, y }, "Klick jemanden an. Dann siehst du, was du über die Person weißt und wen sie kennt.\nDer Balken zeigt, wie gern sie dich hat.", 26, 540, MATT);
}

void App::seiteMappe() {
    if (s_.werke.empty()) { ui_.text({ 960, 540 }, "Noch leer. Unter dem Bahnbogen steht eine Kiste, auf der man zeichnen kann.", 30, MATT, Links::Mitte); return; }
    int reihen = (int(s_.werke.size()) + 3) / 4; if (ui_.rad() != 0) scroll_ = std::clamp(scroll_ - int(ui_.rad()), 0, std::max(0, reihen - 3)); if (buchWahl_ < 0 || buchWahl_ >= int(s_.werke.size())) buchWahl_ = int(s_.werke.size()) - 1;
    for (int k = 0; k < 12; k++) { int i = int(s_.werke.size()) - 1 - (scroll_ * 4 + k); if (i < 0) break; const Werk& b = s_.werke[size_t(i)]; vec4 r(120 + 262.f * float(k % 4), 170 + 262.f * float(k / 4), 236, 186); bool ue = ui_.ueber(r); bildRahmen(werkTextur(b.id), r, b.seiten(), i == buchWahl_ || ue); if (b.status != WerkStatus::Eigen && b.status != WerkStatus::Ausgelegt) ui_.text({ r.x + 118, r.y + 224 }, b.status == WerkStatus::Verkauft ? euro(b.preisCent) : b.status == WerkStatus::Verschenkt ? "verschenkt" : b.status == WerkStatus::Verliehen ? "ausgeliehen" : "weg", 20, b.an > 0 ? Figuren::kreide(Wer(b.an)) : MATT, Links::Mitte); else ui_.text({ r.x + 118, r.y + 224 }, b.titel, 20, HELL, Links::Mitte); if (ue && ui_.geklickt()) buchWahl_ = i; }
    const Werk& b = s_.werke[size_t(buchWahl_)]; bildRahmen(werkTextur(b.id), { 1220, 170, 600, 420 }, b.seiten(), false); float y = 650; ui_.text({ 1220, y }, b.titel, 36, GELB); y += 44; std::string wo = b.status == WerkStatus::Wand && b.an >= 1000 ? std::string("Gesprüht. Es bleibt an der Wand.") : b.status == WerkStatus::Wand && b.an >= SCHUELER ? std::string("Hängt bei ") + profil(Wer(b.an - SCHUELER)).name + "." : b.status == WerkStatus::Wand && b.an >= 10 ? std::string("Bleibt in Unterwerk. Für ") + profil(malorte()[size_t(std::min(b.an - 10, int(malorte().size()) - 1))].wer).name + (b.an - 10 >= MAL_EINZEL ? std::string(" und ") + profil(malorte()[size_t(std::min(b.an - 10, int(malorte().size()) - 1))].gegen).name : "") + "." : b.status == WerkStatus::Eigen ? "Liegt in deiner Mappe." : b.status == WerkStatus::Ausgelegt ? "Liegt gerade aus." : b.an > 0 ? (b.status == WerkStatus::Verkauft ? "Verkauft an " : b.status == WerkStatus::Verschenkt ? "Verschenkt an " : b.status == WerkStatus::Verliehen ? "Ausgeliehen an " : "Mitgenommen von ") + std::string(profil(Wer(b.an)).name) + "." : "Weg."; ui_.text({ 1220, y }, "Tag " + std::to_string(b.tag) + ". " + wo, 23, MATT * 1.2f); y += 50; for (auto& n : b.g.notizen) { y += ui_.absatz({ 1220, y }, n, 24, 600, HELL * .9f) + 10; if (y > 960) break; }
}

void App::tagebuchSeite(const Tagseite& t, vec4 r, float gr, float al) {      // links das Bild vom Tag, rechts die Saetze
    const Werk* b = s_.werk(t.bild); const float bb = b ? r.w * .92f : 0; ui_.papier(r, vec3(.10f, .085f, .125f), uint32_t(t.tag * 7), 9); if (b) bildRahmen(werkTextur(b->id), { r.x + 26, r.y + 26, bb, r.w - 52 }, b->seiten(), false);
    const float x = r.x + (b ? bb + 60 : 44); ui_.text({ x, r.y + 52 }, "Tag " + std::to_string(t.tag), gr + 6, GELB, Links::Links, al); ui_.absatz({ x, r.y + 60 + gr * 1.5f }, t.text, gr, r.x + r.z - x - 40, HELL);
}
void App::seiteTagebuch() {
    const int n = int(s_.tagebuch.size()); if (!n) { ui_.text({ 960, 540 }, "Noch leer. Abends, wenn du schläfst, kommt die erste Seite dazu.", 30, MATT, Links::Mitte); return; }
    if (ui_.rad() != 0) scroll_ = std::clamp(scroll_ - int(ui_.rad()), 0, std::max(0, n - 3)); for (int k = 0; k < 3; k++) { const int i = n - 1 - scroll_ - k; if (i < 0) break; tagebuchSeite(s_.tagebuch[size_t(i)], { 120, 150 + 276.f * float(k), 1680, 256 }, 28, 1); } if (n > 3) ui_.text({ 1800, 1020 }, "Mausrad: blättern", 21, MATT, Links::Rechts);
}

void App::seiteZettel() {
    float y = 200; int n = 0; for (int i = 1; i < WER_ANZAHL; i++) {
        int st = s_.var.get(std::string("auftrag_") + profil(Wer(i)).id); if (st != 1 && st != 2) continue; n++; std::string t; auto w = s_.auftragWuensche(Wer(i), &t); vec3 c = Figuren::kreide(Wer(i)); ui_.papier({ 120, y - 50, 1640, 170 }, vec3(.10f, .085f, .125f), uint32_t(i * 5), 8); ui_.text({ 170, y }, profil(Wer(i)).name, 32, c); ui_.absatz({ 170, y + 46 }, t, 25, 900, HELL * .92f);
        float x = 1130, yy = y; for (auto& q : w) { std::string z = (q.nicht ? "nicht " : q.min >= .6f ? "sehr " : "") + std::string(zugWort(q.zug)); if (x + ui_.textBreite(z, 27) > 1720) { x = 1130; yy += 46; } ui_.text({ x, yy }, z, 27, q.nicht ? ROT : GELB); x += ui_.textBreite(z, 27) + 40; } if (st == 2) { ui_.symbol("haken", { 1150, y + 92 }, 32, hex(0x9BD37A)); ui_.text({ 1176, y + 100 }, "Du hast ein Bild, das passt. Bring es vorbei.", 21, hex(0x9BD37A)); } y += 200; if (y > 900) break;
    }
    if (!n) ui_.text({ 960, 540 }, "Gerade will niemand etwas Bestimmtes. Frag nach.", 30, MATT, Links::Mitte);
}

// ---------------------------------------------------------------- Pause, Optionen, Nacht
void App::sPause() {
    ui_.text({ 200, 250 }, "Pause", 80, HELL); float y = 400; auto k = [&](const char* t) { bool b = ui_.knopf({ 200, y - 42, 760, 62 }, t, 40, HELL); y += 84; return b; };
    if (k("Weiter") || (taste(GLFW_KEY_ESCAPE) && schirmZeit_ > .05f)) wechsel(Schirm::Welt); if (k("Skizzenbuch")) wechsel(Schirm::Buch); if (k("Optionen")) { vorher_ = Schirm::Pause; wechsel(Schirm::Optionen); } if (k("Speichern")) { sichern(); hinweis("Gespeichert."); }
    if (k("Speichern und zum Titel")) { sichern(); notizen_.clear(); wechsel(Schirm::Titel); s_.neu(1); s_.stunde = 21.5f; } else if (k("Speichern und aufhören")) { sichern(); ende_ = true; }
}

void App::sOptionen() {
    ui_.text({ 200, 155 }, "Optionen", 64, HELL); float y = 262; bool neu = false;
    auto regler = [&](const char* n, float& v) { ui_.text({ 200, y }, n, 32, HELL); ui_.linie({ 640, y - 10 }, { 1240, y - 10 }, 3, MATT, .7f, 0); ui_.linie({ 640, y - 10 }, { 640 + 600 * v, y - 10 }, 16, GELB, .95f, 0); if (ui_.gedrueckt() && ui_.ueber({ 620, y - 46, 640, 70 })) { v = clamp01((ui_.maus().x - 640) / 600); neu = true; } y += 74; };
    auto schalter = [&](const char* n, const std::string& w) { ui_.text({ 200, y }, n, 32, HELL); bool b = ui_.knopf({ 640, y - 40, 600, 58 }, w, 32, GELB); y += 74; return b; };
    regler("Lautstärke", opt_.gesamt); regler("Musik", opt_.musik); regler("Geräusche", opt_.geraeusch); regler("   davon Stimmen", opt_.stimme); regler("   davon Umgebung", opt_.umwelt); regler("   davon Schritte", opt_.schritte);
    if (schalter("Sprache", opt_.sprache ? "English" : "Deutsch")) sprachwahl(!opt_.sprache); if (schalter("Striche zittern", opt_.zittern ? "ja" : "nein")) { opt_.zittern = !opt_.zittern; neu = true; } if (schalter("Vollbild", opt_.vollbild ? "ja" : "nein")) { opt_.vollbild = !opt_.vollbild; vollbildNeu_ = neu = true; } if (schalter("Schärfe", opt_.schaerfe > 1.2f ? "hoch" : opt_.schaerfe < .9f ? "niedrig, schneller" : "normal")) { opt_.schaerfe = opt_.schaerfe > 1.2f ? .7f : opt_.schaerfe < .9f ? 1.f : 1.5f; neu = true; }
    if (neu) { ton_.lautstaerke(opt_.gesamt, opt_.musik, opt_.geraeusch, opt_.stimme, opt_.umwelt, opt_.schritte); if (ui_.geklickt()) { ton_.murmeln(int(Wer::Nilay), .5f); ton_.schritt(0, false, Boden::Stein, 1); } opt_.speichern(); } if (zurueckKnopf()) wechsel(vorher_);
}

void App::sNacht(float dt) {
    if (schirmZeit_ <= dt * 1.5f) { nacht_.start(s_.dialoge, "erzaehler", s_.dialoge.hatKnoten("erzaehler", nachtText_) ? nachtText_ : "nacht_1", s_.var); gezeigt_ = 0; tagZeig_ = -1; }
    bool weiter = schirmZeit_ > .3f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_ESCAPE));
    if (tagZeig_ < 0) {
        int schutz = 0; while (nacht_.art() != Gespraech::Art::Zeile && nacht_.art() != Gespraech::Art::Ende && schutz++ < 20) { if (nacht_.art() == Gespraech::Art::Wahl) nacht_.waehle(0); else nacht_.aktionFertig(1); }
        if (nacht_.art() == Gespraech::Art::Ende) { if (schlafOffen_) { s_.schlafen(); schlafOffen_ = false; } s_.ereignisse.clear(); sichern(); if (s_.hunger >= 2) hinweis("Dein Magen knurrt. Du läufst langsamer.", ROT); tagZeig_ = 0; buchZeig_ = s_.tagebuch.empty() || s_.tagebuch.back().tag != s_.tag - 1 ? 0.f : 14.f; return; }
        gezeigt_ += dt * 40; auto l = ui_.umbruch(nacht_.zeile().text, 38, 1100); int rest = int(gezeigt_); float y = 540 - float(l.size()) * 33; for (auto& z : l) { int n = utfLen(z); if (rest <= 0) break; ui_.text({ 960 - ui_.textBreite(z, 38) * .5f, y }, rest >= n ? z : z.substr(0, utfBytes(z, rest)), 38, HELL); rest -= n; y += 66; }
        if (weiter) { if (gezeigt_ < float(utfLen(nacht_.zeile().text))) gezeigt_ = 9999; else { nacht_.weiter(); gezeigt_ = 0; } }
    } else if (buchZeig_ > 0) {      // eine Seite Tagebuch vor dem Einschlafen
        buchZeig_ -= dt; ui_.text({ 960, 300 }, "Du schreibst noch etwas auf.", 28, MATT, Links::Mitte); tagebuchSeite(s_.tagebuch.back(), { 260, 360, 1400, 330 }, 33, 1); if (weiter && buchZeig_ < 13.6f) buchZeig_ = 0;
    } else { tagZeig_ += dt; ui_.symbol("sonne", { 960, 440 }, 130, GELB); ui_.text({ 960, 620 }, "Tag " + std::to_string(s_.tag), 84, HELL, Links::Mitte, clamp01(tagZeig_ * 2)); ui_.text({ 960, 690 }, s_.rufWort(), 28, MATT, Links::Mitte); std::string tt = s_.tagesText(); { float py = tt.empty() ? 770.f : 830.f; for (auto& q : s_.post) { ui_.text({ 960, py }, q, 28, HELL, Links::Mitte, clamp01(tagZeig_ * 2 - .8f)); py += 48; } } if (!tt.empty()) ui_.text({ 960, 770 }, tt, 34, GELB, Links::Mitte, clamp01(tagZeig_ * 2 - .6f)); if (tagZeig_ > (tt.empty() && s_.post.empty() ? 2.2f : 5.f) || (weiter && tagZeig_ > .4f)) { kam_.x = s_.ich.pos.x; wechsel(Schirm::Welt); } }
}
