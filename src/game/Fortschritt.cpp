// Kapitel, Raeume, Szenen, besondere Tage: alles, was aus Malen und Verkaufen eine Geschichte macht
#include "game/Spiel.h"
#include <cstdio>

static std::string euro(int c) { char b[32]; if (c % 100) std::snprintf(b, 32, "%d,%02d €", c / 100, std::abs(c % 100)); else std::snprintf(b, 32, "%d €", c / 100); return b; }

const std::vector<AtelierTeil>& atelierTeile() {
    static const std::vector<AtelierTeil> T{
        { 1, "lampe", "Arbeitslampe", "Hier vergeht beim Malen weniger Zeit.", 3000 }, { 2, "staffelei", "Staffelei", "Deine Bilder sind etwas mehr wert.", 4500 },
        { 4, "regal", "Papierregal", "Jeden Morgen ein Blatt Packpapier.", 4000 }, { 8, "ofen", "Kanonenofen", "Du kochst selbst und wirst jeden Tag satt.", 8000 },
        { 16, "sofa", "Altes Sofa", "Besuch bleibt länger und mag dich mehr.", 7000 }, { 32, "wasserhahn", "Fenster putzen", "Man sieht dich von der Bahn aus. Mehr Ruf.", 6000 } };
    return T;
}

// ---------------------------------------------------------------- Kleider
const std::vector<KleidTeil>& kleiderListe() {
    static const std::vector<KleidTeil> T{
        { false, 0, "Alter Mantel", "Der hält noch.", 0, Wer::Ich }, { false, 1, "Arbeitsjacke", "Aus Halle Blau, Größe L. Nie abgeholt.", 1800, Wer::Tomek }, { false, 2, "Regenmantel", "Hing drei Jahre am Haken.", 2600, Wer::Juri },
        { false, 3, "Samtjacke mit Schal", "Jemand hatte mal was vor.", 4800, Wer::Sandmann }, { false, 4, "Ringelpulli", "Am Ellbogen gestopft, sieht man kaum.", 2200, Wer::Kiki }, { false, 5, "Latzhose", "Vorn passen vier Kreiden rein.", 3200, Wer::Wuttke },
        { true, 0, "Ohne Hut", "Nur deine Haare.", 0, Wer::Ich }, { true, 1, "Strickmütze", "Zweimal gewaschen, sicher ist sicher.", 600, Wer::Ich }, { true, 2, "Hut mit Krempe", "Der Zettel von der Reinigung ist noch dran.", 1400, Wer::Ich },
        { true, 3, "Kopftuch", "Die Punkte sind von Hand gemalt.", 500, Wer::Brzoska }, { true, 4, "Schiebermütze", "Innen steht ein Name. Man kann ihn nicht mehr lesen.", 1100, Wer::Adomeit } };
    return T;
}
const KleidTeil& kleidTeil(bool hut, int nr) { return kleiderListe()[size_t(hut ? KLEID_ZAHL + std::clamp(nr, 0, HUT_ZAHL - 1) : std::clamp(nr, 0, KLEID_ZAHL - 1))]; }
float kleidPlatz(bool hut, int nr) { return hut ? 6.05f + .62f * float(nr - 1) : 2.05f + .78f * float(nr - 1); }     // wo es im Laden haengt, ab x0
void Spiel::nimmKleid(bool h, int nr, int f, bool bezahlt) {
    if (!bezahlt) var.set("kleid_geklaut", var.get("kleid_geklaut") + 1);
    (h ? hutHat[nr] : kleidungHat[nr]) = true; (h ? hutFarbe[nr] : kleidFarbe[nr]) = f; (h ? hut : kleidung) = nr; setzeVars();
}
bool Spiel::traegtLiebling(Wer w) const { return w != Wer::Ich && (kleidTeil(false, kleidung).mag == w || kleidTeil(true, hut).mag == w); }

