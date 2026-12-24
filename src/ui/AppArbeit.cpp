// Brett, schnelles Portraet und Versteigerung
#include "ui/App.h"
#include "ui/Wissen.h"
#include <GLFW/glfw3.h>

static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), GRUEN = hex(0x9BD37A), DUNKEL(.065f, .055f, .085f), TINTE(.12f, .09f, .12f);

void App::sBrett() {
    ui_.text({ 960, 130 }, "Zettel von heute", 50, HELL, Links::Mitte); auto z = s_.aushang(); const int bild = s_.var.get("brett_bild"), job = s_.var.get("brett_job");
    static const vec3 PAPIER[] = { { .92f, .84f, .60f }, { .74f, .84f, .86f }, { .93f, .74f, .66f } };
    for (int i = 0; i < int(z.size()); i++) {
        const int n = z[size_t(i)]; const Vorlage& v = vorlagen()[size_t(n)]; const bool malen = v.griff[0] == 0, hat = (malen ? bild : job) == n + 1, weg = !hat && s_.var.get("zettel_" + std::to_string(n)) == s_.tag, voll = !hat && (malen ? bild : job) != 0;
        vec4 r(150 + 560.f * float(i), 200, 500, 560); const bool ue = ui_.ueber(r) && !weg && !hat && !voll; if (ue) r.y -= 10; ui_.papier(r, PAPIER[i % 3] * (weg ? .45f : 1.f), uint32_t(n * 7 + 3), 7, float(i - 1) * 1.6f); ui_.scheibe({ r.x + 250, r.y + 22 }, 13, ROT);
        ui_.text({ r.x + 40, r.y + 84 }, malen ? "Bild gesucht" : "Arbeit", 38, TINTE); ui_.text({ r.x + 460, r.y + 84 }, euro(s_.lohnFuer(n)), 38, hex(0x8A2A1E), Links::Rechts); float y = r.y + 140; y += ui_.absatz({ r.x + 40, y }, v.text, 27, 420, TINTE) + 14;
        if (malen) for (auto& w : leseWuensche(v.wunsch)) { ui_.text({ r.x + 40, y + 12 }, std::string("- ") + zugWort(w.zug), 28, hex(0x23406E)); y += 42; } ui_.text({ r.x + 40, r.y + 460 }, s_.kennt(v.wer) ? profil(v.wer).name : "Unterschrift unleserlich", 25, TINTE * 1.5f);
        ui_.text({ r.x + 250, r.y + 520 }, weg ? "erledigt" : hat ? "Hast du angenommen" : voll ? "Mach erst den anderen fertig" : "Klicken: Zettel nehmen", 25, hat ? hex(0x2E6B2A) : TINTE, Links::Mitte);
        if (ue && ui_.geklickt() && schirmZeit_ > .2f && s_.nimmZettel(n)) { ton_.spiele(Klang::Blaettern); hinweis(malen ? "Mal das Bild und bring es bis übermorgen hierher." : "Geh hin und drück E. Oben links steht, wo.", GELB); }
    }
    if (bild) { auto w = leseWuensche(vorlagen()[size_t(bild - 1)].wunsch); bool passt = false; for (auto& b : s_.werke) if (b.status <= WerkStatus::Ausgelegt && pruefeAuftrag(b.g, w).erfuellt) passt = true;
        if (ui_.knopf({ 560, 850, 800, 66 }, passt ? "Bild abgeben: Du hast eins, das passt" : "Bild abgeben", 38, passt ? GRUEN : HELL, Links::Mitte, s_.eigeneBilder() > 0)) { zweck_ = Zweck::Brett; gewaehlt_.clear(); scroll_ = 0; partner_ = -1; wechsel(Schirm::BildWahl); return; } }
    if (s_.kapitel() >= 4 && ui_.knopf({ 560, 930, 800, 62 }, "Etwas Großes fürs Viertel bezahlen", 34, hex(0xF0A050), Links::Mitte)) { wechsel(Schirm::Projekte); return; }
    if (zurueckKnopf()) wechsel(Schirm::Welt);
}
// Vier grosse Sachen, die danach fuer immer in der Strasse stehen
void App::sProjekte() {
    ui_.text({ 120, 120 }, "Fürs Viertel", 56, GELB); ui_.text({ 1800, 118 }, euro(s_.cent), 34, GELB, Links::Rechts); ui_.text({ 120, 168 }, "Das bleibt für immer in der Straße stehen.", 25, HELL); const auto& P = projekte();
    for (int i = 0; i < int(P.size()); i++) {
        const Projekt& p = P[size_t(i)]; const bool hat = s_.var.get(std::string("pj_") + p.id) != 0, geht = s_.kapitel() >= p.ab; const vec4 r(110 + 860.f * float(i % 2), 205 + 385.f * float(i / 2), 830, 360); ui_.papier(r, vec3(.10f, .085f, .125f), uint32_t(i * 9 + 5), 9); ui_.text({ r.x + 40, r.y + 62 }, p.name, 36, hat ? hex(0x9BD37A) : Figuren::kreide(p.wer));
        ui_.absatz({ r.x + 40, r.y + 108 }, p.warum, 25, 750, HELL); ui_.text({ r.x + 40, r.y + 268 }, p.wirkt, 24, hex(0x9BD37A)); if (hat) ui_.text({ r.x + 40, r.y + 326 }, "Steht schon da. Danke.", 28, hex(0x9BD37A)); else if (!geht) ui_.text({ r.x + 40, r.y + 326 }, "Geht ab Kapitel " + std::to_string(p.ab) + ".", 26, HELL * .6f);
        else if (ui_.knopf({ r.x + 36, r.y + 286, 500, 56 }, "Bezahlen: " + euro(p.preis), 32, s_.cent >= p.preis ? GELB : HELL * .6f)) { if (s_.projektBauen(i)) { ereignisse(); ton_.spiele(Klang::Kapitel); s_.ich.pos.x = p.x - 2.2f; s_.ich.pos.z = -.4f; hinweis(std::string("Fertig gebaut: ") + p.name, hex(0x9BD37A)); wechsel(Schirm::Welt); return; } hinweis("Dafür fehlen dir noch " + euro(p.preis - s_.cent) + "."); }
    }
    if (zurueckKnopf()) wechsel(Schirm::Brett);
}

