#include "core/Sprache.h"
#include "game/Spiel.h"
#include "world/Viertel.h"
#include <cstdio>

static constexpr float SEK_PRO_STUNDE = 35.f;
static std::string euro(int cent) { char b[32]; if (cent % 100) std::snprintf(b, 32, "%d,%02d €", cent / 100, std::abs(cent % 100)); else std::snprintf(b, 32, "%d €", cent / 100); return b; }

bool Spiel::ladeDialoge(std::string& fehler) { return dialoge.laden(dataPath("data/dialoge"), fehler); }

void Spiel::neu(uint32_t seed) {
    seed_ = seed; rng_ = Rng(seed); var = {}; ich = {}; for (auto& p : leute) p = {};
    freude = 0; cent = 40; tag = 1; stunde = 7.0f; ruf = 0; werke.clear(); naechsteId = 1; toepfe.clear(); deko.clear(); sachen.clear(); topfId_ = 0;
    farben.assign(farbtoene().size(), 0);
    for (const char* f : { "kesselruss", "kalkweiss" }) if (int i = farbtonIndex(f); i >= 0) farben[size_t(i)] = 1;
    for (int& p : papier) p = 0;
    for (bool& b : werkzeug) b = false;
    werkzeug[int(Werkzeug::Kreide)] = werkzeug[int(Werkzeug::Kohle)] = werkzeug[int(Werkzeug::Finger)] = werkzeug[int(Werkzeug::Feder)] = true;
    kleidung = hut = 0; for (bool& b : kleidungHat) b = false; for (bool& b : hutHat) b = false; for (int& f : kleidFarbe) f = 0; for (int& f : hutFarbe) f = 0; kleidungHat[0] = hutHat[0] = true;
    wagen = false; wagenX = Viertel::ort(Punkt::Wagen).x; wagenAusbau = 0; auslage = false; for (int& i : auslageWerk) i = -1;
    misch.clear(); palette = false; atelier = 0; halle = 0; zielAlt_.clear(); zielKap_ = 0; szeneAktiv_.clear(); var.set("kapitel", 1); var.set("dreh", 1 + int(seed % 3));
    satt = true; hunger = 0; bettelt = false; nacht = 0; zufall = -1; zufallTag_ = -1; ereignisse.clear(); alarm_ = ruhe_ = 0; kundenUhr_ = 8;
    for (float& z : zoneFill) z = 0.12f; zoneFill[0] = 1.f;
    ich.pos = Viertel::ort(Punkt::Schlafplatz) + vec3(2.0f, 0, 0);
    neuerMorgen(); tagebuch.clear(); erlebt_.clear(); besucher_ = 0; besuchLos_.clear();
    for (int i = 1; i < WER_ANZAHL; i++) if (Wer(i) != Wer::Hund) { auto pl = tagesplan(Wer(i), tag, var); auto& p = leute[i]; p.pos = { pl[0].x, 0, pl[0].z }; p.da = !pl[0].drin && i <= int(Wer::Ehmke); p.hoch = pl[0].hoch; p.yaw = pl[0].yaw; }
    launeDa_ = false; tierTag_ = -1;
}

void Spiel::neuerMorgen() {
    papier[0] = std::max(papier[0], 3);                      // Karton liegt jeden Morgen hinter der Waescherei
    Rng r(seed_ * 131u + uint32_t(tag) * 977u);
    regen = 0; pfand.clear();
    static const float platz[] = { -36.5f, -18.2f, 1.5f, 10.0f, 27.5f, 35.2f, 52.f, 60.5f, 77.f };
    int start = r.i(9); for (int i = 0; i < 4; i++) pfand.push_back({ platz[(start + i * 2) % 9] + r.sym(.8f), r.range(-1.3f, .9f) });
    if (tagesArt() == 3) papier[3] += 2;
    for (int i = 0; i < WER_ANZAHL; i++) { leute[i].gesehen.clear(); tagesVertrauen_[i] = 0; var.set(std::string("heute_") + profil(Wer(i)).id, 0); leute[i].modus = Person::Plan; leute[i].angebotWerk = -1; }
    if (int n = var.get("kleid_geklaut")) { var.set("kleid_geklaut", 0); var.set("kleid_verdacht", var.get("kleid_verdacht") + n); var.set("v.nilay", std::max(-100, vertrauen(Wer::Nilay) - 14 * n)); ereignisse.push_back({ Ereignis::Hinweis, "Nilay hat nachgezählt: Im Kleiderladen fehlt etwas. Sie ahnt, wer das war." }); }
    var.set("standgebuehr", 0);
    merkMorgen(); morgenGeld(); naeheMorgen(); stilMorgen(); lebenMorgen(); stadtMorgen(); graffitiMorgen(); rivaleMorgen(); dranMorgen(); neuerTag = true; setzeVars();
}

void Spiel::setzeVars() {
    { int o = 0, frei = 0; for (auto& t : topfWuensche()) { const int q = var.get(std::string("ton_") + profil(t.wer).id); o |= q == 1 || q == 2; } for (auto& t : toepfe) frei += !t.status && !t.fuer && !steht(t); var.set("ton_offen", o); var.set("toepfe", frei); }
    ruheVars(); var.set("tag", tag); var.set("phase", phase()); var.set("stunde", int(stunde)); var.set("geld", cent / 100); var.set("ruf", int(ruf));
    var.set("bilder", eigeneBilder()); var.set("pleite", cent < 100); var.set("wagen", wagen); var.set("kleidung", kleidung); var.set("regen", regen > .3f);
    int vk = 0; for (auto& w : werke) vk += w.status == WerkStatus::Verkauft; var.set("verkauft", vk);
    for (size_t i = 0; i < farbtoene().size(); i++) var.set(std::string("hat_") + farbtoene()[i].id, farben[i] != 0);
    var.set("schuld", zaehle(&Spiel::verletzt)); var.set("freunde", zaehle(&Spiel::freund));
    // Fertig heisst: man hat ein Bild, das zum Auftrag passt
    for (int i = 1; i < WER_ANZAHL; i++) { if (i == int(Wer::Hund)) continue;
        std::string k = std::string("auftrag_") + profil(Wer(i)).id; int st = var.get(k); if (st != 1 && st != 2) continue;
        auto w = auftragWuensche(Wer(i)); bool passt = false;
        for (auto& b : werke) if (b.status <= WerkStatus::Ausgelegt && pruefeAuftrag(b.g, w).erfuellt) passt = true;
        var.set(k, passt ? 2 : 1);
    }
    { const int hilf = (var.get("kf_pohl") == 1) + (var.get("kf_quint") == 1) + (var.get("kf_mara") == 1), hang = leihZahl(Wer::Ehmke) + leihZahl(Wer::Vogt); var.set("kf_hilfe", hilf); var.set("kf_bilder", hang); var.set("kf_bereit", var.get("kh") == 2 && hang >= 3 && hilf >= 1); var.set("mara_da", maraDa()); }
    var.set("atelier", atelier & 64 ? 1 : 0); var.set("palette", palette);
    geldVor_ = cent / 100;
}

Werk* Spiel::werk(int id) { for (auto& w : werke) if (w.id == id) return &w; return nullptr; }
const Werk* Spiel::werk(int id) const { for (auto& w : werke) if (w.id == id) return &w; return nullptr; }
int Spiel::eigeneBilder() const { int n = 0; for (auto& w : werke) n += w.status <= WerkStatus::Ausgelegt; return n; }

const char* Spiel::rufWort() const {
    if (ruf < 4) return "Niemand kennt dich."; if (ruf < 12) return "Die Gestalt im Mantel."; if (ruf < 25) return "Ach, das ist doch da vom Bahnbogen.";
    if (ruf < 42) return "Im Viertel weiß man, was du machst."; if (ruf < 65) return "Leute kommen wegen dir."; if (ruf < 85) return "Man redet über dich, auch hinter der Brücke."; return "Unterwerk gehört ein bisschen dir.";
}

void Spiel::vertrauenPlus(Wer w, int n) {
    int& t = tagesVertrauen_[int(w)];
    if (n > 0) { n = std::min(n, std::max(0, 24 - t)); t += n; }        // Freundschaft braucht mehr als einen Tag
    std::string k = std::string("v.") + profil(w).id; var.set(k, std::clamp(var.get(k) + n, -100, 100)); if (n > 1) var.set(std::string("warm_") + profil(w).id, std::min(12, var.get(std::string("warm_") + profil(w).id) + std::min(4, n)));      // etwas zusammen erledigt
}