// ---------------------------------------------------------------- Raeume
std::string Spiel::tuerZu(Raum r) const {
    auto v = [&](Wer w) { return vertrauen(w); }; const bool spaet = stunde >= 23 || stunde < 7;
    switch (r) {
    case Raum::Kueche: if (var.get("brzoska_weg") || var.get("brzoska_fort")) return "Hier wohnt niemand mehr."; if (!kennt(Wer::Brzoska)) return "Hier wohnt jemand. Du kennst sie noch nicht."; if (v(Wer::Brzoska) < 6) return "Frau Brzoska lässt nur Leute rein, die sie mag."; return spaet ? "Frau Brzoska schläft." : "";
    case Raum::Waschraum: return "";
    case Raum::Werkstatt: if (!kennt(Wer::Tomek) || v(Wer::Tomek) < 5) return "Abgeschlossen. Lern erst Tomek besser kennen."; return spaet ? "Tomek schläft." : "";
    case Raum::Pforte: if (!kennt(Wer::Adomeit) || v(Wer::Adomeit) < 8) return "Herr Adomeit lässt dich noch nicht rein."; return spaet ? "Herr Adomeit schläft." : "";
    case Raum::Halle: return kapitel() >= 5 || var.get("ding_schluessel") ? "" : "Das Tor ist mit einer Kette zu.";
    case Raum::Halle9: return v(Wer::Wuttke) >= 20 || v(Wer::Kiki) >= 20 ? "" : "Hier sitzt die Nachtschicht. Die lassen dich nicht rein.";
    case Raum::Stadt: return stadtZu(); case Raum::Kaufhaus: return var.get("kh") == 6 ? "Abgeschlossen. Im Fenster hängt nur noch ein Zettel: Danke für 60 Jahre." : stunde < 8 || stunde >= 21 ? "Das Kaufhaus ist zu. Frau Ehmke fährt ab 8 Uhr." : ""; case Raum::Kopierladen: return stunde < 8 || stunde >= 19.5f ? "Herr Pohl hat zugemacht. Ein Gerät summt noch." : ""; case Raum::Laden: if (var.get("kleid_verdacht") + var.get("kleid_geklaut") >= 2) return "Nilay hat abgeschlossen. Hier ist zu viel verschwunden."; return stunde >= 22 || stunde < 7 ? "Der Laden macht um 7 Uhr auf." : "";
    default: return "";
    }
}
void Spiel::geheIn(Raum r) {
    const Raum alt = raum(); ich.versteckt = bettelt = false;
    if (r == Raum::Strasse) { if (alt == Raum::Strasse) return; ich.pos = { raumInfo(alt).strasseX, 0, -.6f }; ich.yaw = 10; return; }
    const RaumInfo& i = raumInfo(r); ich.pos = { i.tuerX + .5f, 0, 0 }; if (r == Raum::Stadt && draussenVor(alt) == Raum::Stadt) { ich.pos = { raumInfo(alt).strasseX, 0, -.6f }; ich.yaw = 10; return; } ich.yaw = 60; std::string k = std::string("war_") + i.id; var.set(k, 1);
}
bool Spiel::draussenZu(Wer) const { return regen > .45f || stunde >= 23.6f; }

