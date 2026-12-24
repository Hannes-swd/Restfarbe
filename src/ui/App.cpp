#include "ui/App.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <sstream>

void Optionen::laden() {
    std::istringstream in(readText(savePath("optionen.txt"))); std::string k; float v;
    while (in >> k >> v) { if (k == "gesamt") gesamt = clamp01(v); else if (k == "musik") musik = clamp01(v); else if (k == "geraeusch") geraeusch = clamp01(v); else if (k == "zittern") zittern = v > .5f; else if (k == "vollbild") vollbild = v > .5f; else if (k == "schaerfe") schaerfe = std::clamp(v, .5f, 2.f); }
}
void Optionen::speichern() const { if (FILE* f = std::fopen(savePath("optionen.txt").c_str(), "wb")) { std::fprintf(f, "gesamt %.2f\nmusik %.2f\ngeraeusch %.2f\nzittern %d\nvollbild %d\nschaerfe %.2f\n", gesamt, musik, geraeusch, int(zittern), int(vollbild), schaerfe); std::fclose(f); } }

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
    ton_.lautstaerke(opt_.gesamt, opt_.musik, opt_.geraeusch);
    s_.neu(1); s_.stunde = 21.5f; stand_ = Spiel::gibtStand(savePath("")); if (stand_) merkeFreunde(); dunkel_ = 1; return true;
}

void App::hinweis(const std::string& t, vec3 f) { if (t.empty()) return; notizen_.push_back({ t, 4.5f, f }); if (notizen_.size() > 5) notizen_.erase(notizen_.begin()); }
void App::sichern() { if (schirm_ == Schirm::Titel) return; if (s_.speichern(savePath(""))) { stand_ = true; merkeFreunde(); } else hinweis("Speichern hat nicht geklappt.", hex(0xF07060)); }

void App::wechsel(Schirm s) {
    if (s != schirm_) { schirmZeit_ = 0; if (s == Schirm::Automat || s == Schirm::Wagen || s == Schirm::Kleidung) notizen_.clear(); if (s == Schirm::Buch || schirm_ == Schirm::Buch) ton_.spiele(Klang::Blaettern); }
    if (portraet_ > 0 && s != Schirm::Atelier && s != Schirm::Mischen) { s_.leute[portraet_].inSzene = false; portraet_ = 0; }
    bestaetigen_ = wegwerfen_ = 0; schirm_ = s; if (s == Schirm::Buch) portraets();
}

// ---------------------------------------------------------------- Gespraeche
void App::starteGespraech(const std::string& person, const std::string& knoten) {
    Wer w = werVonId(person); partner_ = w < Wer::ANZAHL ? int(w) : -1;
    s_.betteln(false); if (s_.ich.versteckt) s_.verstecken(false);
    s_.vorDialog(w);
    if (partner_ > 0) {
        Person& p = s_.leute[partner_]; seite_ = s_.ich.pos.x < p.pos.x ? -1.f : 1.f;
        if (!p.da) { p.da = true; p.pos = { s_.ich.pos.x + 1.2f, 0, s_.ich.pos.z }; seite_ = -1; }
        if (p.hoch <= 0) { float q = p.pos.x + seite_ * 1.15f; if (std::abs(s_.freierPlatz(p.raum, q, p.pos.z + .12f, 0) - q) > .3f && std::abs(s_.freierPlatz(p.raum, q - seite_ * 2.3f, p.pos.z + .12f, 0) - q + seite_ * 2.3f) < .3f) seite_ = -seite_; }     // auf der freien Seite hinstellen
        p.blase.clear(); if (p.modus != Person::Wartet) p.modus = Person::Plan;
    }
    startKnoten_ = knoten; zeigDing_ = -1; thema_.clear(); blick_ = -9999; if (partner_ < 0) seite_ = -1; imGespraech_ = true; g_.start(s_.dialoge, person, knoten, s_.var); gezeigt_ = 0; wahl_ = 0; zuletzt_.clear(); wechsel(Schirm::Gespraech); gespraechWeiter();
}

