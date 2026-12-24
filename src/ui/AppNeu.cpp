// Belohnungen, Handgriffe, Farben mischen, Atelier und Kapitel
#include "ui/App.h"
#include <GLFW/glfw3.h>

static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), GRUEN = hex(0x9BD37A), DUNKEL(.065f, .055f, .085f);

vec3 App::malFarbe() const { size_t n = farbtoene().size(), i = size_t(std::max(0, farbe_)); return i < n ? farbtoene()[i].farbe : i - n < s_.misch.size() ? s_.misch[i - n].farbe : farbtoene()[0].farbe; }
void App::leinwandTextur() { if (lwTex_ && (lwW_ != lw_.w() || lwH_ != lw_.h())) r_.dropTexture(lwTex_); lwW_ = lw_.w(); lwH_ = lw_.h(); lupe_ = 1; lupeMitte_ = vec2(.5f); zieh_ = 0; umriss_.clear(); if (!lwTex_) lwTex_ = r_.makeTexture(lwW_, lwH_, lw_.rgba().data(), false); else r_.updateTexture(lwTex_, lwW_, lwH_, lw_.rgba().data(), 0, 0, lwW_, lwH_); malt_ = false; }

// Was nach einem Gespraech noch kommt: weitere Gespraeche, dann die Kapitelkarte
void App::naechstes() {
    if (schirm_ != Schirm::Welt || imGespraech_) return;
    if (!kette_.empty()) { auto [d, k] = kette_.front(); kette_.pop_front(); if (s_.dialoge.hatKnoten(d, k)) starteGespraech(d, k); else naechstes(); return; }
    if (s_.freude > 0) { const Wer w = Wer(s_.freude); s_.freude = 0; const Person& p = s_.leute[int(w)]; if (p.da && p.raum == int(s_.raum()) && std::abs(p.pos.x - s_.ich.pos.x) < 6.f) { starteGespraech("leben", std::string("freu_") + profil(w).id, int(w), false); return; } }
    if (s_.var.get("weg") == 2 && s_.kapitel() == 6) for (int i = 1; i <= 2; i++) { std::string k = "galerie_" + std::to_string(i); if (s_.var.get("sandmann_gut") >= i && !s_.var.get(k + "_war") && s_.raum() == Raum::Strasse && s_.phase() < 2) { s_.var.set(k + "_war", 1); ton_.spiele(Klang::Tuer); s_.geheIn(Raum::Halle); s_.ich.pos.x = 370; starteGespraech("geschichte", k); return; } }   // Frau Sandmann zeigt ihre Galerie
    if (kapitelNeu_) { notizen_.clear(); ton_.spiele(Klang::Kapitel); wechsel(Schirm::Kapitel); }
}