// Wer nach Hause geht, ist danach wirklich in seinem Raum
void Spiel::sinnvollHin(int i, const Station& st, float dt) {
    Person& p = leute[i]; const Profil& pr = profil(Wer(i)); int heim = pr.raum; if (Wer(i) == Wer::Juri && !var.get("juri_suppe")) heim = 0; if (Wer(i) == Wer::Brzoska && (var.get("brzoska_fort") || var.get("brzoska_weg"))) heim = 0;
    const bool eule = Wer(i) == Wer::Nilay || Wer(i) == Wer::Wuttke || Wer(i) == Wer::Kiki; bool rein = st.drin || (st.hoch > 0 && heim && raum() == Raum(heim));
    if (Wer(i) == Wer::Nilay && st.drin && stunde > 9 && stunde < 15) heim = 0;        // mittags schlaeft sie zu Hause
    // Wer gesehen wird, geht wirklich durch die Tuer
    auto hinaus = [&](int zu) { const Raum r = Raum(p.raum); if (!zuSehen(p, raumInfo(r).tuerX) || !p.da) return false; const float tx = raumInfo(r).tuerX; if (std::abs(p.pos.x - tx) > .2f) geheZu(p, tx, -.9f, pr.tempo, dt); else starteGang(p, r, true, false, zu); return true; };
    const Raum tuer = heim ? Raum(heim) : std::abs(st.x + 27) < 2 ? Raum::Kueche : std::abs(st.x + 5) < 2 ? Raum::Waschraum : Raum(pr.raum);
    if (p.raum) {
        if (heim && p.raum != heim) { if (hinaus(0)) return; const Raum war = Raum(p.raum); p.pos = { raumInfo(war).strasseX, 0, -1.1f }; p.raum = 0; if (p.da && zuSehen(p, p.pos.x)) starteGang(p, war, false, true, -2); return; }      // nach einer Szene woanders erst wieder hinaus
        if (rein && heim) { p.da = eule || stunde < 23.f || (p.da && zuSehen(p, p.pos.x)); p.hoch = 0; if (std::abs(p.pos.x - pr.raumX) > 1.7f) { if (zuSehen(p, p.pos.x)) { geheZu(p, pr.raumX, -.9f, pr.tempo, dt); return; } p.pos.x = pr.raumX; } p.pos.z = -.9f; if (p.tun == Tun::Gehen || p.tun == Tun::Reden || p.tun == Tun::Stehen) p.tun = pr.raumTun; if (raum() == Raum(p.raum) && std::abs(ich.pos.x - p.pos.x) < 1.8f && p.tun != Tun::Zeichnen) { p.tun = Tun::Stehen; p.yaw = approach(p.yaw, ich.pos.x > p.pos.x ? 50.f : -50.f, 5, dt); } else { p.tun = pr.raumTun; p.yaw = approach(p.yaw, 25, 5, dt); } return; }
        if (hinaus(rein && !heim ? -1 : 0)) return; const Raum war = Raum(p.raum); p.pos = { raumInfo(war).strasseX, 0, -1.1f }; p.raum = 0; p.da = !(rein && !heim); if (p.da && st.hoch <= 0 && zuSehen(p, p.pos.x)) { starteGang(p, war, false, true, -2); return; } if (st.hoch > 0) { p.pos = { st.x, 0, st.z }; p.hoch = st.hoch; } return;
    }
    if (rein) {
        if (!p.da || p.hoch > 0) { if (heim) { const bool war = p.da; p.raum = heim; p.da = true; p.hoch = 0; p.pos = { pr.raumX, 0, -.9f }; if (war && raum() == Raum(heim)) starteGang(p, Raum(heim), true, true, -2); } else p.da = false; return; }
        float ziel = heim ? raumInfo(Raum(heim)).strasseX : st.x; if (std::abs(p.pos.x - ziel) < .15f) { if (int(tuer) && std::abs(ziel - raumInfo(tuer).strasseX) < 2.f && zuSehen(p, ziel)) { starteGang(p, tuer, false, false, heim ? heim : -1); return; } if (heim) { p.raum = heim; p.pos = { pr.raumX, 0, -.9f }; if (raum() == Raum(heim)) starteGang(p, Raum(heim), true, true, -2); } else p.da = false; }
        return;
    }
    if (!p.da) { p.da = true; p.pos = { heim ? raumInfo(Raum(heim)).strasseX : st.x > 60 ? 95.f : st.x, 0, -1.1f }; if (st.hoch > 0) { p.pos = { st.x, 0, st.z }; p.hoch = st.hoch; } else if (heim && zuSehen(p, p.pos.x)) starteGang(p, Raum(heim), false, true, -2); return; }
    if (st.hoch > 0 && p.hoch <= 0 && heim) { float t = raumInfo(Raum(heim)).strasseX; if (std::abs(p.pos.x - t) < 3.2f && zuSehen(p, t)) starteGang(p, Raum(heim), false, false, -1); else if (std::abs(p.pos.x - t) < 3.2f) { p.pos = { st.x, 0, st.z }; p.hoch = st.hoch; } }
    else if (st.hoch <= 0 && p.hoch > 0 && heim) { p.pos = { raumInfo(Raum(heim)).strasseX, 0, -1.1f }; p.hoch = 0; if (zuSehen(p, p.pos.x)) starteGang(p, Raum(heim), false, true, -2); }
}