void App::gespraechWeiter() {   // haelt bei Zeile oder Wahl an, Aktionen gehen ans Spiel
    s_.nachSchritt(); gezeigt_ = 0; wahl_ = 0;
    if (g_.art() == Gespraech::Art::Zeile) zuletzt_ = g_.zeile().text;
    else if (g_.art() == Gespraech::Art::Aktion) aktion(g_.aktion());
    else if (g_.art() == Gespraech::Art::Ende) {
        if (!imGespraech_) return; imGespraech_ = false; bool faden = partner_ > 0 && s_.var.get(std::string("gespraeche_") + profil(Wer(partner_)).id) == 0;
        s_.nachDialog(partner_ > 0 ? Wer(partner_) : Wer::ANZAHL); if (faden) { ton_.spiele(Klang::Faden); hinweis(std::string("Neuer Faden: ") + profil(Wer(partner_)).name, Figuren::kreide(Wer(partner_))); }
        for (auto& p : s_.leute) if (kette_.empty()) p.inSzene = false; if (kette_.empty()) s_.szeneFertig(); if (startKnoten_.rfind("einleitung", 0) == 0) { kette_.push_back({ "erzaehler", "anfang" }); kapitelNeu_ = 1; } if (startKnoten_.rfind("ende_", 0) == 0) { s_.var.set("abend_fertig", 1); kapitelNeu_ = 8; } if (startKnoten_ == "versammlung") s_.pruefeZiele(false); partner_ = -1; zeigDing_ = -1; blick_ = -9999; wechsel(nachGespraech_); nachGespraech_ = Schirm::Welt; naechstes();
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
    case Tat::Reden: starteGespraech(profil(Wer(m.wer)).id, ""); break;
    case Tat::Angebot: { Person& p = s_.leute[m.wer]; partner_ = m.wer; seite_ = s_.ich.pos.x < p.pos.x ? -1.f : 1.f; if (Werk* b = s_.werk(p.angebotWerk)) { zweck_ = Zweck::Auslegen; reaktion_ = s_.reagiere(Wer(m.wer), *b, uint32_t(b->id * 31 + s_.tag)); handel_ = s_.handelStart(Wer(m.wer), b->id); handel_.angebot = std::max(handel_.angebot, p.angebotCent); handelText_.clear(); handelEnde_ = -1; preis_ = b->wunschCent > handel_.angebot ? b->wunschCent : handel_.angebot * 5 / 4; preisText_.clear(); wechsel(Schirm::Handel); } break; }
    case Tat::Schlafen: nachtText_ = "nacht_" + std::to_string(s_.nacht % 10 + 1); schlafOffen_ = true; wechsel(Schirm::Nacht); break;
    case Tat::Zeichnen: s_.ich.pos.z = -.6f; s_.ich.yaw = 40; nachtWand_ = -1; wechsel(Schirm::PapierWahl); break;
    case Tat::Auslegen: zweck_ = Zweck::Auslegen; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Einpacken: s_.einpacken(); break;
    case Tat::Betteln: s_.betteln(!s_.bettelt); break;
    case Tat::Automat: wechsel(Schirm::Automat); ton_.spiele(Klang::Automat); break;
    case Tat::Verstecken: s_.verstecken(!s_.ich.versteckt); break;
    case Tat::Pfand: s_.aufheben(); break;
    case Tat::WagenPlatz: wechsel(Schirm::Wagen); break;
    case Tat::Tuer: { if (Raum(m.wer) == Raum::Kueche && s_.var.get("brzoska_weg")) { starteGespraech("brzoska", ""); break; } std::string zu = s_.tuerZu(Raum(m.wer)); if (!zu.empty()) { ohneNotiz_ = false; hinweis(zu); ton_.spiele(Klang::Tuer, 0, .4f); break; } ton_.spiele(Klang::Tuer); s_.geheIn(Raum(m.wer)); dunkel_ = 0; break; }
    case Tat::Raus: ton_.spiele(Klang::Tuer); s_.geheIn(Raum::Strasse); dunkel_ = 0; break;
    case Tat::Mieten: if (s_.kaufe(25000)) { s_.atelier |= 64; s_.setzeVars(); ereignisse(); s_.geheIn(Raum::Atelier); kette_.push_back({ "geschichte", "atelier_gemietet" }); moment("schluessel", "Bogen 18 gehört dir", "Hier kannst du malen, schlafen und dich einrichten.", 3); } else hinweis("Die Miete kostet 250 €. So viel hast du noch nicht."); break;
    case Tat::Einrichten: wechsel(Schirm::Einrichten); break;
    case Tat::Aufraeumen: if (s_.kaufe(30000)) { s_.versammle(Raum::Halle, true); s_.halle = 1; starteGespraech("geschichte", "halle_auf"); } else hinweis("Besen, Farbe und Glas kosten 300 €."); break;
    case Tat::Haengen: zweck_ = Zweck::Haengen; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Oeffnen: if (s_.stunde >= 18) { s_.halle = 2; s_.versammle(Raum::Halle, true); kette_.push_back({ "geschichte", "ende_" + std::to_string(std::clamp(s_.var.get("weg"), 1, 3)) }); starteGespraech("geschichte", "ausstellung"); } else hinweis("Komm ab 18 Uhr wieder. Dann haben alle Zeit."); break;
    case Tat::Versammlung: s_.versammle(Raum::Hof, false); starteGespraech("geschichte", "versammlung"); break;
    case Tat::Wand: nachtWand_ = m.wer; titel_.clear(); lw_.neu(Papier::Packpapier, uint32_t(s_.tag * 31)); leinwandTextur(); wechsel(Schirm::Atelier); break;
    case Tat::Kleider: kWahl_ = m.wer < 0 ? -1 : m.wer >= 100 ? KLEID_ZAHL + m.wer - 100 : m.wer; wechsel(Schirm::Kleidung); break;
    case Tat::Brett: wechsel(Schirm::Brett); break;
    case Tat::Job: if (int j = s_.var.get("brett_job")) { hgJob_ = true; starteHandgriff(vorlagen()[size_t(j - 1)].griff, std::string("Für ") + profil(vorlagen()[size_t(j - 1)].wer).name); } break;
    case Tat::Portraet: starteMalPortraet(m.wer); break;
    case Tat::Leihen: zweck_ = Zweck::Leihen; lieferWer_ = m.wer; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Abholen: s_.holeLeihbilder(Wer(m.wer)); hinweis("Deine Leihbilder sind wieder in der Mappe."); ton_.spiele(Klang::Blaettern); break;
    case Tat::Versteigern: zweck_ = Zweck::Versteigern; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); break;
    case Tat::Ausfahrt: starteGespraech("erzaehler", s_.wagen && s_.ruf >= 40 ? "ausfahrt_offen" : "ausfahrt_zu"); break;
    default: break;
    }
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
        case Ereignis::Szene: { std::istringstream q(e.text); std::string d, n; q >> d >> n; if (schirm_ == Schirm::Welt) { starteGespraech(d, n); return; } break; }
        case Ereignis::NeuerTag: break;
        default: hinweis(e.text, k);
        }
    }
    static const char* WO[] = { "", "Vor dem Mietshaus", "An der Wäscherei", "Am Werktor", "Auf dem Schrottplatz", "Am Kanal", "An der Ausfahrt", "Unter dem Bahnbogen" };
    for (int i = 1; i <= 7; i++) { if (s_.zoneFill[i] > .97f && farbZone_[i] < .5f && (schirm_ == Schirm::Titel || notizen_.empty())) { farbZone_[i] = 1; if (schirm_ != Schirm::Titel) { ton_.spiele(Klang::Farbe); hinweis(std::string(WO[i]) + " ist wieder Farbe."); } } if (s_.zoneFill[i] < .8f) farbZone_[i] = 0; }
}