std::string App::jobZeile() const {
    std::string t; if (int j = s_.var.get("brett_job")) { const Vorlage& v = vorlagen()[size_t(j - 1)]; t = "Arbeit: " + std::string(s_.raum() != Raum::Strasse ? "draußen" : v.ort < s_.ich.pos.x - 1.6f ? "geh nach links" : v.ort > s_.ich.pos.x + 1.6f ? "geh nach rechts" : "du bist da, drück E") + "  (" + euro(s_.lohnFuer(j - 1)) + ")"; }
    else if (int b = s_.var.get("brett_bild")) { const Vorlage& v = vorlagen()[size_t(b - 1)]; t = "Bild fürs Brett:"; for (auto& w : leseWuensche(v.wunsch)) t += std::string(" ") + zugWort(w.zug); int r = s_.var.get("brett_bis") - s_.tag; t += r <= 0 ? "  (heute abgeben)" : r == 1 ? "  (bis morgen)" : "  (bis übermorgen)"; }
    else if (s_.auktionOffen()) t = "Versteigerung im Waschraum, bis 22 Uhr"; return t;
}

// ---------------------------------------------------------------- Portraet auf Zeit
void App::starteMalPortraet(int w) {
    Person& p = s_.leute[w]; p.inSzene = true; p.tun = Tun::Stehen; p.blase = "Für ein schnelles Bild halte ich still."; p.blaseZeit = 3; p.yaw = s_.ich.pos.x > p.pos.x ? 45.f : -45.f; portraets(); titel_.clear(); nachtWand_ = malort_ = -1; lw_.neu(Papier::Packpapier, uint32_t(s_.tag * 53 + w)); leinwandTextur();
    while (farbe_ < int(s_.farben.size()) && !s_.farben[size_t(farbe_)]) farbe_ = (farbe_ + 1) % int(s_.farben.size()); wechsel(Schirm::Atelier); portraet_ = w; portraetZeit_ = 75;
}
void App::portraetEnde() {
    if (malt_) { malt_ = false; } lw_.strichEnde(); const int w = portraet_; if (lw_.log().empty()) { wechsel(Schirm::Welt); return; } portraet_ = 0;
    std::vector<std::array<uint8_t, 192>> alt; for (auto& b : s_.werke) alt.push_back(b.g.signatur); gut_ = begutachte(lw_, alt); const int lohn = s_.portraetLohn(Wer(w), gut_);
    s_.papier[1]++; int id = s_.fertig(lw_, std::string("Porträt ") + profil(Wer(w)).name); s_.portraetFertig(Wer(w), id, lohn); s_.stunde += .3f; ereignisse(); if (!lohn) hinweis("Dafür gibt es kein Geld.", ROT); wechsel(Schirm::Welt);
}

