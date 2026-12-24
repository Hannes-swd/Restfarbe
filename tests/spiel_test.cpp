// Spielt die Logik ohne Bild durch: Geld, Tagesablauf, Streife, Handel, Speichern
#include "game/Spiel.h"
#include "world/Viertel.h"
#include <cstdio>
#include <filesystem>
#include <future>
static int fehler = 0;
#define PRUEFE(x) do { if (!(x)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)

static int kunstBild(Spiel& s, float wert, std::initializer_list<std::pair<Zug, float>> z) {   // Bild mit vorgegebenem Gutachten
    Werk b; b.id = s.naechsteId++; b.w = 40; b.h = 30; b.rgba.assign(40 * 30 * 4, 200); b.titel = "Probe " + std::to_string(b.id); b.tag = s.tag; b.g.wert = b.g.koennen = b.g.muehe = wert; for (auto& [k, v] : z) b.g.zug[size_t(k)] = v; s.werke.push_back(b); return b.id;
}
static void lauf(Spiel& s, float sek, Steuerung st = {}, bool malt = false) { int t = s.tag; for (float x = 0; x < sek && s.tag == t; x += .05f) { s.update(.05f, st, malt); } }

static Zug Z(int i) { return Zug(i % ZUG_ANZAHL); }
int main() {
    Spiel s; std::string err; if (!s.ladeDialoge(err)) { std::printf("Dialoge: %s\n", err.c_str()); return 1; }
    // Tagesplaene: jede Station gueltig und in der Zeit sortiert
    for (int w = 1; w <= int(Wer::Juri); w++) for (int t = 1; t < 9; t++) { auto p = tagesplan(Wer(w), t, s.var); float vor = 7; PRUEFE(!p.empty()); for (auto& x : p) { PRUEFE(x.bis > vor); vor = x.bis; PRUEFE(x.x >= Viertel::minX() && x.x <= Viertel::maxX()); } PRUEFE(vor >= 25); }
    // Jede Person ist an jedem Tag irgendwann da (Sandmann nicht jeden Tag)
    s.neu(5); bool gesehen[WER_ANZAHL]{}; while (s.tag < 3) { s.update(.1f, {}, false); for (int i = 1; i <= int(Wer::Juri); i++) { gesehen[i] |= s.leute[i].da; PRUEFE(s.leute[i].raum ? raumVonX(s.leute[i].pos.x) == Raum(s.leute[i].raum) : s.leute[i].pos.x > -61 && s.leute[i].pos.x < 91); } if (s.leute[4].pos.x > 1e9f) break; for (int i = 1; i <= 8; i++) { auto& p = s.leute[i]; static int n = 0; if ((p.raum ? raumVonX(p.pos.x) != Raum(p.raum) : p.pos.x > 91 || p.pos.x < -61) && n++ < 4) std::printf("%s tag %d %.2f h raum %d x %.1f modus %d da %d hoch %.1f\n", profil(Wer(i)).id, s.tag, s.stunde, p.raum, p.pos.x, int(p.modus), int(p.da), p.hoch); } s.ereignisse.clear(); } for (int i = 1; i <= int(Wer::Juri); i++) PRUEFE(gesehen[i]);

    // Geschmack: dasselbe Bild ist verschieden viel wert
    s.neu(5); int rot = kunstBild(s, 60, { {Z_rot, .8f}, {Z_warm, .7f}, {Z_ruhig, .5f} }), leer = kunstBild(s, 60, { {Z_leer, .8f}, {Z_kontrast, .8f}, {Z_flaechig, .7f} }); int faul = kunstBild(s, 4, {}); s.werk(faul)->g.faul = true;
    PRUEFE(gefallen(profil(Wer::Brzoska), s.werk(rot)->g) > gefallen(profil(Wer::Sandmann), s.werk(rot)->g)); PRUEFE(gefallen(profil(Wer::Sandmann), s.werk(leer)->g) > gefallen(profil(Wer::Juri), s.werk(leer)->g)); for (int w = 1; w <= 8; w++) PRUEFE(s.wertFuer(Wer(w), *s.werk(faul)) < 60);
    // Handeln: gierig sein beleidigt, das Angebot steigt nie ueber den Geldbeutel
    { Handel h = s.handelStart(Wer::Brzoska, rot); PRUEFE(h.angebot > 0 && h.angebot <= profil(Wer::Brzoska).budgetCent); PRUEFE(s.fordere(h, h.wert * 5) == HandelAntwort::Beleidigt); }
    for (int w = 1; w <= 8; w++) { Handel h = s.handelStart(Wer(w), rot); if (h.angebot <= 0) continue; int vor = h.angebot; HandelAntwort a = s.fordere(h, vor); PRUEFE(a == HandelAntwort::Ja); for (int i = 0; i < 6; i++) { a = s.fordere(h, h.angebot + 50); PRUEFE(h.angebot <= h.budget); if (a == HandelAntwort::Beleidigt) break; } }
    { int c = s.cent; s.verkaufe(Wer::Nilay, rot, 700); PRUEFE(s.cent == c + 700 && s.werk(rot)->status == WerkStatus::Verkauft && s.vertrauen(Wer::Nilay) > 0 && s.ruf > 0); s.verschenke(Wer::Juri, leer); PRUEFE(s.werk(leer)->status == WerkStatus::Verschenkt); }

    // Streife: wer abends mit Bild auf der Strasse steht, wird erwischt, im Versteck nicht
    int erwischt = 0, sicher = 0; for (int k = 0; k < 6; k++) { s.neu(uint32_t(20 + k)); kunstBild(s, 40, {}); s.stunde = 17.2f; s.ich.pos = { -20, 0, 0 }; for (int i = 0; i < 2400; i++) { s.update(.05f, {}, false); for (auto& e : s.ereignisse) if (e.typ == Ereignis::Kontrolle) { erwischt++; i = 9999; } s.ereignisse.clear(); }
        s.neu(uint32_t(20 + k)); kunstBild(s, 40, {}); s.stunde = 17.2f; s.ich.pos = { -17, 0, -1.4f }; s.verstecken(true); bool e2 = false; for (int i = 0; i < 2400; i++) { s.update(.05f, {}, false); for (auto& e : s.ereignisse) e2 |= e.typ == Ereignis::Kontrolle; s.ereignisse.clear(); } sicher += !e2; } PRUEFE(erwischt >= 5); PRUEFE(sicher == 6);

    // Ein ganz normales Leben: pro Tag drei Bilder malen, auslegen, sonst nichts. Wie lange bis zum Wagen?
    struct Art { const char* n; float wert; int proTag; float von, bis; }; struct Erg { float tag, g5, g10, ruf, verk; };
    auto leben = [](Art a) {
        Spiel s; std::string e; s.ladeDialoge(e); Erg o{}; const int N = 5;
        for (int k = 0; k < N; k++) {
            s.neu(uint32_t(100 + k)); Rng r(uint32_t(k + 1)); int wagenTag = 21, t5 = 0, t10 = 0;
            while (s.tag <= 20) {
                int t = s.tag; s.ich.pos = Viertel::ort(t % 2 ? Punkt::DeckeBruecke : Punkt::DeckeWerktor); s.var.set("standgebuehr", 1);
                for (int b = 0; b < a.proTag; b++) { auto z = [&](float u, float v) { return std::pair<Zug, float>{ Zug(r.i(ZUG_ANZAHL)), r.range(u, v) }; }; kunstBild(s, a.wert + r.sym(10), { z(.5f, .9f), z(.4f, .8f), z(.4f, .8f), z(.3f, .7f), z(.3f, .6f) }); lauf(s, 130, {}, true); }
                while (s.tag == t && s.stunde < 21) {
                    std::vector<int> ids; for (auto& w : s.werke) if (w.status <= WerkStatus::Ausgelegt) ids.push_back(w.id);
                    if (!s.auslage && !ids.empty()) { std::reverse(ids.begin(), ids.end()); s.auslegen(ids); } s.update(.05f, {}, false);
                    for (int i = 1; i <= 8; i++) if (s.leute[i].modus == Person::Wartet && s.leute[i].uhr < 20) { s.verkaufe(Wer(i), s.leute[i].angebotWerk, s.leute[i].angebotCent); o.verk += 1.f / N / 20; s.leute[i].modus = Person::Plan; s.leute[i].angebotWerk = -1; } s.ereignisse.clear();
                }
                if (t % 2 == 0) for (int q : s.aushang()) if (vorlagen()[size_t(q)].griff[0] && s.nimmZettel(q)) s.jobFertig();      // jeden zweiten Tag eine Arbeit vom Brett
                if (!s.satt && s.kaufe(150)) s.satt = true; if (s.cent >= 18000 && wagenTag == 21) wagenTag = t; if (t == 5) t5 = s.cent; if (t == 10) t10 = s.cent; if (s.tag == t) s.schlafen(); s.ereignisse.clear();
            }
            o.tag += float(wagenTag) / N; o.g5 += float(t5) / N / 100; o.g10 += float(t10) / N / 100; o.ruf += s.ruf / N;
        }
        return o;
    };
    const Art arten[] = { { "Anfaenger (Wert 35)", 35, 2, 8, 20 }, { "normal (Wert 55)", 55, 3, 4, 12 }, { "sehr gut (Wert 80)", 80, 3, 2, 9 } };
    std::vector<std::future<Erg>> f; for (const Art& a : arten) f.push_back(std::async(std::launch::async, leben, a));
    std::printf("%-22s %8s %8s %8s %6s %12s\n", "Spielweise", "Wagentag", "Geld T5", "Geld T10", "Ruf", "Verkauf/Tag");
    for (size_t i = 0; i < f.size(); i++) { Erg o = f[i].get(); std::printf("%-22s %8.1f %7.0f€ %7.0f€ %6.0f %12.1f\n", arten[i].n, o.tag, o.g5, o.g10, o.ruf, o.verk); PRUEFE(o.tag >= arten[i].von && o.tag <= arten[i].bis); }

    // Regen und Nacht: niemand mehr auf der Strasse, wer ein Zimmer hat, sitzt darin
    for (int k = 0; k < 4; k++) { s.neu(uint32_t(40 + k)); s.stunde = 23.8f; for (int i = 0; i < 1200; i++) { s.stunde = 23.8f; s.update(.05f, {}, false); } for (int i = 1; i <= 8; i++) if (s.leute[i].da && s.leute[i].raum == 0) { std::printf("nachts draussen: %s x %.1f\n", profil(Wer(i)).id, s.leute[i].pos.x); fehler++; } }
    // Eigener Preis: zu teuer verkauft nie, billig verkauft
    for (int teuer = 0; teuer < 2; teuer++) { int verkauft = 0; for (int k = 0; k < 4; k++) { s.neu(uint32_t(60 + k)); s.var.set("standgebuehr", 1); s.ich.pos = Viertel::ort(Punkt::DeckeBruecke); std::vector<int> ids; for (int b = 0; b < 3; b++) { int id = b == 0 ? kunstBild(s, 60, { {Z_warm, .7f}, {Z_ruhig, .6f}, {Z_hell, .5f} }) : b == 1 ? kunstBild(s, 60, { {Z_bunt, .7f}, {Z_detail, .7f} }) : kunstBild(s, 60, { {Z_dunkel, .7f}, {Z_blau, .5f}, {Z_ruhig, .5f} }); s.werk(id)->wunschCent = teuer ? 90000 : 150; ids.push_back(id); } s.auslegen(ids); while (s.stunde < 20 && s.tag == 1) { s.update(.05f, {}, false); s.ereignisse.clear(); } for (auto& b : s.werke) verkauft += b.status == WerkStatus::Verkauft; } std::printf("%s: %d von 12 verkauft\n", teuer ? "teuer" : "billig", verkauft); PRUEFE(teuer ? verkauft == 0 : verkauft >= 6); }
    // Verhandeln: wer in Schritten fordert, holt mehr als das erste Angebot
    { int mehr = 0, n = 0; for (int k = 0; k < 20; k++) for (int w = 1; w <= 7; w++) { s.neu(uint32_t(200 + k)); int id = kunstBild(s, 60, { {Z_warm, .6f}, {Z_kontrast, .6f} }); Handel h = s.handelStart(Wer(w), id); if (h.angebot <= 0) continue; int a = h.angebot; for (int q = 0; q < 3; q++) if (s.fordere(h, h.angebot * 115 / 100) == HandelAntwort::Beleidigt) break; n++; mehr += h.angebot > a; } std::printf("Verhandeln lohnt sich: %d von %d\n", mehr, n); PRUEFE(mehr * 10 > n * 6); }
    // Niemand steht in jemand anderem: viele Tage, draussen, in Raeumen, in Szenen, neben dem Spieler
    { long bilder = 0, drin = 0; int gemeldet = 0; for (int k = 0; k < 4; k++) { s.neu(uint32_t(300 + k)); s.var.set("standgebuehr", 1); Rng r(uint32_t(k + 5)); int ziel = 0; while (s.tag < 9) {
        if (r.chance(.002f)) { ziel = r.i(5); if (ziel == 4) { for (int i = 0; i < 3; i++) kunstBild(s, 55, { { Z_warm, .6f }, { Z_ruhig, .5f } }); s.geheIn(Raum::Strasse); s.ich.pos = Viertel::ort(Punkt::DeckeBruecke); std::vector<int> ids; for (auto& b : s.werke) if (b.status == WerkStatus::Eigen) ids.push_back(b.id); s.auslegen(ids); } else if (ziel == 3) s.geheIn(Raum(1 + r.i(int(Raum::ANZAHL) - 1))); else if (s.raum() != Raum::Strasse) s.geheIn(Raum::Strasse); if (r.chance(.05f)) s.versammle(r.chance(.5f) ? Raum::Hof : Raum::Waschraum, false); else if (r.chance(.3f)) s.szeneFertig(); }
        s.var.set("standgebuehr", 1); s.update(.05f, { ziel == 1 ? 1.f : ziel == 2 ? -1.f : 0.f, 0, false }, false); s.ereignisse.clear(); bilder++;
        auto pruef = [&](vec3 a, vec3 b, const char* n, const char* m) { if (std::abs(a.x - b.x) < .42f && std::abs(a.z - b.z) < .28f) { drin++; if (gemeldet++ < 6) std::printf("ineinander: %s und %s tag %d %.2f h x %.2f/%.2f z %.2f/%.2f\n", n, m, s.tag, s.stunde, a.x, b.x, a.z, b.z); } };
        for (int i = 1; i <= 8; i++) { auto& a = s.leute[i]; if (!a.da || a.hoch > 0) continue; if (Raum(a.raum) == s.raum()) pruef(a.pos, s.ich.pos, profil(Wer(i)).id, "ich"); for (int j = i + 1; j <= 8; j++) { auto& b = s.leute[j]; if (b.da && b.hoch <= 0 && a.raum == b.raum) pruef(a.pos, b.pos, profil(Wer(i)).id, profil(Wer(j)).id); } } } }
      std::printf("Ineinander: %ld von %ld Bildern\n", drin, bilder); PRUEFE(drin * 2000 < bilder); }
    // Der alte Trick geht nicht mehr: Frau Sandmann kauft am Tag nur ein Bild
    { s.neu(9); int geld = 0, n = 0; for (int i = 0; i < 6; i++) { int id = kunstBild(s, 60, { { Z_leer, .6f }, { Z_kontrast, .7f }, { Z_flaechig, .6f } }); Handel h = s.handelStart(Wer::Sandmann, id); if (h.angebot > 0) { geld += h.angebot; n++; s.verkaufe(Wer::Sandmann, id, h.angebot); } } std::printf("Sechs Bilder fuer Sandmann an einem Tag: %d verkauft, %d Euro\n", n, geld / 100); PRUEFE(n == 1); s.schlafen(); PRUEFE(s.mehrKauft(Wer::Sandmann) && s.kaufLust(Wer::Sandmann) < .9f); }
    // Brett, Leihbild, Portraet, Versteigerung
    { s.neu(11); int nBild = 0, nJob = 0; for (int t = 1; t < 12; t++) { s.tag = t; auto z = s.aushang(); PRUEFE(z.size() == 3); for (int q : z) (vorlagen()[size_t(q)].griff[0] ? nJob : nBild)++; } PRUEFE(nBild > 8 && nJob > 8);
      s.neu(11); int z = -1; for (int q : s.aushang()) if (!vorlagen()[size_t(q)].griff[0]) z = q; PRUEFE(s.nimmZettel(z) && !s.nimmZettel(z)); int falsch = kunstBild(s, 60, {}); PRUEFE(!s.liefereBrett(falsch).erfuellt); int gut = kunstBild(s, 60, {}); for (auto& w : leseWuensche(vorlagen()[size_t(z)].wunsch)) s.werk(gut)->g.zug[size_t(w.zug)] = .9f; int c = s.cent; PRUEFE(s.liefereBrett(gut).erfuellt && s.cent > c);
      int l = kunstBild(s, 60, { { Z_blau, .8f }, { Z_wild, .7f }, { Z_bunt, .7f } }); PRUEFE(s.leihe(Wer::Nilay, l)); c = s.cent; s.schlafen(); PRUEFE(s.cent > c && !s.post.empty()); PRUEFE(s.speichern("build")); Spiel t; std::string e2; t.ladeDialoge(e2); PRUEFE(t.laden("build") && t.leihZahl(Wer::Nilay) == 1); s.holeLeihbilder(Wer::Nilay); PRUEFE(s.leihZahl(Wer::Nilay) == 0);
      Gutachten g; PRUEFE(s.portraetLohn(Wer::Tomek, g) < 50); g.striche = 30; g.farben = 4; g.bedeckt = .4f; g.formen = 6; std::printf("Portraet: %d Cent\n", s.portraetLohn(Wer::Tomek, g)); PRUEFE(s.portraetLohn(Wer::Tomek, g) >= 700);
      float summe = 0; int verk = 0; for (int k = 0; k < 30; k++) { s.neu(uint32_t(500 + k)); s.tag = 8; s.stunde = 19; int id = kunstBild(s, 60, { { Z(k), .8f }, { Z(k + 5), .7f }, { Z(k + 9), .5f } }); PRUEFE(s.auktionOffen()); Auktion a = s.auktionStart(id); int schutz = 0; while (!a.ende && schutz++ < 4000) { if (schutz == 60 && !a.rede.empty()) s.auktionRede(a, a.rede[0]); s.auktionWeiter(a, .1f); } PRUEFE(a.ende); if (a.wer) { verk++; summe += float(a.gebot); PRUEFE(a.gebot <= profil(Wer(a.wer)).budgetCent); } } std::printf("Versteigerung: %d von 30 verkauft, im Schnitt %.2f Euro\n", verk, summe / std::max(1, verk) / 100); PRUEFE(verk > 20); }
    // Raeume: hinein und wieder hinaus
    for (int r = 1; r < int(Raum::ANZAHL); r++) { s.neu(3); s.geheIn(Raum(r)); for (int i = 0; i < 200; i++) s.update(.05f, { 1, 0, true }, false); PRUEFE(s.raum() == Raum(r)); auto m = s.moeglich(); s.geheIn(Raum::Strasse); PRUEFE(s.raum() == Raum::Strasse && std::abs(s.ich.pos.x - raumInfo(Raum(r)).strasseX) < .1f); }
    // Alle Kapitel lassen sich auf jedem der drei Wege abschliessen
    for (int weg = 1; weg <= 3; weg++) {
        s.neu(uint32_t(70 + weg)); auto weiter = [&](int soll) { s.pruefeZiele(false); if (s.kapitel() != soll) { std::printf("Weg %d: Kapitel %d statt %d\n", weg, s.kapitel(), soll); for (auto& z : s.ziele()) std::printf("  %s %d/%d\n", z.text.c_str(), z.ist, z.soll); fehler++; } };
        int a = kunstBild(s, 60, {}); s.verkaufe(Wer::Nilay, a, 300); s.var.set("gegessen", 1); weiter(2); for (int i = 1; i <= 4; i++) s.var.set(std::string("kennt_") + profil(Wer(i)).id, 1); s.var.set("handgriffe", 1); s.var.set("war_kueche", 1); weiter(3); s.wagen = true; s.var.set("am_wagen_verkauft", 3); weiter(4);
        s.atelier = 64 | 1 | 2; s.misch.push_back({ vec3(.5f), "Moos" }); weiter(5); for (auto k : { "werk_adomeit", "werk_brzoska", "werk_sandmann" }) s.var.set(k, 1); s.var.set("weg", weg); weiter(6);
        if (weg == 1) { for (int i = 1; i <= 4; i++) s.var.set(std::string("dabei_") + profil(Wer(i)).id, 1); s.halle = 1; } else if (weg == 2) { for (int i = 0; i < 3; i++) s.verkaufe(Wer::Sandmann, kunstBild(s, 70, {}), 2000); s.kleidung = 3; } else { s.var.set("dabei_kiki", 1); s.var.set("dabei_wuttke", 1); for (auto k : { "nachtwand_1", "nachtwand_2", "nachtwand_3" }) s.var.set(k, 1); } weiter(7); PRUEFE(s.halle >= 1); PRUEFE(s.ziele().size() == 2);
    }
    // Zweiter Durchgang ist anders
    { s.neuerDurchgang(5, 1, 2); PRUEFE(s.var.get("runde") == 1 && s.dreh() == 3); Werk b; b.g.wert = 60; int anders = 0; for (int z = 0; z < Z_symmetrie; z++) { b.g.zug = {}; b.g.zug[size_t(z)] = .9f; for (int w = 1; w <= 8; w++) { s.neu(5); float u = s.gefaellt(Wer(w), b); s.neu(77); anders += std::abs(u - s.gefaellt(Wer(w), b)) > .1f; } } PRUEFE(anders > 12); }

    // Kleiderladen: gefaerbt kaufen, liegen bleibt es ueber Speichern hinweg; wer nicht zahlt, bekommt morgens Aerger
    { std::string q = (std::filesystem::temp_directory_path() / "restfarbe_test_k").string(); std::filesystem::remove_all(q); std::filesystem::create_directories(q); s.neu(12); s.nimmKleid(false, 5, 3, true); s.nimmKleid(true, 4, 6, true); PRUEFE(s.speichern(q)); Spiel k; PRUEFE(k.laden(q)); PRUEFE(k.kleidung == 5 && k.kleidFarbe[5] == 3 && k.kleidungHat[5] && k.hut == 4 && k.hutFarbe[4] == 6 && k.hutHat[4] && !k.hutHat[3]);
      int v = s.vertrauen(Wer::Nilay); s.stunde = 12; PRUEFE(s.tuerZu(Raum::Laden).empty()); s.nimmKleid(false, 1, 0, false); s.schlafen(); PRUEFE(s.vertrauen(Wer::Nilay) == v - 14); PRUEFE(s.tuerZu(Raum::Laden).empty()); s.nimmKleid(false, 2, 0, false); PRUEFE(!s.tuerZu(Raum::Laden).empty());
      s.neu(12); s.stunde = 12; s.ich.pos = { 1.2f, 0, -.6f }; bool rein = false; for (auto& m : s.moeglich()) rein |= m.tat == Tat::Tuer && Raum(m.wer) == Raum::Laden; PRUEFE(rein); }
    // Speichern und Laden
    s.neu(9); s.cent = 1234; s.var.set("v.kiki", 33); s.var.set("kennt_kiki", 1); int id = kunstBild(s, 50, { {Z_blau, .7f} }); s.werk(id)->titel = "Schöner Titel mit Umlaut"; s.werk(id)->g.notizen = { "Eine Notiz." }; s.farben[3] = 1; s.wagen = true; s.wagenX = -9.5f; s.tag = 4; s.stunde = 13.5f; s.werk(id)->wunschCent = 1250; s.palette = true; s.atelier = 69; s.halle = 1; s.misch.push_back({ vec3(.2f, .4f, .6f), "Regen im Hof" }); s.var.set("kapitel", 5);
    std::string o = (std::filesystem::temp_directory_path() / "restfarbe_test").string(); std::filesystem::remove_all(o); std::filesystem::create_directories(o); PRUEFE(s.speichern(o)); PRUEFE(s.speichern(o)); Spiel t; PRUEFE(t.ladeDialoge(err)); PRUEFE(t.laden(o)); PRUEFE(t.cent == 1234 && t.tag == 4 && std::abs(t.stunde - 13.5f) < .01f && t.wagen && std::abs(t.wagenX + 9.5f) < .01f && t.vertrauen(Wer::Kiki) == 33 && t.farben[3]); PRUEFE(t.palette && t.atelier == 69 && t.halle == 1 && t.kapitel() == 5 && t.misch.size() == 1 && t.misch[0].name == "Regen im Hof"); PRUEFE(t.werke.size() == 1 && t.werke[0].wunschCent == 1250); PRUEFE(t.werke.size() == 1 && t.werke[0].titel == "Schöner Titel mit Umlaut" && t.werke[0].rgba[0] == 200 && std::abs(t.werke[0].g.zug[Z_blau] - .7f) < .01f && t.werke[0].g.notizen.size() == 1); std::filesystem::remove_all(o); PRUEFE(!t.laden(o));
    std::printf(fehler ? "%d FEHLER\n" : "alles in Ordnung\n", fehler); return fehler ? 1 : 0;
}
