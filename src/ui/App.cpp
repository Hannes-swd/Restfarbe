#include "ui/App.h"
#include "core/Sprache.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <sstream>

void Optionen::laden() {
    sprache = int(spracheVomSystem()); if (const char* p = std::getenv("RESTFARBE_SPRACHE")) sprache = p[0] == 'e' ? 1 : 0;
    std::istringstream in(readText(savePath("optionen.txt"))); std::string k; float v;
    while (in >> k >> v) { if (k == "gesamt") gesamt = clamp01(v); else if (k == "musik") musik = clamp01(v); else if (k == "geraeusch") geraeusch = clamp01(v); else if (k == "stimme") stimme = clamp01(v); else if (k == "umwelt") umwelt = clamp01(v); else if (k == "schritte") schritte = clamp01(v); else if (k == "zittern") zittern = v > .5f; else if (k == "vollbild") vollbild = v > .5f; else if (k == "schaerfe") schaerfe = std::clamp(v, .5f, 2.f); else if (k == "sprache" && !std::getenv("RESTFARBE_SPRACHE")) sprache = v > .5f; }
    spracheSetzen(Sprache(sprache));
}
void Optionen::speichern() const { if (FILE* f = std::fopen(savePath("optionen.txt").c_str(), "wb")) { std::fprintf(f, "gesamt %.2f\nmusik %.2f\ngeraeusch %.2f\nstimme %.2f\numwelt %.2f\nschritte %.2f\nzittern %d\nvollbild %d\nschaerfe %.2f\nsprache %d\n", gesamt, musik, geraeusch, stimme, umwelt, schritte, int(zittern), int(vollbild), schaerfe, sprache); std::fclose(f); } }

std::string App::uhrzeit() const { int m = int(s_.stunde * 12.f + .001f) * 5; char b[16]; std::snprintf(b, 16, "%02d:%02d", m / 60 % 24, m % 60); return b; }     // in Schritten von fuenf Minuten
std::string App::euro(int c) const { char b[32]; if (c % 100) std::snprintf(b, 32, "%d,%02d €", c / 100, std::abs(c % 100)); else std::snprintf(b, 32, "%d €", c / 100); return b; }

bool App::init(int w, int h, bool ton, std::string& fehler) {
    opt_.laden(); w_ = w; h_ = h;
    if (!r_.init(fehler)) return false;
    r_.resize(w, h, opt_.schaerfe); if (!r_.selbstprobe()) { fehler = "Die Grafikkarte zeichnet nichts. Ein neuer Grafiktreiber hilft meistens."; return false; }
    if (!s_.ladeDialoge(fehler)) return false;
    if (!fig_.init(r_)) { fehler = "Figuren konnten nicht gebaut werden"; return false; }
    if (!welt_.init(r_)) { fehler = "Die Straße konnte nicht gebaut werden"; return false; }
    if (!raeume_.init(r_) || !ding_.init(r_)) { fehler = "Die Räume konnten nicht gebaut werden"; return false; }
    if (ton && !ton_.start()) logLine("Kein Ton: Soundkarte nicht verfuegbar, das Spiel laeuft stumm.");
    ton_.lautstaerke(opt_.gesamt, opt_.musik, opt_.geraeusch, opt_.stimme, opt_.umwelt, opt_.schritte);
    s_.neu(1); s_.stunde = 21.5f; stand_ = Spiel::gibtStand(savePath("")); if (stand_) merkeFreunde(); dunkel_ = 1; return true;
}

void App::sprachwahl(int s) {      // alles Gezeichnete wechselt sofort, nur die Schilder in der Welt erst beim naechsten Start
    if (s == opt_.sprache) return; opt_.sprache = s; spracheSetzen(Sprache(s)); opt_.speichern(); ton_.spiele(Klang::Blaettern); handelText_.clear();
    if (schirm_ == Schirm::Optionen) hinweis("Die Schilder an den Häusern wechseln beim nächsten Start.");
}
void App::hinweis(const std::string& t, vec3 f) { if (t.empty()) return; notizen_.push_back({ t, 4.5f, f }); if (notizen_.size() > 5) notizen_.erase(notizen_.begin()); }
void App::sichern() { if (schirm_ == Schirm::Titel) return; if (s_.speichern(savePath(""))) { stand_ = true; merkeFreunde(); } else hinweis("Speichern hat nicht geklappt.", hex(0xF07060)); }

void App::wechsel(Schirm s) {
    if (erinnert_ > 0 && s == Schirm::Welt) { erinnerungEnde(false); return; }
    if (s != schirm_) { schirmZeit_ = 0; if (s == Schirm::Automat || s == Schirm::Wagen || s == Schirm::Kleidung) notizen_.clear(); if (s == Schirm::Buch || schirm_ == Schirm::Buch) ton_.spiele(Klang::Blaettern); }
    if (portraet_ > 0 && s != Schirm::Atelier && s != Schirm::Mischen && s != Schirm::Album) { s_.leute[portraet_].inSzene = false; portraet_ = 0; }
    if (sprueh_ && s != Schirm::Atelier && s != Schirm::Mischen && s != Schirm::Album && s != Schirm::Collage) sprueh_ = s_.spruehen = false;
    bestaetigen_ = wegwerfen_ = 0; schirm_ = s; if (s == Schirm::Buch) portraets();
}

// ---------------------------------------------------------------- Gespraeche
void App::starteGespraech(const std::string& person, const std::string& knoten, int mit, bool zeit) {      // mit: Gespraech steht in einer gemeinsamen Datei, gemeint ist diese Person
    Wer w = mit > 0 ? Wer(mit) : werVonId(person); zeitMit_ = zeit ? mit : 0; partner_ = w < Wer::ANZAHL ? int(w) : -1;
    s_.betteln(false); if (s_.ich.versteckt) s_.verstecken(false);
    s_.vorDialog(w);
    if (partner_ > 0) {
        Person& p = s_.leute[partner_]; seite_ = s_.ich.pos.x < p.pos.x ? -1.f : 1.f;
        if (!p.da) { p.da = true; p.pos = { s_.ich.pos.x + 1.2f, 0, s_.ich.pos.z }; seite_ = -1; }
        if (p.hoch <= 0) { float q = p.pos.x + seite_ * 1.15f; if (std::abs(s_.freierPlatz(p.raum, q, p.pos.z + .12f, 0) - q) > .3f && std::abs(s_.freierPlatz(p.raum, q - seite_ * 2.3f, p.pos.z + .12f, 0) - q + seite_ * 2.3f) < .3f) seite_ = -seite_; }     // auf der freien Seite hinstellen
        p.blase.clear(); if (p.modus != Person::Wartet) p.modus = Person::Plan;
    }
    startKnoten_ = knoten; gPerson_ = person; zeigTopf_ = zeigWerk_ = 0; zeigDing_ = -1; thema_.clear(); blick_ = -9999; if (partner_ < 0) seite_ = -1; imGespraech_ = true; g_.start(s_.dialoge, person, knoten, s_.var); gezeigt_ = 0; wahl_ = 0; zuletzt_.clear(); wechsel(Schirm::Gespraech); gespraechWeiter();
}

void App::gespraechWeiter() {   // haelt bei Zeile oder Wahl an, Aktionen gehen ans Spiel
    s_.nachSchritt(); gezeigt_ = 0; wahl_ = 0;
    if (g_.art() == Gespraech::Art::Zeile) zuletzt_ = g_.zeile().text;
    else if (g_.art() == Gespraech::Art::Aktion) aktion(g_.aktion());
    else if (g_.art() == Gespraech::Art::Ende) {
        if (!imGespraech_) return; imGespraech_ = false; bool faden = partner_ > 0 && partner_ <= int(Wer::Ehmke) && s_.var.get(std::string("gespraeche_") + profil(Wer(partner_)).id) == 0;
        if (zeitMit_ > 0) { s_.zeitVerbracht(Wer(zeitMit_), startKnoten_); zeitMit_ = 0; } s_.nachDialog(partner_ > 0 ? Wer(partner_) : Wer::ANZAHL); if (faden) { ton_.spiele(Klang::Faden); hinweis(std::string("Neuer Faden: ") + profil(Wer(partner_)).name, Figuren::kreide(Wer(partner_))); }
        for (auto& p : s_.leute) if (kette_.empty()) p.inSzene = false; if (kette_.empty()) s_.szeneFertig(); if (startKnoten_.rfind("einleitung", 0) == 0) { kette_.push_back({ "erzaehler", "anfang" }); kapitelNeu_ = 1; } if (startKnoten_ == "kh_nacht") { s_.erlebnis("stadt"); if (s_.var.get("kh") == 5) s_.ruf = std::min(100.f, s_.ruf + 6.f); s_.pruefeZiele(false); } if (startKnoten_.rfind("ende_", 0) == 0) { s_.var.set("abend_fertig", 1); s_.pruefeZiele(false); }
        if (partner_ == int(Wer::Mara) && (startKnoten_.empty() || startKnoten_.rfind("mara_", 0) == 0)) s_.erlebnis("rivale"); if (gPerson_ == "leben") s_.extraFertig(startKnoten_); zeigTopf_ = 0; if (startKnoten_.rfind("bitte_", 0) == 0 && s_.var.get("mal_" + startKnoten_.substr(6)) != 1) { s_.var.set("mal_nein_" + startKnoten_.substr(6), s_.tag); s_.var.set("mal_tag", s_.tag); } if (gPerson_ == "malen" && partner_ > 0) s_.erlebt(Wer(partner_)); if (startKnoten_.rfind("bitte_", 0) == 0 || startKnoten_.rfind("fertig_", 0) == 0) zielZeit_ = 9;
        if (startKnoten_.rfind("schluss_", 0) == 0) { partner_ = -1; zeigDing_ = -1; endeZeigen(std::atoi(startKnoten_.c_str() + 8)); return; }
        if (startKnoten_.rfind("sorry_", 0) == 0) s_.var.set("sorry_tag_" + startKnoten_.substr(6), s_.tag); if (startKnoten_.rfind("brief_", 0) == 0) s_.var.add("brief_heute_" + std::to_string(s_.tag), 1); if (startKnoten_ == "entscheiden" && !s_.var.get("entschluss")) s_.var.set("brief_warten", s_.tag);
        if (startKnoten_ == "ausfahrt_offen" && s_.var.get("ausfahrt_wahl") == 1) { s_.var.set("ausfahrt_wahl", 0); insStadt(); } if (startKnoten_ == "frost") { s_.stunde = std::max(s_.stunde, 23.f); s_.setzeVars(); } if (startKnoten_ == "versammlung") s_.pruefeZiele(false); const int mit = partner_; partner_ = -1; zeigDing_ = -1; blick_ = -9999; wechsel(nachGespraech_); nachGespraech_ = Schirm::Welt; naechstes();
        if (mit > 0 && schirm_ == Schirm::Welt && kette_.empty() && gPerson_ != "neues" && gPerson_ != "naehe" && gPerson_ != "schluss" && gPerson_ != "geschichte" && gPerson_ != "szenen") bleibNoch(mit);      // man steht sowieso da: der andere erzaehlt einfach weiter
    }
}
void App::fertigAktion(int erg) { wechsel(Schirm::Gespraech); probeKleid_ = probeHut_ = -1; g_.aktionFertig(erg); gespraechWeiter(); }

