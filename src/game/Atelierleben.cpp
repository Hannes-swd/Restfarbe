// Was im eigenen Atelier passiert: Besuch, Unterricht, eigene Ausstellung. Die Texte stehen in data/dialoge/neues.txt
#include "game/Spiel.h"

static std::string id(Wer w) { return profil(w).id; }

// ---------------------------------------------------------------- Besuch
void Spiel::besuchWaehlen(int wer) {      // was gefaellt dieser Person von allem, was gerade haengt?
    const Wer w = Wer(wer); int best = 0, zahl = 0; float g = -9; bool topf = false, foto = false; for (auto& d : deko) { topf |= d.art == Deko::TOPF; foto |= d.art == Deko::FOTO; if (d.art != Deko::BILD) continue; const Werk* b = werk(d.id); if (!b || b->status != WerkStatus::Eigen) continue; zahl++; const float q = gefaellt(w, *b); if (q > g) { g = q; best = b->id; } }
    var.set("bs_bild", best); var.set("bs_gut", g > .32f ? 2 : g > .02f ? 1 : 0); var.set("bs_zahl", zahl); var.set("bs_topf", topf); var.set("bs_foto", foto); var.set("bs_mal", var.get("bs_war_" + id(w))); var.add("bs_war_" + id(w), 1);
}
void Spiel::besuchTick(float dt) {
    if (raum() != Raum::Atelier) { besuchUhr_ = 7; if (besucher_ > 0 && !leute[besucher_].inSzene) besucher_ = 0; return; }
    if (besucher_ > 0) { Person& p = leute[besucher_]; if (p.gang >= 0) return; if (!besuchLos_.empty()) { ereignisse.push_back({ Ereignis::Szene, "neues " + besuchLos_, besucher_ }); besuchLos_.clear(); erlebt(Wer(besucher_)); } else if (!p.inSzene) besucher_ = 0; return; }
    if (stunde < 9 || stunde > 20.5f || tag < var.get("besuch_next") || verschnaufen() || var.get("lehr_tag") == tag || (besuchUhr_ -= dt) > 0) return; besuchUhr_ = 5;
    auto frei = [&](Wer w) { const Person& p = leute[int(w)]; return kennt(w) && !gegangen(w) && !verletzt(w) && !p.inSzene && p.modus == Person::Plan && !schwererTag(w); };
    int zahl = 0; for (auto& d : deko) zahl += d.art == Deko::BILD && werk(d.id) != nullptr; const int l = var.get("lehrling"), st = var.get("lehr_stufe"); int wer = 0; std::string k;
    if (l && st < 5 && tag >= var.get("lehr_next") && frei(Wer(l))) { wer = l; k = "lehre_" + id(Wer(l)) + "_" + std::to_string(st + 1); }
    else if (!l && kapitel() >= 4 && !var.get("lehr_nein")) for (Wer w : { Wer::Kiki, Wer::Juri }) if (frei(w) && vertrauen(w) >= 30 && !wer) { wer = int(w); k = "lehre_frage_" + id(w); }
    if (!wer && zahl >= 2) { std::vector<int> v; for (int i = 1; i <= int(Wer::Juri); i++) if (frei(Wer(i)) && vertrauen(Wer(i)) >= 10 && tag - var.get("besuch_" + id(Wer(i))) >= 8) v.push_back(i); if (!v.empty()) { wer = v[size_t(rng_.i(int(v.size())))]; k = "besuch_" + id(Wer(wer)); } }
    if (!wer) return; const Wer w = Wer(wer); besuchWaehlen(wer); var.set("besuch_" + id(w), tag); var.set("besuch_next", tag + 2 + rng_.i(3)); setzeVars();
    besucher_ = wer; besuchLos_ = k; Person& p = leute[wer]; p.da = p.inSzene = true; p.raum = int(Raum::Atelier); p.hoch = 0; p.pos = { raumInfo(Raum::Atelier).x0 + 1.4f, 0, -.9f }; p.tun = Tun::Stehen; p.yaw = 40; p.blase.clear(); starteGang(p, Raum::Atelier, true, true, -2);
    if (k[0] == 'b') erlebnis("besuch", wer);
}