bool Spiel::kaufe(int c) { if (cent < c) return false; cent -= c; ereignisse.push_back({ Ereignis::Geld, "", 0, -c }); return true; }
void Spiel::gib(int c) { cent += c; ereignisse.push_back({ Ereignis::Geld, "", 0, c }); }

float Spiel::spannung() const {
    if (phase() < 2 || var.get("standgebuehr") || var.get("wuttke_schichtende") || tagesArt() == 5 || raum() != Raum::Strasse) return 0;
    float s = 0; for (Wer w : { Wer::Wuttke, Wer::Kiki }) { const Person& p = leute[int(w)]; if (!p.da || p.raum || vertrauen(w) >= 60) continue; s = std::max(s, 1.f - std::abs(p.pos.x - ich.pos.x) / 16.f); if (p.modus == Person::Verfolgt) s = 1; }
    return clamp01(s);
}

// ---------------------------------------------------------------- Welt laeuft
void Spiel::update(float dt, const Steuerung& s, bool zeichnet) {
    float zdt = dt * zeitFaktor * (zeichnet ? 0.55f : 1.f);
    stunde += zdt / SEK_PRO_STUNDE;
    if (stunde >= 25.f) { ereignisse.push_back({ Ereignis::Hinweis, "Dir fallen die Augen zu, da wo du stehst." }); if (std::abs(ich.pos.x - Viertel::ort(Punkt::Schlafplatz).x) > 8) hunger++; schlafen(); return; }

    // Wetter: manche Tage haben einen Regenschauer
    float schauer = 0; if (tagesArt() == 2) schauer = smooth01(8.f, 8.6f, stunde) * (1 - smooth01(20.f, 21.f, stunde)); else if (hashF(seed_ + uint32_t(tag) * 31u) < .42f && tag > 1) { float von = 9 + 11 * hashF(seed_ + uint32_t(tag) * 57u); schauer = smooth01(von, von + .4f, stunde) * (1 - smooth01(von + 2.4f, von + 3.2f, stunde)); }
    regen = approach(regen, schauer, .8f, dt);

    // Zug
    if (zugX > -900) { zugX += dt * 17.f; if (zugX > 170) { zugX = -999; zugUhr_ = rng_.range(55, 110); } }
    else if ((zugUhr_ -= dt) < 0) zugX = -130;

    // Spieler
    if (!ich.versteckt && !bettelt && !zeichnet) {
        float l = std::sqrt(s.x * s.x + s.z * s.z); if (ich.puste < .03f) ich.erschoepft = true; else if (ich.puste > .45f) ich.erschoepft = false; bool will = s.rennen && !ich.erschoepft && l > .1f;
        float tempo = (will ? 3.7f : 1.95f) * (hunger >= 2 ? .8f : 1.f);
        ich.puste = clamp01(ich.puste + (will ? -dt / 6.5f : dt / 5.f));
        if (l > .1f) {
            vec3 d(s.x / std::max(1.f, l), 0, s.z / std::max(1.f, l) * .7f); vec3 vor = ich.pos; ich.pos += d * tempo * dt;
            if (Raum q = raumVonX(vor.x); q != Raum::Strasse) { const RaumInfo& ri = raumInfo(q); ich.pos.x = std::clamp(ich.pos.x, ri.x0 + .5f, ri.x1 - .5f); ich.pos.z = std::clamp(ich.pos.z, -1.2f, 1.2f); }
            else { ich.pos.x = std::clamp(ich.pos.x, Viertel::minX() + 1.5f, Viertel::maxX() - 1.f); ich.pos.z = std::clamp(ich.pos.z, -1.12f, 1.4f); }   // weiter hinten stehen Wagen und Kisten
            ich.schritt += glm::length(ich.pos - vor); ich.tun = will ? Tun::Rennen : Tun::Gehen;
            float ty = s.x > .1f ? 72.f : s.x < -.1f ? -72.f : (s.z > 0 ? 5.f : 175.f); float dy = ty - ich.yaw; ich.yaw += dy * (1 - std::exp(-12 * dt));
        } else ich.tun = Tun::Stehen;
    } else { ich.puste = clamp01(ich.puste + dt / 5.f); ich.tun = zeichnet ? Tun::Zeichnen : ich.versteckt ? Tun::Verstecken : Tun::Betteln; }

    besuchTick(dt); graffitiTick(dt); bewegeLeute(dt); zufallTick(dt); szenen(dt); kunden(dt); streife(dt); abstand(dt); if ((zielUhr_ -= dt) < 0) { zielUhr_ = .6f; pruefeZiele(false); }

    // Farbe kommt mit der Freundschaft zurueck
    auto naeh = [&](Wer w) { return clamp01(float(vertrauen(w)) / 60.f); };
    float ziel[16] = { 1, .10f + .90f * naeh(Wer::Brzoska), .10f + .90f * naeh(Wer::Nilay), .10f + .90f * naeh(Wer::Adomeit), .10f + .90f * naeh(Wer::Tomek), .10f + .90f * std::max(naeh(Wer::Kiki), naeh(Wer::Wuttke)),
        .08f + .92f * clamp01(.5f * naeh(Wer::Juri) + .5f * naeh(Wer::Sandmann) + ruf / 200.f), .16f + .84f * clamp01(ruf / 45.f) };
    for (int i = 1; i <= 8; i++) ziel[7 + i] = (kennt(Wer(i)) ? .35f : .12f) + .65f * naeh(Wer(i));
    for (int i = 0; i < 16; i++) zoneFill[i] = moveTo(zoneFill[i], std::min(1.f, ziel[i]), dt * .22f);
}

void Spiel::geheZu(Person& p, float x, float z, float tempo, float dt) {
    float dx = x - p.pos.x, dz = z - p.pos.z;
    if (std::abs(dx) > .06f) { float st = std::min(std::abs(dx), tempo * dt) * (dx > 0 ? 1.f : -1.f); p.pos.x += st; p.schritt += std::abs(st); p.tun = tempo > 2.6f ? Tun::Rennen : Tun::Gehen; float ty = dx > 0 ? 74.f : -74.f; p.yaw += (ty - p.yaw) * (1 - std::exp(-9 * dt)); }
    p.pos.z = moveTo(p.pos.z, z, dt * .8f); (void)dz;
}

void Spiel::bewegeLeute(float dt) {
    for (int i = 1; i <= int(Wer::Juri); i++) {
        Person& p = leute[i]; Wer w = Wer(i); const Profil& pr = profil(w);
        if (p.blaseZeit > 0 && (p.blaseZeit -= dt) <= 0) p.blase.clear();
        p.bettelPause -= dt; p.spruchPause -= dt;
        if (gangTick(p, dt)) continue; if (p.modus == Person::Plan && !p.inSzene && maraKunde(p, dt)) continue; if (p.modus != Person::Plan || p.inSzene) continue;
        if (zufall >= 0 && zwischenfaelle()[size_t(zufall)].wer == w && p.da && !p.raum) { p.tun = std::abs(p.pos.x - ich.pos.x) > 2.5f ? Tun::Winken : Tun::Stehen; const float ty = ich.pos.x > p.pos.x ? 45.f : -45.f; p.yaw += (ty - p.yaw) * (1 - std::exp(-6 * dt)); continue; }      // wartet auf dich
        auto plan = tagesplan(w, tag, var); size_t k = 0; while (k + 1 < plan.size() && stunde >= plan[k].bis) k++;
        Station st = plan[k]; if (draussenZu(w) && st.hoch <= 0) st.drin = true;
        sinnvollHin(i, st, dt); if (p.raum || !p.da || p.gang >= 0) continue; if (st.drin) { const RaumInfo& ri = raumInfo(Raum(pr.raum)); st.x = pr.raum ? ri.strasseX : st.x; } const float fehlt = std::abs(p.pos.x - st.x); bool amZiel = fehlt < .1f || (!st.drin && st.hoch <= 0 && p.tun != Tun::Gehen && p.tun != Tun::Rennen && fehlt < 1.7f);   // wer Platz gemacht hat, bleibt da stehen
        if (!amZiel) { p.hoch = 0; float z = std::clamp(st.z, -1.1f, .6f); geheZu(p, st.x, z, pr.tempo * (st.drin ? 1.35f : 1.f), dt); }
        else if (st.drin) {}
        else { if (st.hoch > 0) p.pos.x = st.x; p.pos.z = st.hoch > 0 ? st.z : moveTo(p.pos.z, st.z, dt); p.hoch = st.hoch; p.tun = st.tun; p.yaw += (st.yaw - p.yaw) * (1 - std::exp(-6 * dt)); }
        p.miene = vertrauen(w) < -25 ? Miene::Wuetend : vertrauen(w) > 40 ? Miene::Froh : Miene::Neutral; if (schwererTag(w)) { p.miene = Miene::Traurig; if (p.da && p.hoch <= 0 && p.tun != Tun::Gehen && p.tun != Tun::Rennen) p.tun = Tun::Sitzen; }
        naeheGruss(i); if (leute[i].blase.empty() && (grussRuhe_ -= dt) < 0) { lebenGruss(i); stilGruss(i); merkGruss(i); if (!leute[i].blase.empty()) grussRuhe_ = 300.f; }
        // Im Vorbeigehen faellt mal ein Satz
        if (p.da && p.tun == Tun::Gehen && p.spruchPause <= 0 && std::abs(p.pos.x - ich.pos.x) < 2.2f && !ich.versteckt) { p.spruchPause = 45; if (bettelt) {} else sage(w, regen > .4f && rng_.chance(.5f) ? "regen" : "vorbei"); }
    }
    stadtLeute(dt); nachtLeute(dt); tiereTick(dt); launeTick(dt);
    // Sicherung laeuft Adomeit hinterher
    Person& a = leute[int(Wer::Adomeit)], &h = leute[int(Wer::Hund)]; h.da = a.da; h.raum = a.raum; float zx = a.pos.x - (a.yaw > 0 ? .95f : -.95f);
    if (std::abs(h.pos.x - a.pos.x) > 12) h.pos = a.pos; h.tun = Tun::Sitzen; h.yaw += ((a.yaw > 30 ? 60.f : a.yaw < -30 ? -60.f : 25.f) - h.yaw) * (1 - std::exp(-5 * dt));
    if (std::abs(h.pos.x - zx) > .5f || (h.uhr > 0 && std::abs(h.pos.x - zx) > .08f)) { h.uhr = 1; geheZu(h, zx, a.pos.z + .35f, 1.5f, dt); } else h.uhr = 0;
}