// ---------------------------------------------------------------- Etwas bekommen
void App::moment(const std::string& ding, const std::string& titel, const std::string& text, int art, vec3 farbe, bool dialog) {
    mo_ = {}; mo_.ding = dingIndex(ding); mo_.titel = titel; mo_.text = text; mo_.art = art; mo_.farbe = farbe; mo_.dialog = dialog; mo_.danach = art == 1 ? Schirm::Automat : dialog ? Schirm::Gespraech : Schirm::Welt; hgTreffer_ = false;
    ton_.spiele(art == 1 ? Klang::Automat : Klang::Freude); wechsel(Schirm::Moment);
}
void App::momentWelt(std::vector<Stroke>& dyn) {        // das Ding selbst, in der Welt
    float t = schirmZeit_; vec3 p; float gr = .5f, dreh = zeit_ * 1.2f;
    auto strahlen = [&](vec3 m, float r0, float r1, int n, float kraft) { for (int i = 0; i < n; i++) { float w = float(i) / float(n) * 2 * PI + zeit_ * .35f, l = r1 * (.7f + .3f * std::sin(float(i) * 2.4f + zeit_ * 3)); vec3 d(std::cos(w), std::sin(w), 0); dyn.push_back(makeStroke(m + d * r0, m + d * (r0 + l) * .5f, m + d * l, .035f, { 0, 0, 1 }, i % 3 ? hex(0xFFD86A) : hex(0xFFF3C8), .75f * kraft, float(i) * 7.f, Kind::Glow, 0, 0, 1.f)); } };
    if (mo_.art == 2 || mo_.art == 3) {       // Wagen oder Atelier: Funken fallen ueber das neue Teil
        vec3 m = mo_.art == 2 ? vec3(s_.wagenX, 1.8f, -1.3f) : vec3(kam_.x, 1.6f, -.8f); if (t > .8f && t < 3.4f) for (int i = 0; i < 46; i++) { float u = std::fmod(hashF(uint32_t(i) * 31u) + (t - .8f) * .55f, 1.f); vec3 q = m + vec3((hashF(uint32_t(i) * 7u) - .5f) * 4.6f, 1.6f - 2.8f * u, hashF(uint32_t(i) * 3u) * .5f); vec3 c = hex(i % 4 == 0 ? 0xF4C948 : i % 4 == 1 ? 0xF06A55 : i % 4 == 2 ? 0x6FC7C0 : 0xF1E9DA); dyn.push_back(makeStroke(q, q + vec3(.03f, .07f, 0), q + vec3(0, .15f, 0), .05f, { 0, 0, 1 }, c, 1 - u * .6f, float(i), Kind::Glow, 0, 0, 1.f)); }
        if (mo_.art == 2) return;
    }
    if (mo_.ding < 0) { strahlen(s_.ich.pos + vec3(0, 1.0f, -.45f), .75f, 1.25f, 26, smooth01(0, .5f, t)); return; } const vec3 ich = s_.ich.pos, oben = ich + vec3(0, 2.18f, .1f); float heben = smooth01(1.15f, 1.75f, t);
    if (mo_.art == 1) {    // faellt im Automaten nach unten, wird aufgehoben, dann gezeigt
        vec3 fach(Viertel::ort(Punkt::Automat).x + .1f, 1.75f, -1.05f), klappe(fach.x, .34f, -.95f); float f = clamp01((t - .15f) / .45f); f *= f; p = glm::mix(fach, klappe, f); if (f >= 1) p.y += .10f * std::abs(std::sin((t - .6f) * 12.f)) * std::exp(-(t - .6f) * 6.f); p = glm::mix(p, oben, heben); gr = lerp(.30f, .5f, heben); dreh = heben > 0 ? zeit_ * 1.2f : 0;
    } else { heben = smooth01(0, .5f, t); p = glm::mix(ich + vec3(.3f, 1, .3f), oben, heben); }
    p.y += .03f * std::sin(zeit_ * 2.4f) * heben; if (heben > .3f) strahlen(p - vec3(0, 0, .25f), .34f, .85f, 18, heben);
    mat4 M = glm::rotate(glm::translate(mat4(1), p), std::sin(dreh) * .7f, vec3(0, 1, 0)) * glm::scale(mat4(1), vec3(gr / std::max(.02f, dinge()[size_t(mo_.ding)].groesse))); ding_.draw(r_, mo_.ding, M, dyn, mo_.farbe);
}
void App::sMoment(float) {
    float t = schirmZeit_, ab = mo_.art == 1 ? 1.5f : mo_.art >= 2 ? 1.f : .3f; if (t > ab) {
        if (!hgTreffer_) { hgTreffer_ = true; ton_.spiele(mo_.art == 1 ? Klang::Freude : Klang::Farbe); } float a = clamp01((t - ab) * 3), b = std::max(ui_.textBreite(mo_.titel, 54), ui_.textBreite(mo_.text, 28)) + 120; ui_.papier({ 960 - b * .5f, 830, b, 160 }, DUNKEL, uint32_t(mo_.titel.size() * 7), 12); ui_.text({ 960, 900 }, mo_.titel, 54, GELB, Links::Mitte, a); ui_.text({ 960, 954 }, mo_.text, 28, HELL, Links::Mitte, a);
        if (t > ab + .45f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_ESCAPE))) { if (mo_.dialog) fertigAktion(1); else wechsel(mo_.danach); }
    }
}