// ---------------------------------------------------------------- Unterricht: das Kind malt dein Bild nach, mit jeder Stunde sieht es mehr
int Spiel::schuelerBild() {
    const int l = var.get("lehrling"), stufe = std::clamp(var.get("lehr_stufe") + 1, 1, 5); if (!l) return 0; const Werk* v = nullptr; for (auto& b : werke) if (b.status != WerkStatus::Wand && !b.rgba.empty() && (!v || b.g.wert + float(b.id) * .2f > v->g.wert + float(v->id) * .2f)) v = &b; if (!v) return 0;
    const float t = float(stufe) / 5.f * (var.get("lehr_eigen") > var.get("lehr_genau") ? .78f : 1.f); Leinwand lw; lw.neu(l == int(Wer::Juri) ? Papier::Packpapier : Papier::Karton, uint32_t(stufe * 77 + l)); Rng r(seed_ + uint32_t(stufe * 991 + l * 13)); const float W = float(lw.w()), H = float(lw.h());
    static const uint32_t KIKI[] = { 0x3FBF6A, 0xF2E25A, 0xE8468C, 0x6A4FD0 }, JURI[] = { 0xF2C230, 0x3A8AD8, 0xF06A3A, 0x6CC04A }; const uint32_t* eigen = l == int(Wer::Kiki) ? KIKI : JURI;
    auto lies = [&](float x, float y) { const int px = std::clamp(int(x * float(v->w)), 0, v->w - 1), py = std::clamp(int(y * float(v->h)), 0, v->h - 1); const uint8_t* q = &v->rgba[(size_t(py) * v->w + px) * 4]; return vec3(q[0], q[1], q[2]) / 255.f; };
    const int n = 150 + 130 * stufe; const float gr = lerp(.062f, .020f, t), dick = lerp(24.f, 9.f, t);
    for (int i = 0; i < n; i++) {
        const float x = r.range(.03f, .97f), y = r.range(.03f, .97f), e = .015f; const vec3 c = lies(x, y); const vec3 dx = lies(x + e, y) - lies(x - e, y), dy = lies(x, y + e) - lies(x, y - e); vec2 g(dx.x + dx.y + dx.z, dy.x + dy.y + dy.z); float w = glm::length(g) > .12f ? std::atan2(g.x, -g.y) : .12f; w += r.sym(1.4f * (1 - t));
        const vec2 weg(r.sym(.07f * (1 - t)), r.sym(.07f * (1 - t))); const vec2 m((x + weg.x) * W, (y + weg.y) * H), d(std::cos(w) * W * gr, std::sin(w) * W * gr); const vec3 f = glm::mix(hex(eigen[r.i(4)]), c, std::clamp(.35f + .62f * t + r.sym(.12f), 0.f, 1.f));
        lw.strichStart(m - d, Werkzeug::Kreide, f, dick * r.range(.7f, 1.2f), .9f); lw.strichWeiter(m + vec2(r.sym(6), r.sym(6)), .95f); lw.strichWeiter(m + d, .8f); lw.strichEnde();
    }
    std::erase_if(werke, [&](const Werk& b) { return b.status == WerkStatus::Wand && b.an == SCHUELER + l; });
    Werk b; b.id = naechsteId++; b.papier = lw.papier(); b.tag = tag; b.titel = std::string("Von ") + profil(Wer(l)).name + ", Stunde " + std::to_string(stufe); b.g.leer = true; b.g.signatur = {}; b.g.notizen = { "Das hat " + std::string(profil(Wer(l)).name) + " gemalt, neben dir." }; const float k = 720.f / W; b.w = 720; b.h = int(H * k); b.rgba.resize(size_t(b.w) * b.h * 4);
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) { const uint8_t* q = &lw.rgba()[(size_t(std::min(lw.h() - 1, int(float(y) / k))) * lw.w() + size_t(std::min(lw.w() - 1, int(float(x) / k)))) * 4]; uint8_t* d = &b.rgba[(size_t(y) * b.w + x) * 4]; d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255; }
    b.status = WerkStatus::Wand; b.an = SCHUELER + l; werke.push_back(std::move(b)); var.set("lehr_stufe", stufe); var.set("lehr_tag", tag); var.set("lehr_next", tag + 2 + rng_.i(2)); erlebnis("lehren", l); return werke.back().id;
}