void App::aktion(const std::string& a) {
    std::istringstream in(a); std::string n, p; in >> n >> p; Wer w = p.empty() ? Wer(std::max(0, partner_)) : werVonId(p);
    auto wahl = [&](Zweck z) { if (s_.eigeneBilder() == 0) { hinweis("Du hast gerade kein Bild."); fertigAktion(z == Zweck::Liefern ? 2 : 0); return; } zweck_ = z; lieferWer_ = int(w); gewaehlt_.clear(); scroll_ = 0; wechsel(Schirm::BildWahl); };
    if (n == "zeigen") wahl(Zweck::Zeigen); else if (n == "schenken") wahl(Zweck::Schenken); else if (n == "abliefern") wahl(Zweck::Liefern);
    else if (n == "kleidung") { kWahl_ = -1; wechsel(Schirm::Kleidung); }
    else if (n == "auftrag") { std::string t; s_.auftragWuensche(w, &t); s_.var.set(std::string("auftrag_") + profil(w).id, 1); hinweis("Neuer Auftrag im Skizzenbuch (Tab)", hex(0xF2C94C)); ton_.spiele(Klang::Blaettern); fertigAktion(1); }
    else if (n == "farbe") { int i = farbtonIndex(p); if (i >= 0) { s_.farben[size_t(i)] = 1; farbe_ = i; moment("kreide", farbtoene()[size_t(i)].name, "Eine neue Farbe zum Malen.", 0, farbtoene()[size_t(i)].farbe, true); } else fertigAktion(1); }
    else if (n == "essen") { s_.satt = true; s_.hunger = 0; s_.var.set("gegessen", 1); hinweis("Satt für heute."); fertigAktion(1); }
    else if (n == "thema") { size_t q = a.find(' '); thema_ = a.substr(q + 1); fertigAktion(-1); }
    else if (n == "ding") { zeigDing_ = p == "weg" ? -1 : dingIndex(p); fertigAktion(-1); }
    else if (n == "bekommen") { s_.var.set("ding_" + p, 1); zeigDing_ = -1; int i = dingIndex(p); moment(p, i >= 0 ? dinge()[size_t(i)].name : p, "Steckt jetzt in deiner Tasche.", 0, vec3(1), true); }
    else if (n == "geben") { s_.var.set("ding_" + p, 0); int i = dingIndex(p); if (i >= 0) hinweis(std::string("Abgegeben: ") + dinge()[size_t(i)].name); zeigDing_ = i; ton_.spiele(Klang::Blaettern); fertigAktion(-1); }
    else if (n == "bemalen") starteBemalen(p);
    else if (n == "topf") { zeigTopf_ = 0; for (auto& t : s_.toepfe) if (t.fuer == int(w) && t.status != 1) zeigTopf_ = t.id; fertigAktion(-1); }
    else if (n == "topf_geben") { Topf* neu = nullptr; for (auto& t : s_.toepfe) if (t.fuer == int(w)) { if (t.status == 2) t.status = 1; neu = &t; } if (neu) { neu->status = 2; zeigTopf_ = neu->id; } ton_.spiele(Klang::Farbe); fertigAktion(-1); }
    else if (n == "topf_weg") { for (auto& t : s_.toepfe) if (t.fuer == int(w) && t.status == 0) t.fuer = 0; zeigTopf_ = 0; fertigAktion(-1); }
    else if (n == "graffiti_weg") { s_.graffitiWeg(); fertigAktion(-1); }
    else if (n == "bs_bild") { zeigWerk_ = s_.var.get("bs_bild"); fertigAktion(-1); }
    else if (n == "schueler_bild") { zeigWerk_ = s_.schuelerBild(); ton_.spiele(Klang::Farbe); fertigAktion(-1); }
    else if (n == "bs_verkauf" || n == "bs_schenken") { if (const Werk* b = s_.werk(s_.var.get("bs_bild")); b && partner_ > 0) { const Wer q = Wer(partner_); if (n == "bs_schenken") s_.verschenke(q, b->id); else { const int c = std::min(profil(q).budgetCent, s_.wertFuer(q, *b)) / 10 * 10; s_.verkaufe(q, b->id, std::max(10, c)); hinweis("Verkauft für " + euro(std::max(10, c)) + ".", hex(0xF4C948)); } ereignisse(); } ton_.spiele(Klang::Freude, 0, .6f); fertigAktion(-1); }
    else if (n == "erinnerung") starteErinnerung(int(w));
    else if (n == "handgriff") { size_t q = a.find(p); starteHandgriff(p, a.substr(std::min(a.size(), q + p.size() + 1))); }
    else if (n == "rein" || n == "raus") {
        Raum r = n == "rein" ? raumVonId(p) : Raum::Strasse; if (r != s_.raum()) { ton_.spiele(Klang::Tuer); s_.geheIn(r); if (r != Raum::Strasse) { const RaumInfo& ri = raumInfo(r); s_.ich.pos.x = (ri.x0 + ri.x1) * .5f; } if (partner_ > 0) { Person& q = s_.leute[partner_]; q.raum = int(r); q.da = q.inSzene = true; q.hoch = 0; q.pos = { s_.ich.pos.x + 1.2f, 0, -.4f }; seite_ = -1; } }
        fertigAktion(-1); }
    else if (n == "blick") { blick_ = p == "zurueck" ? -9999.f : float(std::atof(p.c_str())); fertigAktion(-1); }
    else if (n == "weg") { s_.var.set("weg", std::atoi(p.c_str())); ton_.spiele(Klang::Farbe); fertigAktion(-1); }
    else if (n == "wagen_kaufen") { int ok = 0; if (!s_.wagen && s_.kaufe(18000)) { s_.wagen = true; ok = 1; } s_.vorDialog(Wer::Tomek); if (ok) { ereignisse(); moment("wagenrad", "Dein Wagen!", "Häng Bilder dran. Er verkauft auch, wenn du weg bist.", 2, vec3(1), true); } else fertigAktion(0); }
    else if (n == "quittung") { int ok = s_.kaufe(500); if (ok) { s_.var.set("standgebuehr", 1); ton_.spiele(Klang::MuenzeWeg); } s_.vorDialog(Wer::Wuttke); fertigAktion(ok); }
    else if (n == "zeit") { s_.stunde = std::min(24.6f, s_.stunde + float(std::atof(p.c_str()))); fertigAktion(1); }
    else if (n == "bild_weg") { Werk* best = nullptr; for (auto& b : s_.werke) if (b.status <= WerkStatus::Ausgelegt && (!best || b.g.wert > best->g.wert)) best = &b; if (best) { s_.einpacken(); best->status = WerkStatus::Verloren; best->an = partner_; hinweis("„" + best->titel + "“ ist weg.", hex(0xF07060)); ton_.spiele(Klang::Verlust); } s_.vorDialog(Wer::Ich); fertigAktion(best ? 1 : 0); }
    else fertigAktion(1);   // pause und Unbekanntes
}