void Spiel::raumTaten(std::vector<Moeglich>& m) const {
    const Raum r = raum(); const RaumInfo& i = raumInfo(r); const float x = ich.pos.x;
    if (r == Raum::Hof && kapitel() == 5 && !var.get("weg") && stunde >= 19 && ziele()[0].fertig()) m.push_back({ Tat::Versammlung, 0, "Zur Versammlung setzen" });
    if (r == Raum::Atelier) { m.push_back({ Tat::Zeichnen, 0, "Zeichnen" }); m.push_back({ Tat::Schmuecken, 0, "Bilder und Sachen aufhängen" }); if (ausstellungGeht()) m.push_back({ Tat::Ausstellung, 0, "Eigene Ausstellung machen" }); m.push_back({ Tat::Einrichten, 0, "Möbel kaufen" }); if (stunde > 18) m.push_back({ Tat::Schlafen, 0, "Schlafen" }); }
    if (r == Raum::Waschraum && auktionOffen() && eigeneBilder() > 0) m.insert(m.begin(), { Tat::Versteigern, 0, "Ein Bild versteigern" });
    if (Wer w = wirt(r); w != Wer::Ich && kennt(w) && vertrauen(w) >= 5) { int n = leihZahl(w); if (r == Raum::Stadt && (x < i.x0 + 5.6f || x > i.x0 + 14.f)) n = 0; else if (n < (r == Raum::Kaufhaus ? 4 : 2) && eigeneBilder() > 0) m.push_back({ Tat::Leihen, int(w), r == Raum::Stadt ? "Bild ins Schaufenster hängen (Geld jeden Morgen)" : "Bild ausleihen (Geld jeden Morgen)" }); if (n) m.push_back({ Tat::Abholen, int(w), "Leihbilder zurückholen" }); }
    if (r == Raum::Kaufhaus && var.get("kh") == 3) m.insert(m.begin(), { Tat::Fensternacht, 0, stunde >= 17 ? "Die Nacht der Fenster beginnen" : "Ab 17 Uhr: Nacht der Fenster" });
    if (r == Raum::Laden) {
        const KleidTeil* n = nullptr; float d = .42f; for (auto& t : kleiderListe()) if (t.nr && !(t.hut ? hutHat[t.nr] : kleidungHat[t.nr])) if (float q = std::abs(i.x0 + kleidPlatz(t.hut, t.nr) - x); q < d) { d = q; n = &t; }
        if (n) m.push_back({ Tat::Kleider, (n->hut ? 100 : 0) + n->nr, std::string("Anprobieren: ") + n->name }); else if (x > i.x0 + 8.f) m.push_back({ Tat::Kleider, -1, "Vor den Spiegel stellen" });
    }
    if (r == Raum::Halle) {
        if (kapitel() == 6 && var.get("weg") == 1 && halle == 0) m.push_back({ Tat::Aufraeumen, 0, "Halle aufräumen (Material 300 €)" });
        if (kapitel() == 7 && !var.get("abend_fertig")) { int n = 0; for (auto& w : werke) n += w.status == WerkStatus::Wand && w.an < 0; if (n < 8 && eigeneBilder() > 0) m.push_back({ Tat::Haengen, 0, "Bilder aufhängen" }); if (n >= 6) m.push_back({ Tat::Oeffnen, 0, stunde >= 18 ? "Die Tore öffnen" : "Ab 18 Uhr: Tore öffnen" }); }
    }
    if (r == Raum::Stadt) {
        const float w = x - i.x0; const bool da = auslage && auslageX > 150; if (w < 5.6f) { if (da) m.push_back({ Tat::Einpacken, 0, "Bilder einpacken" }); else if (eigeneBilder() > 0) m.push_back({ Tat::Auslegen, 0, "Bilder an den Wagen hängen" }); m.push_back({ Tat::Zeichnen, 0, "Zeichnen" }); m.push_back({ Tat::Raus, 0, "Zurück nach Unterwerk (1 Stunde)" }); }
        if (w > 26.5f && w < 33.f && eigeneBilder() > 0 && !var.get("druck_rest") && stunde < 19.5f) m.push_back({ Tat::Drucken, 0, "Postkarten drucken lassen (8 €)" }); if (w > 34 && w < 40) m.push_back({ Tat::Reden, 0, "Ins Kunsthaus schauen" }); for (Raum t : { Raum::Kaufhaus, Raum::Kopierladen }) if (std::abs(raumInfo(t).strasseX - x) < 1.2f) m.push_back({ Tat::Tuer, int(t), std::string("Rein: ") + raumInfo(t).name }); return;
    }
    if (r == Raum::Kopierladen && x > i.x0 + 3.4f && eigeneBilder() > 0 && !var.get("druck_rest")) m.insert(m.begin(), { Tat::Drucken, 0, "Postkarten drucken lassen (8 €)" }); if (r == Raum::Werkstatt && var.get("scheibe") && std::abs(x - i.x0 - 6.1f) < 1.3f) m.insert(m.begin(), { Tat::Toepfern, 0, "Töpfern (Ton kostet 5 €)" });
    if (std::abs(x - i.tuerX) < 1.5f) m.push_back({ Tat::Raus, 0, "Rausgehen" });
}