// ---------------------------------------------------------------- Versteigerung
void App::sAuktion(float dt) {
    for (auto& p : s_.leute) if (p.blaseZeit > 0 && (p.blaseZeit -= dt) <= 0) p.blase.clear();
    if (s_.auktionWeiter(auktion_, dt)) { ton_.spiele(auktion_.hammer ? Klang::Hammer : Klang::Auswahl, 0, .8f); if (auktion_.ende) { if (const Werk* b = s_.werk(auktion_.werk); b && auktion_.wer) aukText_ = std::string("Verkauft an ") + profil(Wer(auktion_.wer)).name + " für " + euro(auktion_.gebot) + "!"; else aukText_ = "Niemand bietet. Du nimmst das Bild wieder mit."; ereignisse(); if (schirm_ != Schirm::Auktion) return; } }
    ui_.papier({ 60, 690, 1800, 350 }, DUNKEL, 91, 12); if (const Werk* b = s_.werk(auktion_.werk)) { bildRahmen(werkTextur(b->id), { 110, 730, 360, 260 }, b->seiten(), false); }
    static const char* H[] = { "", "Zum Ersten ...", "Zum Zweiten ...", "" }; ui_.text({ 530, 770 }, auktion_.wer ? "Höchstes Gebot" : "Startpreis", 25, MATT); ui_.text({ 530, 850 }, euro(auktion_.gebot), 66, GELB); if (auktion_.wer) ui_.text({ 530, 900 }, profil(Wer(auktion_.wer)).name, 30, Figuren::kreide(Wer(auktion_.wer))); if (!auktion_.ende && auktion_.hammer) ui_.text({ 530, 970 }, H[std::min(3, auktion_.hammer)], 40, ROT);
    if (auktion_.ende) { ui_.absatz({ 960, 800 }, aukText_, 32, 860, HELL); if (ui_.knopf({ 960, 940, 300, 60 }, "Weiter", 40, GELB) || taste(GLFW_KEY_E) || taste(GLFW_KEY_ENTER)) { s_.szeneFertig(); wechsel(Schirm::Welt); } return; }
    ui_.absatz({ 960, 765 }, aukText_, 26, 840, HELL); const auto rede = auktion_.rede; float x = 960; if (!rede.empty()) ui_.text({ 960, 870 }, "Erzähl etwas, solange geboten wird:", 24, MATT);
    for (int q : rede) { std::string t = std::string("„") + zugWort(q) + "“"; float b = ui_.textBreite(t, 34); if (ui_.knopf({ x, 890, b + 10, 56 }, t, 34, GELB)) { aukText_ = s_.auktionRede(auktion_, q); ton_.spiele(Klang::Blaettern); } x += b + 60; }
    if (ui_.knopf({ 960, 970, 500, 46 }, "Bild zurückziehen", 25, MATT)) { s_.ruf = std::max(0.f, s_.ruf - 1); s_.szeneFertig(); hinweis("Du nimmst dein Bild wieder mit. Ein paar Leute murren."); wechsel(Schirm::Welt); }
}
