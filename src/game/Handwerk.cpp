// Ton von der Scheibe und bemalte Sachen anderer Leute
#include "game/Spiel.h"

static std::string id(Wer w) { return profil(w).id; }
const std::vector<TopfWunsch>& topfWuensche() {      // Platz in der Welt, Groesse
    static const std::vector<TopfWunsch> T = {
        { Wer::Adomeit, "ein Napf für Sicherung", "breit und flach, innen hohl", Raum::Pforte, { 325.75f, .02f, -1.70f }, .40f }, { Wer::Juri, "eine Dose für Kronkorken", "hoch und tief ausgehöhlt", Raum::Strasse, { -30.35f, .02f, -1.75f }, .40f },
        { Wer::Brzoska, "eine Vase", "hoch, oben schmaler als unten", Raum::Kueche, { 205.0f, .82f, -1.9f }, .34f }, { Wer::Nilay, "eine Schale für verlorene Knöpfe", "breiter als hoch, innen hohl", Raum::Waschraum, { 245.0f, .98f, -2.3f }, .34f } };
    return T;
}
bool topfPasst(const TopfWunsch& t, const Topf& f) {
    const float b = f.breit(), v = b / std::max(.05f, f.hoch); switch (t.wer) { case Wer::Adomeit: return v >= 1.7f && f.loch >= .25f; case Wer::Juri: return v <= .95f && f.loch >= .5f; case Wer::Brzoska: { float u = 0; for (int i = 2; i < 12; i++) u = std::max(u, f.radius(float(i) / 19.f)); float o = 9; for (int i = 12; i < 20; i++) o = std::min(o, f.radius(float(i) / 19.f)); return v <= 1.05f && o < u * .72f && f.loch >= .2f; } default: return v >= 1.2f && f.loch >= .25f; }
}
int Spiel::tonOffen() const { int n = 0; for (auto& t : topfWuensche()) { if (var.get("ton_" + id(t.wer)) == 1) return n; n++; } return -1; }
int bunt(const std::vector<Tupfer>& t) { std::vector<vec3> f; for (auto& q : t) { bool neu = true; for (vec3 c : f) neu &= glm::length(c - q.f) > .12f; if (neu) f.push_back(q.f); } return int(f.size()); }
void Spiel::topfFertig(Topf& t, float sekunden, float anteil, const std::vector<Tupfer>& bunte) {
    const std::vector<Tupfer>& f = anteil < 0 ? t.farbe : bunte; const float voll = anteil < 0 ? std::min(15.f, float(t.farbe.size()) * .12f) : std::min(15.f, anteil * 22.f);
    t.id = ++topfId_; t.tag = tag; const int o = tonOffen(); t.fuer = o >= 0 ? int(topfWuensche()[size_t(o)].wer) : 0;
    t.note = std::clamp(30.f * clamp01(1.f - t.krumm() * 16.f) + (t.loch > .2f ? 18.f : 0.f) + 9.f * float(std::min(3, bunt(f))) + voll + std::min(10.f, sekunden * .12f), 0.f, 100.f);
    if (o >= 0) { const std::string n = id(Wer(t.fuer)); var.set("ton_" + n, 2); var.set("ton_passt_" + n, topfPasst(topfWuensche()[size_t(o)], t)); var.set("ton_schoen_" + n, t.note >= 48); farbFreude(Wer(t.fuer), f); }
    toepfe.push_back(t); stunde = std::min(24.5f, stunde + 1.f); setzeVars();
}
int Spiel::topfWert(const Topf& t, Wer w) const { return int((150.f + t.note * 26.f) * (w == Wer::Vogt ? 1.f : .45f) * (1.f + ruf / 90.f)) / 50 * 50; }
int Spiel::verkaufeTopf(Wer w) { Topf* b = nullptr; for (auto& t : toepfe) if (!t.status && !t.fuer && !steht(t) && (!b || t.note > b->note)) b = &t; if (!b) return 0; const int c = topfWert(*b, w); b->status = 1; gib(c); vertrauenPlus(w, 3); ruf = std::min(100.f, ruf + .8f); setzeVars(); return c; }
void Spiel::bemalt(const std::string& ding, const std::vector<Tupfer>& t, float anteil, const std::vector<Tupfer>& bunte) { const std::vector<Tupfer>& f = anteil < 0 ? t : bunte; const bool gut = anteil < 0 ? t.size() > 40 : anteil > .35f; sachen[ding] = t; var.set("sache_" + ding, 1 + gut + (gut && bunt(f) >= 3)); const Wer w = ding == "fahrrad" ? Wer::Juri : ding == "suppe" ? Wer::Brzoska : ding == "kanne" ? Wer::Adomeit : ding == "kopfhoerer" ? Wer::Nilay : Wer::Ich; if (w != Wer::Ich && gut) farbFreude(w, f); setzeVars(); }
