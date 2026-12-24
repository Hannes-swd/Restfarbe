// Tueren zeichnen und die kurze Szene, wenn du selbst hinein- oder hinausgehst
#include "ui/App.h"

void App::starteGang(Raum zu) {
    if (bot_ || gangT_ >= 0) { if (gangT_ < 0) gangWechsel(zu); return; }
    gangT_ = 0; gangZu_ = zu; gangAus_ = s_.raum(); gangRaus_ = gangAus_ != Raum::Strasse && draussenVor(gangAus_) == zu; gangDa_ = false; gangVon_ = s_.ich.pos; gangTag_ = s_.tag; s_.ich.versteckt = false; s_.betteln(false); ton_.spiele(Klang::Tuer);
}
void App::gangWechsel(Raum zu) { if (s_.raum() == Raum::Stadt && zu == Raum::Strasse) { s_.einpacken(); s_.stunde = std::min(24.4f, s_.stunde + 1.f); hinweis("Zurück in Unterwerk."); } s_.geheIn(zu); dunkel_ = 0; }
void App::gangIch(float dt) {
    if (gangT_ < 0) return; if (schirm_ != Schirm::Welt || s_.tag != gangTag_) { if (s_.tag != gangTag_ || schirm_ == Schirm::Titel) { gangT_ = -1; s_.ich.pos.y = 0; } return; }
    gangT_ += dt / (gangDa_ ? .95f : .90f); const Raum tuer = gangRaus_ ? gangAus_ : gangZu_; const float k = std::min(1.f, gangT_);
    if (!gangDa_) {
        const Raum t = tuer; gangSchritt(s_.ich.pos, s_.ich.yaw, s_.ich.schritt, s_.ich.tun, gangVon_, tuerSchwelle(t, gangRaus_), k, false, dt); if (gangT_ < 1) return;
        gangWechsel(gangZu_); gangBis_ = s_.ich.pos; gangVon_ = tuerSchwelle(t, !gangRaus_); s_.ich.pos = gangVon_; gangDa_ = true; gangT_ = 0; ton_.spiele(Klang::Tuer, 0, .6f); return;
    }
    gangSchritt(s_.ich.pos, s_.ich.yaw, s_.ich.schritt, s_.ich.tun, gangVon_, gangBis_, k, true, dt); if (gangT_ >= 1) { gangT_ = -1; s_.ich.pos = gangBis_; }
}
void App::tuerenWelt(Raum bild, std::vector<Stroke>& dyn) {
    float offen[int(Raum::ANZAHL)]{}; bool andere[int(Raum::ANZAHL)]{};
    for (int i = 1; i < WER_ANZAHL; i++) { const Person& p = s_.leute[size_t(i)]; if (!p.da || p.gang < 0 || Raum(p.raum) != bild) continue; const float o = gangOffen(p.gang, p.gangRaus); if (o > offen[p.gangTuer]) { offen[p.gangTuer] = o; andere[p.gangTuer] = true; } }
    if (gangT_ >= 0) { const Raum t = gangRaus_ ? gangAus_ : gangZu_; if (t != Raum::Strasse && s_.raum() == bild) offen[int(t)] = std::max(offen[int(t)], gangOffen(std::min(1.f, gangT_), gangDa_)); }
    for (int i = 1; i < int(Raum::ANZAHL); i++) {
        const Raum r = Raum(i); const bool innen = r == bild; if (r == Raum::Stadt || (!innen && draussenVor(r) != bild)) continue; const RaumInfo& ri = raumInfo(r); if (innen && ri.draussen) continue; Tuerblatt t = tuerblatt(r); if (innen) { t.x = ri.tuerX; t.y = 0; t.z = -2.95f; t.b = .46f; t.h = r == Raum::Halle ? 2.2f : 2.08f; t.immer = false; } const float o = offen[i];
        if (o > .01f && tuerWar_[i] <= .01f && andere[i]) ton_.spiele(Klang::Tuer, std::clamp((t.x - s_.ich.pos.x) / 9.f, -1.f, 1.f), .35f); tuerWar_[i] = o; if ((o <= .005f && !t.immer) || std::abs(t.x - kam_.x) > 16) continue;
        Rng q(uint32_t(i) * 131u + 9u); const int zone = innen ? 0 : ri.zone; const vec3 n(0, 0, 1), farbe = hex(t.farbe), kante = hex(t.kante); auto st = [&](vec3 a, vec3 b, float w, vec3 nn, vec3 f, Kind k, float druck = 1.f) { dyn.push_back(makeStroke(a, (a + b) * .5f, b, w, nn, f, druck, q.f() * 50, k, zone)); };
        if (o > .005f) for (int k = 0; k < 9; k++) { const float x = t.x - t.b + .06f + (2 * t.b - .12f) * float(k) / 8.f; st({ x, t.y + .02f, t.z + .02f }, { x, t.y + t.h - .02f, t.z + .02f }, .17f, n, innen ? vec3(.10f, .09f, .13f) : glm::mix(vec3(.13f, .09f, .10f), vec3(.62f, .40f, .20f), .55f - .06f * std::abs(float(k) - 4.f)), Kind::Fill, 1.15f); }      // drinnen brennt Licht
        for (float s : { -1.f, 1.f }) st({ t.x + s * (t.b + .04f), t.y, t.z + .05f }, { t.x + s * (t.b + .04f), t.y + t.h + .04f, t.z + .05f }, .09f, n, kante * .8f, Kind::Line); st({ t.x - t.b - .08f, t.y + t.h + .05f, t.z + .05f }, { t.x + t.b + .08f, t.y + t.h + .05f, t.z + .05f }, .09f, n, kante * .85f, Kind::Line);
        // Das Blatt haengt links und schwingt nach vorn. Ein Stueck offen rueckt es vor die Person, damit es sie beim Zugehen verdeckt
        const float w = glm::radians(102.f) * o, vor = .56f * smooth01(0.f, .16f, o); const vec3 u(std::cos(w), 0, std::sin(w)), nn(-std::sin(w), 0, std::cos(w)), h(t.x - t.b, t.y, t.z + .06f + vor); const vec3 flach = glm::normalize(nn + vec3(0, 0, .35f)); auto p = [&](float a, float b, float v = 0) { return h + u * (a * 2 * t.b) + vec3(0, b * t.h, 0) + nn * v; };
        for (int k = 0; k < 8; k++) { const float a = (float(k) + .5f) / 8.f; for (int j = 0; j < 2; j++) st(p(a, .01f + .48f * float(j)), p(a + q.sym(.02f), .53f + .46f * float(j)), .19f * t.b / .46f, flach, farbe * q.range(.84f, 1.08f), Kind::Fill, 1.1f); }
        auto kasten = [&](float a0, float b0, float a1, float b1, float d, vec3 f) { const vec3 e[4] = { p(a0, b0, .015f), p(a1, b0, .015f), p(a1, b1, .015f), p(a0, b1, .015f) }; for (int k = 0; k < 4; k++) st(e[k], e[(k + 1) % 4], d, flach, f, Kind::Line, .95f); }; kasten(.02f, .005f, .98f, .995f, .035f, kante); kasten(.17f, .08f, .83f, .42f, .022f, kante * .85f); kasten(.17f, .50f, .83f, .92f, .022f, kante * .85f); st(p(.88f, .46f, .04f), p(.76f, .46f, .04f), .045f, flach, hex(0xE8C468), Kind::Line);
    }
}