// ---------------------------------------------------------------- Taten in der Welt
void App::tat(const Moeglich& m) {
    if (m.tat != Tat::Nichts) ton_.spiele(Klang::Auswahl, 0, .6f);
    switch (m.tat) {
    case Tat::Reden: if (!m.wer) { starteGespraech("erzaehler", "kunsthaus"); break; } if (s_.schwererTag(Wer(m.wer)) && bleibNoch(m.wer)) break; starteGespraech(profil(Wer(m.wer)).id, ""); break;
    case Tat::Angebot: { Person& p = s_.leute[m.wer]; partner_ = m.wer; seite_ = s_.ich.pos.x < p.pos.x ? -1.f : 1.f; if (Werk* b = s_.werk(p.angebotWerk)) { zweck_ = Zweck::Auslegen; reaktion_ = s_.reagiere(Wer(m.wer), *b, uint32_t(b->id * 31 + s_.tag)); handel_ = s_.handelStart(Wer(m.wer), b->id); handel_.angebot = std::max(handel_.angebot, p.angebotCent); handelText_.clear(); handelEnde_ = -1; preis_ = b->wunschCent > handel_.angebot ? b->wunschCent : handel_.angebot * 5 / 4; preisText_.clear(); wechsel(Schirm::Handel); } break; }
    case Tat::Schlafen: nachtText_ = "nacht_" + std::to_string(s_.nacht % 10 + 1); schlafOffen_ = true; wechsel(Schirm::Nacht); break;
    case Tat::Zeichnen: s_.ich.pos.z = -.6f; s_.ich.yaw = 40; nachtWand_ = malort_ = -1; wechsel(Schirm::PapierWahl); break;
    case Tat::Auslegen: zweck_ = Zweck::Auslegen; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Einpacken: s_.einpacken(); break;
    case Tat::Betteln: s_.betteln(!s_.bettelt); break;
    case Tat::Automat: wechsel(Schirm::Automat); ton_.spiele(Klang::Automat); break;
    case Tat::Verstecken: s_.verstecken(!s_.ich.versteckt); break;
    case Tat::Pfand: s_.aufheben(); break;
    case Tat::WagenPlatz: wechsel(Schirm::Wagen); break;
    case Tat::Tuer: { if (Raum(m.wer) == Raum::Kueche && s_.var.get("brzoska_weg")) { starteGespraech("brzoska", ""); break; } std::string zu = s_.tuerZu(Raum(m.wer)); if (!zu.empty()) { ohneNotiz_ = false; hinweis(zu); ton_.spiele(Klang::Tuer, 0, .4f); break; } starteGang(Raum(m.wer)); break; }
    case Tat::Raus: starteGang(draussenVor(s_.raum())); break;
    case Tat::Mieten: if (s_.kaufe(25000)) { s_.atelier |= 64; s_.setzeVars(); ereignisse(); s_.geheIn(Raum::Atelier); kette_.push_back({ "geschichte", "atelier_gemietet" }); moment("schluessel", "Bogen 18 gehört dir", "Hier kannst du malen, schlafen und dich einrichten.", 3); } else hinweis("Die Miete kostet 250 €. So viel hast du noch nicht."); break;
    case Tat::Einrichten: wechsel(Schirm::Einrichten); break; case Tat::Schmuecken: starteDeko(); break;
    case Tat::Aufraeumen: if (s_.kaufe(30000)) { s_.versammle(Raum::Halle, true); s_.halle = 1; starteGespraech("geschichte", "halle_auf"); } else hinweis("Besen, Farbe und Glas kosten 300 €."); break;
    case Tat::Haengen: zweck_ = Zweck::Haengen; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Oeffnen: if (s_.stunde >= 18) { s_.halle = 2; s_.versammle(Raum::Halle, true); kette_.push_back({ "geschichte", "ende_" + std::to_string(std::clamp(s_.var.get("weg"), 1, 3)) }); starteGespraech("geschichte", "ausstellung"); } else hinweis("Komm ab 18 Uhr wieder. Dann haben alle Zeit."); break;
    case Tat::Versammlung: s_.versammle(Raum::Hof, false); starteGespraech("geschichte", "versammlung"); break;
    case Tat::Wand: nachtWand_ = m.wer; malort_ = -1; titel_.clear(); lw_.neu(Papier::Packpapier, uint32_t(s_.tag * 31)); leinwandTextur(); wechsel(Schirm::Atelier); break;
    case Tat::Kleider: kWahl_ = m.wer < 0 ? -1 : m.wer >= 100 ? KLEID_ZAHL + m.wer - 100 : m.wer; wechsel(Schirm::Kleidung); break;
    case Tat::Brett: wechsel(Schirm::Brett); break; case Tat::Plan: ton_.spiele(Klang::Blaettern); wechsel(Schirm::Plan); break;
    case Tat::Job: if (int j = s_.var.get("brett_job")) { hgJob_ = true; starteHandgriff(vorlagen()[size_t(j - 1)].griff, std::string("Für ") + profil(vorlagen()[size_t(j - 1)].wer).name); } break;
    case Tat::Zufall: if (s_.zufall >= 0) { const Zwischenfall& z = zwischenfaelle()[size_t(s_.zufall)]; hgZufall_ = true; hgJob_ = false; starteHandgriff(z.griff, z.titel); } break;
    case Tat::Sorry: starteGespraech("schluss", std::string("sorry_") + profil(Wer(m.wer)).id, m.wer, false); break;
    case Tat::Brief: starteGespraech("schluss", std::string("brief_") + profil(Wer(m.wer)).id, m.wer, false); break;
    case Tat::Holz: if (s_.kaufe(2000)) { s_.var.add("holz", 1); s_.var.set("holz_tag", s_.tag); ereignisse(); hinweis("Holz für eine kalte Nacht. " + std::to_string(s_.var.get("holz")) + " von 5."); } else hinweis("Das Holz kostet 20 €."); break;
    case Tat::Frost: s_.frostAbend(); starteGespraech("schluss", "frost"); break;
    case Tat::Entscheiden: starteGespraech("schluss", "entscheiden"); break;
    case Tat::Schluss: { sichern(); int e = s_.letzterAbend(); starteGespraech("schluss", "schluss_" + std::to_string(e)); break; }
    case Tat::MalRede: starteGespraech("malen", s_.malKnoten(Wer(m.wer)), m.wer, false); break;
    case Tat::Malort: malort_ = m.wer; nachtWand_ = -1; titel_.clear(); lw_.neu(malorte()[size_t(malort_)].papier, uint32_t(s_.tag * 71 + malort_)); leinwandTextur(); wechsel(Schirm::Atelier); break;
    case Tat::Ausstellung: starteSchau(); break;
    case Tat::Spruehen: starteSpruehen(); break;
    case Tat::Portraet: starteMalPortraet(m.wer); break;
    case Tat::Leihen: zweck_ = Zweck::Leihen; lieferWer_ = m.wer; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Abholen: s_.holeLeihbilder(Wer(m.wer)); hinweis("Deine Leihbilder sind wieder in der Mappe."); ton_.spiele(Klang::Blaettern); break;
    case Tat::Versteigern: zweck_ = Zweck::Versteigern; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Ausfahrt: { const std::string zu = s_.stadtZu(); if (!zu.empty()) { if (!s_.wagen) starteGespraech("erzaehler", "ausfahrt_zu"); else hinweis(zu); break; } s_.var.set("ausfahrt_wahl", 0); starteGespraech("erzaehler", "ausfahrt_offen"); break; }
    case Tat::Gratulieren: starteGespraech("leben", s_.gratuliere(Wer(m.wer)), m.wer, false); break;
    case Tat::Nachtgast: starteGespraech("leben", s_.nachtRede(Wer(m.wer)), m.wer, false); break;
    case Tat::Streicheln: s_.streicheln(); ton_.spiele(Klang::Schnurren); tierTon_ = 16; break;
    case Tat::Fensternacht: { if (s_.stunde < 17) { hinweis("Die Nacht der Fenster beginnt um 17 Uhr."); break; } std::vector<int> l = { int(Wer::Ehmke), int(Wer::Vogt) }; if (s_.var.get("kf_pohl") == 1) l.push_back(int(Wer::Pohl)); if (s_.var.get("kf_quint") == 1) l.push_back(int(Wer::Quint)); if (s_.var.get("kf_mara") == 1) l.push_back(int(Wer::Mara)); s_.var.set("kf_tag", s_.tag); s_.stelle(Raum::Kaufhaus, l); s_.stunde = std::max(s_.stunde, 19.f); starteGespraech("leben", "kh_nacht", int(Wer::Ehmke), false); break; }
    case Tat::Extra: { const Extra& x = extras()[size_t(m.wer)]; starteGespraech("leben", x.knoten, int(x.wer), false); break; }
    case Tat::Toepfern: if (s_.kaufe(500)) { ereignisse(); starteToepfern(); } else hinweis("Ein Klumpen Ton kostet 5 €."); break;
    case Tat::TopfVerkauf: { const int c = s_.verkaufeTopf(Wer(m.wer)); s_.var.set(std::string("topf_tag_") + profil(Wer(m.wer)).id, s_.tag); ereignisse(); s_.sagt(Wer(m.wer), "handel_ja"); hinweis("Topf verkauft: " + euro(c), hex(0xF4C948)); break; }
    case Tat::Drucken: zweck_ = Zweck::Drucken; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    default: break;
    }
}

void App::insStadt() {
    s_.einpacken(); s_.stunde = std::min(24.f, s_.stunde + 1.f); const bool erst = !s_.var.get("war_stadt"); s_.geheIn(Raum::Stadt); s_.ich.pos.x = raumInfo(Raum::Stadt).x0 + 5.f; dunkel_ = 0; ton_.spiele(Klang::Tuer); s_.erlebnis("stadt"); if (erst) kette_.push_back({ "erzaehler", "stadt_erste" }); else hinweis("Innenstadt");
}
void App::ereignisse() {
    while (!s_.ereignisse.empty()) {
        Ereignis e = s_.ereignisse.front(); s_.ereignisse.pop_front(); vec3 k = e.wer > 0 ? Figuren::kreide(Wer(e.wer)) : vec3(.92f, .88f, .8f);
        switch (e.typ) {
        case Ereignis::Geld: geldDiff_ = geldZeig_ > 0 ? geldDiff_ + e.zahl : e.zahl; geldZeig_ = 2.6f; ton_.spiele(e.zahl > 0 ? Klang::Muenze : Klang::MuenzeWeg); break;
        case Ereignis::Schreck: ton_.spiele(Klang::Schreck); hinweis("Versteck dich oder lauf (Umschalt).", hex(0xF07060)); break;
        case Ereignis::Kontrolle: ton_.spiele(Klang::Schreck, 0, .7f); starteGespraech("wuttke", "kontrolle"); return;
        case Ereignis::Verkauft: ton_.spiele(Klang::Freude); hinweis(e.text, k); for (int i = 0; i < 6; i++) muenzen_.push_back({ aufSchirm(s_.leute[std::max(1, e.wer)].pos + vec3(0, 1, 0)) + vec2(float(i * 17 % 50), float(i * 29 % 60)), -.07f * float(i) }); break;
        case Ereignis::Ziel: ton_.spiele(Klang::Bestaetigen); hinweis("Geschafft: " + e.text, hex(0x9BD37A)); break;
        case Ereignis::Kapitel: kapitelNeu_ = e.zahl; break;
        case Ereignis::Szene: { std::istringstream q(e.text); std::string d, n; q >> d >> n; if (schirm_ == Schirm::Welt) { starteGespraech(d, n, e.wer, false); return; } break; }
        case Ereignis::NeuerTag: break;
        default: hinweis(e.text, k);
        }
    }
    static const char* WO[] = { "", "Vor dem Mietshaus", "An der Wäscherei", "Am Werktor", "Auf dem Schrottplatz", "Am Kanal", "An der Ausfahrt", "Unter dem Bahnbogen" };
    for (int i = 1; i <= 7; i++) { if (s_.zoneFill[i] > .97f && farbZone_[i] < .5f && (schirm_ == Schirm::Titel || notizen_.empty())) { farbZone_[i] = 1; if (schirm_ != Schirm::Titel) { ton_.spiele(Klang::Farbe); hinweis(std::string(WO[i]) + " ist wieder Farbe."); } } if (s_.zoneFill[i] < .8f) farbZone_[i] = 0; }
}