void Spiel::sage(Wer w, const std::string& art) {
    std::string t = dialoge.spruch(profil(w).id, art, rng_.next()); if (t.empty()) return;
    Person& p = leute[int(w)]; p.blase = t; p.blaseZeit = 3.2f + float(t.size()) * .055f;
}

// ---------------------------------------------------------------- Kundschaft an Decke und Wagen
void Spiel::kunden(float dt) {
    const bool offen = auslage || bettelt; const float ax = auslage ? auslageX : ich.pos.x;
    if ((kundenUhr_ -= dt) < 0) {
        kundenUhr_ = rng_.range(7, 13) / (1.f + ruf / 70.f) * (tagesArt() == 1 ? .55f : 1.f); if (auslage) for (int id : auslageWerk) if (const Werk* b = id >= 0 ? werk(id) : nullptr; b && b->wunschCent > 0 && b->wunschCent * 2 < preisVorschlag(*b)) { kundenUhr_ *= .45f; break; }   // Schnaeppchen sprechen sich herum
        if (offen) {   // jemand hat gehoert, dass es hier etwas zu sehen gibt
            std::vector<int> k;
            for (int i = 1; i <= int(Wer::Juri); i++) {
                Person& p = leute[i]; if (!p.da || p.modus != Person::Plan || p.hoch > 0 || (auslage && !mehrKauft(Wer(i))) || (p.raum && (phase() >= 2 || Raum(p.raum) == raum() || stunde < 7.5f)) || p.inSzene || regen > .55f || vertrauen(Wer(i)) < -45 || std::abs((p.raum ? raumInfo(Raum(p.raum)).strasseX : p.pos.x) - ax) > 60.f) continue;
                if ((Wer(i) == Wer::Wuttke || Wer(i) == Wer::Kiki) && phase() >= 2) continue;
                bool neues = !auslage && bettelt && p.bettelPause <= 0; if (auslage) for (int id : auslageWerk) if (id >= 0 && std::find(p.gesehen.begin(), p.gesehen.end(), id) == p.gesehen.end()) neues = true;
                if (neues) k.push_back(i);
            }
            if (!k.empty()) { Person& p = leute[k[size_t(rng_.i(int(k.size())))]]; if (auslage && zuMara(p)) return; if (p.raum) { p.pos = { raumInfo(Raum(p.raum)).strasseX, 0, -1.1f }; p.raum = 0; } p.modus = Person::ZurAuslage; p.ziel = ax + rng_.sym(.9f); p.uhr = 60; }
        }
    }
    for (int i = 1; i < WER_ANZAHL; i++) {
        if (i == int(Wer::Hund) || i > int(Wer::Ehmke)) continue;
        Person& p = leute[i]; Wer w = Wer(i);
        if (p.modus == Person::Plan) {   // wer sowieso vorbeikommt, schaut auch hin
            if (offen && (!auslage || mehrKauft(w)) && p.da && !p.raum && !p.inSzene && p.tun == Tun::Gehen && std::abs(p.pos.x - ax) < 1.f && !((w == Wer::Wuttke || w == Wer::Kiki) && phase() >= 2)) {
                bool neues = bettelt && p.bettelPause <= 0; if (auslage) for (int id : auslageWerk) if (id >= 0 && std::find(p.gesehen.begin(), p.gesehen.end(), id) == p.gesehen.end()) neues = true;
                if (neues) { p.modus = Person::ZurAuslage; p.ziel = p.pos.x; p.uhr = 20; }
            }
            continue;
        }
        if (p.modus == Person::ZurAuslage) {
            if (!offen || (p.uhr -= dt) < 0) { p.modus = Person::Plan; continue; }
            if (std::abs(p.pos.x - p.ziel) > .15f) { geheZu(p, p.ziel, .1f, profil(w).tempo * 1.15f, dt); continue; }
            p.modus = Person::Schaut; p.uhr = rng_.range(2.6f, 4.2f); p.tun = Tun::Betrachten; p.yaw = 160;
        } else if (p.modus == Person::Schaut) {
            if ((p.uhr -= dt) > 0) continue;
            if (bettelt && !auslage) {
                int gabe = 0; float v = float(vertrauen(w)); float herz = w == Wer::Brzoska ? .8f : w == Wer::Sandmann ? .45f : w == Wer::Juri ? .5f : w == Wer::Wuttke ? .1f : .55f;
                if (rng_.chance(clamp01(herz + v / 120.f))) gabe = w == Wer::Juri ? 10 : w == Wer::Sandmann ? 200 : 20 + 10 * rng_.i(8 + int(std::max(0.f, v) / 12.f));
                sage(w, "betteln"); p.bettelPause = 150; if (gabe) { gib(gabe); ereignisse.push_back({ Ereignis::Pfand, profil(w).name + std::string(" legt ") + euro(gabe) + " in die Mütze.", i, gabe }); }
                p.modus = Person::Plan; continue;
            }
            if (!auslage) { p.modus = Person::Plan; continue; }
            int best = -1; float bg = -2; for (int id : auslageWerk) if (id >= 0 && std::find(p.gesehen.begin(), p.gesehen.end(), id) == p.gesehen.end()) if (const Werk* b = werk(id)) { float g = gefaellt(w, *b) - (b->wunschCent > 0 && b->wunschCent > wertFuer(w, *b) ? .25f * float(b->wunschCent) / float(std::max(1, wertFuer(w, *b))) : 0.f); if (g > bg) { bg = g; best = id; } }
            if (best >= 0) p.gesehen.push_back(best);
            if (best < 0) { p.modus = Person::Plan; continue; }
            Reaktion r = reagiere(w, *werk(best), rng_.next()); p.blase = r.text; p.blaseZeit = 4.f + float(r.text.size()) * .05f;
            p.miene = r.gefallen > .4f ? Miene::Staunen : r.gefallen > .1f ? Miene::Froh : Miene::Skeptisch;
            const float schnapp = werk(best)->wunschCent > 0 ? clamp01(1.2f - float(werk(best)->wunschCent) / float(std::max(1, r.wertCent))) : 0.f;   // ein guter Preis hilft nach
            if (r.gefallen > -.02f - .22f * schnapp && r.wertCent >= 30 && rng_.chance(.74f + r.gefallen + .3f * schnapp)) {
                int preis = std::min(int(float(r.wertCent) * profil(w).geiz), profil(w).budgetCent); preis = std::max(10, preis / 10 * 10); const int wunsch = werk(best)->wunschCent; const int mitte = std::min(profil(w).budgetCent, r.wertCent);
                if (wunsch > 0) {      // auf dem Schild steht ein Preis
                    p.blaseZeit = 5.5f;
                    if (wunsch <= mitte) { p.blase = passtSatz(w, wunsch); verkaufe(w, best, wunsch); p.modus = Person::Plan; p.uhr = 0; continue; }
                    p.blase = teuerSatz(w, wunsch); if (wunsch > mitte * 9 / 5) { p.miene = Miene::Skeptisch; p.modus = Person::Plan; continue; }
                }
                if (auslageWagen && wunsch == 0 && (std::abs(ich.pos.x - auslageX) > 6.f)) {   // der Wagen verkauft auch ohne dich
                    int id = best; for (int& s : auslageWerk) if (s == id) s = -1;
                    verkaufe(w, id, preis); p.modus = Person::Plan;
                } else { p.modus = Person::Wartet; p.uhr = 26; p.angebotWerk = best; p.angebotCent = preis; p.tun = Tun::Stehen; p.yaw = 20; }
            } else { p.modus = Person::Plan; p.uhr = 0; }
        } else if (p.modus == Person::Wartet) {
            bool weg = !auslage; bool liegt = false; for (int id : auslageWerk) liegt |= id == p.angebotWerk; if (!liegt) weg = true;
            if ((p.uhr -= dt) < 0 || weg) { p.modus = Person::Plan; p.angebotWerk = -1; }
        }
    }
}