// ---------------------------------------------------------------- Eigene Ausstellung
const std::vector<Thema>& themen() {
    static const std::vector<Thema> T{ { "Als der Strom weg war", "dunkle Bilder", { Z_dunkel, -1 } }, { "Alle Farben, die ich hatte", "bunte Bilder", { Z_bunt, -1 } }, { "Bitte leise", "ruhige Bilder mit viel Platz", { Z_ruhig, Z_leer } },
        { "Schneller als ich", "wilde Bilder", { Z_wild, -1 } }, { "Nah am Ofen", "warme Farben", { Z_warm, Z_orange } }, { "Der Kanal friert nicht", "kalte und blaue Bilder", { Z_kalt, Z_blau } }, { "Komm näher ran", "Bilder mit vielen Einzelheiten", { Z_detail, -1 } } };
    return T;
}
float themaPasst(const Thema& t, const Werk& b) { float m = 0; for (int z : t.zug) if (z >= 0) m = std::max(m, b.g.zug[size_t(z)]); return clamp01((m - .12f) / .38f); }
bool Spiel::ausstellungGeht() const { int k = 0; for (int i = 1; i <= int(Wer::Juri); i++) k += kennt(Wer(i)) && !gegangen(Wer(i)); return (atelier & 64) && k >= 3 && eigeneBilder() >= 4 && tag >= var.get("ausst_next") && stunde >= 9 && stunde < 19.5f; }
std::string Spiel::kommtNicht(Wer w) const {
    if (gegangen(w)) return "ist nicht mehr da"; if (verletzt(w) || vertrauen(w) < -5) return "ist sauer auf dich"; if (vertrauen(w) < 8 && ruf < 30) return "kennt dich zu wenig"; if (schwererTag(w)) return "hat heute einen schlechten Tag"; return "";
}
Schau Spiel::schauStart(int thema, const std::vector<int>& bilder, const std::vector<int>& gaeste) {
    Schau s; s.thema = thema; s.bilder = bilder; for (int g : gaeste) if (kommtNicht(Wer(g)).empty()) s.gaeste.push_back(g); float p = 0; for (int b : bilder) if (const Werk* q = werk(b)) p += themaPasst(themen()[size_t(thema)], *q); s.passt = bilder.empty() ? 0 : p / float(bilder.size());
    s.fremde = int(ruf / 9.f * (.5f + s.passt)); stelle(Raum::Atelier, s.gaeste); ich.pos.x = raumInfo(Raum::Atelier).x0 + 1.2f; ich.pos.z = .9f; ich.yaw = 60; s.uhr = 2.5f; stunde = std::max(stunde, 18.f); var.set("ausst_next", tag + 6); return s;
}
bool Spiel::schauWeiter(Schau& s, float dt) {      // wahr: gerade ist etwas passiert
    if (s.ende || (s.uhr -= dt) > 0) return false; for (auto& p : leute) p.blase.clear();
    if (s.dran >= int(s.gaeste.size())) { s.ende = true; s.eintritt = s.fremde * 100; gib(s.eintritt); ruf = std::min(100.f, ruf + 1.f + 5.f * s.passt + .5f * float(s.gaeste.size())); var.add("ausst_zahl", 1); var.set("ausst_note", s.passt > .6f ? 2 : s.passt > .3f ? 1 : 0); stunde = 21; erlebnis("ausstellung", 0, themen()[size_t(s.thema)].name); setzeVars(); return true; }
    const Wer w = Wer(s.gaeste[size_t(s.dran++)]); Person& p = leute[int(w)]; const Werk* best = nullptr; float g = -9; for (int b : s.bilder) if (const Werk* q = werk(b); q && q->status == WerkStatus::Eigen) { const float f = gefaellt(w, *q); if (f > g) { g = f; best = q; } }
    s.werk = best ? best->id : 0; s.wer = int(w); s.uhr = 5.2f; s.kauf = 0; if (!best) { s.text = "Alles weg? Dann war ich zu spät."; p.blase = s.text; p.blaseZeit = 5; return true; }
    s.text = reagiere(w, *best, rng_.next()).text; p.blase = s.text; p.blaseZeit = 6; p.tun = Tun::Betrachten; p.miene = g > .15f ? Miene::Froh : g < -.1f ? Miene::Skeptisch : Miene::Neutral; vertrauenPlus(w, g > .15f ? 3 : 1);
    if (g > .30f - .14f * s.passt && w != Wer::Juri && !best->g.kopie) { const int c = std::min(profil(w).budgetCent, int(float(wertFuer(w, *best)) * (1.f + .35f * s.passt))) / 50 * 50; if (c >= 100) { s.kauf = c; s.summe += c; s.verkauft++; s.punkte.push_back(best->id); verkaufe(w, best->id, c); } }
    return true;
}