void App::tonBild(float dt) {
    Umgebung u; u.stunde = s_.stunde; u.regen = s_.regen; float x = kam_.x; auto nah = [&](float a, float b, float weit) { float d = x < a ? a - x : x > b ? x - b : 0; return clamp01(1 - d / weit); };
    u.bogen = nah(-58, -40, 8); u.feuer = nah(-57, -52, 9) * (s_.phase() != 1 ? 1.f : .35f); u.waesche = nah(-13, 4, 10); u.schrott = nah(35, 57, 9); u.kanal = nah(58, 80, 12); u.spannung = s_.spannung(); u.atelier = schirm_ == Schirm::Atelier;
    for (int i = 0; i < 8; i++) u.freund[i] = schirm_ == Schirm::Titel ? titelFreund_[i] : clamp01(float(s_.vertrauen(Wer(i + 1))) / 60.f); if (schirm_ == Schirm::Titel) u.spannung = 0;
    ton_.umgebung(u); ton_.kreide(schirm_ == Schirm::Atelier && malt_ ? clamp01(lw_.tempo() / 1500.f) : 0.f, int(wz_), e_ ? e_->druck : 1.f);
    if (schirm_ == Schirm::Welt && s_.ich.schritt - schrittAlt_ > (s_.ich.tun == Tun::Rennen ? 1.05f : .72f)) { schrittAlt_ = s_.ich.schritt; ton_.schritt(0, s_.ich.tun == Tun::Rennen, s_.regen > .3f); }
    if (s_.zugX > -100 && s_.zugX - dt * 17.f <= -100) ton_.spiele(Klang::Zug, -.3f, .7f);
}