// ---------------------------------------------------------------- Die Nachtschicht
void Spiel::streife(float dt) {
    ruhe_ -= dt; if (spruehen) ruhe_ = std::max(ruhe_, 3.f);
    if (phase() < 2 || var.get("standgebuehr") || var.get("wuttke_schichtende") || tagesArt() == 5 || raum() != Raum::Strasse) { for (Wer w : { Wer::Wuttke, Wer::Kiki }) if (leute[int(w)].modus >= Person::Verfolgt) leute[int(w)].modus = Person::Plan; alarm_ = 0; return; }
    for (Wer w : { Wer::Wuttke, Wer::Kiki }) {
        Person& p = leute[int(w)]; if (!p.da || p.raum || p.inSzene) continue;
        if (vertrauen(w) >= 60) { if (p.modus >= Person::Verfolgt) p.modus = Person::Plan; continue; }
        float dx = ich.pos.x - p.pos.x, d = std::abs(dx); bool vorne = (dx > 0) == (p.yaw > 0);
        bool sieht = !ich.versteckt && vorne && d < 6.5f && ruhe_ <= 0 && p.tun != Tun::Zeichnen;
        if (p.modus == Person::Plan) {
            if (sieht && (eigeneBilder() > 0 || cent >= 100)) { alarm_ += dt * (d < 3 ? 3.f : 1.f); if (alarm_ > .55f) { p.modus = Person::Verfolgt; p.uhr = 9; alarm_ = 0; ereignisse.push_back({ Ereignis::Schreck, w == Wer::Wuttke ? "He. Sie da. Bleiben Sie doch mal stehen." : "Onkel Dennis! Da ist wer!", int(w) }); p.blase = ereignisse.back().text; p.blaseZeit = 3; } }
            else if (!sieht) alarm_ = std::max(0.f, alarm_ - dt * .3f);
        } else if (p.modus == Person::Verfolgt) {
            if (ich.versteckt && d > 2.2f) { p.modus = Person::Sucht; p.uhr = 6; p.ziel = ich.pos.x + (dx > 0 ? -2.2f : 2.2f); continue; }
            geheZu(p, ich.pos.x, ich.pos.z, 2.75f, dt); p.uhr -= dt;
            if (d < 1.3f) { p.modus = Person::Plan; ruhe_ = 25; ich.versteckt = false; bettelt = false; ereignisse.push_back({ Ereignis::Kontrolle, "", int(Wer::Wuttke) }); return; }
            if (p.uhr < 0 || d > 11.f) { p.modus = Person::Plan; ruhe_ = 14; ereignisse.push_back({ Ereignis::Entkommen, "Abgehängt." }); }
        } else if (p.modus == Person::Sucht) {
            if (std::abs(p.pos.x - p.ziel) > .15f) geheZu(p, p.ziel, -.2f, 1.6f, dt); else { p.tun = Tun::Stehen; p.yaw = 70.f * std::sin(p.uhr * 1.7f); }
            if (!ich.versteckt && d < 5.f) { p.modus = Person::Verfolgt; p.uhr = 9; continue; }
            if ((p.uhr -= dt) < 0) { p.modus = Person::Plan; ruhe_ = 14; ereignisse.push_back({ Ereignis::Entkommen, "Sie gehen weiter." }); }
        }
    }
}

// ---------------------------------------------------------------- Was kann ich hier tun?
std::vector<Moeglich> Spiel::moeglich() const {
    std::vector<Moeglich> m; const float x = ich.pos.x;
    if (ich.versteckt) return { { Tat::Verstecken, 0, "Herauskommen" } };
    if (bettelt) return { { Tat::Betteln, 0, "Aufstehen" } };
    const Raum hier = raum();
    auto nah = [&](Punkt p, float r) { return std::abs(Viertel::ort(p).x - x) < r; };
    int best = -1; float bd = 1.9f;
    for (int i = 1; i < WER_ANZAHL; i++) { const Person& p = leute[i]; if (i == int(Wer::Hund) || Raum(p.raum) != hier || !p.da || p.gang >= 0 || p.modus >= Person::Verfolgt) continue; float d = std::abs(p.pos.x - x) - (p.modus == Person::Wartet ? 1.2f : 0.f); if (d < bd) { bd = d; best = i; } }
    if (best > int(Wer::Ehmke)) { if (var.get(std::string("ng_tag_") + profil(Wer(best)).id) != tag) m.push_back({ Tat::Nachtgast, best, "Ansprechen" }); best = -1; }
    if (hier == Raum::Strasse && tiere[1].da && tiere[1].tun == 3 && std::abs(tiere[1].x - x) < 1.1f && var.get("katze_tag") != tag) m.push_back({ Tat::Streicheln, 0, "Katze streicheln" });
    if (best > 0) {
        const Person& p = leute[best]; std::string n = kennt(Wer(best)) ? profil(Wer(best)).name : "Ansprechen";
        if (p.modus == Person::Wartet) m.push_back({ Tat::Angebot, best, "Will etwas kaufen" });
        m.push_back({ Tat::Reden, best, kennt(Wer(best)) ? "Mit " + n + " reden" : n });
    }
    const bool stadt = best > int(Wer::Juri); if (best > 0) if (const int v = var.get("toepfe"); v > 0 && kennt(Wer(best)) && var.get(std::string("topf_tag_") + profil(Wer(best)).id) != tag) { const Topf* t = nullptr; for (auto& q : toepfe) if (!q.status && !q.fuer && !steht(q) && (!t || q.note > t->note)) t = &q; if (t) m.push_back({ Tat::TopfVerkauf, best, "Einen Topf verkaufen (" + euro(topfWert(*t, Wer(best))) + ")" }); }
    if (best > 0 && !stadt) schlussTaten(m, best); schlussTaten(m, 0); malTaten(m, 0); if (best > 0 && !stadt) malTaten(m, best); if (best > 0 && !stadt) merkTaten(m, best);
    if (best > 0) if (int e = extraFuer(Wer(best)); e >= 0) m.insert(m.begin(), { Tat::Extra, e, extras()[size_t(e)].text });
    if (best > 0 && magPortraet(Wer(best))) m.push_back({ Tat::Portraet, best, "Schnell porträtieren" });
    if (int j = var.get("brett_job"); j && hier == Raum::Strasse && std::abs(vorlagen()[size_t(j - 1)].ort - x) < 1.6f) m.insert(m.begin(), { Tat::Job, 0, "Hier arbeiten (" + euro(lohnFuer(j - 1)) + ")" });
    if (zufall >= 0 && hier == Raum::Strasse && std::abs(zufallX - x) < 2.f) m.insert(m.begin(), { Tat::Zufall, 0, zwischenfaelle()[size_t(zufall)].tat });
    if (hier == Raum::Strasse && std::abs(BRETT_X - x) < 1.4f) m.insert(m.begin(), { Tat::Brett, 0, "Zettel am Brett lesen" }); if (hier == Raum::Strasse) for (float q : PLAN_X) if (std::abs(q - x) < 1.25f) m.push_back({ Tat::Plan, 0, "Stadtplan ansehen" });
    if (hier != Raum::Strasse) { raumTaten(m); return m; }
    if (kapitel() == 6 && var.get("weg") == 3 && phase() == 3) for (int i = 0; i < 3; i++) if (std::abs(nachtWandX(i) - x) < 2.f && !var.get("nachtwand_" + std::to_string(i + 1)) && var.get("nachtwand_tag") != tag) m.insert(m.begin(), { Tat::Wand, i, "Diese Wand bemalen" });
    if (phase() >= 2 && spannung() > .05f) for (auto& v : Viertel::verstecke()) if (std::abs(v.x - x) < 1.4f) { m.insert(m.begin(), { Tat::Verstecken, 0, "Verstecken" }); break; }
    for (size_t i = 0; i < pfand.size(); i++) if (std::abs(pfand[i].x - x) < .9f) { m.push_back({ Tat::Pfand, int(i), "Pfandflasche aufheben" }); break; }
    bool amWagen = wagen && std::abs(wagenX - x) < 2.4f, deckeOrt = nah(Punkt::DeckeBruecke, 1.8f) || nah(Punkt::DeckeWerktor, 1.8f);
    bool beiAuslage = auslage && std::abs(auslageX - x) < 3.f; if (beiAuslage) m.push_back({ Tat::Einpacken, 0, "Bilder einpacken" });
    else if ((deckeOrt || amWagen) && eigeneBilder() > 0) m.push_back({ Tat::Auslegen, 0, amWagen ? "Bilder an den Wagen hängen" : "Decke ausbreiten" });
    if (var.get("spray") && phase() == 3 && graffitiZahl() < 14 && kannSpruehen(x)) m.push_back({ Tat::Spruehen, 0, "Hier sprühen" });
    if (nah(Punkt::Kunstplatz, 1.3f) || amWagen || beiAuslage) m.push_back({ Tat::Zeichnen, 0, "Zeichnen" });
    if (deckeOrt && !auslage) m.push_back({ Tat::Betteln, 0, "Hinsetzen und betteln" });
    if (nah(Punkt::Automat, 1.2f)) m.push_back({ Tat::Automat, 0, "Werksautomat" });
    if (amWagen) m.push_back({ Tat::WagenPlatz, 0, "Wagen schieben oder ausbauen" });
    if (nah(Punkt::Schlafplatz, 1.3f)) m.push_back({ Tat::Schlafen, 0, stunde > 18 ? "Schlafen" : "Hinlegen bis morgen" });
    for (int i = 1; i < int(Raum::Stadt); i++) if (std::abs(raumInfo(Raum(i)).strasseX - x) < 1.1f) { bool miete = Raum(i) == Raum::Atelier && !(atelier & 64); m.push_back({ miete ? Tat::Mieten : Tat::Tuer, i, miete ? "Bogen 18: mieten für 250 €" : std::string("Rein: ") + raumInfo(Raum(i)).name }); break; }
    if (nah(Punkt::Ausfahrt, 1.8f)) m.push_back({ Tat::Ausfahrt, 0, stadtZu().empty() ? "In die Innenstadt fahren (1 Stunde)" : "Zur Brücke schauen" });
    if (m.empty()) for (auto& v : Viertel::verstecke()) if (phase() >= 2 && std::abs(v.x - x) < 1.1f) { m.push_back({ Tat::Verstecken, 0, "Verstecken" }); break; }
    return m;
}