// Schritte der anderen, Tiere, Donner und Strassenbahn: alles kommt von da, wo man es sieht
void App::geraeuscheUmDich(float dt, Raum hier) {
    const Boden boden = raumInfo(hier).draussen || hier == Raum::Strasse ? (s_.winter() ? Boden::Schnee : s_.regen > .3f ? Boden::Nass : Boden::Stein) : Boden::Holz; auto seite = [&](float x) { return std::clamp((x - kam_.x) / 9.f, -1.f, 1.f); };
    if (s_.ich.schritt - schrittAlt_ > (s_.ich.tun == Tun::Rennen ? 1.05f : .72f) || s_.ich.schritt < schrittAlt_) { if (s_.ich.schritt > schrittAlt_) ton_.schritt(seite(s_.ich.pos.x) * .5f, s_.ich.tun == Tun::Rennen, boden); schrittAlt_ = s_.ich.schritt; }
    for (int i = 1; i < WER_ANZAHL; i++) { const Person& p = s_.leute[size_t(i)]; float& weg = schrittWer_[size_t(i)]; vec3& alt = ortWer_[size_t(i)]; const float d = std::abs(p.pos.x - alt.x), fern = std::abs(p.pos.x - kam_.x); alt = p.pos; if (!p.da || p.hoch > 0 || d > .6f || fern > 10.f) { weg = 0; continue; } weg += d; const float l = Wer(i) == Wer::Hund ? .34f : Wer(i) == Wer::Juri ? .5f : .68f; if (weg > l) { weg = 0; ton_.schritt(seite(p.pos.x), false, boden, (Wer(i) == Wer::Hund ? .16f : .34f) * (1.f - fern / 11.f)); } }
    if (hier == Raum::Strasse) {
        for (size_t i = 0; i < s_.tiere.size(); i++) { const Tier& t = s_.tiere[i]; const float fern = std::abs(t.x - kam_.x); if (t.da && t.fort && !tierFort_[i] && i >= 2 && fern < 14.f) ton_.spiele(Klang::Flattern, seite(t.x), i == 6 ? .9f : .6f); tierFort_[i] = t.da && t.fort; }
        if ((tierTon_ -= dt) < 0) { const Tier& d = s_.tiere[0]; const Tier& k = s_.tiere[1]; tierTon_ = 1.f; if (d.da && d.tun == 3 && std::abs(d.x - kam_.x) < 7.f) { ton_.spiele(Klang::Schnuppern, seite(d.x), .9f); tierTon_ = 3.5f; } else if (k.da && std::abs(k.x - s_.ich.pos.x) < 4.f) { ton_.spiele(Klang::Miau, seite(k.x), .55f); tierTon_ = 14.f + 12.f * hashF(uint32_t(zeit_ * 60)); } }
        if ((kraeheTon_ -= dt) < 0) { kraeheTon_ = 3.f; for (int i = 1; i <= int(Wer::Juri); i++) if (const float x = Spiel::tuerX(Wer(i)); s_.wuetend(Wer(i)) && std::abs(x - kam_.x) < 9.f) { ton_.spiele(Klang::Kraehe, seite(x), .6f); kraeheTon_ = 11.f + 12.f * hashF(uint32_t(zeit_ * 60)); break; } }
    }
    if (hier == Raum::Stadt && (bahn_ -= dt) < 0) { bahn_ = 30.f + 30.f * hashF(uint32_t(zeit_ * 60)); ton_.spiele(Klang::Bahn, 0, .8f); }
}

void App::tonBild(float dt) {
    Umgebung u; u.stunde = s_.stunde; u.regen = s_.winter() ? 0.f : s_.regen; float x = kam_.x; auto nah = [&](float a, float b, float weit) { float d = x < a ? a - x : x > b ? x - b : 0; return clamp01(1 - d / weit); };
    u.bogen = nah(-58, -40, 8); u.feuer = nah(-57, -52, 9) * (s_.phase() != 1 ? 1.f : .35f); u.waesche = nah(-13, 4, 10); u.schrott = nah(35, 57, 9); u.kanal = nah(58, 80, 12); u.spannung = s_.spannung(); u.atelier = schirm_ == Schirm::Atelier;
    // Jeder Raum klingt anders, und draussen bleibt draussen
    const Raum hier = schirm_ == Schirm::Titel ? Raum::Strasse : raumVonX(x); u.innen = hier == Raum::Strasse || raumInfo(hier).draussen ? 0.f : 1.f; u.schnee = s_.winter() && schirm_ != Schirm::Titel ? 1.f : 0.f; u.laune = schirm_ == Schirm::Titel ? 0.f : s_.laune;
    switch (hier) { case Raum::Kueche: u.uhr = 1; u.feuer = .30f; break; case Raum::Waschraum: u.waesche = .85f; if (schirm_ == Schirm::Auktion) u.menge = 1; break; case Raum::Werkstatt: u.uhr = .4f; u.schrott = .35f; break; case Raum::Pforte: u.radio = 1; u.uhr = .5f; break; case Raum::Halle: u.bogen = .7f; break; case Raum::Halle9: u.bogen = .8f; break; case Raum::Atelier: u.feuer = .45f; break; case Raum::Laden: u.naeh = 1; break; case Raum::Hof: u.bogen = .15f; break; case Raum::Stadt: u.stadt = 1; u.menge = .55f; break; case Raum::Kaufhaus: u.uhr = .7f; u.menge = s_.var.get("kh") == 5 ? .8f : .12f; break; case Raum::Kopierladen: u.waesche = .45f; break; default: break; }
    if (startKnoten_.rfind("schluss_", 0) == 0 || schirm_ == Schirm::Ende) { u.fest = 1; u.menge = std::max(u.menge, .5f); }
    for (int i = 0; i < 8; i++) u.freund[i] = schirm_ == Schirm::Titel ? titelFreund_[i] : clamp01(float(s_.vertrauen(Wer(i + 1))) / 60.f); if (schirm_ == Schirm::Titel) u.spannung = 0;
    ton_.umgebung(u); ton_.kreide(schirm_ == Schirm::Atelier && malt_ ? clamp01(lw_.tempo() / 1500.f) : 0.f, wz_ == Werkzeug::Feder ? 5 : int(wz_), wz_ == Werkzeug::Feder ? .45f : e_ && e_->stift ? e_->druck : fest_);
    if (schirm_ == Schirm::Toepfern || schirm_ == Schirm::Bemalen) { const vec2 m = ui_.maus(); const float v = glm::length(m - mausTon_) / std::max(dt, .001f); mausTon_ = m; const bool nassTon = schirm_ == Schirm::Toepfern && hwWerkzeug_ < 3; if (e_ && e_->links) ton_.kreide(clamp01((nassTon && hwScheibe_ ? 350.f : 0.f) / 1500.f + v / 1500.f), nassTon ? 3 : 2, .7f); if (nassTon && e_ && e_->links && (matsch_ -= dt) < 0) { matsch_ = .55f; ton_.spiele(Klang::Matsch, 0, .9f); } }
    if (schirm_ == Schirm::Welt) geraeuscheUmDich(dt, hier);
    if (bleib_ > 0 && schirm_ == Schirm::Welt && (bleibZeit_ -= dt) < 0) { const Person& p = s_.leute[size_t(bleib_)]; const int w = bleib_; bleib_ = 0; if (p.da && p.raum == int(hier) && std::abs(p.pos.x - s_.ich.pos.x) < 3.f) bleibNoch(w); }
    if (!s_.winter() && s_.regen > .55f && schirm_ != Schirm::Titel && (donner_ -= dt) < 0) { donner_ = 18.f + 30.f * hashF(uint32_t(zeit_ * 60)); ton_.spiele(Klang::Donner, hashF(uint32_t(zeit_ * 61)) - .5f, u.innen > 0 ? .4f : .8f); }
    if (s_.zugX > -100 && s_.zugX - dt * 17.f <= -100) ton_.spiele(Klang::Zug, -.3f, .7f);
}