// ---------------------------------------------------------------- Mit den eigenen Haenden
void App::starteHandgriff(const std::string& art, const std::string& text) {
    hgArt_ = art; hgText_ = text; hgStufe_ = std::min(3, s_.var.get("hg_" + art) / 3); hgZeit_ = hgA_ = hgAlt_ = 0; hgN_ = 0; hgZug_ = -1; hgP_.clear(); hgFall_ = vec2(0); hgBotAlt_ = {}; Rng q(uint32_t(s_.tag * 131 + int(text.size()) * 17 + s_.var.get("handgriffe")));
    if (art == "schrauben") for (int i = 0; i < 3; i++) hgP_.push_back({ 620 + 340.f * float(i), 520 + q.sym(60), 0, 0 });
    else if (art == "wischen") for (int y = 0; y < 8; y++) for (int x = 0; x < 15; x++) hgP_.push_back({ 480 + 68.f * float(x) + q.sym(14), 330 + 60.f * float(y) + q.sym(14), 1, q.f() });
    else if (art == "sortieren") for (int i = 0; i < 9 + 2 * hgStufe_; i++) hgP_.push_back({ (i < 9 ? 480 + 118.f * float(i) : 560 + 150.f * float(i - 9)) + q.sym(20), i < 9 ? 380 + q.sym(70) : 545 + q.sym(25), float((i * (1 + s_.tag % 2) + i / 3 + s_.tag) % 3), 0 });
    else if (art == "naehen") for (int i = 0; i < 12; i++) hgP_.push_back({ 470 + 88.f * float(i), 540 + (i % 2 ? 1.f : -1.f) * (46.f + 30.f * float(hgStufe_) * q.f()) + q.sym(8), 0, 0 });
    else if (art == "tasten") for (int i = 0; i < 3; i++) hgP_.push_back({ 480 + 340.f * float(i) + q.range(0, 260), q.range(320, 760), 0, 0 });
    else spielStart(art, q);
    wechsel(Schirm::Handgriff);
}
void App::handgriffEnde(int erg) { if (hgZufall_) { hgZufall_ = false; const int w = s_.zufall >= 0 ? int(zwischenfaelle()[size_t(s_.zufall)].wer) : 0; s_.zufallFertig(erg != 0); ereignisse(); wechsel(Schirm::Welt); if (erg && w > 0) { bleib_ = w; bleibZeit_ = 3.5f; } return; } if (!hgJob_) { fertigAktion(erg); return; } hgJob_ = false; if (erg) { s_.jobFertig(); ereignisse(); } wechsel(Schirm::Welt); }
void App::sHandgriff(float dt) {
    hgZeit_ += dt; const vec2 m = ui_.maus(); ui_.papier({ 370, 130, 1180, 780 }, vec3(.085f, .07f, .11f), 71, 14); ui_.text({ 960, 205 }, hgText_, 42, GELB, Links::Mitte); const char* wie = ""; bool fertig = false; const vec3 MESSING = hex(0xD9A441), STOFF = hex(0x5E7FB8);
    if (hgArt_ == "schrauben") {
        wie = "Halt die Maus auf der Schraube und dreh im Kreis."; int zu = 0;
        for (size_t i = 0; i < hgP_.size(); i++) {
            vec4& s = hgP_[i]; vec2 c(s.x, s.y); const float voll = 2.6f + .5f * float(hgStufe_); bool rein = s.z >= voll; zu += rein; vec2 d = m - c; float w = std::atan2(d.y, d.x);
            if (!rein && ui_.gedrueckt() && glm::length(d) < 170 && glm::length(d) > 12) { if (hgZug_ == int(i)) { float dw = w - hgAlt_; while (dw > PI) dw -= 2 * PI; while (dw < -PI) dw += 2 * PI; int vor = int(s.z * 4); s.z += std::abs(dw) / (2 * PI); s.w += dw; if (int(s.z * 4) != vor) ton_.spiele(Klang::Ratsche, 0, .8f); if (s.z >= voll) ton_.spiele(Klang::Bestaetigen); } hgZug_ = int(i); hgAlt_ = w; } else if (hgZug_ == int(i)) hgZug_ = -1;
            float r = 74 - 16 * std::min(1.f, s.z / voll); ui_.scheibe(c + vec2(8, 12), r, vec3(.03f), .8f); ui_.scheibe(c, r, rein ? MESSING : MESSING * .72f, 1); ui_.kreis(c, r, 6, MESSING * 1.2f); vec2 k(std::cos(s.w), std::sin(s.w)); ui_.linie(c - k * (r * .7f), c + k * (r * .7f), 15, vec3(.10f, .07f, .06f), 1, 0); if (rein) ui_.symbol("haken", c + vec2(0, 118), 50, GRUEN); else ui_.kreis(c, 118, 3, MATT, .3f + .3f * std::sin(zeit_ * 4));
        } fertig = zu == 3;
    } else if (hgArt_ == "wischen") {
        wie = "Reib den Dreck mit gedrückter Maus weg."; ui_.schraffur({ 440, 300, 1040, 490 }, hex(0x7FB3C8), 12, 22, 14, .55f); int rest = 0; for (auto& f : hgP_) { if (f.z > 0 && ui_.gedrueckt() && glm::length(vec2(f) - m) < 78 - 9.f * float(hgStufe_)) { f.z -= dt * 7; if (f.z <= 0 && (++hgN_ % 6) == 0) ton_.spiele(Klang::Wischen, 0, .8f); } if (f.z > 0) { rest++; ui_.linie({ f.x - 40, f.y + 16 * f.w }, { f.x + 40, f.y - 14 }, 46, glm::mix(hex(0x4A3A30), hex(0x6A5A44), f.w), .5f + .5f * f.z); } }
        ui_.kreis(m, 74 - 9.f * float(hgStufe_), 5, HELL, .8f); if (rest <= 5) fertig = true;
    } else if (hgArt_ == "sortieren") {
        wie = "Zieh jedes Teil in die Kiste mit derselben Farbe."; static const vec3 C[] = { hex(0xE2483A), hex(0xF4C948), hex(0x4C78C8) }; int drin = 0; for (int i = 0; i < 3; i++) { float x = 520 + 330.f * float(i); ui_.papier({ x, 660, 240, 170 }, C[i] * .35f, uint32_t(i + 5), 6); ui_.rahmen({ x, 660, 240, 170 }, 8, C[i]); }
        if (hgZug_ < 0 && ui_.geklickt()) for (int i = 0; i < int(hgP_.size()); i++) if (hgP_[size_t(i)].w < 1 && glm::length(vec2(hgP_[size_t(i)]) - m) < 56) hgZug_ = i;
        if (hgZug_ >= 0) { vec4& t = hgP_[size_t(hgZug_)]; t.x = m.x; t.y = m.y; if (!ui_.gedrueckt()) { int k = int((m.x - 520) / 330.f); bool in = m.y > 630 && m.x > 500 && k >= 0 && k < 3 && m.x < 520 + 330.f * float(k) + 260; if (in && k == int(t.z)) { t.w = 1; t.x = 565 + 330.f * float(k) + 42.f * float(hgN_ % 4); t.y = 730 + 40.f * float(hgN_ % 2); hgN_++; ton_.spiele(Klang::Muenze, 0, .4f); } else if (in) { ton_.spiele(Klang::Verlust, 0, .3f); t.y = 420; } hgZug_ = -1; } }
        for (int i = 0; i < int(hgP_.size()); i++) { auto& t = hgP_[size_t(i)]; drin += t.w >= 1; vec2 p(t); vec3 c = C[int(t.z)]; float g = t.w >= 1 ? 22.f : 36.f; if (i % 3 == 0) { ui_.kreis(p, g, 13, c); } else if (i % 3 == 1) { ui_.linie(p - vec2(g, g * .5f), p + vec2(g, g * .5f), 24, c); ui_.linie(p + vec2(g, -g * .4f), p + vec2(g, g), 13, c * .8f); } else { ui_.scheibe(p, g, c); ui_.scheibe(p, g * .35f, DUNKEL); } } fertig = drin == int(hgP_.size());
    } else if (hgArt_ == "naehen") {
        wie = "Klick die Punkte der Reihe nach an, von links nach rechts."; ui_.schraffur({ 430, 400, 1060, 128 }, STOFF, 4, 15, 13, .9f); ui_.schraffur({ 430, 552, 1060, 128 }, hex(0xB5624A), -3, 15, 13, .9f);
        if (hgN_ < int(hgP_.size()) && ui_.geklickt() && glm::length(vec2(hgP_[size_t(hgN_)]) - m) < 42 - 6.f * float(hgStufe_)) { hgN_++; ton_.spiele(Klang::Nadel, 0, .9f); }
        for (int i = 0; i < int(hgP_.size()); i++) { vec2 p(hgP_[size_t(i)]); if (i < hgN_ && i > 0) ui_.linie(vec2(hgP_[size_t(i - 1)]), p, 9, HELL, 1); ui_.scheibe(p, i == hgN_ ? 15 + 4 * std::sin(zeit_ * 6) : 9, i < hgN_ ? HELL : i == hgN_ ? GELB : DUNKEL); } if (hgN_ > 0 && hgN_ < int(hgP_.size())) ui_.linie(vec2(hgP_[size_t(hgN_ - 1)]), m, 4, HELL, .7f); fertig = hgN_ >= int(hgP_.size());
    } else if (hgArt_ == "tasten") {
        wie = "Es ist dunkel. Je heller der Ring, desto näher bist du. Klick, um zuzugreifen."; float nah = 9999; int best = -1, da = 0; for (int i = 0; i < int(hgP_.size()); i++) { auto& p = hgP_[size_t(i)]; if (p.z > 0) { da++; ui_.scheibe(vec2(p), 30, MESSING); ui_.symbol("haken", vec2(p) + vec2(0, -54), 34, GRUEN); continue; } float d = glm::length(vec2(p) - m); if (d < nah) { nah = d; best = i; } }
        float w = clamp01(1 - nah / 420); vec3 c = glm::mix(hex(0x394060), hex(0xFFE08A), w * w); ui_.kreis(m, 60 - 26 * w, 4 + 9 * w, c); ui_.text(m + vec2(0, -76), w > .9f ? "Da ist was!" : w > .6f ? "warm" : w > .3f ? "lauwarm" : "kalt", 26, c, Links::Mitte); if (best >= 0 && ui_.geklickt()) { if (nah < 52 - 7.f * float(hgStufe_)) { hgP_[size_t(best)].z = 1; ton_.spiele(Klang::Muenze, 0, .6f); } else ton_.spiele(Klang::Auswahl, 0, .3f); } fertig = da == int(hgP_.size());
    } else if (hgArt_ != "takt") {
        fertig = spielBild(dt, wie);
    } else {
        wie = "Drück Leertaste oder klick, wenn der Zeiger im hellen Feld ist."; float tempo = 1.9f + .22f * float(hgN_) + .30f * float(hgStufe_), u = .5f + .5f * std::sin(hgZeit_ * tempo), ziel = .2f + .6f * hashF(uint32_t(hgN_) * 91u + 7u), br = .10f - .013f * float(hgStufe_); ui_.linie({ 480, 520 }, { 1440, 520 }, 34, MATT * .4f, .9f, 0); ui_.linie({ 480 + 960 * (ziel - br), 520 }, { 480 + 960 * (ziel + br), 520 }, 46, GELB, 1, 0); float x = 480 + 960 * u; ui_.linie({ x, 440 }, { x + 3, 600 }, 13, HELL, 1);
        if (hgA_ > 0) hgA_ -= dt; if (hgZeit_ > .3f && hgA_ <= 0 && (ui_.geklickt() || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_E))) { hgA_ = .25f; if (std::abs(u - ziel) < br + .012f) { hgN_++; ton_.spiele(Klang::Bestaetigen, 0, .7f); } else { ton_.spiele(Klang::Verlust, 0, .3f); } } for (int i = 0; i < 5; i++) { vec2 p(720 + 120.f * float(i), 720); if (i < hgN_) ui_.scheibe(p, 30, GRUEN); else ui_.kreis(p, 30, 5, MATT); } fertig = hgN_ >= 5;
    }
    ui_.text({ 960, 262 }, wie, 25, HELL * .85f, Links::Mitte); static const char* ST[] = { "", "Stufe 2", "Stufe 3", "Stufe 4: Profi" }; if (hgStufe_) ui_.text({ 1500, 205 }, ST[hgStufe_], 24, GELB, Links::Rechts); if (fertig) { s_.var.add("handgriffe", 1); s_.var.add("hg_" + hgArt_, 1); const int bonus = 50 * hgStufe_; if (bonus) { s_.gib(bonus); ereignisse(); } ton_.spiele(Klang::Freude); hinweis(bonus ? "Gut gemacht. " + euro(bonus) + " extra, weil du das kannst." : s_.var.get("hg_" + hgArt_) % 3 == 0 && s_.var.get("hg_" + hgArt_) <= 9 ? "Gut gemacht. Beim nächsten Mal wird es schwerer und bringt extra Geld." : "Gut gemacht.", GRUEN); handgriffEnde(1); return; }
    if (ui_.knopf({ 420, 834, 420, 50 }, "Aufhören", 26, MATT) || taste(GLFW_KEY_ESCAPE)) handgriffEnde(0);
}