void Spiel::aufheben() { for (size_t i = 0; i < pfand.size(); i++) if (std::abs(pfand[i].x - ich.pos.x) < .9f) { int c = 25 + 10 * rng_.i(4); pfand.erase(pfand.begin() + ptrdiff_t(i)); gib(c); ereignisse.push_back({ Ereignis::Pfand, "Pfand: " + euro(c), 0, c }); return; } }
void Spiel::verstecken(bool an) {
    ich.versteckt = an; if (!an) { ich.pos.z = -1.f; return; }
    if (!an) return;
    for (auto& v : Viertel::verstecke()) if (std::abs(v.x - ich.pos.x) < 1.6f) { ich.pos = { v.x, 0, v.z }; ich.yaw = 20; }
}
void Spiel::betteln(bool an) { bettelt = an; if (an) { ich.pos.z = -1.1f; ich.yaw = 8; } }

bool Spiel::auslegen(const std::vector<int>& ids) {
    einpacken(); const bool stadt = raum() == Raum::Stadt; const float wx = stadt ? raumInfo(Raum::Stadt).x0 + 2.9f : wagenX; bool amWagen = stadt || (wagen && std::abs(wagenX - ich.pos.x) < 2.6f); auslageWagen = amWagen;
    auslageX = amWagen ? wx : std::abs(Viertel::ort(Punkt::DeckeBruecke).x - ich.pos.x) < 4 ? Viertel::ort(Punkt::DeckeBruecke).x : Viertel::ort(Punkt::DeckeWerktor).x;
    int n = 0; for (int id : ids) if (Werk* w = werk(id); w && w->status == WerkStatus::Eigen && n < (amWagen ? 6 : 3)) { w->status = WerkStatus::Ausgelegt; auslageWerk[n++] = id; if (w->altWunsch != w->wunschCent) { w->altWunsch = w->wunschCent; for (auto& p : leute) std::erase(p.gesehen, id); } }   // neuer Preis: alle schauen noch einmal
    auslage = n > 0; kundenUhr_ = std::min(kundenUhr_, 5.f); if (auslage && std::abs(ich.pos.x - auslageX) < 2.2f) { ich.pos.x = auslageX + 2.3f; ich.yaw = -20; } return auslage;
}
void Spiel::einpacken() { for (int& id : auslageWerk) { if (Werk* w = werk(id); w && w->status == WerkStatus::Ausgelegt) w->status = WerkStatus::Eigen; id = -1; } auslage = false; }

void Spiel::schlafen() {
    if (!auslageWagen || auslageX > 150) einpacken();
    ich.versteckt = false; bettelt = false; hunger = satt ? std::max(0, hunger - 1) : hunger + 1; satt = (atelier & 8) != 0; const bool zuhause = (atelier & 64) && raum() == Raum::Atelier; schreibeTagebuch(); tag++; nacht++; stunde = 7; regen = 0;
    ich.pos = zuhause ? vec3(raumInfo(Raum::Atelier).x0 + 4.f, 0, 0) : Viertel::ort(Punkt::Schlafplatz) + vec3(1.6f, 0, 0); ich.yaw = 40; if (atelier & 4) papier[1]++; neuerMorgen();
    for (int i = 1; i <= int(Wer::Juri); i++) { auto pl = tagesplan(Wer(i), tag, var); Person& p = leute[i]; p.pos = { pl[0].x, 0, pl[0].z }; p.da = !pl[0].drin; p.hoch = pl[0].hoch; p.blase.clear(); p.raum = 0; p.inSzene = false; p.modus = Person::Plan; } szeneAktiv_.clear();
    ereignisse.push_back({ Ereignis::NeuerTag, "Tag " + std::to_string(tag), 0, tag });
    if (hunger >= 2) ereignisse.push_back({ Ereignis::Hinweis, "Dein Magen knurrt. Du läufst langsamer." });
}

// ---------------------------------------------------------------- Kunst und Handel
int Spiel::fertig(const Leinwand& l, const std::string& titel) {
    std::vector<std::array<uint8_t, 192>> alt; for (auto& w : werke) alt.push_back(w.g.signatur);
    Werk b; b.id = naechsteId++; b.papier = l.papier(); b.tag = tag; b.g = begutachte(l, alt); b.titel = titel.empty() ? titelVorschlag(b.g) : titel;
    float k = std::min(1.f, 720.f / float(l.w())); b.w = int(float(l.w()) * k); b.h = int(float(l.h()) * k); b.rgba.resize(size_t(b.w) * b.h * 4);
    const auto& src = l.rgba();
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {     // Flaechenmittel, damit das Korn nicht flimmert
        int x0 = int(float(x) / k), x1 = std::max(x0 + 1, std::min(l.w(), int(float(x + 1) / k))), y0 = int(float(y) / k), y1 = std::max(y0 + 1, std::min(l.h(), int(float(y + 1) / k))); int s[3]{}, n = 0;
        for (int v = y0; v < y1; v++) for (int u = x0; u < x1; u++) { const uint8_t* q = &src[(size_t(v) * l.w() + u) * 4]; for (int c = 0; c < 3; c++) s[c] += q[c]; n++; }
        uint8_t* d = &b.rgba[(size_t(y) * b.w + x) * 4]; for (int c = 0; c < 3; c++) d[c] = uint8_t(s[c] / std::max(1, n)); d[3] = 255;
    }
    if (papier[int(b.papier)] > 0) papier[int(b.papier)]--;
    werke.push_back(std::move(b)); erlebnis("bild", werke.back().id); setzeVars(); return werke.back().id;
}

