// Neue kleine Spiele fuer die Haende: entwirren, giessen, fangen, stapeln, wellen, puzzle, merken. Der Rahmen steht in AppNeu.cpp (sHandgriff).
#include "ui/App.h"
#include <GLFW/glfw3.h>
static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), GRUEN = hex(0x9BD37A), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f);
static const vec2 KN[] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 0 }, { 0, 2 }, { 2, 4 }, { 4, 6 } };      // Schnur von Knoten zu Knoten
static const vec3 LAMPE[] = { hex(0xF06A55), hex(0xF4C948), hex(0x6FC08A), hex(0x6A9BE8) };

static bool kreuzt(vec2 a, vec2 b, vec2 c, vec2 d) { auto s = [](vec2 p, vec2 q, vec2 r) { return (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x); }; return s(a, b, c) * s(a, b, d) < 0 && s(c, d, a) * s(c, d, b) < 0; }
static int kreuzungen(const std::vector<vec4>& p, bool* rot = nullptr) {
    int n = 0; for (size_t i = 0; i < std::size(KN); i++) for (size_t j = i + 1; j < std::size(KN); j++) { const int a = int(KN[i].x), b = int(KN[i].y), c = int(KN[j].x), d = int(KN[j].y); if (a == c || a == d || b == c || b == d) continue; if (kreuzt(vec2(p[size_t(a)]), vec2(p[size_t(b)]), vec2(p[size_t(c)]), vec2(p[size_t(d)]))) { n++; if (rot) rot[i] = rot[j] = true; } } return n;
}
static vec2 ringPlatz(int i) { const float a = float(i) * 2 * PI / 7.f - 1.2f; return { 960 + 400 * std::cos(a), 560 + 215 * std::sin(a) }; }
static vec2 puzzlePlatz(int i) { return { 660 + 200.f * float(i % 3), 320 + 200.f * float(i / 3) }; }

void App::spielStart(const std::string& art, Rng& q) {
    if (art == "entwirren") { int o[7] = { 0, 1, 2, 3, 4, 5, 6 }; for (int v = 0; v < 60; v++) { for (int i = 6; i > 0; i--) std::swap(o[i], o[q.i(i + 1)]); hgP_.clear(); for (int i = 0; i < 7; i++) hgP_.push_back(vec4(ringPlatz(o[i]) + vec2(q.sym(24), q.sym(20)), 0, 0)); if (kreuzungen(hgP_) >= 5) break; } }
    else if (art == "giessen") for (int i = 0; i < 3; i++) hgP_.push_back({ 640 + 320.f * float(i), .50f + .1f * float(q.i(4)), 0, 0 });      // x, Strich, Fuellung, fertig
    else if (art == "fangen") for (int i = 0; i < 9; i++) hgP_.push_back({ q.range(500, 1420), 250 - 150.f * float(i), q.f() * 6, 0 });      // x, y, Schwung, gefangen
    else if (art == "stapeln") hgAlt_ = 0;      // hgP_ sind die Kisten, die schon liegen
    else if (art == "wellen") { hgP_.push_back({ q.range(.15f, .85f), q.range(.25f, .9f), .5f, .5f }); hgP_.push_back({ q.range(.15f, .85f), q.range(.25f, .9f), 0, 0 }); if (std::abs(hgP_[0].x - .5f) < .15f) hgP_[0].x += .25f; if (std::abs(hgP_[1].x - hgP_[0].x) < .15f) hgP_[1].x = hgP_[0].x > .5f ? hgP_[0].x - .35f : hgP_[0].x + .35f; }      // Ziel: Abstand, Hoehe; Regler: Abstand, Hoehe
    else if (art == "puzzle") { int o[6] = { 0, 1, 2, 3, 4, 5 }; for (int i = 5; i > 0; i--) std::swap(o[i], o[q.i(i + 1)]); for (int i = 0; i < 6; i++) hgP_.push_back({ (o[i] % 2 ? 1290.f : 430.f) + q.sym(10), 295 + 165.f * float(o[i] / 2) + q.sym(8), float(q.i(3)), 0 }); }      // linke obere Ecke, Bild, liegt
    else if (art == "merken") { int vor = -1; for (int i = 0; i < 7; i++) { int l = q.i(4); if (l == vor) l = (l + 1 + q.i(3)) % 4; vor = l; hgP_.push_back({ float(l), 0, 0, 0 }); } }
}