// ---------------------------------------------------------------- Ein Bild
void App::bild(float dt, const Eingabe& e, int w, int h) {
    e_ = &e; bildDt_ = dt; zeit_ += dt; schirmZeit_ += dt; w_ = std::max(16, w); h_ = std::max(16, h); r_.resize(w_, h_, opt_.schaerfe);
    UiEingabe ue; ue.maus = e.maus; ue.gedrueckt = e.links; ue.geklickt = e.klick; ue.losgelassen = e.los; ue.rad = e.rad; ui_.beginn(w_, h_, ue, zeit_);

    bool laeuft = schirm_ == Schirm::Welt || schirm_ == Schirm::Atelier || schirm_ == Schirm::Titel;
    if (film_.still) laeuft = false;
    if (laeuft) {
        Steuerung st; if (schirm_ == Schirm::Welt && gangT_ < 0) { auto k = [&](int a, int b) { return e.halt[a] || e.halt[b]; }; st.x = float(k(GLFW_KEY_D, GLFW_KEY_RIGHT)) - float(k(GLFW_KEY_A, GLFW_KEY_LEFT)); st.z = float(k(GLFW_KEY_S, GLFW_KEY_DOWN)) - float(k(GLFW_KEY_W, GLFW_KEY_UP)); st.rennen = e.halt[GLFW_KEY_LEFT_SHIFT] || e.halt[GLFW_KEY_RIGHT_SHIFT]; }
        if (schirm_ == Schirm::Titel) { s_.stunde = 21.5f; s_.regen = 0; }
        int tagVor = s_.tag; s_.update(std::min(dt, .1f), st, schirm_ == Schirm::Atelier); gangIch(std::min(dt, .1f)); ereignisse();
        if (s_.tag != tagVor && schirm_ != Schirm::Titel && schirm_ != Schirm::Gespraech) { nachtText_ = "nacht_" + std::to_string(s_.nacht % 10 + 1); if (schirm_ == Schirm::Atelier) { lw_.strichEnde(); hinweis("Das angefangene Bild bleibt liegen."); } wechsel(Schirm::Nacht); }
    }
    if (schirm_ == Schirm::Welt && gangT_ < 0) naechstes();
    if (schirm_ == Schirm::Welt && !s_.var.get("plan_hinweis") && std::abs(s_.ich.pos.x - PLAN_X[0]) < 5.5f && schirmZeit_ > 2.f) { s_.var.set("plan_hinweis", 1); hinweis("Neben dem Bahnbogen steht ein Stadtplan. Schau drauf, wenn du nicht weißt, wohin."); }
    if (schirm_ == Schirm::Toepfern || schirm_ == Schirm::Bemalen) hwBildNeu(); if (zeigTopf_ > 0) for (auto& t : s_.toepfe) if (t.id == zeigTopf_) { zeigBild_ = topfBild(t); break; }
    if (zeigDing_ >= 0) zeigBild_ = ding_.bild(r_, zeigDing_, 24.f * std::sin(zeit_ * .8f), zeit_);     // muss vor dem Weltbild passieren
    tonBild(dt); zeichneWelt(dt, w_, h_); if (fotoNehmen_ && schirm_ == Schirm::Kamera) fotoAufnehmen();

    if (schirm_ == Schirm::Welt || schirm_ == Schirm::Gespraech || schirm_ == Schirm::Atelier || schirm_ == Schirm::Auktion || schirm_ == Schirm::Schau) blasen();
    switch (schirm_) {
    case Schirm::Titel: sTitel(); break; case Schirm::Welt: if (gangT_ < 0) sHud(dt); break; case Schirm::Gespraech: sGespraech(dt); break; case Schirm::PapierWahl: sPapier(); break; case Schirm::Atelier: sAtelier(dt); break; case Schirm::Gutachten: sGutachten(dt); break;
    case Schirm::BildWahl: sBildWahl(); break; case Schirm::Handel: sHandel(); break; case Schirm::Automat: sAutomat(); break; case Schirm::Kleidung: sKleidung(); break; case Schirm::Wagen: sWagen(); break; case Schirm::Buch: sBuch(dt); break;
    case Schirm::Pause: sPause(); break; case Schirm::Optionen: sOptionen(); break; case Schirm::Nacht: sNacht(dt); break;
    case Schirm::Schau: sSchau(dt); break; case Schirm::Projekte: sProjekte(); break; case Schirm::Collage: sCollage(dt); break; case Schirm::Mischen: sMischen(); break; case Schirm::Handgriff: sHandgriff(dt); break; case Schirm::Moment: sMoment(dt); break; case Schirm::Einrichten: sEinrichten(); break; case Schirm::Kapitel: sKapitel(dt); break; case Schirm::Ende: sEnde(); break; case Schirm::Toepfern: sToepfern(dt); break; case Schirm::Bemalen: sBemalen(dt); break; case Schirm::Brett: sBrett(); break; case Schirm::Kamera: sKamera(dt); break; case Schirm::Foto: sFoto(); break; case Schirm::Album: sAlbum(); break; case Schirm::Deko: sDeko(dt); break; case Schirm::Plan: sPlan(); break; case Schirm::Auktion: sAuktion(dt); break;
    }
    const bool rede = schirm_ == Schirm::Gespraech || schirm_ == Schirm::Handel, unten = schirm_ == Schirm::Automat || schirm_ == Schirm::Wagen || schirm_ == Schirm::Einrichten || schirm_ == Schirm::Brett || rede; float y = schirm_ == Schirm::Kleidung ? 930.f : rede ? 520.f : unten ? 1036.f : 420.f, nx = rede ? 40.f : unten ? 640.f : 40.f;   // im Gespraech nie ueber der Rede
    for (size_t i = 0; schirm_ != Schirm::Plan && schirm_ != Schirm::Pause && i < notizen_.size();) {   // kurze Notizen am linken Rand
        Notiz& n = notizen_[i]; n.zeit -= dt; if (n.zeit <= 0) { notizen_.erase(notizen_.begin() + ptrdiff_t(i)); continue; }
        if (schirm_ != Schirm::Titel && schirm_ != Schirm::Atelier && schirm_ != Schirm::Collage && schirm_ != Schirm::Schau && schirm_ != Schirm::Kamera && schirm_ != Schirm::Foto && schirm_ != Schirm::Album && schirm_ != Schirm::Buch && schirm_ != Schirm::Moment && schirm_ != Schirm::Kapitel && schirm_ != Schirm::Ende && schirm_ != Schirm::Handgriff && schirm_ != Schirm::Nacht) { float br = ui_.textBreite(n.t, 25); ui_.papier({ nx, y - 36, br + 52, 54 }, vec3(.07f, .06f, .09f), uint32_t(n.t.size() * 7 + 1), 6); ui_.text({ nx + 24, y }, n.t, 25, n.farbe, Links::Links, clamp01(n.zeit * 2)); y += unten ? -60.f : 60.f; } i++;
    }
    for (size_t i = 0; i < muenzen_.size();) { auto& m = muenzen_[i]; m.t += dt * 1.1f; if (m.t >= 1) { muenzen_.erase(muenzen_.begin() + ptrdiff_t(i)); continue; } if (m.t > 0) { float u = m.t * m.t * (3 - 2 * m.t); ui_.symbol("muenze", glm::mix(m.von, vec2(64, 62), u) - vec2(0, 190 * std::sin(u * PI)), 40, hex(0xF4C948)); } i++; }
    if (!film_.ui || film_.titel || !film_.texte.empty() || film_.maske > 0) filmTitel();
    r_.drawUi(ui_.liste(), zeit_, opt_.zittern ? 1.f : .15f); e_ = nullptr;
}