// ---------------------------------------------------------------- Ein Bild
void App::bild(float dt, const Eingabe& e, int w, int h) {
    e_ = &e; bildDt_ = dt; zeit_ += dt; schirmZeit_ += dt; w_ = std::max(16, w); h_ = std::max(16, h); r_.resize(w_, h_, opt_.schaerfe);
    UiEingabe ue; ue.maus = e.maus; ue.gedrueckt = e.links; ue.geklickt = e.klick; ue.losgelassen = e.los; ue.rad = e.rad; ui_.beginn(w_, h_, ue, zeit_);

    bool laeuft = schirm_ == Schirm::Welt || schirm_ == Schirm::Atelier || schirm_ == Schirm::Titel;
    if (laeuft) {
        Steuerung st; if (schirm_ == Schirm::Welt) { auto k = [&](int a, int b) { return e.halt[a] || e.halt[b]; }; st.x = float(k(GLFW_KEY_D, GLFW_KEY_RIGHT)) - float(k(GLFW_KEY_A, GLFW_KEY_LEFT)); st.z = float(k(GLFW_KEY_S, GLFW_KEY_DOWN)) - float(k(GLFW_KEY_W, GLFW_KEY_UP)); st.rennen = e.halt[GLFW_KEY_LEFT_SHIFT] || e.halt[GLFW_KEY_RIGHT_SHIFT]; }
        if (schirm_ == Schirm::Titel) { s_.stunde = 21.5f; s_.regen = 0; }
        int tagVor = s_.tag; s_.update(std::min(dt, .1f), st, schirm_ == Schirm::Atelier); ereignisse();
        if (s_.tag != tagVor && schirm_ != Schirm::Titel && schirm_ != Schirm::Gespraech) { nachtText_ = "nacht_" + std::to_string(s_.nacht % 10 + 1); if (schirm_ == Schirm::Atelier) { lw_.strichEnde(); hinweis("Das angefangene Bild bleibt liegen."); } wechsel(Schirm::Nacht); }
    }
    if (schirm_ == Schirm::Welt) naechstes();
    if (zeigDing_ >= 0) zeigBild_ = ding_.bild(r_, zeigDing_, 24.f * std::sin(zeit_ * .8f), zeit_);     // muss vor dem Weltbild passieren
    tonBild(dt); zeichneWelt(dt, w_, h_);

    if (schirm_ == Schirm::Welt || schirm_ == Schirm::Gespraech || schirm_ == Schirm::Atelier || schirm_ == Schirm::Auktion) blasen();
    switch (schirm_) {
    case Schirm::Titel: sTitel(); break; case Schirm::Welt: sHud(dt); break; case Schirm::Gespraech: sGespraech(dt); break; case Schirm::PapierWahl: sPapier(); break; case Schirm::Atelier: sAtelier(dt); break; case Schirm::Gutachten: sGutachten(dt); break;
    case Schirm::BildWahl: sBildWahl(); break; case Schirm::Handel: sHandel(); break; case Schirm::Automat: sAutomat(); break; case Schirm::Kleidung: sKleidung(); break; case Schirm::Wagen: sWagen(); break; case Schirm::Buch: sBuch(dt); break;
    case Schirm::Pause: sPause(); break; case Schirm::Optionen: sOptionen(); break; case Schirm::Nacht: sNacht(dt); break;
    case Schirm::Mischen: sMischen(); break; case Schirm::Handgriff: sHandgriff(dt); break; case Schirm::Moment: sMoment(dt); break; case Schirm::Einrichten: sEinrichten(); break; case Schirm::Kapitel: sKapitel(dt); break; case Schirm::Brett: sBrett(); break; case Schirm::Auktion: sAuktion(dt); break;
    }
    const bool rede = schirm_ == Schirm::Gespraech || schirm_ == Schirm::Handel, unten = schirm_ == Schirm::Automat || schirm_ == Schirm::Wagen || schirm_ == Schirm::Einrichten || schirm_ == Schirm::Brett || rede; float y = schirm_ == Schirm::Kleidung ? 930.f : rede ? 520.f : unten ? 1036.f : 420.f, nx = rede ? 40.f : unten ? 640.f : 40.f;   // im Gespraech nie ueber der Rede
    for (size_t i = 0; i < notizen_.size();) {   // kurze Notizen am linken Rand
        Notiz& n = notizen_[i]; n.zeit -= dt; if (n.zeit <= 0) { notizen_.erase(notizen_.begin() + ptrdiff_t(i)); continue; }
        if (schirm_ != Schirm::Titel && schirm_ != Schirm::Atelier && schirm_ != Schirm::Buch && schirm_ != Schirm::Moment && schirm_ != Schirm::Kapitel && schirm_ != Schirm::Handgriff && schirm_ != Schirm::Nacht) { float br = ui_.textBreite(n.t, 25); ui_.papier({ nx, y - 36, br + 52, 54 }, vec3(.07f, .06f, .09f), uint32_t(n.t.size() * 7 + 1), 6); ui_.text({ nx + 24, y }, n.t, 25, n.farbe, Links::Links, clamp01(n.zeit * 2)); y += unten ? -60.f : 60.f; } i++;
    }
    for (size_t i = 0; i < muenzen_.size();) { auto& m = muenzen_[i]; m.t += dt * 1.1f; if (m.t >= 1) { muenzen_.erase(muenzen_.begin() + ptrdiff_t(i)); continue; } if (m.t > 0) { float u = m.t * m.t * (3 - 2 * m.t); ui_.symbol("muenze", glm::mix(m.von, vec2(64, 62), u) - vec2(0, 190 * std::sin(u * PI)), 40, hex(0xF4C948)); } i++; }
    r_.drawUi(ui_.liste(), zeit_, opt_.zittern ? 1.f : .15f); e_ = nullptr;
}