// Testspieler fuer die Skripte: loest das Spiel ueber dieselbe Maus wie ein Mensch
App::HandMaus App::spielBot() {
    HandMaus b = hgBotAlt_; b.klick = false; const float t = hgZeit_; auto druck = [&](bool an) { b.klick = an && !b.unten; b.unten = an; }; const bool takt = std::fmod(t, .3f) < .12f;
    if (hgArt_ == "entwirren") { if (hgZug_ >= 0) { b.pos = ringPlatz(hgZug_); druck(glm::length(vec2(hgP_[size_t(hgZug_)]) - b.pos) > 2); } else { druck(false); for (int i = 0; i < 7; i++) if (glm::length(vec2(hgP_[size_t(i)]) - ringPlatz(i)) > 5) { b.pos = vec2(hgP_[size_t(i)]); druck(takt); break; } } }
    else if (hgArt_ == "giessen") druck(hgN_ < 3 && hgP_[size_t(hgN_)].z < hgP_[size_t(hgN_)].y - .02f && hgA_ <= 0);
    else if (hgArt_ == "fangen") { float best = -9999; for (auto& p : hgP_) if (p.w < 1 && p.y > best && p.y < 790) { best = p.y; b.pos = { p.x, 780 }; } }
    else if (hgArt_ == "stapeln") { const float x = kisteX(); druck(hgA_ <= 0 && std::abs(x - (hgP_.empty() ? 960.f : hgP_.back().x)) < 22 && !b.unten); }
    else if (hgArt_ == "wellen") { const vec4& z = hgN_ ? hgP_[1] : hgP_[0]; const bool erst = std::abs(hgP_[0].z - z.x) > .012f; b.pos = erst ? vec2(560 + 800 * z.x, 720) : vec2(560 + 800 * z.y, 800); druck(erst || std::abs(hgP_[0].w - z.y) > .012f); if (hgZug_ >= 0 && hgZug_ != (erst ? 0 : 1)) druck(false); }
    else if (hgArt_ == "puzzle") { if (hgZug_ >= 0) { b.pos = puzzlePlatz(hgZug_) + vec2(100); druck(glm::length(vec2(hgP_[size_t(hgZug_)]) - puzzlePlatz(hgZug_)) > 4); } else { druck(false); for (int i = 5; i >= 0; i--) if (hgP_[size_t(i)].w < 1) { b.pos = vec2(hgP_[size_t(i)]) + vec2(100); druck(takt); break; } } }
    else if (hgArt_ == "merken") { druck(false); if (hgZug_ >= 0 && takt) { b.pos = { 570 + 260.f * hgP_[size_t(hgZug_)].x, 560 }; druck(!hgBotAlt_.unten); } }
    return hgBotAlt_ = b;
}

float App::kisteX() const { return 960 + 330 * std::sin(hgZeit_ * (1.5f + .22f * float(hgP_.size())) + float(hgP_.size()) * 1.7f); }