std::string Spiel::titelVorschlag(const Gutachten& g) const {
    static const char* nach[ZUG_ANZAHL] = { "Unter dem Bogen", "Kalk", "Lohntag", "Sonntag im Werk", "Alles auf einmal", "Neben der Tonne", "Pumpenhaus", "Bestandsliste", "Pause", "Wand mit Fläche", "Halle Rot", "Rostregen", "Schwefel", "Kanalgeruch", "Nachtwäsche", "Violett ohne Nummer", "Zwei Hälften", "Licht an, Licht aus" };
    int b = 0; for (int i = 0; i < ZUG_ANZAHL; i++) if (g.zug[size_t(i)] > g.zug[size_t(b)]) b = i;
    std::string t = tr(nach[b]); int gleich = 0; for (auto& w : werke) if (w.titel.rfind(t, 0) == 0) gleich++;
    return gleich ? t + " " + std::to_string(gleich + 1) : t;
}

int Spiel::wertFuer(Wer w, const Werk& b) const {
    float g = gefaellt(w, b);
    float grund = 290.f + std::pow(b.g.wert / 100.f, 1.30f) * 3650.f;                                   // Cent
    static const float mat[] = { 1.f, 1.05f, 1.15f, 1.15f, 1.45f };
    float f = std::clamp(1.f + g * .9f, .08f, 2.f) * mat[int(b.papier)] * (1.f + ruf / 55.f) * (1.f + float(vertrauen(w)) / 350.f);
    f *= kaufLust(w); if (w == Wer::Sandmann) f *= lerp(.6f, 2.1f, smooth01(38.f, 82.f, b.g.wert)); if (atelier & 2) f *= 1.08f; if (tagesArt() == 4) f *= 1.f + .6f * b.g.zug[size_t(tagesFarbe())];
    if (b.g.leer || b.g.faul) f *= .05f; if (b.g.gekritzel) f *= .4f; if (b.g.kopie) f *= .3f;
    if (traegtLiebling(w)) f *= w == Wer::Sandmann ? 1.25f : 1.12f;
    if (const Stil st = stil(); st.staerke > .3f && ruf >= 8) f *= 1.f + .22f * st.staerke * stilPasst(b, st) * clamp01(ruf / 30.f);      // man kauft dich, nicht nur das Bild
    if (const Zug lf = lieblingsfarbe(w); lf != ZUG_ANZAHL && b.g.zug[size_t(lf)] > .3f) f *= 1.15f;
    if (w == Wer::Vogt) f *= 1.2f; return int(grund * f);
}

Reaktion Spiel::reagiere(Wer w, const Werk& b, uint32_t z) const {
    const Profil& p = profil(w); Reaktion r; r.gefallen = gefaellt(w, b); r.wertCent = wertFuer(w, b); const Gutachten& g = b.g;
    if (g.leer || g.faul) r.art = "bild_faul"; else if (g.kopie) r.art = "bild_kopie"; else if (g.gekritzel && p.geschmack[Z_wild] < .5f) r.art = "bild_gekritzel";
    else r.art = r.gefallen > .42f ? "bild_liebt" : r.gefallen > .10f ? "bild_mag" : r.gefallen > -.18f ? "bild_egal" : "bild_nichts";
    r.text = dialoge.spruch(p.id, r.art, z);
    // Dazu eine Bemerkung ueber das, was wirklich auf dem Bild ist
    if (r.art == "bild_liebt" || r.art == "bild_mag" || r.art == "bild_egal") {
        int best = -1; float bs = .5f; for (int i = 0; i < ZUG_ANZAHL; i++) { float s = g.zug[size_t(i)] * (1.f + .5f * std::abs(p.geschmack[size_t(i)])); if (s > bs && !dialoge.spruch(p.id, std::string("zug_") + zugName(i), z).empty()) { bs = s; best = i; } }
        if (best >= 0) r.text += " " + dialoge.spruch(p.id, std::string("zug_") + zugName(best), z / 7 + 3);
    }
    if (const Stil st = stil(); st.staerke > .35f && ruf >= 8 && r.art != "bild_faul" && r.art != "bild_kopie" && z % 3 == 0) { const float p2 = stilPasst(b, st); if (p2 > .85f) r.text += " Ganz klar von dir."; else if (p2 < .3f) r.text += " So kenne ich dich gar nicht."; }
    return r;
}

Handel Spiel::handelStart(Wer w, int id) {
    Handel h; h.wer = int(w); h.werk = id; h.satt = !mehrKauft(w); const Werk* b = werk(id); if (!b) return h; const Profil& p = profil(w);
    h.wert = wertFuer(w, *b); h.budget = p.budgetCent; h.zuarm = h.wert > h.budget * 2; int a = std::min(int(float(h.wert) * p.geiz), h.budget);
    h.angebot = h.satt || a < 10 ? 0 : a < 100 ? a / 10 * 10 : a / 50 * 50; h.geduld = 1.f + float(std::max(0, vertrauen(w))) / 100.f;
    h.grenze = std::min(h.budget, int(float(h.wert) * (1.02f + .28f * hashF(uint32_t(id * 71 + int(w) * 13 + tag)) + .15f * clamp01(float(vertrauen(w)) / 80.f)))); h.grenze = std::max(h.grenze, h.angebot); return h;
}

HandelAntwort Spiel::fordere(Handel& h, int c) {
    h.runde++; float ueber = float(c) / std::max(1.f, float(h.wert)); h.geduld -= .22f + std::max(0.f, ueber - 1.f) * .9f;
    if (c <= h.angebot) return HandelAntwort::Ja;
    if (h.geduld < 0 || ueber > 2.2f) return HandelAntwort::Beleidigt;
    if (c <= h.grenze) { h.angebot = c; return HandelAntwort::Ja; }
    int neu = std::min(h.grenze, h.angebot + (std::min(h.grenze, c) - h.angebot) * (h.runde == 1 ? 45 : 60) / 100); h.letztes = h.geduld < .34f; neu = neu < 100 ? neu / 10 * 10 : neu / 50 * 50; h.angebot = std::max(h.angebot, neu);
    return HandelAntwort::Nein;
}

void Spiel::verkaufe(Wer w, int id, int c) {
    Werk* b = werk(id); if (!b) return; erlebnis("verkauf", id); for (int& s : auslageWerk) if (s == id) s = -1;
    if (auslage && !auslageWagen) { bool rest = false; for (int s : auslageWerk) rest |= s >= 0; auslage = rest; }
    int wert = wertFuer(w, *b); float g = gefaellt(w, *b); if (auslageWagen && b->status == WerkStatus::Ausgelegt) var.add("am_wagen_verkauft", 1); if (w == Wer::Sandmann && b->g.wert >= 45) var.add("sandmann_gut", 1);
    b->status = WerkStatus::Verkauft; b->an = int(w); b->preisCent = c; if (c > 0) gib(c); var.add(std::string("kh_") + profil(w).id, 1); var.add(std::string("kv_") + profil(w).id, w == Wer::Sandmann ? 2 : 1);
    bool billig = c < wert * 6 / 10; vertrauenPlus(w, billig ? (profil(w).budgetCent < 400 ? 9 : 5) : c <= wert ? 3 : 1);
    ruf = std::min(100.f, ruf + (.5f + b->g.wert / 38.f + std::max(0.f, g)) * profil(w).rufGewicht * (ruf > 50 ? .6f : 1.f));
    ereignisse.push_back({ Ereignis::Verkauft, "„" + b->titel + "“ verkauft für " + euro(c), int(w), c }); farbFreude(w, b->g.wert < 25 ? 0.f : b->g.zug[size_t(std::min(int(lieblingsfarbe(w)), ZUG_ANZAHL - 1))]); setzeVars();
}
void Spiel::verschenke(Wer w, int id) {
    Werk* b = werk(id); if (!b) return; for (int& s : auslageWerk) if (s == id) s = -1; float g = gefaellt(w, *b);
    b->status = WerkStatus::Verschenkt; b->an = int(w); b->preisCent = 0; vertrauenPlus(w, b->g.faul || b->g.leer ? -2 : g > .1f ? 11 : 5);
    ruf = std::min(100.f, ruf + (.5f + b->g.wert / 55.f) * profil(w).rufGewicht * .8f); farbFreude(w, b->g.wert < 25 ? 0.f : b->g.zug[size_t(std::min(int(lieblingsfarbe(w)), ZUG_ANZAHL - 1))]); setzeVars();
}