// ---------------------------------------------------------------- Testskript
void malDemo(Leinwand& l, int art) {
    Rng r(uint32_t(art) * 97 + 5); const auto& F = farbtoene(); auto f = [&](const char* n) { int i = farbtonIndex(n); return i < 0 ? vec3(1) : F[size_t(i)].farbe; }; float W = float(l.w()), H = float(l.h());
    auto zug = [&](vec2 a, vec2 b, Werkzeug w, vec3 c, float rad, float druck) { l.strichStart(a, w, c, rad, druck); int n = 14; vec2 k((a.x + b.x) / 2 + r.sym(W * .02f), (a.y + b.y) / 2 + r.sym(H * .02f)); for (int i = 1; i <= n; i++) { float t = float(i) / float(n); l.strichWeiter(glm::mix(glm::mix(a, k, t), glm::mix(k, b, t), t), druck * r.range(.85f, 1.f)); l.tick(.035f); } l.strichEnde(); l.tick(.12f); };
    vec3 himmel = art % 3 == 0 ? f("nachtblau") : art % 3 == 1 ? f("orange") : f("kanalgruen"), haus = art % 3 == 0 ? f("werkrot") : art % 3 == 1 ? f("violett9") : f("schwefelgelb");
    for (int i = 0; i < 30; i++) { float y = H * (.03f + .018f * float(i)); zug({ W * r.range(0, .1f), y }, { W * r.range(.85f, 1.f), y + r.sym(12) }, Werkzeug::Kreide, i % 5 == 4 ? f("violett9") : himmel, 15, .8f); }
    for (int i = 0; i < 22; i++) { float y = H * (.62f + .018f * float(i)); zug({ W * r.range(0, .06f), y }, { W * r.range(.9f, 1.f), y + r.sym(8) }, Werkzeug::Kreide, i % 4 ? f("rostbraun") : f("kesselruss"), 14, .85f); }
    for (int k = 0; k < 3; k++) { float x = W * (.14f + .28f * float(k)), b = W * .19f, o = H * (.30f + .06f * float(k % 2)); for (int i = 0; i < 13; i++) { float u = x + b * float(i) / 12.f; zug({ u, o }, { u, H * .74f }, Werkzeug::Kreide, i % 4 == 2 ? f("rostbraun") : haus, 9, .95f); } zug({ x - 12, o }, { x + b * .5f, o - H * .12f }, Werkzeug::Pinsel, f("kesselruss"), 8, 1); zug({ x + b * .5f, o - H * .12f }, { x + b + 12, o }, Werkzeug::Pinsel, f("kesselruss"), 8, 1); for (int j = 0; j < 2; j++) for (int q = 0; q < 4; q++) zug({ x + b * (.2f + .42f * float(j)), H * (.47f + .02f * float(q)) }, { x + b * (.38f + .42f * float(j)), H * (.47f + .02f * float(q)) }, Werkzeug::Kreide, f("schwefelgelb"), 6, 1); }
    for (int i = 0; i < 12; i++) { float a = float(i) * .52f; zug({ W * .84f, H * .15f }, vec2(W * .84f, H * .15f) + vec2(std::cos(a), std::sin(a)) * 34.f, Werkzeug::Kreide, f("kalkweiss"), 9, 1); }
}

