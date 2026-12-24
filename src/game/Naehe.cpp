// Zeit miteinander: Leute kennenlernen, schlechte Tage merken, Erinnerungen malen. Hier gibt es nie Geld.
#include "game/Spiel.h"

static std::string id(Wer w) { return profil(w).id; }

const Erinnerung& erinnerung(Wer w) {
    static const Erinnerung E[] = {
        { "", "", "" },
        { "Alles war rot. Der Dampf, die Wand, unsere Gesichter. Und so warm.", "rot>=0.35 warm>=0.35", "werkrot" },
        { "Kurz vor Schluss, alle weg. An der Decke hat das Licht gewackelt. Blau, ganz hell.", "blau>=0.35 hell>=0.3", "tuerkis" },
        { "Im Mai war alles gelb. Bis oben an den Rand. Ganz ruhig.", "gelb>=0.35 ruhig>=0.35", "schwefelgelb" },
        { "Dann ging die Sonne auf. Das Wasser war orange und ganz hell.", "orange>=0.35 hell>=0.3", "orange" },
        { "Ein grüner Mantel. Ganz klein, ganz weit weg. Und sonst nur leer.", "gruen>=0.25 leer>=0.35", "kanalgruen" },
        { "Weiß und leer, bis zum Zaun. Und ganz hinten ein dunkler Punkt.", "hell>=0.35 leer>=0.3", "kalkweiss" },
        { "Die Tapete. Violett, mit hundert winzigen Blumen.", "violett>=0.35 detail>=0.35", "violett9" },
        { "Es ist ganz dunkel. Und dann kommt der Bus. Alle Fenster sind gelb.", "dunkel>=0.35 gelb>=0.2", "schwefelgelb" } };
    return E[std::clamp(int(w), 0, 8)];
}

int Spiel::naehe(Wer w) const { return var.get("naehe_" + id(w)); }
bool Spiel::schwererTag(Wer w) const { return var.get("schwer") == int(w) && !var.get("trost_" + id(w)); }

// leer = gerade nicht. Sonst der Knoten in naehe.txt
std::string Spiel::zeitKnoten(Wer w) const {
    const Person& p = leute[int(w)]; if (!p.da || p.hoch > 0 || p.inSzene || p.modus != Person::Plan || !kennt(w) || stunde > 23.f) return "";
    if (schwererTag(w)) return "s_" + id(w);
    if (var.get("zeit_" + id(w)) == tag || var.get("zeit_heute") >= 2) return "";
    static const int AB[] = { 6, 16, 28, 28 }; const int n = std::min(naehe(w), 3); if (vertrauen(w) < AB[n]) return "";
    return (n < 3 ? "n_" : "r_") + id(w) + (n < 3 ? "_" + std::to_string(n + 1) : "");
}
// Dafuer gibt es keinen Knopf. Man redet, man erledigt etwas zusammen, und irgendwann bleibt der andere einfach noch
std::string Spiel::gemeinsam(Wer w) const { return w < Wer::Brzoska || w > Wer::Juri || (!schwererTag(w) && var.get("warm_" + id(w)) < 5) ? "" : zeitKnoten(w); }
void Spiel::zeitVerbracht(Wer w, const std::string& knoten) { erlebnis("zeit", int(w));
    if (knoten.rfind("s_", 0) == 0) { var.set("trost_" + id(w), tag); var.set("schwer", 0); }
    else { var.add("naehe_" + id(w), 1); var.set("zeit_" + id(w), tag); var.add("zeit_heute", 1); }
    erlebt(w); vertrauenPlus(w, 4); var.set("warm_" + id(w), 0); stunde = std::min(24.5f, stunde + 1.f); setzeVars();
}
void Spiel::naeheMorgen() {      // ab und zu geht es jemandem schlecht. Man muss es selbst merken.
    var.set("zeit_heute", 0); var.set("schwer", 0); if (tag < 4 || hashU(seed_ * 7u + uint32_t(tag) * 401u) % 3u) return;
    std::vector<int> k; for (int i = 1; i <= int(Wer::Juri); i++) if (kennt(Wer(i)) && vertrauen(Wer(i)) >= 8 && naehe(Wer(i)) >= 1 && !var.get("trost_" + id(Wer(i)))) k.push_back(i);
    if (!k.empty()) var.set("schwer", k[hashU(seed_ + uint32_t(tag) * 17u) % k.size()]);
}
// Was jemand von sich aus sagt, wenn man vorbeikommt
void Spiel::naeheGruss(int i) {
    Person& p = leute[i]; const Wer w = Wer(i); if (!p.da || p.inSzene || p.modus != Person::Plan || !p.blase.empty() || ich.versteckt || p.raum != int(raum()) || std::abs(p.pos.x - ich.pos.x) > 3.2f) return;
    static const char* SCHWER[] = { "", "Ach. Sie sind es.", "...", "Hm.", "Guten Abend. Ja.", "Was guckst du so?", "Heute kein Eintrag.", "Ich habe gerade keine Zahlen.", "Hier ist besetzt." };
    static const char* LANGE[] = { "", "Da sind Sie ja! Ich hab zweimal für Sie mitgekocht.", "Wo WARST du? Ich hatte Theorien. Neun Stück!", "Warst weg. Hab ich gemerkt.", "Vier Tage ohne Sie. Ich habe nicht nachgezählt. Doch.", "Ach, du lebst noch. Mir egal. Wo warst du?", "Sie fehlten im Buch! Die Kollegin war in Sorge.", "Sie waren nicht hier. Mir ist das aufgefallen.", "Du warst vier Tage weg! Ich hab es mit Kreide gezählt." };
    if (schwererTag(w)) { if (var.get("schwer_gesagt") != tag) { var.set("schwer_gesagt", tag); p.blase = SCHWER[i]; p.blaseZeit = 5; p.miene = Miene::Traurig; } return; }
    const int letzt = var.get("da_" + id(w)); if (letzt && tag - letzt >= 4 && naehe(w) >= 1 && vertrauen(w) >= 15 && var.get("lange_" + id(w)) != tag) { var.set("lange_" + id(w), tag); var.set("da_" + id(w), tag); p.blase = LANGE[i]; p.blaseZeit = 7; p.miene = Miene::Froh; vertrauenPlus(w, 1); }
}
bool Spiel::erinnerungGemalt(Wer w, int wid) {
    Werk* b = werk(wid); if (!b) return false; const bool genau = pruefeAuftrag(b->g, leseWuensche(erinnerung(w).wunsch)).erfuellt; b->titel = std::string("Erinnerung von ") + profil(w).name;
    b->status = WerkStatus::Verschenkt; b->an = int(w); b->preisCent = 0; vertrauenPlus(w, genau ? 10 : 6); var.set("erinnert_" + id(w), genau ? 2 : 1); setzeVars(); return genau;
}
