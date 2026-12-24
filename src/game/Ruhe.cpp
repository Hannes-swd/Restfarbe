// Wer hat heute etwas? Jeden Morgen wird ausgelost, der Rest hat einfach einen normalen Tag.
// Pro Person und Tag hoechstens eine Sache: Geschichte, Bitte/Frage oder gemeinsame Zeit.
#include "game/Spiel.h"
static std::string id(Wer w) { return profil(w).id; }

void Spiel::dranMorgen() {
    if (var.get("dran_tag") == tag) return; var.set("dran_tag", tag);
    std::vector<std::pair<float, int>> k; int kenn = 0; for (int i = 1; i <= int(Wer::Juri); i++) kenn += kennt(Wer(i)) && !gegangen(Wer(i));
    for (int i = 1; i <= int(Wer::Juri); i++) {
        const Wer w = Wer(i); if (!kennt(w) || gegangen(w)) continue; const int her = tag - var.get("dran_" + id(w)); if (her <= 1 && kenn > 2) continue;      // nie zwei Tage hintereinander
        k.push_back({ hashF(seed_ * 23u + uint32_t(tag) * 1319u + uint32_t(i) * 71u) + .16f * float(std::min(her, 8)), i });
    }
    std::sort(k.rbegin(), k.rend()); const uint32_t h = hashU(seed_ * 3u + uint32_t(tag) * 757u); const size_t n = kenn <= 3 ? 1 + h % 2u : 2 + h % 2u;
    for (size_t j = 0; j < std::min(n, k.size()); j++) var.set("dran_" + id(Wer(k[j].second)), tag);
}
void Spiel::erlebt(Wer w) { if (w > Wer::Ich && w < Wer::ANZAHL) var.set("erlebt_" + id(w), tag); var.set("letzt_ev", tag * 2400 + int(stunde * 100)); }
bool Spiel::verschnaufen() const { return var.get("letzt_ev") > 0 && tag * 2400 + int(stunde * 100) - var.get("letzt_ev") < 100; }      // eine Stunde im Spiel

Lust Spiel::lust(Wer w) const {
    const std::string n = id(w); if (var.get("erlebt_" + n) == tag || schwererTag(w)) return Lust::Nichts; const uint32_t h = hashU(seed_ * 29u + uint32_t(tag) * 431u + uint32_t(w) * 89u) % 10u;
    if (w > Wer::Juri) return h < 5 ? Lust::Bitte : Lust::Nichts;
    const bool zeit = var.get("warm_" + n) >= 3 && !zeitKnoten(w).empty(); if (var.get("dran_" + n) != tag) return h < 1 && zeit ? Lust::Zeit : Lust::Nichts;
    const bool bitte = extraRoh(w) >= 0 || malKnoten(w).rfind("danach_", 0) == 0; if (h >= 7 && zeit) return Lust::Zeit; return h >= 4 && bitte ? Lust::Bitte : Lust::Geschichte;
}
void Spiel::ruheVars() {       // die Gespraeche lesen ruhig_<name> und bleiben dann beim Plaudern
    for (int i = 1; i <= int(Wer::Juri); i++) { const Wer w = Wer(i); bool r = kennt(w) && lust(w) != Lust::Geschichte;
        if (w == Wer::Brzoska && var.get("brief_gelesen") > 0 && !var.get("haus_gerettet")) r = false;       // hier laeuft eine Frist
        if (w == Wer::Adomeit && kapitel() == 6 && var.get("weg") == 1) r = false; var.set("ruhig_" + id(w), r); }
}
