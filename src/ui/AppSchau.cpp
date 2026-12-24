// Die eigene Ausstellung: Thema, Bilder, Gaeste. Danach steht man in der Ecke und hoert zu.
#include "ui/App.h"
#include "ui/Wissen.h"
#include <GLFW/glfw3.h>
static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), GRUEN = hex(0x9BD37A), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f);

void App::starteSchau() { schau_ = {}; schauThema_ = 0; schauWahl_.clear(); schauGast_.clear(); schauLaeuft_ = false; scroll_ = 0; for (int i = 1; i <= int(Wer::Ehmke); i++) if (Wer(i) != Wer::Hund && s_.kennt(Wer(i)) && s_.kommtNicht(Wer(i)).empty()) schauGast_.push_back(i); wechsel(Schirm::Schau); }
void App::sSchau(float dt) {
    if (schauLaeuft_) { schauAbend(dt); return; }
    ui_.text({ 80, 96 }, "Deine Ausstellung", 54, GELB); const auto& T = themen(); float y = 170; ui_.text({ 80, y }, "Welches Schild hängt an der Tür?", 26, HELL); y += 24;
    for (int i = 0; i < int(T.size()); i++) { const vec4 r(80, y, 430, 74); const bool an = i == schauThema_, ue = ui_.ueber(r); ui_.papier(r, an ? vec3(.20f, .16f, .10f) : DUNKEL, uint32_t(i + 5), 4); ui_.text({ 104, y + 32 }, T[size_t(i)].name, 27, an || ue ? GELB : HELL); ui_.text({ 104, y + 60 }, T[size_t(i)].wort, 21, MATT * 1.2f); if (ue && ui_.geklickt()) { schauThema_ = i; ton_.spiele(Klang::Blaettern); } y += 84; }
    std::vector<int> ids; for (auto it = s_.werke.rbegin(); it != s_.werke.rend(); ++it) if (it->status == WerkStatus::Eigen) ids.push_back(it->id); const auto& th = T[size_t(schauThema_)];
    std::stable_sort(ids.begin(), ids.end(), [&](int a, int b) { return themaPasst(th, *s_.werk(a)) > themaPasst(th, *s_.werk(b)); }); const int reihen = (int(ids.size()) + 3) / 4; if (ui_.rad() != 0) scroll_ = std::clamp(scroll_ - int(ui_.rad()), 0, std::max(0, reihen - 3));
    ui_.text({ 570, 170 }, "Welche Bilder? (3 bis 6)", 26, HELL); if (reihen > 3) ui_.text({ 1360, 170 }, "Mausrad: mehr", 21, MATT, Links::Rechts);
    for (int k = 0; k < 12; k++) { const int i = scroll_ * 4 + k; if (i >= int(ids.size())) break; const Werk& b = *s_.werk(ids[size_t(i)]); const vec4 r(570 + 202.f * float(k % 4), 196 + 224.f * float(k / 4), 180, 146); auto it = std::find(schauWahl_.begin(), schauWahl_.end(), b.id); const bool an = it != schauWahl_.end(), ue = ui_.ueber(r); bildRahmen(werkTextur(b.id), r, b.seiten(), an || ue); const float p = themaPasst(th, b); ui_.text({ r.x + 90, r.y + 180 }, p > .6f ? "passt gut" : p > .3f ? "passt etwas" : "passt nicht", 21, p > .6f ? GRUEN : p > .3f ? GELB : MATT, Links::Mitte); if (an) ui_.symbol("haken", { r.x + 160, r.y + 20 }, 38, GRUEN); if (ue && ui_.geklickt()) { if (an) schauWahl_.erase(it); else if (schauWahl_.size() < 6) schauWahl_.push_back(b.id); ton_.spiele(Klang::Blaettern); } }
    ui_.text({ 1430, 170 }, "Wen lädst du ein?", 26, HELL); y = 196; for (int i = 1; i <= int(Wer::Ehmke); i++) { const Wer w = Wer(i); if (w == Wer::Hund || !s_.kennt(w)) continue; const std::string nein = s_.kommtNicht(w); auto it = std::find(schauGast_.begin(), schauGast_.end(), i); const bool an = it != schauGast_.end(); const vec4 r(1420, y, 440, 50); const bool ue = nein.empty() && ui_.ueber(r); ui_.kreis({ 1444, y + 25 }, 13, 3, nein.empty() ? HELL : MATT * .6f); if (an) ui_.scheibe({ 1444, y + 25 }, 9, Figuren::kreide(w)); ui_.text({ 1474, y + 33 }, profil(w).name, 25, !nein.empty() ? MATT * .7f : ue ? GELB : HELL); if (!nein.empty()) { ui_.text({ 1474, y + 57 }, nein, 19, ROT * .8f); y += 20; } if (ue && ui_.geklickt()) { if (an) schauGast_.erase(it); else schauGast_.push_back(i); ton_.spiele(Klang::Blaettern); } y += 52; }
    const bool ok = schauWahl_.size() >= 3 && !schauGast_.empty(); if (!ok) ui_.text({ 1840, 940 }, schauWahl_.size() < 3 ? "Wähl noch mindestens " + std::to_string(3 - schauWahl_.size()) + (schauWahl_.size() == 2 ? " Bild." : " Bilder.") : "Lade jemanden ein.", 24, MATT * 1.2f, Links::Rechts);
    if (ui_.knopf({ 1320, 965, 520, 70 }, "Tür auf um 18 Uhr", 44, GELB, Links::Rechts, ok)) { schau_ = s_.schauStart(schauThema_, schauWahl_, schauGast_); schauLaeuft_ = true; notizen_.clear(); ton_.spiele(Klang::Tuer); kam_.x = (raumInfo(Raum::Atelier).x0 + raumInfo(Raum::Atelier).x1) * .5f; return; } if (zurueckKnopf("Doch nicht")) wechsel(Schirm::Welt);
}
void App::schauAbend(float dt) {
    for (auto& p : s_.leute) if (p.blaseZeit > 0 && (p.blaseZeit -= dt) <= 0) p.blase.clear();
    if (!schau_.ende && schirmZeit_ > .3f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_SPACE))) schau_.uhr = 0;
    if (s_.schauWeiter(schau_, dt)) { ton_.spiele(schau_.ende ? Klang::Kapitel : schau_.kauf ? Klang::Freude : Klang::Auswahl, 0, .8f); ereignisse(); if (schirm_ != Schirm::Schau) return; }
    const Thema& th = themen()[size_t(schau_.thema)]; { const std::string t = std::string("„") + th.name + "“"; const float b = ui_.textBreite(t, 40); ui_.papier({ 960 - b * .5f - 40, 30, b + 80, 74 }, DUNKEL, 21, 6); ui_.text({ 960, 82 }, t, 40, GELB, Links::Mitte); }
    ui_.papier({ 60, 760, 1800, 280 }, DUNKEL, 91, 12);
    if (schau_.ende) {
        ui_.text({ 120, 830 }, schau_.passt > .6f ? "Alles hat zusammengepasst. Die Leute reden noch auf der Straße darüber." : schau_.passt > .3f ? "Ein guter Abend. Manche haben das Thema gesucht." : "Die Leute mochten dich. Das Schild an der Tür haben sie nicht verstanden.", 32, HELL);
        ui_.text({ 120, 890 }, std::to_string(schau_.verkauft) + (schau_.verkauft == 1 ? " Bild verkauft: " : " Bilder verkauft: ") + euro(schau_.summe), 32, GELB); if (schau_.fremde > 1) ui_.text({ 120, 940 }, std::to_string(schau_.fremde) + " Fremde haben 1 € Eintritt bezahlt.", 28, MATT * 1.3f);
        if (ui_.knopf({ 1400, 950, 400, 60 }, "Licht aus", 42, GELB, Links::Rechts) || taste(GLFW_KEY_E) || taste(GLFW_KEY_ENTER)) { s_.szeneFertig(); schauLaeuft_ = false; ton_.spiele(Klang::Tuer); wechsel(Schirm::Welt); sichern(); } return;
    }
    if (!schau_.wer) { ui_.text({ 120, 850 }, "Die Tür geht auf. Es wird voll.", 36, HELL); return; }
    if (const Werk* b = s_.werk(schau_.werk)) { bildRahmen(werkTextur(b->id), { 100, 780, 320, 240 }, b->seiten(), false); if (schau_.kauf) ui_.scheibe({ 404, 1004 }, 13, ROT); ui_.text({ 480, 830 }, b->titel, 28, MATT * 1.3f); }
    ui_.text({ 480, 880 }, profil(Wer(schau_.wer)).name, 32, Figuren::kreide(Wer(schau_.wer))); ui_.absatz({ 480, 930 }, schau_.text, 32, 1000, HELL); if (schau_.kauf) ui_.text({ 1800, 850 }, "kauft es für " + euro(schau_.kauf), 36, GELB, Links::Rechts); ui_.text({ 1800, 1015 }, "Klick: weiter", 22, MATT, Links::Rechts);
}