// ---------------------------------------------------------------- Kapitel
const char* Spiel::kapitelName() const {
    static const char* N[] = { "", "Kohle und Kalk", "Neun Klingeln", "Vier Räder", "Eigene Wände", "Wem gehört die Farbe?", "", "Der erste Abend", "Vierzehn Grad unter null", "Ein Platz für eine Person", "Der letzte Abend" }; int k = std::min(10, kapitel());
    if (k == 6) return var.get("weg") == 1 ? "Offene Tore" : var.get("weg") == 2 ? "Ein guter Preis" : "Nachtfarbe"; return N[k];
}
std::vector<Ziel> Spiel::ziele() const {
    auto g = [&](const char* k) { return var.get(k); }; std::vector<Ziel> z; int verkauft = 0, dabei = 0, kenn = 0, hang = 0; for (auto& w : werke) { verkauft += w.status == WerkStatus::Verkauft; hang += w.status == WerkStatus::Wand && w.an < 0; }
    for (int i = 1; i <= int(Wer::Juri); i++) { kenn += kennt(Wer(i)); dabei += var.get(std::string("dabei_") + profil(Wer(i)).id) != 0; }
    switch (kapitel()) {
    case 1: z = { { "Mal ein Bild (Kiste unter dem Bahnbogen)", int(werke.size()), 1 }, { "Verkauf ein Bild auf der Decke", verkauft, 1 }, { "Iss etwas (Suppe am Automaten oder bei jemandem)", g("gegessen"), 1 } }; break;
    case 2: z = { { "Lern Leute kennen", kenn, 4 }, { "Hilf jemandem mit deinen Händen", g("handgriffe"), 1 }, { "Besuch Frau Brzoska in ihrer Küche (Tür Nr. 9)", g("war_kueche"), 1 } }; break;
    case 3: z = { { "Kauf Tomek den Wagen ab (180 €)", int(wagen), 1 }, { "Verkauf Bilder am Wagen", g("am_wagen_verkauft"), 3 } }; break;
    case 4: { int n = 0; for (auto& t : atelierTeile()) n += (atelier & t.bit) != 0; z = { { "Miete Bogen 18 am Bahnbogen (250 €)", (atelier & 64) ? 1 : 0, 1 }, { "Kauf etwas für dein Atelier", n, 2 }, { "Misch eine eigene Farbe (Palette vom Automaten)", int(misch.size()), 1 } }; break; }
    case 5: z = { { "Frag Adomeit, Brzoska und Sandmann nach dem Farbwerk", (g("werk_adomeit") != 0) + (g("werk_brzoska") != 0 || g("brzoska_weg")) + (g("werk_sandmann") != 0), 3 }, { "Geh ab 19 Uhr in den Hinterhof und entscheide dich", g("weg") != 0, 1 } }; break;
    case 6: if (g("weg") == 1) z = { { "Hol Leute ins Boot (rede mit ihnen)", dabei, 4 }, { "Räum Halle Rot auf (300 €)", halle > 0, 1 } };
        else if (g("weg") == 2) z = { { "Verkauf Sandmann gute Bilder", g("sandmann_gut"), 3 }, { "Trag die Samtjacke (Kleiderladen neben der Wäscherei)", kleidung == 3 || g("samt_getragen"), 1 } };
        else z = { { "Überzeug Kiki und Wuttke", (g("dabei_kiki") != 0) + (g("dabei_wuttke") != 0), 2 }, { "Bemal nachts ab 21 Uhr Wände (Bogen, Kanal, Bauzaun)", (g("nachtwand_1") != 0) + (g("nachtwand_2") != 0) + (g("nachtwand_3") != 0), 3 } }; break;
    case 8: case 9: case 10: z = zieleSchluss(); break;
    default: if (g("abend_fertig")) break; z = { { "Häng Bilder in Halle Rot auf", hang, 6 }, { "Öffne ab 18 Uhr die Tore", g("abend_fertig"), 1 } };
    }
    for (auto& x : z) x.ist = std::min(x.ist, x.soll); return z;
}
void Spiel::pruefeZiele(bool still) {
    if (kleidung == 3 && kapitel() == 6) var.set("samt_getragen", 1);
    auto z = ziele(); if (zielKap_ != kapitel() || zielAlt_.size() != z.size()) { zielKap_ = kapitel(); zielAlt_.clear(); for (auto& x : z) zielAlt_.push_back(x.fertig()); }
    for (size_t i = 0; i < z.size(); i++) { if (z[i].fertig() && !zielAlt_[i] && !still) ereignisse.push_back({ Ereignis::Ziel, z[i].text }); zielAlt_[i] = z[i].fertig(); }
    bool alle = !z.empty(); for (auto& x : z) alle &= x.fertig(); if (kapitel() == 7 && var.get("abend_fertig")) alle = true; if (!alle || kapitel() >= 10) return;
    int k = kapitel() + 1; var.set("kapitel", k); var.set("k" + std::to_string(k) + "_tag", tag); if (k == 10) { int m = 0; for (auto& w : werke) m = std::max(m, w.id); var.set("k10_werk", m); } if (k == 6) var.set("sandmann_gut", 0); if (k == 7 && halle == 0) halle = 1; if (!still) { ereignisse.push_back({ Ereignis::Kapitel, "", 0, k }); erlebnis("kapitel", 0, kapitelName()); }
}