bool App::befehl(const std::string& zeile) {
    std::istringstream in(zeile); std::string b, p, q; in >> b;
    if (b == "neu") { s_.neu(3); imGespraech_ = false; wechsel(Schirm::Welt); } else if (b == "geh") { float x = 0; in >> x; s_.ich.pos.x = x; kam_.x = x; } else if (b == "zeit") in >> s_.stunde; else if (b == "tag") in >> s_.tag;
    else if (b == "geld") in >> s_.cent; else if (b == "ruf") in >> s_.ruf; else if (b == "setze") { int n = 0; in >> p >> n; s_.var.set(p, n); } else if (b == "zonen") { float v = 1; in >> v; for (int i = 1; i < 16; i++) s_.zoneFill[i] = v; }
    else if (b == "gespraech") { in >> p >> q; starteGespraech(p, q); } else if (b == "mal") { int a = 0; in >> a; lw_.neu(Papier::Karton, uint32_t(a + 1)); malDemo(lw_, a); s_.fertig(lw_, ""); } else if (b == "malweiter") { int a = 0; in >> a; malDemo(lw_, a); }
    else if (b == "farben") for (auto& f : s_.farben) f = 1; else if (b == "wagen") { s_.wagen = true; in >> s_.wagenAusbau; } else if (b == "person") { float x = 0; in >> p >> x; Wer w = werVonId(p); if (w < Wer::ANZAHL) { s_.leute[int(w)].pos = { x, 0, -.6f }; s_.leute[int(w)].da = true; } }
    else if (b == "auslegen") { std::vector<int> ids; for (auto& w : s_.werke) if (w.status == WerkStatus::Eigen) ids.push_back(w.id); s_.auslegen(ids); } else if (b == "verkaufe") { int id = 0, c = 0; in >> p >> id >> c; s_.verkaufe(werVonId(p), id, c); }
    else if (b == "handel") { in >> p; partner_ = int(werVonId(p)); if (!s_.werke.empty()) { zweck_ = Zweck::Auslegen; reaktion_ = s_.reagiere(Wer(partner_), s_.werke[0], 3); handel_ = s_.handelStart(Wer(partner_), s_.werke[0].id); preis_ = handel_.angebot * 5 / 4; preisText_.clear(); handelText_.clear(); handelEnde_ = -1; wechsel(Schirm::Handel); } } else if (b == "auslegewahl") tat({ Tat::Auslegen, 0, "" });
    else if (b == "brett") { for (int n : s_.aushang()) s_.nimmZettel(n); } else if (b == "portraet") { in >> p; starteMalPortraet(int(werVonId(p))); } else if (b == "pzeit") in >> portraetZeit_; else if (b == "auktion") { auktion_ = s_.auktionStart(s_.werke.back().id); aukText_ = "Alle sind da. Erzähl ihnen, was an dem Bild gut ist."; wechsel(Schirm::Auktion); } else if (b == "leihe") { in >> p; s_.leihe(werVonId(p), s_.werke.back().id); } else if (b == "raum") { in >> p; s_.geheIn(raumVonId(p)); } else if (b == "kapitel") { int n = 1; in >> n; s_.var.set("kapitel", n); } else if (b == "atelier") in >> s_.atelier; else if (b == "halle") in >> s_.halle; else if (b == "palette") s_.palette = true; else if (b == "karte") { in >> kapitelNeu_; s_.var.set("kapitel", kapitelNeu_); wechsel(Schirm::Kapitel); } else if (b == "handgriff") { in >> p; starteHandgriff(p, "Probe"); } else if (b == "moment") { int a = 0; in >> p >> a; moment(p, "Probe", "Ein Satz dazu.", a); } else if (b == "versammle") { in >> p; s_.versammle(raumVonId(p), false); }
    else if (b == "schirm") { int n = 0; in >> n; wechsel(Schirm(n)); } else if (b == "seite") { in >> buchSeite_ >> buchWahl_; } else return false;
    return true;
}

// Fuer die Titelmusik: wer ist im gespeicherten Spiel schon Freund?
void App::merkeFreunde() {
    std::istringstream in(readText(savePath("stand.txt"))); std::string l; for (float& f : titelFreund_) f = 0;
    while (std::getline(in, l)) for (int i = 0; i < 8; i++) { std::string k = std::string("var v.") + profil(Wer(i + 1)).id + " "; if (l.rfind(k, 0) == 0) titelFreund_[i] = clamp01(float(std::atoi(l.c_str() + k.size())) / 60.f); }
}