// ---------------------------------------------------------------- Farben mischen
static vec3 mische(const std::vector<int>& k) {       // wie Pigmente: jedes schluckt Licht, deshalb wird Blau mit Gelb gruen
    vec3 l(0), a(0); for (int i : k) { vec3 c = glm::clamp(farbtoene()[size_t(i)].farbe, vec3(.02f), vec3(1)); l += glm::log(c); a += c; } float n = float(std::max<size_t>(1, k.size())); return glm::clamp(glm::exp(l / n) * .72f + a / n * .28f, vec3(0), vec3(1));
}
void App::sMischen() {
    ui_.papier({ 60, 60, 1800, 880 }, vec3(.075f, .06f, .095f), 91, 14); ui_.text({ 120, 140 }, "Farben mischen", 54, GELB); ui_.text({ 120, 190 }, "Klick bis zu 6 Kleckse auf die Palette. Zweimal dieselbe Farbe macht sie stärker.", 25, HELL * .85f); const auto& F = farbtoene();
    for (size_t i = 0; i < F.size(); i++) { vec2 p(170 + 135.f * float(i % 3), 290 + 130.f * float(i / 3)); if (!s_.farben[i]) { ui_.kreis(p, 40, 3, MATT * .5f, .5f); continue; } bool ue = glm::length(ui_.maus() - p) < 52; if (luma(F[i].farbe) < .16f) ui_.kreis(p, 50, 3, MATT, .7f); ui_.scheibe(p, ue ? 52.f : 44.f, F[i].farbe); if (ue) { ui_.text({ 300, 850 }, F[i].name, 28, glm::mix(F[i].farbe, vec3(1), .35f), Links::Mitte); if (ui_.geklickt() && klecks_.size() < 6) { klecks_.push_back(int(i)); ton_.spiele(Klang::Auswahl, -.2f, .6f); } } }
    ui_.scheibe({ 860, 520 }, 262, hex(0x4E3628), 1); ui_.scheibe({ 862, 518 }, 258, hex(0x6A4A36), 1); ui_.kreis({ 860, 520 }, 270, 8, hex(0xB07E54)); ui_.scheibe({ 700, 640 }, 42, vec3(.05f)); vec3 c = mische(klecks_); if (!klecks_.empty()) { ui_.scheibe({ 900, 540 }, 96, c); for (size_t i = 0; i < klecks_.size(); i++) { float w = float(i) * 1.05f - 2.3f; vec2 p = vec2(880, 520) + vec2(std::cos(w), std::sin(w)) * 190.f; ui_.scheibe(p, 44, F[size_t(klecks_[i])].farbe); ui_.linie(p, glm::mix(p, vec2(900, 540), .55f), 20, glm::mix(F[size_t(klecks_[i])].farbe, c, .5f), .8f, .25f); if (glm::length(ui_.maus() - p) < 44 && ui_.geklickt() && schirmZeit_ > .2f) { klecks_.erase(klecks_.begin() + ptrdiff_t(i)); break; } } }
    float x = 1230; if (klecks_.size() >= 2) {
        ui_.linie({ x, 330 }, { x + 420, 290 }, 90, c * .75f, 1); ui_.linie({ x + 4, 312 }, { x + 418, 274 }, 52, c, 1); if (e_) { for (char q : e_->text) if (mischName_.size() < 26 && q != '\n') mischName_ += q; if (taste(GLFW_KEY_BACKSPACE) && !mischName_.empty()) { while (mischName_.size() > 1 && (uint8_t(mischName_.back()) & 0xC0) == 0x80) mischName_.pop_back(); mischName_.pop_back(); } }
        ui_.text({ x, 440 }, (mischName_.empty() ? "Name?" : mischName_) + (std::fmod(zeit_, 1.f) < .5f ? "_" : ""), 36, mischName_.empty() ? MATT : HELL); ui_.text({ x, 482 }, "Tippe einen Namen.", 21, MATT);
        if (ui_.knopf({ x, 520, 520, 60 }, s_.misch.size() < 8 ? "Als Kreide pressen" : "Älteste Farbe ersetzen", 36, GELB) || taste(GLFW_KEY_ENTER)) { Mischung n; n.farbe = c; n.name = mischName_.empty() ? "Farbe Nr. " + std::to_string(s_.var.get("gemischt") + 1) : mischName_; if (s_.misch.size() >= 8) s_.misch.erase(s_.misch.begin()); s_.misch.push_back(n); s_.var.add("gemischt", 1); farbe_ = int(F.size() + s_.misch.size()) - 1; klecks_.clear(); mischName_.clear(); moment("mischkreide", n.name, "Deine eigene Farbe. Die gibt es sonst nirgends.", 0, c); mo_.danach = mischZurueck_; return; }
    } else ui_.absatz({ x, 330 }, "Mindestens zwei Kleckse, dann siehst du hier deine neue Kreide.", 27, 520, MATT);
    for (size_t i = 0; i < s_.misch.size(); i++) { float yy = 660 + 62.f * float(i % 4), xx = x + 300.f * float(i / 4); ui_.linie({ xx, yy }, { xx + 60, yy - 8 }, 30, s_.misch[i].farbe, 1); ui_.text({ xx + 78, yy + 6 }, s_.misch[i].name, 22, HELL * .9f); }
    if (zurueckKnopf()) wechsel(mischZurueck_);
}