// ---------------------------------------------------------------- Kein Tag wie der andere, kein Durchgang wie der andere
int Spiel::tagesArt() const { if (tag <= 2) return 0; float r = hashF(seed_ * 7u + uint32_t(tag) * 4099u); return r < .14f ? 1 : r < .24f ? (tag > 3 ? 2 : 0) : r < .36f ? 3 : r < .54f ? 4 : r < .64f ? 5 : 0; }
Zug Spiel::tagesFarbe() const { static const Zug F[] = { Z_rot, Z_gelb, Z_gruen, Z_blau, Z_violett, Z_bunt, Z_dunkel }; return F[hashU(seed_ + uint32_t(tag) * 17u) % 7]; }
std::string Spiel::tagesText() const {
    static const char* F[] = { "Rote", "Gelbe", "Grüne", "Blaue", "Violette", "Bunte", "Dunkle" };
    switch (tagesArt()) { case 1: return "Markttag: Heute schauen mehr Leute vorbei."; case 2: return "Heute regnet es fast den ganzen Tag. Alle bleiben drinnen. Besuch sie."; case 3: return "Neben der Tonne liegt gutes Papier. 2 Bögen mehr."; case 4: return std::string(F[hashU(seed_ + uint32_t(tag) * 17u) % 7]) + " Bilder bringen heute mehr Geld."; case 5: return "Die Nachtschicht hat heute frei. Der Abend ist ruhig."; default: return ""; }
}
float Spiel::gefaellt(Wer w, const Werk& b) const {      // in jedem Durchgang hat jede Person zwei neue Vorlieben
    uint32_t h = hashU(seed_ * 31u + uint32_t(w) * 977u); int plus = int(h % uint32_t(Z_symmetrie)), minus = int((h >> 8) % uint32_t(Z_symmetrie)); if (w == Wer::Sandmann) plus = Z_kontrast;
    float s = gefallen(profil(w), b.g) + .42f * (b.g.zug[size_t(plus)] - .28f) - .30f * std::max(0.f, b.g.zug[size_t(minus)] - .35f); return std::clamp(s, -1.f, 1.f);
}
void Spiel::neuerDurchgang(uint32_t seed, int runde, int alt) { neu(seed); var.set("runde", runde); if (runde > 0) var.set("dreh", alt % 3 + 1); }