bool App::spielBild(float dt, const char*& wie) {      // true, wenn geschafft
    const HandMaus maus = hgBot_ ? spielBot() : HandMaus{ ui_.maus(), ui_.gedrueckt(), ui_.geklickt() }; const vec2 m = maus.pos; if (hgA_ > 0) hgA_ -= dt;
    if (hgArt_ == "entwirren") {
        wie = "Zieh die Knoten auseinander, bis sich nichts mehr kreuzt."; if (hgZug_ < 0 && maus.klick) { float best = 60; for (int i = 0; i < 7; i++) if (const float d = glm::length(vec2(hgP_[size_t(i)]) - m); d < best) { best = d; hgZug_ = i; } if (hgZug_ >= 0) ton_.spiele(Klang::Auswahl, 0, .35f); }
        if (hgZug_ >= 0) { if (maus.unten) { hgP_[size_t(hgZug_)].x = std::clamp(m.x, 440.f, 1480.f); hgP_[size_t(hgZug_)].y = std::clamp(m.y, 310.f, 790.f); } else hgZug_ = -1; }
        bool rot[std::size(KN)]{}; const int n = kreuzungen(hgP_, rot); for (size_t i = 0; i < std::size(KN); i++) ui_.linie(vec2(hgP_[size_t(KN[i].x)]), vec2(hgP_[size_t(KN[i].y)]), 13, rot[i] ? ROT : hex(0xC9A06A), .95f, 0);
        for (int i = 0; i < 7; i++) { const vec2 p(hgP_[size_t(i)]); const bool an = i == hgZug_ || (hgZug_ < 0 && glm::length(p - m) < 60); ui_.scheibe(p, an ? 30.f : 24.f, an ? GELB : hex(0xE8CFA0)); ui_.kreis(p, 13, 5, hex(0x7A5638)); } ui_.text({ 960, 866 }, n ? "Noch " + std::to_string(n) + (n == 1 ? " Kreuzung" : " Kreuzungen") : "Frei!", 28, n ? ROT : GRUEN, Links::Mitte); return n == 0 && hgZug_ < 0;
    }
    if (hgArt_ == "giessen") {
        wie = "Halt die Maustaste gedrückt zum Einschenken. Lass am gelben Strich los."; const vec3 suppe = hex(0xE08A3A); const float TOL = .055f - .008f * float(hgStufe_); const int akt = hgN_; const bool giesst = akt < 3 && maus.unten && hgA_ <= 0 && hgZeit_ > .3f;
        for (int i = 0; i < 3; i++) {
            vec4& s = hgP_[size_t(i)]; const float o = 480, h = 260, br = 105; if (i == akt) {
                if (giesst) { hgAlt_ += dt; s.z += dt * (.16f + .22f * hgAlt_); if (int(hgAlt_ * 6) != int((hgAlt_ - dt) * 6)) ton_.spiele(Klang::Giessen, 0, .8f); } else if (hgAlt_ > 0) { hgAlt_ = 0; if (s.z >= s.y - TOL && s.z <= s.y + TOL) { s.w = 1; hgN_++; hgA_ = .35f; ton_.spiele(Klang::Bestaetigen); } }
                if (s.z > s.y + TOL) { s.z = 0; hgAlt_ = 0; hgA_ = .9f; ton_.spiele(Klang::Verlust, 0, .4f); hinweis("Zu viel! Noch mal.", ROT); }
            }
            const float y = o + h * (1 - s.z); if (s.z > .02f) ui_.schraffur({ s.x - br + 8, y, 2 * br - 16, h * s.z }, suppe, 6, 12, 14, 1); ui_.linie({ s.x - br, o - 20 }, { s.x - br + 14, o + h }, 14, HELL, 1, .02f); ui_.linie({ s.x + br, o - 20 }, { s.x + br - 14, o + h }, 14, HELL, 1, .02f); ui_.linie({ s.x - br + 10, o + h + 4 }, { s.x + br - 10, o + h + 4 }, 16, HELL, 1);
            ui_.linie({ s.x - br - 18, o + h * (1 - s.y) }, { s.x + br + 18, o + h * (1 - s.y) }, 9, s.w >= 1 ? GRUEN : GELB, 1, 0); if (s.w >= 1) ui_.symbol("haken", { s.x, 800 }, 46, GRUEN);
            if (i == akt) { const float k = giesst ? 1.f : 0.f; const vec2 t(s.x + 60, 372); ui_.scheibe(t, 44, hex(0x8A93A8)); ui_.linie(t + vec2(34, -10), t + vec2(130, -46), 16, hex(0x6A7288), 1, 0); if (k > 0) ui_.linie(t + vec2(-46, 10), { s.x + 8, std::max(y, o) }, 15 + 3 * std::sin(zeit_ * 30), suppe, 1); }
        } return hgN_ >= 3 && hgA_ <= 0;
    }
    if (hgArt_ == "fangen") {
        wie = "Beweg den Korb mit der Maus und fang alles, was herunterkommt."; static const vec3 C[] = { hex(0xE8EAF2), hex(0xF06A55), hex(0x6A9BE8), hex(0xF4C948), hex(0xA77BD0) }; const float kx = std::clamp(m.x, 470.f, 1450.f); int da = 0;
        for (int i = 0; i < int(hgP_.size()); i++) {
            vec4& p = hgP_[size_t(i)]; if (p.w >= 1) { da++; continue; } p.z += dt * 2.1f; p.y += dt * (165 + 28.f * float(hgStufe_) + 14.f * float(i % 4)); p.x = std::clamp(p.x + std::sin(p.z) * 130 * dt, 470.f, 1450.f);
            if (p.y > 715 && p.y < 800 && std::abs(p.x - kx) < 105) { p.w = 1; ton_.spiele(Klang::Muenze, 0, .35f); continue; } if (p.y > 840) { p.y = 250; p.x = 480 + 950 * hashF(uint32_t(hgZeit_ * 60) * 31u + uint32_t(i)); ton_.spiele(Klang::Blaettern, 0, .2f); } if (p.y < 290) continue;
            const vec3 c = C[i % 5]; const vec2 o(p.x, p.y); const float w = std::sin(p.z) * 12; if (i % 3 == 0) { ui_.schraffur({ o.x - 28, o.y - 28, 56, 62 }, c, 82 + w, 10, 12, 1); ui_.linie(o + vec2(-28, -22), o + vec2(-56, 8 + w), 20, c, 1); ui_.linie(o + vec2(28, -22), o + vec2(56, 8 - w), 20, c, 1); } else if (i % 3 == 1) { ui_.linie(o + vec2(-6, -34), o + vec2(-6 + w, 14), 26, c, 1); ui_.linie(o + vec2(-6 + w, 14), o + vec2(28 + w, 24), 24, c, 1); } else { ui_.linie(o + vec2(-24, -32), o + vec2(24, -32), 16, c, 1); ui_.linie(o + vec2(-15, -28), o + vec2(-20 + w, 38), 24, c, 1); ui_.linie(o + vec2(15, -28), o + vec2(20 + w, 38), 24, c, 1); }
        }
        const vec3 korb = hex(0xC08A50); ui_.schraffur({ kx - 88, 752, 176, 60 }, korb, 0, 13, 9, 1); for (int i = 0; i < 6; i++) ui_.linie({ kx - 80 + 32.f * float(i), 746 }, { kx - 70 + 28.f * float(i), 816 }, 8, korb * .75f, 1); ui_.linie({ kx - 100, 744 }, { kx + 100, 744 }, 15, korb * 1.2f, 1); ui_.text({ 1440, 866 }, std::to_string(da) + " von " + std::to_string(hgP_.size()), 28, GELB, Links::Rechts); return da == int(hgP_.size());
    }
    if (hgArt_ == "stapeln") {
        wie = "Klick oder drück Leertaste, wenn die Kiste genau über dem Stapel hängt."; const vec3 C[] = { hex(0xB5793F), hex(0x8A9A5A), hex(0xA8503A), hex(0x5E7FB8), hex(0xC9A24A) }; const float gr = 78; const int n = int(hgP_.size());
        auto kiste = [&](vec2 o, vec3 c) { ui_.schraffur({ o.x - 88, o.y - gr + 6, 176, gr - 10 }, c, 3, 13, 13, 1); ui_.rahmen({ o.x - 90, o.y - gr + 3, 180, gr - 6 }, 7, c * 1.35f); ui_.linie({ o.x - 78, o.y - 12 }, { o.x + 78, o.y - gr + 14 }, 7, c * .6f, 1, 0); }; const float boden = 815; ui_.linie({ 560, boden + 6 }, { 1360, boden + 6 }, 12, MATT * .7f, 1);
        for (int i = 0; i < n; i++) kiste({ hgP_[size_t(i)].x, boden - gr * float(i) }, C[i % 5]); const float x = kisteX();
        if (hgZug_ < 0 && n < 5) { ui_.linie({ x, 290 }, { x, 318 }, 7, HELL, 1); kiste({ x, 318 + gr }, C[n % 5]); if (hgA_ <= 0 && hgZeit_ > .3f && (maus.klick || taste(GLFW_KEY_SPACE))) { hgZug_ = 0; hgAlt_ = 318 + gr; hgFall_ = { x, 0 }; } }
        if (hgZug_ >= 0) {      // faellt
            hgFall_.y += 2600 * dt; hgAlt_ += hgFall_.y * dt; const float ziel = boden - gr * float(n); const bool passt = n == 0 || std::abs(hgFall_.x - hgP_.back().x) < 82 - 9.f * float(hgStufe_); if (hgZug_ == 0 && passt && hgAlt_ >= ziel) { hgP_.push_back({ hgFall_.x, 0, 0, 0 }); hgZug_ = -1; hgA_ = .25f; ton_.spiele(Klang::Kiste, 0, .9f); }
            else if (hgAlt_ > boden + 30) { hgZug_ = -1; hgA_ = .5f; ton_.spiele(Klang::Verlust, 0, .4f); if (n > 1) hgP_.pop_back(); hinweis("Daneben. Eine Kiste ist mit runtergefallen.", ROT); } else kiste({ hgFall_.x, hgAlt_ }, C[n % 5]);
        } return n >= 5 && hgA_ <= 0;
    }
    if (hgArt_ == "wellen") {
        wie = "Schieb die zwei Regler, bis deine helle Welle auf der gelben liegt."; vec4& r = hgP_[0]; const vec4 z = hgN_ ? hgP_[1] : hgP_[0]; if (hgZug_ >= 0 && !maus.unten) hgZug_ = -1; if (maus.klick) for (int i = 0; i < 2; i++) if (std::abs(m.y - (720 + 80.f * float(i))) < 38 && m.x > 520 && m.x < 1400) hgZug_ = i; if (hgZug_ >= 0) (hgZug_ ? r.w : r.z) = clamp01((m.x - 560) / 800);
        const float gut = std::max(std::abs(r.z - z.x), std::abs(r.w - z.y) * .8f), nah = clamp01(1 - gut * 2.6f); ui_.papier({ 440, 296, 1040, 350 }, vec3(.05f, .09f, .10f), 9, 6); auto welle = [&](float a, float h, vec3 c, float br, float lauf) { vec2 v(460, 470); for (int i = 0; i <= 90; i++) { const float x = 460 + 1000 * float(i) / 90; const vec2 p(x, 470 + 150 * h * std::sin((x - 960) * (.006f + .022f * a) + lauf)); if (i) ui_.linie(v, p, br, c, 1, 0); v = p; } };
        const float lauf = zeit_ * 1.6f; welle(z.x, z.y, GELB, 16, lauf); welle(r.z, r.w, HELL, 7, lauf); Rng q(uint32_t(zeit_ * 20)); for (int i = 0; i < int(34 * (1 - nah)); i++) { const vec2 p(q.range(460, 1460), q.range(310, 630)); ui_.linie(p, p + vec2(q.range(6, 30), 0), 5, MATT, .5f, 0); }
        static const char* N[] = { "Sender", "Stärke" }; for (int i = 0; i < 2; i++) { const float y = 720 + 80.f * float(i), v = i ? r.w : r.z; ui_.text({ 535, y + 9 }, N[i], 24, HELL, Links::Rechts); ui_.linie({ 560, y }, { 1360, y }, 10, MATT * .6f, 1, 0); ui_.scheibe({ 560 + 800 * v, y }, hgZug_ == i ? 28.f : 23.f, hgZug_ == i ? GELB : HELL); }
        if (hgZug_ >= 0 && int(hgZeit_ * 2.4f) != int((hgZeit_ - dt) * 2.4f)) ton_.spiele(Klang::Funk, 0, .25f + .75f * (1 - nah));      // je naeher, desto weniger Rauschen
        ui_.text({ 1440, 866 }, "Sender " + std::to_string(std::min(hgN_ + 1, 2)) + " von 2", 28, GELB, Links::Rechts); if (gut < .035f - .005f * float(hgStufe_) && hgZug_ < 0) { hgAlt_ += dt; if (hgAlt_ > .35f) { hgAlt_ = 0; hgN_++; ton_.spiele(Klang::Bestaetigen); if (hgN_ < 2) hinweis("Da ist jemand! Noch ein Sender.", GRUEN); } } else hgAlt_ = 0; return hgN_ >= 2;
    }
    if (hgArt_ == "puzzle") {
        wie = "Zieh jeden Fetzen an seinen Platz."; ui_.rahmen({ 652, 312, 616, 416 }, 5, MATT, .7f); if (hgZug_ < 0 && maus.klick) for (int i = 5; i >= 0; i--) { const vec4& p = hgP_[size_t(i)]; if (p.w < 1 && m.x > p.x && m.x < p.x + 200 && m.y > p.y && m.y < p.y + 200) { hgZug_ = i; hgFall_ = m - vec2(p); ton_.spiele(Klang::Blaettern, 0, .3f); break; } }
        if (hgZug_ >= 0) { vec4& p = hgP_[size_t(hgZug_)]; const vec2 z = puzzlePlatz(hgZug_); if (maus.unten) { const vec2 o = hgBot_ ? m - vec2(100) : m - hgFall_; p.x = std::clamp(o.x, 380.f, 1340.f); p.y = std::clamp(o.y, 280.f, 660.f); } else { if (glm::length(vec2(p) - z) < 55) { p.x = z.x; p.y = z.y; p.w = 1; ton_.spiele(Klang::Bestaetigen, 0, .6f); } hgZug_ = -1; } }
        const int motiv = int(hgP_[0].z); int da = 0; for (int runde = 0; runde < 3; runde++) for (int i = 0; i < 6; i++) {      // erst was liegt, dann der Rest, zuletzt der Fetzen in der Hand
            const vec4& p = hgP_[size_t(i)]; const int r = i == hgZug_ ? 2 : p.w >= 1 ? 0 : 1; if (r != runde) continue; da += p.w >= 1; ui_.papier({ p.x, p.y, 200, 200 }, vec3(.86f, .82f, .72f), uint32_t(i + 40), 5); const vec2 o = vec2(p) - puzzlePlatz(i) + vec2(660, 320); ui_.ausschnitt({ p.x + 3, p.y + 3, 194, 194 }); const vec3 t = hex(0x2A3C70), b = hex(0xC04A34), g = hex(0x4A8A5A), ge = hex(0xD9A02A);
            auto l = [&](float x, float y, float x2, float y2, float br, vec3 c) { ui_.linie(o + vec2(x, y), o + vec2(x2, y2), br, c, 1, .01f); };
            if (motiv == 0) { l(90, 340, 510, 340, 12, t); l(130, 340, 130, 170, 12, t); l(470, 340, 470, 170, 12, t); l(100, 180, 300, 50, 16, b); l(300, 50, 500, 180, 16, b); l(260, 340, 260, 230, 10, t); l(260, 230, 340, 230, 10, t); l(340, 230, 340, 340, 10, t); ui_.kreis(o + vec2(510, 70), 40, 12, ge); l(170, 220, 220, 260, 9, g); l(380, 220, 430, 260, 9, g); l(30, 370, 570, 372, 14, g); }
            else if (motiv == 1) { l(80, 250, 520, 250, 16, b); l(80, 250, 160, 340, 16, b); l(160, 340, 440, 340, 16, b); l(440, 340, 520, 250, 16, b); l(300, 250, 300, 40, 12, t); l(300, 45, 460, 215, 11, ge); l(300, 215, 460, 215, 11, ge); l(290, 80, 170, 215, 11, g); l(170, 215, 290, 215, 11, g); for (int k = 0; k < 6; k++) l(20 + 95.f * float(k), 370, 75 + 95.f * float(k), 355, 12, t); }
            else { ui_.kreis(o + vec2(170, 290), 75, 12, t); ui_.kreis(o + vec2(440, 290), 75, 12, t); l(170, 290, 260, 150, 13, b); l(260, 150, 390, 150, 13, b); l(390, 150, 440, 290, 13, b); l(170, 290, 310, 290, 13, b); l(310, 290, 390, 150, 13, b); l(260, 150, 245, 105, 11, t); l(205, 102, 285, 105, 14, ge); l(390, 150, 378, 85, 11, t); l(378, 85, 440, 75, 13, ge); l(20, 375, 580, 372, 12, g); }
            ui_.ausschnitt(vec4(0)); }
        ui_.text({ 1440, 866 }, std::to_string(da) + " von 6", 28, GELB, Links::Rechts); return da == 6;
    }
    // merken: erst zuschauen, dann nachmachen. hgZug_ -1 = vormachen, sonst die naechste Lampe
    const int lang = 3 + hgN_ + (hgStufe_ + 1) / 2; hgAlt_ += dt; int an = -1; wie = hgZug_ < 0 ? "Schau zu, welche Lampen leuchten." : "Jetzt du: Klick sie in derselben Reihenfolge an (oder 1 bis 4).";
    if (hgZug_ < 0) { const float t = (hgAlt_ - .7f) / .62f; const int k = int(std::floor(t)); if (t >= 0 && k < lang && t - float(k) < .7f) { an = int(hgP_[size_t(k)].x); if (hgP_[size_t(k)].y < 1) { hgP_[size_t(k)].y = 1; ton_.spiele(Klang::Auswahl, 0, .6f); } } if (k >= lang) { hgZug_ = 0; hgFall_ = { -1, 0 }; } }
    int wahl = -1; if (hgZug_ >= 0 && maus.klick) for (int i = 0; i < 4; i++) if (glm::length(vec2(570 + 260.f * float(i), 560) - m) < 100) wahl = i; if (hgZug_ >= 0) for (int i = 0; i < 4; i++) if (taste(GLFW_KEY_1 + i)) wahl = i;
    if (wahl >= 0) { hgFall_ = { float(wahl), .25f }; if (wahl == int(hgP_[size_t(hgZug_)].x)) { hgZug_++; ton_.spiele(Klang::Auswahl, 0, .7f); if (hgZug_ >= lang) { hgN_++; ton_.spiele(Klang::Bestaetigen); if (hgN_ >= 3) return true; hgZug_ = -1; hgAlt_ = -.3f; for (auto& p : hgP_) p.y = 0; } } else { ton_.spiele(Klang::Verlust, 0, .4f); hinweis("Das war eine andere. Schau noch mal zu.", ROT); hgZug_ = -1; hgAlt_ = -.4f; for (auto& p : hgP_) p.y = 0; } }
    if (hgFall_.y > 0) { hgFall_.y -= dt; an = int(hgFall_.x); }
    for (int i = 0; i < 4; i++) { const vec2 p(570 + 260.f * float(i), 560); ui_.linie({ p.x, 300 }, { p.x, 455 }, 7, MATT * .7f, 1); if (i == an) ui_.kreis(p, 116, 14, LAMPE[i] * .7f); ui_.scheibe(p, 88, i == an ? LAMPE[i] * 1.25f : LAMPE[i] * .32f); ui_.kreis(p, 92, 7, i == an ? HELL : MATT); ui_.text({ p.x, 720 }, std::to_string(i + 1), 28, MATT, Links::Mitte); }
    for (int i = 0; i < 3; i++) if (i < hgN_) ui_.scheibe({ 900 + 60.f * float(i), 800 }, 17, GRUEN); else ui_.kreis({ 900 + 60.f * float(i), 800 }, 17, 5, MATT); return false;
}
