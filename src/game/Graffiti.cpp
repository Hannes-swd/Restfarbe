// Freies Spruehen: nachts an fast jede Wand. Ein Werk mit status Wand und an >= 1000 (darin steckt, wo es ist).
#include "game/Spiel.h"

float graffitiX(const Werk& b) { return float(b.an - 1000) * .1f - 60.f; }
Rahmen graffitiRahmen(float x) {
    float z = -2.9f, y = 1.55f; Viertel::freieWand(x, z, y); Rahmen r; const vec3 m(x, y, z + .035f), U(SPRUEH_B * .5f, 0, 0), V(0, SPRUEH_H * .5f, 0); r.ecke[0] = m - U + V; r.ecke[1] = m + U + V; r.ecke[2] = m + U - V; r.ecke[3] = m - U - V; r.normale = { 0, 0, 1 }; return r;
}
bool Spiel::kannSpruehen(float x) const {
    float z, y; if (!Viertel::freieWand(x, z, y)) return false;
    for (int i = 1; i < int(Raum::Stadt); i++) if (std::abs(raumInfo(Raum(i)).strasseX - x) < SPRUEH_B * .5f + .55f) return false;
    if (std::abs(x - 3.9f) < 2.4f || std::abs(BRETT_X - x) < 1.9f) return false;      // Haltestelle und Brett
    for (float p : PLAN_X) if (std::abs(p - x) < 1.7f) return false; for (int i = 0; i < 3; i++) if (std::abs(nachtWandX(i) - x) < 1.7f) return false;
    for (auto& o : malorte()) if (o.raum == Raum::Strasse && std::abs(o.m.x - x) < (o.b + SPRUEH_B) * .5f && std::abs(o.m.y - y) < (o.h + SPRUEH_H) * .5f) return false;
    return !(wagen && std::abs(wagenX - x) < 2.2f);
}
int Spiel::graffitiZahl() const { int n = 0; for (auto& b : werke) n += b.status == WerkStatus::Wand && b.an >= 1000; return n; }
int Spiel::graffitiFertig(const Leinwand& l, float x, bool erwischt) {
    papier[int(l.papier())]++; const int id = fertig(l, "Graffiti"); Werk* b = werk(id); if (!b) return -1;
    for (auto& w : werke) if (w.status == WerkStatus::Wand && w.an >= 1000 && std::abs(graffitiX(w) - x) < SPRUEH_B * .8f) { w.status = WerkStatus::Verloren; w.an = -1; }      // uebermalt
    wandBild(*b, l, { 0, 0, float(l.w()), float(l.h()) }); b->status = WerkStatus::Wand; b->an = 1000 + int((x + 60.f) * 10.f + .5f);
    const int gut = b->g.striche < 5 || b->g.wert < 14 ? 0 : b->g.wert < 45 ? 1 : 2; var.set("spr_gut", gut); var.add("spr_zahl", 1); var.set("spr_letzt", id);
    if (!erwischt && var.get("spr_tag") != tag) { ruf = std::min(100.f, ruf + 1.f + 1.5f * float(gut)); vertrauenPlus(Wer::Kiki, 1 + gut); } var.set("spr_tag", tag); erlebnis(erwischt ? "erwischt" : "spruehen", id); setzeVars(); return id;
}
void Spiel::graffitiWeg() { if (Werk* b = werk(var.get("spr_letzt")); b && b->status == WerkStatus::Wand && b->an >= 1000) { b->status = WerkStatus::Verloren; b->an = -1; } }
void Spiel::graffitiMorgen() {      // Schmierereien schrubbt Herr Adomeit weg, gute Bilder bleiben
    int weg = 0; for (auto& b : werke) if (b.status == WerkStatus::Wand && b.an >= 1000 && b.g.wert < 14 && tag - b.tag >= 3) { b.status = WerkStatus::Verloren; b.an = -1; weg++; }
    if (weg && !gegangen(Wer::Adomeit)) post.push_back("Herr Adomeit hat eine Wand geschrubbt. Er sagt: Das war kein Bild, das war Geschmier.");
}
void Spiel::graffitiTick(float dt) {      // wer tagsueber daran vorbeigeht, sagt manchmal etwas
    if ((sprayUhr_ -= dt) > 0 || phase() >= 3 || raum() != Raum::Strasse) return; sprayUhr_ = 1.f;
    for (auto& b : werke) if (b.status == WerkStatus::Wand && b.an >= 1000 && std::abs(graffitiX(b) - ich.pos.x) < 11) for (int i = 1; i <= int(Wer::Juri); i++) {
        Person& p = leute[i]; if (!p.da || p.raum || p.inSzene || p.hoch > 0 || p.blaseZeit > 0 || std::abs(p.pos.x - graffitiX(b)) > 1.4f) continue; const std::string k = "sg_" + std::to_string(b.id) + "_" + profil(Wer(i)).id; if (var.get(k)) continue; var.set(k, 1);
        const float g = gefaellt(Wer(i), b); if (rng_.chance(.45f)) { sprayUhr_ = 6; continue; } const Reaktion r = reagiere(Wer(i), b, rng_.next()); p.blase = r.text; p.blaseZeit = 4.f + float(r.text.size()) * .05f; p.miene = g > .15f ? Miene::Froh : g < -.1f ? Miene::Skeptisch : Miene::Neutral; if (g > .15f) vertrauenPlus(Wer(i), 1); sprayUhr_ = 45; return;
    }
}