// ---------------------------------------------------------------- Szenen, die man nur zur richtigen Zeit sieht
void Spiel::szenen(float dt) {
    (void)dt; static thread_local std::vector<SzenenPlan> S; static thread_local const void* von = nullptr; if (von != dialoge.d.get()) { S = dialoge.szenen(); von = dialoge.d.get(); }
    auto ort = [](const SzenenPlan& z) { Raum r = raumVonId(z.ort); return std::pair<Raum, float>{ r, r == Raum::Strasse ? float(std::atof(z.ort.c_str())) : (raumInfo(r).x0 + raumInfo(r).x1) * .5f + 1.f }; };
    if (!szeneAktiv_.empty()) {
        const SzenenPlan* z = nullptr; for (auto& s : S) if (s.knoten == szeneAktiv_) z = &s; if (!z) { szeneFertig(); return; }
        auto [r, x] = ort(*z); if (stunde > z->bis || (r == Raum::Strasse && !z->wer.empty() && regen > .5f && z->bed.find("regen") == std::string::npos && x > -50)) { szeneFertig(); return; }
        if (raum() == r && std::abs(ich.pos.x - x) < (r == Raum::Strasse ? 3.6f : 6.f) && !ich.versteckt) { var.set("sz_" + z->knoten, 1); var.set("sz_tag", tag); erlebt(Wer::Ich); var.add("sz_heute_" + std::to_string(tag), 1); ereignisse.push_back({ Ereignis::Szene, z->datei + " " + z->knoten }); ich.pos.x = std::clamp(ich.pos.x, x - 2.6f, x + 2.6f); }
        return;
    }
    const int gab = var.get("sz_heute_" + std::to_string(tag)), soll = 1 + int(hashU(seed_ * 11u + uint32_t(tag) * 97u) % 2u); if (gab >= 3 || verschnaufen()) return; int slot = int(stunde * 2); if (slot == kundeRund_) return; kundeRund_ = slot;
    std::vector<const SzenenPlan*> k; for (auto& s : S) {
        if (stunde < s.von || stunde > s.bis - .4f || var.get("sz_" + s.knoten) || !bedingung(s.bed, var)) continue; auto [r, x] = ort(s); if (!tuerZu(r).empty() || (raum() == r && std::abs(ich.pos.x - x) < 13)) continue;
        bool frei = true; for (auto& n : s.wer) { const Person& p = leute[int(werVonId(n))]; if (p.modus != Person::Plan || vertrauen(werVonId(n)) < -50 || (p.da && Raum(p.raum) == raum() && std::abs(p.pos.x - ich.pos.x) < 12)) frei = false; if ((n == "brzoska" && (var.get("brzoska_weg") || var.get("brzoska_fort") || var.get("brzoska_zu") == 2)) || (n == "tomek" && var.get("tomek_verraten")) || (n == "nilay" && var.get("nilay_zu") == 2)) frei = false; } if (frei) k.push_back(&s);
    }
    bool besuch = false; for (auto* z : k) if (z->datei == "naehe") { k = { z }; besuch = true; break; }      // Besuch bei dir geht vor
    if (k.empty() || (gab >= soll && !besuch) || (!besuch && hashU(seed_ * 5u + uint32_t(tag * 101 + slot)) % 3u)) return; const SzenenPlan& s = *k[hashU(seed_ + uint32_t(tag * 53 + slot)) % k.size()]; auto [r, x] = ort(s); szeneAktiv_ = s.knoten; float n = float(s.wer.size());
    for (size_t i = 0; i < s.wer.size(); i++) { Person& p = leute[int(werVonId(s.wer[i]))]; float o = (float(i) - (n - 1) * .5f) * 1.35f; p.inSzene = true; p.da = true; p.raum = int(r); p.hoch = 0; p.pos = { x + o, 0, -.7f }; p.tun = Tun::Stehen; p.yaw = o < -.1f ? 45.f : o > .1f ? -45.f : 20.f; }
}
void Spiel::szeneFertig() { szeneAktiv_.clear(); for (auto& p : leute) p.inSzene = false; }
void Spiel::versammle(Raum r, bool nurDabei) {
    std::vector<int> l; for (int w = 1; w <= int(Wer::Juri); w++) { std::string id = profil(Wer(w)).id; if ((id == "brzoska" && (var.get("brzoska_weg") || var.get("brzoska_fort") || var.get("brzoska_zu") == 2)) || (id == "tomek" && var.get("tomek_verraten")) || (id == "nilay" && var.get("nilay_zu") == 2) || (nurDabei && !kennt(Wer(w)))) continue; l.push_back(w); }
    stelle(r, l);
}
void Spiel::stelle(Raum r, const std::vector<int>& l) {
    szeneFertig(); const RaumInfo& i = raumInfo(r); float a = i.x0 + 2.4f, b = i.x1 - 1.6f; for (size_t k = 0; k < l.size(); k++) { Person& p = leute[l[k]]; float x = lerp(a, b, l.size() > 1 ? float(k) / float(l.size() - 1) : .5f); p.inSzene = true; p.da = true; p.raum = int(r); p.modus = Person::Plan; p.hoch = 0; p.pos = { x, 0, k % 2 ? -.95f : -.35f }; p.tun = r == Raum::Halle ? Tun::Betrachten : Tun::Stehen; p.yaw = r == Raum::Halle ? 160.f : x < (a + b) * .5f ? 40.f : -40.f; p.blase.clear(); }
    ich.pos = { (a + b) * .5f, 0, .75f };
}

