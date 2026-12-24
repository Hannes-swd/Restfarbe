// Wo auf der Strasse liegt, was gerade zu tun ist
#include "game/Spiel.h"
static float draussenX(const Spiel& s, Wer w) { const Person& p = s.leute[int(w)]; if (p.da && p.raum) return raumInfo(Raum(p.raum)).strasseX; if (p.da) return p.pos.x; const int r = profil(w).raum; return r ? raumInfo(Raum(r)).strasseX : Viertel::ort(Punkt::Ausfahrt).x; }
std::vector<PlanZiel> Spiel::planZiele() const {
    std::vector<PlanZiel> l; const auto z = ziele(); auto ort = [](Punkt p) { return Viertel::ort(p).x; }; auto tuer = [](Raum r) { return raumInfo(r).strasseX; };
    auto leuteDie = [&](const std::function<bool(Wer)>& ja) { std::vector<float> x; for (int i = 1; i <= int(Wer::Juri); i++) if (const Person& p = leute[i]; ja(Wer(i)) && !gegangen(Wer(i)) && p.da) x.push_back(draussenX(*this, Wer(i))); std::sort(x.begin(), x.end(), [&](float a, float b) { return std::abs(a - ich.pos.x) < std::abs(b - ich.pos.x); }); if (x.size() > 3) x.resize(3); return x; };
    auto offen = [&](const char* k) { const std::string v = k; return leuteDie([this, v](Wer w) { return kennt(w) && !var.get(v + profil(w).id); }); };
    for (int i = 0; i < int(z.size()); i++) {
        if (z[size_t(i)].fertig()) continue; std::vector<float> x; const int k = kapitel(), weg = var.get("weg");
        switch (k * 10 + i) {
        case 10: x = { ort(Punkt::Kunstplatz) }; break; case 11: x = { ort(Punkt::DeckeBruecke), ort(Punkt::DeckeWerktor) }; break; case 12: x = { ort(Punkt::Automat) }; break;
        case 20: x = leuteDie([this](Wer w) { return !kennt(w); }); break; case 21: x = { BRETT_X }; break; case 22: x = { tuer(Raum::Kueche) }; break;
        case 30: x = { ort(Punkt::Wagen) }; break; case 31: x = { wagen ? wagenX : ort(Punkt::Wagen) }; break;
        case 40: case 41: x = { tuer(Raum::Atelier) }; break; case 42: x = { palette ? ort(Punkt::Kunstplatz) : ort(Punkt::Automat) }; break;
        case 50: for (Wer w : { Wer::Adomeit, Wer::Brzoska, Wer::Sandmann }) if (!var.get(std::string("werk_") + profil(w).id) && !gegangen(w)) x.push_back(draussenX(*this, w)); break; case 51: x = { tuer(Raum::Hof) }; break;
        case 60: if (weg == 1) x = offen("dabei_"); else if (weg == 2) x = { draussenX(*this, Wer::Sandmann) }; else x = { draussenX(*this, Wer::Kiki), draussenX(*this, Wer::Wuttke) }; break;
        case 61: if (weg == 1) x = { tuer(Raum::Halle) }; else if (weg == 2) x = { tuer(Raum::Laden) }; else for (int n = 0; n < 3; n++) if (!var.get("nachtwand_" + std::to_string(n + 1))) x.push_back(nachtWandX(n)); break;
        case 70: case 71: x = { tuer(Raum::Halle) }; break;
        case 100: x = { (atelier & 64) ? tuer(Raum::Atelier) : ort(Punkt::Kunstplatz) }; break; case 101: break; case 102: x = { tuer(Raum::Hof) }; break;
        default: { const std::string& t = z[size_t(i)].text; if (t.find("Frag Leute") == 0) x = offen("da_"); else if (t.find("Erzähl") == 0) x = offen("brief_"); else if (t.find("Atelier") != t.npos) x = { tuer(Raum::Atelier) }; else if (t.find("Schlafplatz") != t.npos) x = { ort(Punkt::Schlafplatz) }; break; }
        }
        l.push_back({ z[size_t(i)].text, x, 0 });
    }
    // Die Bitte, etwas zu bemalen
    if (const std::string t = malText(); !t.empty()) {
        const int m = malAufgabe(); const bool laeuft = m >= 0 && var.get(std::string("mal_") + profil(malorte()[size_t(m)].wer).id) == 1; const int q = streitOffen(); const Malort& o = malorte()[size_t(q >= 0 && !laeuft ? q : std::max(0, m))]; float x = o.raum == Raum::Strasse ? o.m.x : tuer(o.raum);
        if (t.rfind("Rede mit", 0) == 0) x = draussenX(*this, o.wer); else if (t.rfind("Hör dir", 0) == 0) x = draussenX(*this, o.gegen); l.push_back({ t, { x }, 1 });
    }
    if (const int j = var.get("brett_job")) l.push_back({ "Arbeit vom Brett", { vorlagen()[size_t(j - 1)].ort }, 1 }); return l;
}