// ---------------------------------------------------------------- Testskript
// Bilder fuer die Shopseite: 10 Katze am Fenster, 11 Suppentopf, 12 Haus am Kanal. teil 0..1 = wie weit gemalt ist
static void malSchau(Leinwand& l, int art, float teil, float von = 0) {
    Rng r(uint32_t(art) * 31 + 7); const auto& F = farbtoene(); auto f = [&](const char* n) { int i = farbtonIndex(n); return i < 0 ? vec3(1) : F[size_t(i)].farbe; }; const float W = float(l.w()), H = float(l.h());
    struct Zug { std::vector<vec2> p; Werkzeug w; vec3 c; float rad, druck; }; std::vector<Zug> z;
    auto linie = [&](std::vector<vec2> p, vec3 c, float rad, Werkzeug w = Werkzeug::Kreide, float d = .95f) { z.push_back({ p, w, c, rad, d }); };
    auto voll = [&](const std::vector<vec2>& p, vec3 c, float rad, float grad, Werkzeug w = Werkzeug::Kreide) {       // ausmalen mit Strichen in eine Richtung
        const float a = glm::radians(grad); const vec2 u(std::cos(a), std::sin(a)), v(-u.y, u.x); float lo = 1e9f, hi = -1e9f; for (vec2 q : p) { lo = std::min(lo, glm::dot(q * vec2(W, H), v)); hi = std::max(hi, glm::dot(q * vec2(W, H), v)); }
        for (float t = lo + rad * .5f; t < hi; t += rad * 1.15f) { std::vector<float> s; for (size_t i = 0; i < p.size(); i++) { const vec2 A = p[i] * vec2(W, H), B = p[(i + 1) % p.size()] * vec2(W, H); const float x = glm::dot(A, v) - t, y = glm::dot(B, v) - t; if ((x < 0) != (y < 0)) s.push_back(glm::dot(glm::mix(A, B, x / (x - y)), u)); }
            std::sort(s.begin(), s.end()); for (size_t i = 0; i + 1 < s.size(); i += 2) if (s[i + 1] - s[i] > 2) { const float e = rad * .35f; vec2 A = u * (s[i] + e + r.sym(e)) + v * t, B = u * (s[i + 1] - e + r.sym(e)) + v * (t + r.sym(rad * .2f)); if (r.f() < .5f) std::swap(A, B); z.push_back({ { A / vec2(W, H), (A + B) * .5f / vec2(W, H) + vec2(0, r.sym(.003f)), B / vec2(W, H) }, w, c * r.range(.92f, 1.06f), rad, r.range(.8f, 1.f) }); } } };
    auto oval = [&](vec2 m, vec2 g, int n = 26, float a0 = 0, float a1 = 6.2832f) { std::vector<vec2> p; for (int i = 0; i < n; i++) { const float a = a0 + (a1 - a0) * float(i) / float(a1 - a0 > 6.f ? n : n - 1); p.push_back(m + vec2(std::cos(a) * g.x, std::sin(a) * g.y * W / H)); } return p; };
    auto kasten = [](float x, float y, float x2, float y2) { return std::vector<vec2>{ { x, y }, { x2, y }, { x2, y2 }, { x, y2 } }; };
    const vec3 schwarz = f("kesselruss"), weiss = f("kalkweiss"), orange = f("orange"), gelb = f("schwefelgelb"), rot = f("werkrot"), blau = f("nachtblau"), lila = f("violett9"), tuerkis = f("tuerkis"), braun = f("rostbraun"), gruen = f("kanalgruen"), rosa = f("hautrosa");
    if (art == 10) {
        voll(kasten(0, 0, 1, .78f), blau, 17, 4); for (int i = 0; i < 26; i++) { const vec2 p(r.f(), r.range(0, .7f)); linie({ p, p + vec2(r.range(.05f, .14f), r.sym(.01f)) }, r.f() < .5f ? lila : tuerkis, 9, Werkzeug::Kreide, .55f); }
        voll(oval({ .80f, .20f }, { .075f, .075f }), gelb, 9, 25); for (int i = 0; i < 14; i++) { const float a = float(i) * .449f; linie({ vec2(.80f, .20f) + vec2(std::cos(a), std::sin(a) * W / H) * .095f, vec2(.80f, .20f) + vec2(std::cos(a), std::sin(a) * W / H) * .125f }, weiss, 5); }
        voll(kasten(0, .76f, 1, 1), rot, 15, -2); for (int j = 0; j < 4; j++) for (int i = 0; i < 9; i++) linie({ { .02f + .115f * float(i) + (j % 2 ? .05f : 0), .79f + .06f * float(j) }, { .10f + .115f * float(i) + (j % 2 ? .05f : 0), .79f + .06f * float(j) } }, i % 3 ? braun : orange, 7);
        const std::vector<vec2> koerper{ { .33f, .80f }, { .31f, .66f }, { .35f, .52f }, { .42f, .44f }, { .52f, .44f }, { .59f, .54f }, { .62f, .68f }, { .60f, .80f } }; voll(koerper, orange, 12, 78);
        voll(oval({ .47f, .35f }, { .115f, .098f }), orange, 11, 12); voll({ { .37f, .29f }, { .375f, .12f }, { .45f, .22f } }, orange, 9, 70); voll({ { .49f, .22f }, { .565f, .12f }, { .575f, .29f } }, orange, 9, 110); voll({ { .395f, .24f }, { .395f, .17f }, { .43f, .22f } }, rosa, 6, 80); voll({ { .515f, .22f }, { .55f, .17f }, { .555f, .24f } }, rosa, 6, 100);
        voll(oval({ .47f, .67f }, { .07f, .085f }), weiss, 9, 85); voll(oval({ .47f, .405f }, { .05f, .034f }), weiss, 7, 0); for (int i = 0; i < 4; i++) { linie({ { .345f, .58f + .055f * float(i) }, { .40f, .60f + .055f * float(i) } }, braun, 8); linie({ { .60f, .58f + .055f * float(i) }, { .545f, .60f + .055f * float(i) } }, braun, 8); } for (int i = -1; i < 2; i++) linie({ { .47f + .025f * float(i), .22f }, { .47f + .02f * float(i), .27f } }, braun, 7);
        linie({ { .60f, .76f }, { .70f, .78f }, { .75f, .70f }, { .73f, .58f }, { .77f, .52f } }, orange, 17); linie({ { .74f, .57f }, { .77f, .52f } }, weiss, 13);
        for (float x : { .43f, .515f }) { voll(oval({ x, .335f }, { .020f, .018f }), gelb, 6, 0); linie({ { x, .318f }, { x, .355f } }, schwarz, 5); } voll({ { .458f, .375f }, { .488f, .375f }, { .473f, .398f } }, rosa, 5, 0); linie({ { .473f, .40f }, { .455f, .425f }, { .435f, .418f } }, schwarz, 3); linie({ { .473f, .40f }, { .492f, .425f }, { .512f, .418f } }, schwarz, 3);
        for (int i = -1; i < 2; i++) { linie({ { .42f, .40f + .012f * float(i) }, { .32f, .395f + .035f * float(i) } }, weiss, 2.5f); linie({ { .53f, .40f + .012f * float(i) }, { .63f, .395f + .035f * float(i) } }, weiss, 2.5f); }
    } else if (art == 14) {      // nur Schwarz und Weiss: der Hund auf Pappe, so faengt das Spiel an
        for (int i = 0; i < 16; i++) linie({ { .03f + .03f * r.f(), .80f + .012f * float(i) }, { .94f + .03f * r.f(), .79f + .012f * float(i) } }, schwarz, 11, Werkzeug::Kreide, .8f);
        voll({ { .34f, .46f }, { .66f, .45f }, { .70f, .56f }, { .67f, .68f }, { .35f, .68f }, { .31f, .57f } }, weiss, 11, 6); for (float x : { .345f, .40f, .60f, .652f }) voll(kasten(x, .64f, x + .04f, .82f), weiss, 9, 88);
        voll(oval({ .27f, .37f }, { .105f, .085f }), weiss, 10, 14); voll({ { .19f, .39f }, { .11f, .41f }, { .105f, .47f }, { .20f, .475f } }, weiss, 9, 4); voll({ { .285f, .29f }, { .37f, .31f }, { .385f, .49f }, { .325f, .50f } }, schwarz, 9, 80);
        voll(oval({ .53f, .54f }, { .085f, .062f }), schwarz, 9, 20); voll(oval({ .118f, .415f }, { .020f, .019f }), schwarz, 6, 0); voll(oval({ .235f, .345f }, { .016f, .018f }), schwarz, 6, 0); linie({ { .14f, .455f }, { .18f, .45f }, { .215f, .43f } }, schwarz, 5);
        linie({ { .69f, .50f }, { .76f, .44f }, { .79f, .34f }, { .77f, .27f } }, weiss, 17); linie({ { .33f, .47f }, { .38f, .51f }, { .40f, .47f } }, schwarz, 9); for (int i = 0; i < 3; i++) linie({ { .83f + .025f * float(i), .24f + .02f * float(i) }, { .87f + .025f * float(i), .33f + .015f * float(i) } }, weiss, 6);
    } else if (art == 13) {      // Juris Drache
        voll(kasten(0, 0, 1, .80f), gelb, 18, 3); for (int i = 0; i < 18; i++) { const vec2 p(r.f() * .9f, r.range(.02f, .74f)); linie({ p, p + vec2(r.range(.08f, .2f), r.sym(.012f)) }, orange, 9, Werkzeug::Kreide, .45f); } voll(kasten(0, .80f, 1, 1), lila, 16, -2);
        linie({ { .26f, .66f }, { .17f, .75f }, { .09f, .70f }, { .07f, .57f }, { .12f, .47f } }, gruen, 24); voll({ { .07f, .49f }, { .13f, .35f }, { .18f, .49f } }, rot, 9, 80);
        voll({ { .39f, .56f }, { .24f, .20f }, { .37f, .27f }, { .43f, .14f }, { .49f, .27f }, { .60f, .22f }, { .54f, .56f } }, blau, 11, 70); for (vec2 e : { vec2(.24f, .20f), vec2(.43f, .14f), vec2(.60f, .22f) }) linie({ { .46f, .55f }, e }, tuerkis, 7);
        for (float x : { .30f, .37f, .50f, .57f }) voll(kasten(x, .74f, x + .055f, .88f), gruen, 10, 88); voll(oval({ .44f, .65f }, { .21f, .115f }), gruen, 14, 8);
        voll({ { .54f, .66f }, { .63f, .70f }, { .74f, .46f }, { .77f, .28f }, { .66f, .26f }, { .62f, .44f } }, gruen, 13, 75); voll(oval({ .73f, .25f }, { .085f, .062f }), gruen, 10, 10); voll({ { .76f, .19f }, { .88f, .22f }, { .885f, .30f }, { .76f, .33f } }, gruen, 10, 5);
        voll(oval({ .45f, .73f }, { .13f, .045f }), weiss, 9, 2); for (vec2 p : { vec2(.62f, .33f), vec2(.595f, .44f), vec2(.55f, .54f), vec2(.30f, .565f), vec2(.245f, .60f) }) voll({ p + vec2(-.02f, .035f), p + vec2(-.035f, -.045f), p + vec2(.03f, .0f) }, rot, 7, 60);
        for (float x : { .68f, .75f }) linie({ { x, .17f }, { x - .025f, .08f } }, weiss, 9); voll(oval({ .745f, .225f }, { .023f, .021f }), weiss, 6, 0); linie({ { .752f, .215f }, { .752f, .24f } }, schwarz, 7); linie({ { .875f, .245f }, { .868f, .25f } }, schwarz, 6); linie({ { .87f, .305f }, { .80f, .31f }, { .765f, .285f } }, schwarz, 5);
        voll({ { .89f, .27f }, { .94f, .17f }, { .95f, .25f }, { 1.f, .23f }, { .97f, .30f }, { 1.f, .37f }, { .94f, .34f } }, rot, 8, 20); linie({ { .90f, .275f }, { .96f, .27f } }, weiss, 9);
    } else if (art == 11) {
        voll(kasten(0, 0, 1, .66f), gelb, 18, 88); for (int i = 0; i < 9; i++) linie({ { .06f + .11f * float(i), .02f }, { .05f + .11f * float(i), .62f } }, orange, 8, Werkzeug::Kreide, .5f); voll(kasten(0, .66f, 1, 1), tuerkis, 17, 2); for (int i = 0; i < 6; i++) linie({ { 0, .70f + .055f * float(i) }, { 1, .69f + .055f * float(i) } }, blau, 6, Werkzeug::Kreide, .6f);
        voll({ { .27f, .42f }, { .73f, .42f }, { .70f, .78f }, { .64f, .84f }, { .36f, .84f }, { .30f, .78f } }, rot, 13, 86); voll(oval({ .5f, .42f }, { .235f, .05f }), braun, 9, 0); voll(oval({ .5f, .425f }, { .20f, .036f }), orange, 8, 0); for (int i = 0; i < 9; i++) voll(oval({ .33f + .042f * float(i), .42f + r.sym(.02f) }, { .013f, .011f }, 9), i % 3 ? gruen : weiss, 5, 30);
        linie({ { .28f, .50f }, { .20f, .50f }, { .20f, .60f }, { .29f, .60f } }, schwarz, 11); linie({ { .72f, .50f }, { .80f, .50f }, { .80f, .60f }, { .71f, .60f } }, schwarz, 11); for (int i = 0; i < 6; i++) voll(oval({ .35f + .06f * float(i), .64f + .03f * float(i % 2) }, { .018f, .018f }, 12), weiss, 6, 0); linie({ { .33f, .50f }, { .345f, .74f } }, rosa, 9, Werkzeug::Kreide, .7f);
        for (int k = 0; k < 4; k++) { const float x = .36f + .09f * float(k); linie({ { x, .34f }, { x + .03f, .26f }, { x - .01f, .18f }, { x + .03f, .08f } }, weiss, 9, Werkzeug::Kreide, .75f); } linie({ { .10f, .92f }, { .12f, .74f } }, schwarz, 7); voll(oval({ .123f, .70f }, { .026f, .038f }), schwarz, 6, 0);
    } else {
        voll(kasten(0, 0, 1, .55f), orange, 18, 3); for (int i = 0; i < 20; i++) { const vec2 p(r.f() * .9f, r.range(.02f, .5f)); linie({ p, p + vec2(r.range(.10f, .25f), r.sym(.012f)) }, r.f() < .5f ? rosa : lila, 11, Werkzeug::Kreide, .6f); } voll(oval({ .22f, .30f }, { .06f, .06f }), weiss, 9, 0);
        voll(kasten(.46f, .16f, .88f, .60f), rot, 12, 1); voll({ { .43f, .17f }, { .53f, .05f }, { .81f, .05f }, { .91f, .17f } }, schwarz, 10, 2); for (int j = 0; j < 2; j++) for (int i = 0; i < 4; i++) { const float x = .50f + .095f * float(i), y = .22f + .17f * float(j); voll(kasten(x, y, x + .055f, y + .10f), (i + j) % 3 ? blau : gelb, 7, 88); linie({ { x + .027f, y }, { x + .027f, y + .10f } }, weiss, 3); }
        voll(kasten(.33f, .02f, .385f, .58f), braun, 10, 88); linie({ { .36f, .02f }, { .30f, -.02f } }, weiss, 14, Werkzeug::Kreide, .5f); voll(kasten(0, .58f, 1, 1), gruen, 17, 1); for (int i = 0; i < 24; i++) { const vec2 p(r.f() * .85f, r.range(.62f, .97f)); linie({ p, p + vec2(r.range(.06f, .16f), 0) }, i % 3 == 0 ? rot : i % 3 == 1 ? blau : orange, 8, Werkzeug::Kreide, .65f); } linie({ { 0, .58f }, { 1, .585f } }, schwarz, 9);
    }
    const size_t n = size_t(float(z.size()) * teil); for (size_t i = size_t(float(z.size()) * von); i < n; i++) { const Zug& q = z[i]; const vec2 wh(W, H); l.strichStart(q.p[0] * wh, q.w, q.c, q.rad * W / 1000.f, q.druck); const int m = 6; for (size_t k = 0; k + 1 < q.p.size(); k++) for (int j = 1; j <= m; j++) { l.strichWeiter(glm::mix(q.p[k], q.p[k + 1], float(j) / float(m)) * wh, q.druck); l.tick(.03f); } l.strichEnde(); l.tick(.1f); }
}