// ---------------------------------------------------------------- Preise und Handeln
int Spiel::preisVorschlag(const Werk& b) const { int s = 0, n = 0; for (int i = 1; i <= int(Wer::Juri); i++) { Wer w = Wer(i); if (w == Wer::Sandmann || w == Wer::Juri || gefaellt(w, b) < 0) continue; s += std::min(wertFuer(w, b), profil(w).budgetCent); n++; } int p = n ? s / n * 9 / 10 : 100; return std::max(50, p < 500 ? p / 50 * 50 : p / 100 * 100); }
std::string Spiel::teuerSatz(Wer w, int c) const {
    static const char* T[15] = { "", "{} für ein Bild? Dafür heize ich eine Woche.", "{}? Das kann ich nicht zahlen, sorry.", "{}. Zu viel.", "{}? Das steht in keinem Verhältnis.", "{}?! Bist du irre?", "{} ist mir zu teuer. Leider.", "{} zahle ich dafür nicht.", "{}? So viel gibt es gar nicht!", "", "{}? Dafür kriege ich drei Puppen mit Kopf.", "{}? So viel verdien ich nicht mal mit Nachtzuschlag!", "{}. Oh. Nein. Das, nein.", "{}? Dafür mal ich dir fünf. Heute.", "{}? Dafür fährt der Aufzug bei mir ein Jahr." };
    std::string t = T[std::clamp(int(w), 1, 14)]; t.replace(t.find("{}"), 2, euro(c)); return t;
}
std::string Spiel::passtSatz(Wer w, int c) const {
    static const char* T[15] = { "", "{}? Das geht. Das nehme ich.", "{}? Fair. Gehört mir!", "{}. Gut. Nehm ich.", "{}, das ist korrekt. Gekauft.", "Nur {}? Gib her!", "{}, einverstanden. Das nehme ich mit.", "{}. Einpacken, bitte.", "{}? Das hab ich! Das hab ich genau!", "", "{}? Wunderbar, das nehme ich.", "{}? Abgemacht. Schnell, ich muss los!", "{}. Ja. Das geht. Danke.", "{}? Unter Preis. Nehm ich.", "{}. Ein ordentlicher Preis. Ich nehme es." };
    std::string t = T[std::clamp(int(w), 1, 14)]; t.replace(t.find("{}"), 2, euro(c)); return t;
}
std::string Spiel::erklaere(Handel& h) {
    const Werk* b = werk(h.werk); if (!b || h.erklaert) return ""; h.erklaert = true; const Profil& p = profil(Wer(h.wer)); int best = -1; float bs = .14f;
    for (int i = 0; i < ZUG_ANZAHL; i++) { float s = p.geschmack[size_t(i)] * b->g.zug[size_t(i)]; if (s > bs) { bs = s; best = i; } }
    static const char* W[ZUG_ANZAHL] = { "das Dunkle", "das Helle", "die vielen Farben", "die Ruhe darin", "das Wilde", "die warmen Töne", "die kalten Töne", "die kleinen Einzelheiten", "den vielen Platz", "die großen Flächen", "das Rot", "das Orange", "das Gelb", "das Grün", "das Blau", "das Violett", "wie die Hälften zusammenpassen", "Hell gegen Dunkel" };
    if (best < 0) { h.geduld -= .12f; return "Du erzählst von dem Bild. Es hilft nicht. Es ist nicht der Geschmack."; }
    h.grenze = std::min(h.budget, h.grenze * 118 / 100); h.wert = h.wert * 112 / 100; h.angebot = std::min(h.grenze, h.angebot * 112 / 100 / 10 * 10); h.geduld += .1f; return std::string("Du zeigst auf ") + W[best] + ". Das zieht: Das Angebot steigt auf " + euro(h.angebot) + ".";
}
