// Spielt das echte Spiel allein durch (nur im Testskript: "spiele <weg> <tage>")
#include "ui/App.h"
#include <GLFW/glfw3.h>

int App::testspieler(int weg) {      // eine Entscheidung; Rueckgabe: Taste, 0 nichts, -1 fertig
    static Rng z(91); static int schritt = 0, kap = 0, tagAlt = -1; static std::string knoten; Variablen& v = s_.var;
    if (kap != s_.kapitel()) { kap = s_.kapitel(); logLine("Tag " + std::to_string(s_.tag) + ": Kapitel " + std::to_string(kap) + " " + s_.kapitelName() + ", " + euro(s_.cent)); }
    switch (schirm_) {
    case Schirm::Gespraech:
        if (g_.art() == Gespraech::Art::Zeile) { if (werVonId(g_.zeile().wer) < Wer::ANZAHL && g_.zeile().wer != "ich" && werVonId(g_.zeile().wer) != Wer::Hund) { const Person& p = s_.leute[int(werVonId(g_.zeile().wer))]; if (schirmZeit_ > .5f && (!p.da || p.raum != int(s_.raum())) && knoten != g_.knoten()) { knoten = g_.knoten(); logLine("UNSICHTBAR spricht " + g_.zeile().wer + " in " + g_.person() + ":" + knoten); } } g_.weiter(); gespraechWeiter(); }
        else if (g_.art() == Gespraech::Art::Wahl) { int n = int(g_.wahlen().size()), w = z.i(n); if (g_.knoten().rfind("versammlung", 0) == 0 || g_.person() == "geschichte") for (int i = 0; i < n; i++) if (g_.hinweise()[size_t(i)].find("Weg") != std::string::npos) w = std::min(n - 1, weg - 1); if (n == 3 && s_.kapitel() == 5 && s_.raum() == Raum::Hof && g_.person() == "geschichte") w = weg - 1; g_.waehle(w); zuletzt_.clear(); gespraechWeiter(); }
        return 0;
    case Schirm::Handgriff: v.add("handgriffe", 1); fertigAktion(z.chance(.85f)); return 0;
    case Schirm::Moment: case Schirm::Kapitel: case Schirm::Nacht: case Schirm::Gutachten: return schirmZeit_ > 2.2f ? GLFW_KEY_E : 0;
    case Schirm::Welt: break;
    default: return schirmZeit_ > .3f ? GLFW_KEY_ESCAPE : 0;
    }
    if (imGespraech_ || !kette_.empty() || kapitelNeu_ || schirmZeit_ < .15f) return 0;
    if (v.get("abend_fertig")) return -1;
    if (tagAlt != s_.tag) { tagAlt = s_.tag; schritt = 0; }
    auto tu = [&](Tat t, int wer = -1) { for (auto& m : s_.moeglich()) if (m.tat == t && (wer < 0 || m.wer == wer)) { tat(m); return true; } return false; };
    auto hin = [&](float x) { if (s_.raum() != Raum::Strasse) s_.geheIn(Raum::Strasse); s_.ich.pos = { x, 0, 0 }; kam_.x = x; };
    int k = s_.kapitel(); schritt++; s_.stunde += .12f; if (s_.stunde > 23.5f || schritt > 150) { hin(Viertel::ort(Punkt::Schlafplatz).x); if (!tu(Tat::Schlafen)) logLine("Schlafen geht nicht"); schritt = 0; return 0; }
    if (schritt == 1) { int neu = 0; for (int i = 0; i < 3; i++) { lw_.neu(Papier::Karton, uint32_t(s_.tag * 7 + i)); malDemo(lw_, z.i(3)); int id = s_.fertig(lw_, ""); if (Werk* b = s_.werk(id)) { b->g.kopie = false; b->g.wert = 55 + z.range(0, 20); b->g.gekritzel = b->g.faul = false; b->wunschCent = s_.preisVorschlag(*b); neu++; } } return 0; }
    if (schritt == 2) { hin(s_.wagen ? s_.wagenX : Viertel::ort(Punkt::DeckeBruecke).x); std::vector<int> ids; for (auto& b : s_.werke) if (b.status == WerkStatus::Eigen) ids.push_back(b.id); s_.auslegen(ids); return 0; }
    if (!s_.satt && schritt == 3 && s_.kaufe(150)) { s_.satt = true; v.set("gegessen", 1); return 0; }
    if (schritt % 9 == 4) { for (int i = 1; i <= 8; i++) if (s_.leute[i].modus == Person::Wartet) { s_.verkaufe(Wer(i), s_.leute[i].angebotWerk, s_.leute[i].angebotCent); s_.leute[i].modus = Person::Plan; s_.leute[i].angebotWerk = -1; } }
    if (schritt % 12 == 5 && s_.auslage) for (int id : s_.auslageWerk) if (Werk* b = s_.werk(id)) { Wer w = Wer(1 + z.i(7)); int c = std::min(s_.wertFuer(w, *b), profil(w).budgetCent); s_.verkaufe(w, id, c); break; }      // die Zeit laeuft hier zu schnell fuer echte Kundschaft, die prueft spiel_test
    if (k >= 3 && !s_.wagen && s_.cent >= 18000 && s_.vertrauen(Wer::Tomek) >= 0) { hin(41); s_.leute[int(Wer::Tomek)].da = true; aktionTestWagen(); return 0; }
    if (k == 4 && !(s_.atelier & 64) && s_.cent >= 25000) { hin(raumInfo(Raum::Atelier).strasseX); if (!tu(Tat::Mieten)) logLine("Mieten geht nicht"); return 0; }
    if (k >= 4 && (s_.atelier & 64)) { for (auto& t : atelierTeile()) if (!(s_.atelier & t.bit) && s_.kaufe(t.preis)) { s_.atelier |= t.bit; moment(t.ding, t.name, t.wozu, 3); return 0; } if (!s_.palette && s_.kaufe(1200)) { s_.palette = true; s_.misch.push_back({ vec3(.4f, .6f, .3f), "Moos" }); return 0; } }
    if (k == 5 && s_.ziele()[0].fertig() && s_.stunde >= 19) { s_.geheIn(Raum::Hof); if (!tu(Tat::Versammlung)) logLine("Versammlung geht nicht"); return 0; }
    if (k == 6 && weg == 1 && s_.halle == 0 && s_.cent >= 30000 && s_.ziele()[0].fertig()) { s_.geheIn(Raum::Halle); if (!tu(Tat::Aufraeumen)) logLine("Aufraeumen geht nicht"); return 0; }
    if (k == 6 && weg == 2) { s_.kleidung = 3; for (auto& b : s_.werke) if (b.status <= WerkStatus::Ausgelegt && s_.stunde > 12) { b.g.wert = std::max(b.g.wert, 60.f); s_.einpacken(); s_.verkaufe(Wer::Sandmann, b.id, 2500); return 0; } }
    if (k == 6 && weg == 3 && s_.stunde >= 21) for (int i = 0; i < 3; i++) if (!v.get("nachtwand_" + std::to_string(i + 1)) && v.get("nachtwand_tag") != s_.tag) { hin(Spiel::nachtWandX(i)); if (!tu(Tat::Wand, i)) { logLine("Wand geht nicht " + std::to_string(i)); return 0; } malDemo(lw_, 1); testNachtWand(); return 0; }
    if (k == 7) { s_.geheIn(Raum::Halle); int n = 0; for (auto& b : s_.werke) n += b.status == WerkStatus::Wand && b.an < 0; if (n < 6) { s_.einpacken(); for (auto& b : s_.werke) if (n < 6 && b.status == WerkStatus::Eigen) { b.status = WerkStatus::Wand; b.an = -1; n++; } } else if (s_.stunde >= 18) { if (!tu(Tat::Oeffnen)) logLine("Oeffnen geht nicht"); return 0; } }
    Wer w = Wer(1 + z.i(8)); const Person& p = s_.leute[int(w)]; if (!p.da || p.inSzene || v.get(std::string("bot_") + profil(w).id) == s_.tag * 4 + int(s_.stunde / 6)) return 0;
    if (p.raum) { if (!s_.tuerZu(Raum(p.raum)).empty()) return 0; hin(raumInfo(Raum(p.raum)).strasseX); if (!tu(Tat::Tuer, p.raum)) logLine("Tuer geht nicht: " + std::string(raumInfo(Raum(p.raum)).id)); if (s_.raum() == Raum::Strasse) return 0; s_.ich.pos.x = p.pos.x - .9f; } else hin(p.pos.x + (p.pos.x > 80 ? -.9f : .9f));
    v.set(std::string("bot_") + profil(w).id, s_.tag * 4 + int(s_.stunde / 6)); if (!tu(Tat::Reden, int(w))) starteGespraech(profil(w).id, ""); return 0;
}
void App::aktionTestWagen() { starteGespraech("tomek", ""); s_.cent -= 18000; s_.wagen = true; s_.wagenX = 41; }