std::vector<Wunsch> Spiel::auftragWuensche(Wer w, std::string* text) const { return leseWuensche(dialoge.auftrag(profil(w).id), text); }
AuftragErgebnis Spiel::liefere(Wer w, int id) {
    Werk* b = werk(id); if (!b) return {}; auto e = pruefeAuftrag(b->g, auftragWuensche(w));
    if (e.erfuellt && !b->g.faul && !b->g.kopie) {
        int lohn = std::min(std::max(wertFuer(w, *b) * 3 / 2, 200), profil(w).budgetCent * 5 / 4); lohn = lohn / 50 * 50; verkaufe(w, id, lohn); vertrauenPlus(w, 12); var.set(std::string("auftrag_") + profil(w).id, 3);
    } else e.erfuellt = false;
    return e;
}

// ---------------------------------------------------------------- Gespraeche
void Spiel::vorDialog(Wer w) { setzeVars(); vertrauenVor_ = w < Wer::ANZAHL ? vertrauen(w) : 0; }
void Spiel::nachSchritt() { int g = var.get("geld"); if (g != geldVor_) { int d = (g - geldVor_) * 100; cent = std::max(0, cent + d); ereignisse.push_back({ Ereignis::Geld, "", 0, d }); } var.set("geld", cent / 100); geldVor_ = cent / 100; }
void Spiel::nachDialog(Wer w) {
    nachSchritt(); if (w >= Wer::ANZAHL) return; if (w > Wer::Ich) erlebnis("rede", int(w)); std::string id = profil(w).id; if (var.get(id + "_tag") == tag && var.get("erlebt_" + id) != tag) erlebt(w); var.set("da_" + id, tag); var.add("gespraeche_" + id, 1); var.set("heute_" + id, var.get("heute_" + id) + 1);
    const int plus = vertrauen(w) - vertrauenVor_; var.set("warm_" + id, plus < 0 ? 0 : std::min(12, var.get("warm_" + id) + 2 + std::min(4, plus))); if (tagesVertrauen_[int(w)] == 0 && vertrauen(w) > -20) vertrauenPlus(w, 1); setzeVars();
}

// ---------------------------------------------------------------- Speichern: Text plus ein Bild pro Werk
bool Spiel::gibtStand(const std::string& o) { FILE* f = std::fopen((o + "/stand.txt").c_str(), "rb"); if (f) std::fclose(f); return f != nullptr; }

bool Spiel::speichern(const std::string& o) const {
    std::string s = "restfarbe 1\n"; char b[512]; auto z = [&](const char* fmt, auto... a) { std::snprintf(b, sizeof b, fmt, a...); s += b; };
    z("seed %u\ncent %d\ntag %d\nstunde %.3f\nruf %.3f\nich %.2f %.2f\nkleidung %d %d\nwagen %d %.2f %d\nsatt %d %d\nnacht %d\nid %d\n", seed_, cent, tag, stunde, ruf, ich.pos.x, ich.pos.z, kleidung, hut, int(wagen), wagenX, wagenAusbau, int(satt), hunger, nacht, naechsteId);
    z("palette %d\natelier %d\nhalle %d\n", int(palette), atelier, halle); for (auto& m : misch) z("misch %.4f %.4f %.4f %s\n", m.farbe.r, m.farbe.g, m.farbe.b, m.name.c_str());
    s += "papier"; for (int p : papier) z(" %d", p); s += "\nwerkzeug"; for (bool w : werkzeug) z(" %d", int(w)); s += "\nkhat"; for (bool k : kleidungHat) z(" %d", int(k)); s += "\nhhat"; for (bool k : hutHat) z(" %d", int(k)); s += "\nkfarbe"; for (int k : kleidFarbe) z(" %d", k); for (int k : hutFarbe) z(" %d", k);
    s += "\n"; for (size_t i = 0; i < farben.size(); i++) if (farben[i]) z("farbe %s\n", farbtoene()[i].id);
    s += "pfand"; for (auto& p : pfand) z(" %.2f %.2f", p.x, p.y); s += "\n";
    for (auto& [k, v] : var.v) z("var %s %d\n", k.c_str(), v);
    for (auto& w : werke) {
        z("werk %d %d %d %d %d %d %d %d\ntitel %s\ngut %.3f %.3f %.3f %.3f %.2f %d %d %d %d %d %d %d\nzug", w.id, int(w.papier), w.w, w.h, w.tag, int(w.status), w.an, w.preisCent, w.titel.c_str(), w.g.koennen, w.g.muehe, w.g.wert, w.g.bedeckt, w.g.aktivSekunden, w.g.striche, w.g.farben, w.g.formen, int(w.g.leer), int(w.g.faul), int(w.g.gekritzel), int(w.g.kopie));
        for (float f : w.g.zug) z(" %.3f", f); s += "\nsig "; for (uint8_t q : w.g.signatur) z("%02x", q); s += "\n"; for (auto& n : w.g.notizen) z("notiz %s\n", n.c_str()); if (w.wunschCent) z("wunsch %d\n", w.wunschCent);
    }
    auto tupf = [&](const std::vector<Tupfer>& t) { for (auto& q : t) z("tupf %.3f %.3f %.3f %.3f %.3f %.3f %.3f %d\n", q.p.x, q.p.y, q.p.z, q.r, q.f.r, q.f.g, q.f.b, q.teil); };
    for (auto& t : toepfe) { z("topf %d %d %d %d %.2f %.3f %.3f\ntopfform", t.id, t.fuer, t.tag, t.status, t.note, t.hoch, t.loch); for (auto& q : t.r) for (float f : q) z(" %.3f", f); s += "\n"; tupf(t.farbe); }
    for (auto& d : deko) { z("deko %d %d %.3f %.3f %.3f %.3f %.2f %d %d ", d.art, d.id, d.p.x, d.p.y, d.p.z, d.gross, d.dreh, d.rahmen, d.platz); s += d.datei + "\n"; }
    for (auto& [n, t] : sachen) { z("sache %s\n", n.c_str()); tupf(t); }
    for (auto& t : tagebuch) { z("tagebuch %d %d ", t.tag, t.bild); s += t.text + "\n"; }
    if (auslage && auslageWagen && auslageX < 150) { s += "auslage"; for (int id : auslageWerk) z(" %d", id); s += "\n"; }
    s += "ende\n";
    for (auto& w : werke) {        // Bilder nur einmal schreiben, sie aendern sich nicht mehr
        std::snprintf(b, sizeof b, "%s/bild_%04d.rgb", o.c_str(), w.id); if (FILE* da = std::fopen(b, "rb")) { std::fclose(da); continue; }
        FILE* f = std::fopen(b, "wb"); if (!f) return false; std::vector<uint8_t> rgb(size_t(w.w) * w.h * 3); for (size_t i = 0; i < size_t(w.w) * w.h; i++) for (size_t c = 0; c < 3; c++) rgb[i * 3 + c] = w.rgba[i * 4 + c];
        bool ok = std::fwrite(rgb.data(), 1, rgb.size(), f) == rgb.size(); std::fclose(f); if (!ok) return false;
    }
    std::string tmp = o + "/stand.neu", ziel = o + "/stand.txt"; FILE* f = std::fopen(tmp.c_str(), "wb"); if (!f) return false;     // erst fertig schreiben, dann tauschen
    bool ok = std::fwrite(s.data(), 1, s.size(), f) == s.size(); ok = std::fclose(f) == 0 && ok; if (!ok) return false;
    std::remove(ziel.c_str()); return std::rename(tmp.c_str(), ziel.c_str()) == 0;
}