// ---------------------------------------------------------------- Atelier und Kapitel
void App::sEinrichten() {
    ui_.papier({ 90, 80, 1000, 890 }, DUNKEL, 51, 12); ui_.text({ 140, 160 }, "Dein Atelier", 54, GELB); ui_.text({ 1040, 158 }, euro(s_.cent), 30, GELB, Links::Rechts); float y = 250;
    for (auto& t : atelierTeile()) { bool hat = (s_.atelier & t.bit) != 0; ui_.text({ 140, y + 42 }, t.wozu, 22, MATT); if (hat) { ui_.text({ 140, y }, t.name, 34, GRUEN); ui_.symbol("haken", { 1010, y - 6 }, 36, GRUEN); } else if (ui_.knopf({ 140, y - 42, 860, 50 }, std::string(t.name) + "   " + euro(t.preis), 34, HELL)) { if (s_.kaufe(t.preis)) { int alt = s_.atelier; s_.atelier |= t.bit; s_.setzeVars(); if (t.bit == 32) s_.ruf = std::min(100.f, s_.ruf + 8); ereignisse(); moment(t.ding, t.name, t.wozu, 3); mo_.alt = alt; bool alle = true; for (auto& q : atelierTeile()) alle &= (s_.atelier & q.bit) != 0; if (alle) kette_.push_back({ "geschichte", "atelier_fertig" }); return; } hinweis("Dafür reicht es nicht."); } y += 112; }
    if (s_.palette && ui_.knopf({ 560, 990, 420, 56 }, "Farben mischen", 30, GELB)) { mischZurueck_ = Schirm::Einrichten; klecks_.clear(); wechsel(Schirm::Mischen); return; } if (zurueckKnopf()) wechsel(Schirm::Welt);
}
void App::zeigeZiele() {
    if (std::string j = jobZeile(); !j.empty()) { float b = ui_.textBreite(j, 22); ui_.papier({ 28, 876, b + 60, 46 }, DUNKEL, 53, 6); ui_.symbol("hand", { 56, 899 }, 26, GELB); ui_.text({ 80, 907 }, j, 22, HELL); }
    const std::string mal = s_.malText(); auto z = s_.ziele(); if (z.empty() && mal.empty()) return; std::string jetzt = s_.kapitelName() + mal;
    auto nebenbei = [&](float y) { if (mal.empty()) return; ui_.papier({ 28, y, ui_.textBreite(mal, 22) + 92, 46 }, DUNKEL, 57, 6); ui_.symbol("pinsel", { 58, y + 23 }, 28, hex(0xF08A3C)); ui_.text({ 84, y + 31 }, mal, 22, HELL); }; if (z.empty()) { nebenbei(152); return; } for (auto& q : z) jetzt += std::to_string(q.ist); if (jetzt != zielText_) { zielText_ = jetzt; zielZeit_ = 9; } zielZeit_ -= bildDt_;
    if (zielZeit_ < 0 && !ui_.ueber({ 20, 140, 420, 60 })) { for (size_t i = 0; i < z.size(); i++) if (!z[i].fertig()) { z = { z[i] }; break; } std::string t = z[0].text + (z[0].soll > 1 ? "  " + std::to_string(z[0].ist) + "/" + std::to_string(z[0].soll) : ""); ui_.papier({ 28, 152, ui_.textBreite(t, 22) + 84, 46 }, DUNKEL, 47, 6); ui_.kreis({ 56, 175 }, 9, 3, GELB); ui_.text({ 78, 183 }, t, 22, HELL); nebenbei(206); return; }      // klein, bis sich etwas aendert oder die Maus darauf zeigt
    float b = ui_.textBreite(s_.kapitelName(), 27) + 130; for (auto& q : z) b = std::max(b, ui_.textBreite(q.text, 22) + (q.soll > 1 ? 120.f : 56.f)); ui_.papier({ 28, 152, b + 34, 56 + 38.f * float(z.size()) }, DUNKEL, 47, 7); ui_.text({ 48, 186 }, "Kapitel " + std::to_string(std::min(10, s_.kapitel())) + ": " + s_.kapitelName(), 25, GELB); float y = 226;
    for (auto& q : z) { bool f = q.fertig(); if (f) ui_.symbol("haken", { 60, y - 7 }, 26, GRUEN); else ui_.kreis({ 60, y - 7 }, 9, 3, HELL); ui_.text({ 84, y }, q.text + (q.soll > 1 ? "  " + std::to_string(q.ist) + "/" + std::to_string(q.soll) : ""), 22, f ? GRUEN * .8f : HELL); y += 38; }
    nebenbei(152 + 56 + 38.f * float(z.size()) + 8);
}
void App::sKapitel(float) {
    float t = schirmZeit_; std::string n = "Kapitel " + std::to_string(kapitelNeu_), name = s_.kapitelName(); static const uint32_t F[] = { 0xE2483A, 0xF08A3C, 0xF4C948, 0x7FB65A, 0x3FA79B, 0x4C78C8, 0x8B62B8, 0xE58AA0, 0xCFE4F2, 0xF1E9DA };
    for (int i = 0; i < 10; i++) { float u = smooth01(.1f + .09f * float(i), .7f + .09f * float(i), t); if (u > 0 && i < kapitelNeu_) ui_.linie({ 360, 632 + 14.f * float(i) }, { 360 + 1200 * u, 626 + 14.f * float(i) }, 15, hex(F[i]), .95f); } ui_.text({ 960, 440 }, n, 40, HELL, Links::Mitte, clamp01(t * 2)); ui_.text({ 960, 560 }, name, 96, GELB, Links::Mitte, clamp01(t * 2 - .5f));
    if (t > 1.1f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_ESCAPE))) { int k = kapitelNeu_; kapitelNeu_ = 0; std::string kn = "kapitel_" + std::to_string(k); wechsel(Schirm::Welt); const char* d = k > 7 ? "schluss" : "geschichte"; if (s_.dialoge.hatKnoten(d, kn)) starteGespraech(d, kn); }
}
void App::rahmenGross(const Rahmen& r, float f, unsigned t) { vec3 m = (r.ecke[0] + r.ecke[2]) * .5f, e[4]; for (int i = 0; i < 4; i++) e[i] = m + (r.ecke[i] - m) * f + r.normale * .02f; r_.drawPicture(t, e, r.normale); }
void App::wandFertig() {       // das Bild klebt jetzt gross an der Mauer
    s_.papier[1]++; if (Werk* b = s_.werk(neuesWerk_)) { b->status = WerkStatus::Wand; b->an = nachtWand_; }
    s_.var.set("nachtwand_" + std::to_string(nachtWand_ + 1), 1); s_.var.set("nachtwand_tag", s_.tag); s_.ruf = std::min(100.f, s_.ruf + 5); int n = s_.var.get("nachtwand_1") + s_.var.get("nachtwand_2") + s_.var.get("nachtwand_3"); kette_.push_back({ "geschichte", "wand_" + std::to_string(n) }); nachtWand_ = -1;
}
void App::malortFertig() {
    const int i = malort_; malort_ = -1; const std::string wer = profil(malorte()[size_t(i)].wer).id, st = "st" + std::to_string(i - MAL_EINZEL); const bool streit = i >= MAL_EINZEL, neu = streit ? s_.var.get(st) != 2 : s_.var.get("mal_" + wer) == 1; neuesWerk_ = s_.malortFertig(i, lw_); ton_.spiele(Klang::Farbe); ereignisse();
    if (neu) kette_.push_back({ "malen", streit ? st + "_fertig" : "fertig_" + wer }); else hinweis("Neu übermalt.");
}
void App::testNachtWand() { neuesWerk_ = s_.fertig(lw_, "Wand"); wandFertig(); wechsel(Schirm::Welt); }