void malDemo(Leinwand& l, int art) {
    if (art >= 10) { malSchau(l, art % 100, art >= 100 ? float(art / 100) * .1f : 1.f); return; }
    Rng r(uint32_t(art) * 97 + 5); const auto& F = farbtoene(); auto f = [&](const char* n) { int i = farbtonIndex(n); return i < 0 ? vec3(1) : F[size_t(i)].farbe; }; float W = float(l.w()), H = float(l.h());
    auto zug = [&](vec2 a, vec2 b, Werkzeug w, vec3 c, float rad, float druck) { l.strichStart(a, w, c, rad, druck); int n = 14; vec2 k((a.x + b.x) / 2 + r.sym(W * .02f), (a.y + b.y) / 2 + r.sym(H * .02f)); for (int i = 1; i <= n; i++) { float t = float(i) / float(n); l.strichWeiter(glm::mix(glm::mix(a, k, t), glm::mix(k, b, t), t), druck * r.range(.85f, 1.f)); l.tick(.035f); } l.strichEnde(); l.tick(.12f); };
    vec3 himmel = art % 3 == 0 ? f("nachtblau") : art % 3 == 1 ? f("orange") : f("kanalgruen"), haus = art % 3 == 0 ? f("werkrot") : art % 3 == 1 ? f("violett9") : f("schwefelgelb");
    for (int i = 0; i < 30; i++) { float y = H * (.03f + .018f * float(i)); zug({ W * r.range(0, .1f), y }, { W * r.range(.85f, 1.f), y + r.sym(12) }, Werkzeug::Kreide, i % 5 == 4 ? f("violett9") : himmel, 15, .8f); }
    for (int i = 0; i < 22; i++) { float y = H * (.62f + .018f * float(i)); zug({ W * r.range(0, .06f), y }, { W * r.range(.9f, 1.f), y + r.sym(8) }, Werkzeug::Kreide, i % 4 ? f("rostbraun") : f("kesselruss"), 14, .85f); }
    for (int k = 0; k < 3; k++) { float x = W * (.14f + .28f * float(k)), b = W * .19f, o = H * (.30f + .06f * float(k % 2)); for (int i = 0; i < 13; i++) { float u = x + b * float(i) / 12.f; zug({ u, o }, { u, H * .74f }, Werkzeug::Kreide, i % 4 == 2 ? f("rostbraun") : haus, 9, .95f); } zug({ x - 12, o }, { x + b * .5f, o - H * .12f }, Werkzeug::Pinsel, f("kesselruss"), 8, 1); zug({ x + b * .5f, o - H * .12f }, { x + b + 12, o }, Werkzeug::Pinsel, f("kesselruss"), 8, 1); for (int j = 0; j < 2; j++) for (int q = 0; q < 4; q++) zug({ x + b * (.2f + .42f * float(j)), H * (.47f + .02f * float(q)) }, { x + b * (.38f + .42f * float(j)), H * (.47f + .02f * float(q)) }, Werkzeug::Kreide, f("schwefelgelb"), 6, 1); }
    for (int i = 0; i < 12; i++) { float a = float(i) * .52f; zug({ W * .84f, H * .15f }, vec2(W * .84f, H * .15f) + vec2(std::cos(a), std::sin(a)) * 34.f, Werkzeug::Kreide, f("kalkweiss"), 9, 1); }
}

// Schriftzug wie im Titelbild, Lage und Groesse als Anteil am Bild
void App::filmTitel() {
    if (!film_.ui) { UiEingabe leer; ui_.beginn(w_, h_, leer, zeit_); }
    const float s = std::min(float(w_) / 1920.f, float(h_) / 1080.f); const vec2 WH{ float(w_), float(h_) }, off = (WH - vec2(1920, 1080) * s) * .5f; auto ort = [&](vec2 p) { return (p * WH - off) / s; };
    if (film_.grund >= 0) ui_.flaeche({ ort({ 0, 0 }) - vec2(4), WH / s + vec2(8) }, vec3(film_.grund));
    if (film_.maske > 0) {      // Zickzack mit breiter Kreide: rechts davon ist die Welt schon bunt
        Rng q(77); const float n = film_.maskeN, H = 1.f / n; auto rand = [&](float y) { return film_.maske + film_.maskeS * (y - .5f); }; const float br = WH.y / s * H * .62f;
        for (float y = -.1f; y < 1.1f; y += H * .5f) { const float x0 = rand(y) + q.sym(.035f); ui_.linie(ort({ x0, y }), ort({ 1.12f, y + q.sym(.02f) }), br, vec3(1), 1.f, .006f); ui_.linie(ort({ x0 + .05f, y + H * .2f }), ort({ 1.12f, y + H * .2f }), br, vec3(1), 1.f, .004f); ui_.linie(ort({ x0 + .08f, y - H * .15f }), ort({ 1.12f, y - H * .15f }), br * 1.2f, vec3(1), 1.f, .004f); }
    }
    if (film_.titel) {
        static const uint32_t F[] = { 0xEE5344, 0xF7923C, 0xF9D04E, 0x8CC665, 0x47B8AB, 0x5C8ADB, 0xA276D0, 0xF093AA, 0xF6EFE2 }; const char* wort[] = { "R", "e", "s", "t", "f", "a", "r", "b", "e" };
        const float g = film_.tg * WH.x / s, luft = g * .076f; float breit = -luft; for (auto* q : wort) breit += ui_.textBreite(q, g) + luft; const vec2 m = ort(film_.tp);
        for (int lage = 0; lage < 3; lage++) { float x = m.x - breit * .5f; for (int i = 0; i < 9; i++) { const vec3 c = film_.weiss ? vec3(1) : hex(F[i]); const vec2 p(x, m.y + g * .043f * std::sin(float(i) * 1.9f));
            if (lage == 0) for (int k = 0; k < 12; k++) { const float a = float(k) * PI / 6; ui_.text(p + vec2(std::cos(a), std::sin(a)) * g * .052f, wort[i], g, film_.weiss ? vec3(1) : vec3(.045f, .03f, .07f), Links::Links, 1.f); }
            if (lage == 1) ui_.text(p + vec2(g * .022f, g * .028f), wort[i], g, c * (film_.weiss ? 1.f : .45f), Links::Links, 1.f);
            if (lage == 2) for (int k = 0; k < 4; k++) ui_.text(p + vec2(float(k % 2), float(k / 2)) * g * .014f, wort[i], g, c, Links::Links, 1.f);
            x += ui_.textBreite(wort[i], g) + luft; } }
    }
    for (auto& [t, r] : film_.texte) { const vec2 p = ort({ r.x, r.y }); const float g = r.z * WH.x / s; for (int k = 0; k < 8; k++) { const float a = float(k) * PI / 4; ui_.text(p + vec2(std::cos(a), std::sin(a)) * g * .07f, t, g, vec3(.045f, .03f, .07f), Links::Mitte, 1.f); } ui_.text(p, t, g, vec3(.97f, .94f, .87f), Links::Mitte, 1.f); ui_.text(p + vec2(g * .015f), t, g, vec3(.97f, .94f, .87f), Links::Mitte, 1.f); }
}