bool Spiel::laden(const std::string& o) {
    std::string t = readText(o + "/stand.txt"); if (t.rfind("restfarbe 1\n", 0) != 0 || t.find("\nende\n") == std::string::npos) return false;
    neu(1); var = {}; bool alt = true; pfand.clear(); farben.assign(farbtoene().size(), 0); size_t i = 0; Werk* w = nullptr; std::vector<Tupfer>* tu = nullptr;
    while (i < t.size()) {
        size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size(); std::string l = t.substr(i, e - i); i = e + 1; size_t sp = l.find(' '); std::string k = l.substr(0, sp), r = sp == std::string::npos ? "" : l.substr(sp + 1); const char* c = r.c_str(); int a = 0, b = 0;
        auto liste = [&](auto fn) { const char* q = c; char* n = nullptr; for (int j = 0;; j++) { double v = std::strtod(q, &n); if (n == q) break; q = n; fn(j, v); } };
        if (k == "seed") seed_ = uint32_t(std::strtoul(c, nullptr, 10)); else if (k == "cent") cent = std::atoi(c); else if (k == "tag") tag = std::atoi(c); else if (k == "stunde") stunde = float(std::atof(c)); else if (k == "ruf") ruf = float(std::atof(c));
        else if (k == "ich") { std::sscanf(c, "%f %f", &ich.pos.x, &ich.pos.z); } else if (k == "kleidung") std::sscanf(c, "%d %d", &kleidung, &hut);
        else if (k == "wagen") { std::sscanf(c, "%d %f %d", &a, &wagenX, &wagenAusbau); wagen = a != 0; } else if (k == "satt") { std::sscanf(c, "%d %d", &a, &hunger); satt = a != 0; } else if (k == "nacht") nacht = std::atoi(c); else if (k == "id") naechsteId = std::atoi(c);
        else if (k == "papier") liste([&](int j, double v) { if (j < int(Papier::ANZAHL)) papier[j] = int(v); }); else if (k == "werkzeug") liste([&](int j, double v) { if (j < int(Werkzeug::ANZAHL)) werkzeug[j] = v != 0; });
        else if (k == "khat") liste([&](int j, double v) { if (j < KLEID_ZAHL) kleidungHat[j] = v != 0; }); else if (k == "hhat") liste([&](int j, double v) { if (j < HUT_ZAHL) hutHat[j] = v != 0; }); else if (k == "kfarbe") liste([&](int j, double v) { int f = std::clamp(int(v), 0, STOFFFARBEN - 1); if (j < KLEID_ZAHL) kleidFarbe[j] = f; else if (j < KLEID_ZAHL + HUT_ZAHL) hutFarbe[j - KLEID_ZAHL] = f; });
        else if (k == "farbe") { a = farbtonIndex(r); if (a >= 0) farben[size_t(a)] = 1; } else if (k == "pfand") liste([&](int j, double v) { if (j % 2 == 0) pfand.push_back({ float(v), 0 }); else pfand.back().y = float(v); });
        else if (k == "var") { size_t q = r.rfind(' '); if (r.rfind("kapitel ", 0) == 0) alt = false; if (q != std::string::npos) var.set(r.substr(0, q), std::atoi(r.c_str() + q)); }
        else if (k == "werk") { Werk n; int st = 0; if (std::sscanf(c, "%d %d %d %d %d %d %d %d", &n.id, &a, &n.w, &n.h, &n.tag, &st, &n.an, &n.preisCent) != 8 || n.w < 1 || n.h < 1 || n.w > 4096 || n.h > 4096 || a < 0 || a >= int(Papier::ANZAHL) || st < 0 || st > int(WerkStatus::Verliehen)) return false; n.papier = Papier(a); n.status = WerkStatus(st); werke.push_back(std::move(n)); w = &werke.back(); }
        else if (k == "palette") palette = std::atoi(c) != 0; else if (k == "atelier") atelier = std::atoi(c); else if (k == "halle") halle = std::atoi(c); else if (k == "wunsch" && w) w->wunschCent = std::atoi(c);
        else if (k == "misch") { Mischung m; int n = 0; if (std::sscanf(c, "%f %f %f %n", &m.farbe.r, &m.farbe.g, &m.farbe.b, &n) == 3 && misch.size() < 8) { m.name = r.substr(std::min(r.size(), size_t(n))); misch.push_back(m); } }
        else if (k == "titel" && w) w->titel = r; else if (k == "notiz" && w) w->g.notizen.push_back(r); else if (k == "zug" && w) liste([&](int j, double v) { if (j < ZUG_ANZAHL) w->g.zug[size_t(j)] = float(v); });
        else if (k == "gut" && w) { int f[4]{}; std::sscanf(c, "%f %f %f %f %f %d %d %d %d %d %d %d", &w->g.koennen, &w->g.muehe, &w->g.wert, &w->g.bedeckt, &w->g.aktivSekunden, &w->g.striche, &w->g.farben, &w->g.formen, &f[0], &f[1], &f[2], &f[3]); w->g.leer = f[0]; w->g.faul = f[1]; w->g.gekritzel = f[2]; w->g.kopie = f[3]; }
        else if (k == "sig" && w) { for (size_t j = 0; j < 192 && j * 2 + 1 < r.size(); j++) w->g.signatur[j] = uint8_t(std::strtol(r.substr(j * 2, 2).c_str(), nullptr, 16)); }
        else if (k == "auslage") { liste([&](int j, double v) { if (j < 6) auslageWerk[j] = int(v); }); auslage = auslageWagen = true; auslageX = wagenX; }
        else if (k == "topf") { Topf q; if (std::sscanf(c, "%d %d %d %d %f %f %f", &q.id, &q.fuer, &q.tag, &q.status, &q.note, &q.hoch, &q.loch) == 7) { topfId_ = std::max(topfId_, q.id); toepfe.push_back(q); tu = &toepfe.back().farbe; } }
        else if (k == "topfform" && !toepfe.empty()) liste([&](int j, double v) { if (j < Topf::RI * Topf::WI) toepfe.back().r[j / Topf::WI][j % Topf::WI] = std::clamp(float(v), .05f, 1.2f); });
        else if (k == "deko") { Deko d; int n = 0; if (std::sscanf(c, "%d %d %f %f %f %f %f %d %d %n", &d.art, &d.id, &d.p.x, &d.p.y, &d.p.z, &d.gross, &d.dreh, &d.rahmen, &d.platz, &n) >= 9 && d.art >= 0 && d.art <= Deko::FOTO && deko.size() < 60) { d.gross = std::clamp(d.gross, .1f, 2.5f); if (n > 0) d.datei = r.substr(std::min(r.size(), size_t(n))); deko.push_back(d); } }
        else if (k == "tagebuch") { Tagseite q; int n = 0; if (std::sscanf(c, "%d %d %n", &q.tag, &q.bild, &n) >= 2) { q.text = r.substr(std::min(r.size(), size_t(n))); tagebuch.push_back(q); } }
        else if (k == "sache") tu = &sachen[r]; else if (k == "tupf" && tu) { Tupfer q; if (std::sscanf(c, "%f %f %f %f %f %f %f %d", &q.p.x, &q.p.y, &q.p.z, &q.r, &q.f.r, &q.f.g, &q.f.b, &q.teil) >= 7) tu->push_back(q); }
        (void)b;
    }
    for (auto& b : werke) {
        char n[512]; std::snprintf(n, sizeof n, "%s/bild_%04d.rgb", o.c_str(), b.id); std::string d = readText(n); size_t px = size_t(b.w) * b.h; b.rgba.assign(px * 4, 255);
        if (d.size() == px * 3) for (size_t j = 0; j < px; j++) for (size_t c = 0; c < 3; c++) b.rgba[j * 4 + c] = uint8_t(d[j * 3 + c]);
        if (b.status == WerkStatus::Ausgelegt && !auslage) b.status = WerkStatus::Eigen;
    }
    if (alt) { var.set("dreh", 1); var.set("kapitel", wagen ? 4 : tag >= 3 ? 2 : 1); if (!satt || tag > 1) var.set("gegessen", 1); }   // Spielstand aus der ersten Fassung
    neuerTag = false; ereignisse.clear(); freude = 0; merkStart(); dranMorgen(); setzeVars(); pruefeZiele(true); if (raumVonX(ich.pos.x) == Raum::Strasse) ich.pos.x = std::clamp(ich.pos.x, -58.f, 89.f);
    for (int j = 1; j <= int(Wer::Juri); j++) { auto pl = tagesplan(Wer(j), tag, var); size_t q = 0; while (q + 1 < pl.size() && stunde >= pl[q].bis) q++; Person& p = leute[j]; p.pos = { pl[q].x, 0, pl[q].z }; p.da = !pl[q].drin; p.hoch = pl[q].hoch; p.raum = 0; }
    return true;
}