bool App::befehl(const std::string& zeile) {
    std::istringstream in(zeile); std::string b, p, q; in >> b;
    if (b == "neu") { s_.neu(3); sachenNeu(); for (auto& [id, t] : tex_) r_.dropTexture(t); tex_.clear(); notizen_.clear(); imGespraech_ = false; wechsel(Schirm::Welt); } else if (b == "geh") { float x = 0; in >> x; s_.ich.pos.x = x; kam_.x = x; } else if (b == "zeit") in >> s_.stunde; else if (b == "tag") in >> s_.tag;
    else if (b == "geld") in >> s_.cent; else if (b == "ruf") in >> s_.ruf; else if (b == "regen") in >> s_.regen; else if (b == "setze") { int n = 0; in >> p >> n; s_.var.set(p, n); } else if (b == "zonen") { float v = 1; in >> v; for (int i = 1; i < 16; i++) s_.zoneFill[i] = v; }
    else if (b == "gespraech") { in >> p >> q; starteGespraech(p, q); } else if (b == "mal") { int a = 0; in >> a; lw_.neu(Papier::Karton, uint32_t(a + 1)); malDemo(lw_, a); s_.fertig(lw_, ""); } else if (b == "malweiter") { int a = 0; in >> a; malDemo(lw_, a); }
    else if (b == "farben") for (auto& f : s_.farben) f = 1; else if (b == "wagen") { s_.wagen = true; in >> s_.wagenAusbau; } else if (b == "person") { float x = 0; in >> p >> x; Wer w = werVonId(p); if (w < Wer::ANZAHL) { s_.leute[int(w)].pos = { x, 0, -.6f }; s_.leute[int(w)].da = true; } }
    else if (b == "auslegen") { std::vector<int> ids; for (auto& w : s_.werke) if (w.status == WerkStatus::Eigen) ids.push_back(w.id); s_.auslegen(ids); } else if (b == "verkaufe") { int id = 0, c = 0; in >> p >> id >> c; s_.verkaufe(werVonId(p), id, c); }
    else if (b == "handel") { in >> p; partner_ = int(werVonId(p)); if (!s_.werke.empty()) { zweck_ = Zweck::Auslegen; reaktion_ = s_.reagiere(Wer(partner_), s_.werke[0], 3); handel_ = s_.handelStart(Wer(partner_), s_.werke[0].id); preis_ = handel_.angebot * 5 / 4; preisText_.clear(); handelText_.clear(); handelEnde_ = -1; wechsel(Schirm::Handel); } } else if (b == "auslegewahl") tat({ Tat::Auslegen, 0, "" });
    else if (b == "deko") starteDeko(); else if (b == "schau") starteSchau(); else if (b == "besuch") { in >> p; s_.besuchWaehlen(int(werVonId(p))); starteGespraech("neues", "besuch_" + p, int(werVonId(p)), false); } else if (b == "spruehen") starteSpruehen(); else if (b == "maltakt") { int n = 10, k = 1, m = 100; in >> n >> k >> m; malSchau(lw_, n, float(k) / float(m), float(k - 1) / float(m)); } else if (b == "maldemo") { int n = 0; in >> n; malDemo(lw_, n); } else if (b == "lampe") lampeRuhe_ = 0; else if (b == "spruehtest") { lw_.neu(Papier::Platte, 3); malDemo(lw_, 1); int id = s_.graffitiFertig(lw_, -59, false); for (float x = -57; x < 88; x += .5f) { bool frei = s_.kannSpruehen(x); for (auto& w : s_.werke) if (w.id != id && w.an >= 1000 && std::abs(graffitiX(w) - x) < 2.6f) frei = false; if (frei) { Werk k = *s_.werk(id); k.id = s_.naechsteId++; k.an = 1000 + int((x + 60) * 10 + .5f); s_.werke.push_back(k); } } s_.graffitiWeg(); } else if (b == "waende") { std::string l; bool an = false; for (float x = -58; x < 89; x += .5f) if (const bool j = s_.kannSpruehen(x); j != an) { an = j; l += (j ? " " : "..") + std::to_string(int(x)); } logLine("Waende:" + l); } else if (b == "sag") { in >> p >> q; int n = 0; in >> n; starteGespraech(p, q, n, false); } else if (b == "collage") { s_.var.set("schere", 1); s_.werkzeug[int(Werkzeug::Marker)] = true; lw_.neu(Papier::Platte, 5); leinwandTextur(); nachtWand_ = malort_ = -1; starteCollage(); } else if (b == "plan") wechsel(Schirm::Plan);
    else if (b == "ende") { int n = 1; in >> n; endeZeigen(n); } else if (b == "schlussabend") { int n = s_.letzterAbend(); starteGespraech("schluss", "schluss_" + std::to_string(n)); } else if (b == "frost") { s_.frostAbend(); starteGespraech("schluss", "frost"); } else if (b == "malort") { int n = 0, a = 1; in >> n >> a; const Malort& o = malorte()[size_t(n)]; s_.geheIn(o.raum); s_.ich.pos = { o.m.x - .4f, 0, -.4f }; kam_.x = o.m.x; s_.var.set(std::string("kennt_") + profil(o.wer).id, 1); s_.var.set(std::string("mal_") + profil(o.wer).id, 1); if (n >= MAL_EINZEL) { const std::string k = "st" + std::to_string(n - MAL_EINZEL); s_.var.set(std::string("kennt_") + profil(o.gegen).id, 1); s_.var.set(k, 1); s_.var.set(k + "_a", 1); s_.var.set(k + "_b", 2); } tat({ Tat::Malort, n, "" }); if (a >= 0) malDemo(lw_, a); leinwandTextur(); } else if (b == "malortfertig") { malortFertig(); wechsel(Schirm::Welt); } else if (b == "zeitmit") { in >> p >> q; starteGespraech("naehe", q, int(werVonId(p))); } else if (b == "erinnerungfertig") erinnerungEnde(true); else if (b == "stadt") { s_.wagen = true; insStadt(); } else if (b == "extra") { in >> p; for (auto& x : extras()) if (p == x.knoten) { s_.var.set(std::string("kennt_") + profil(x.wer).id, 1); starteGespraech("leben", p, int(x.wer), false); } } else if (b == "toepfern") { s_.var.set("scheibe", 1); s_.geheIn(Raum::Werkstatt); s_.ich.pos.x = 286.1f; starteToepfern(); } else if (b == "topfdemo") { int a = 0; in >> a; topfDemo(a); } else if (b == "topffertig") { hwZeit_ = 99; toepfernFertig(); } else if (b == "bemalen") { in >> p; starteBemalen(p); } else if (b == "maledemo") maleDemo(); else if (b == "bemalenfertig") bemalenFertig(); else if (b == "kennt") { in >> p; s_.var.set("kennt_" + p, 1); } else if (b == "brett") { for (int n : s_.aushang()) s_.nimmZettel(n); } else if (b == "portraet") { in >> p; starteMalPortraet(int(werVonId(p))); } else if (b == "pzeit") in >> portraetZeit_; else if (b == "auktion") { auktion_ = s_.auktionStart(s_.werke.back().id); aukText_ = "Alle sind da. Erzähl ihnen, was an dem Bild gut ist."; wechsel(Schirm::Auktion); } else if (b == "leihe") { in >> p; s_.leihe(werVonId(p), s_.werke.back().id); } else if (b == "raum") { in >> p; s_.geheIn(raumVonId(p)); } else if (b == "kapitel") { int n = 1; in >> n; s_.var.set("kapitel", n); } else if (b == "atelier") in >> s_.atelier; else if (b == "halle") in >> s_.halle; else if (b == "palette") s_.palette = true; else if (b == "karte") { in >> kapitelNeu_; s_.var.set("kapitel", kapitelNeu_); wechsel(Schirm::Kapitel); } else if (b == "handgriff") { in >> p; starteHandgriff(p, "Probe"); } else if (b == "moment") { int a = 0; in >> p >> a; moment(p, "Probe", "Ein Satz dazu.", a); } else if (b == "versammle") { in >> p; s_.versammle(raumVonId(p), false); }
    else if (b == "ui") { int n = 1; in >> n; film_.ui = n != 0; } else if (b == "still") { int n = 1; in >> n; film_.still = n != 0; } else if (b == "grund") in >> film_.grund; else if (b == "titelweiss") { int n = 0; in >> n; film_.weiss = n != 0; } else if (b == "maske") { film_.maske = 0; in >> film_.maske >> film_.maskeS >> film_.maskeN; }
    else if (b == "kam") { film_.kam = 0; if (in >> film_.a.x >> film_.a.y >> film_.a.z >> film_.za) { film_.kam = 1; film_.b = film_.a; film_.zb = film_.za; film_.t = film_.d = 0; if (in >> film_.b.x >> film_.b.y >> film_.b.z >> film_.zb) in >> film_.d; } }
    else if (b == "titel") { film_.titel = 0; if (in >> film_.tp.x >> film_.tp.y >> film_.tg) film_.titel = 1; } else if (b == "schrift") { film_.texte.clear(); vec4 r(.5f, .9f, .03f, 0); if (in >> r.x >> r.y >> r.z) { std::getline(in >> std::ws, p); film_.texte.push_back({ p, r }); } }
    else if (b == "pose") { float x = 0, z = 0, y = 0; int t = 0, m = 0; in >> p >> x >> z >> y >> t >> m; const vec3 o(x, 0, z); if (p == "ich") { s_.ich.pos = o; s_.ich.yaw = y; s_.ich.tun = Tun(t); in >> s_.kleidung >> s_.hut; } else if (Wer w = werVonId(p); w < Wer::ANZAHL) { auto& l = s_.leute[int(w)]; l.pos = o; l.yaw = y; l.tun = Tun(t); l.miene = Miene(m); l.da = l.inSzene = true; l.hoch = 0; l.gang = -1; l.raum = int(raumVonX(x)); l.blase.clear(); l.blaseZeit = 0; } }
    else if (b == "leer") { for (int i = 1; i < WER_ANZAHL; i++) s_.leute[i].da = false; }
    else if (b == "schirm") { int n = 0; in >> n; wechsel(Schirm(n)); } else if (b == "kamera") { s_.var.set("kamera", 1); starteKamera(); } else if (b == "album") { albumZurueck_ = Schirm::Welt; fotosLaden(); wechsel(Schirm::Album); } else if (b == "zoomfoto") { in >> kamZoom_ >> kamZiel_.x >> kamZiel_.y; } else if (b == "hgspiel") { in >> p; int k = 1; in >> k; hgBot_ = false; hgZufall_ = true; s_.tag += k - 1; std::getline(in >> std::ws, q); starteHandgriff(p, q.empty() ? "Probe " + p : q); } else if (b == "ruhig") notizen_.clear(); else if (b == "hgbot") { hgBot_ = true; } else if (b == "hgstand") { std::printf("hg %s %s nach %.1f s, geschafft %d\n", hgArt_.c_str(), schirm_ == Schirm::Handgriff ? "OFFEN" : "fertig", double(hgZeit_), s_.var.get("handgriffe")); } else if (b == "zufall") { int n = 0; in >> n; s_.zufallStart(n); ereignisse(); } else if (b == "seite") { in >> buchSeite_ >> buchWahl_; } else return false;
    return true;
}

// Fuer die Titelmusik: wer ist im gespeicherten Spiel schon Freund?
void App::merkeFreunde() {
    std::istringstream in(readText(savePath("stand.txt"))); std::string l; for (float& f : titelFreund_) f = 0;
    while (std::getline(in, l)) for (int i = 0; i < 8; i++) { std::string k = std::string("var v.") + profil(Wer(i + 1)).id + " "; if (l.rfind(k, 0) == 0) titelFreund_[i] = clamp01(float(std::atoi(l.c_str() + k.size())) / 60.f); }
}
