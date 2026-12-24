// Abstand zwischen Leuten, Kauflust und die anderen Wege zu Geld: Aushang, Portraet, Leihbilder, Versteigerung
#include "game/Spiel.h"
#include <cstdio>

static std::string euro(int c) { char b[32]; if (c % 100) std::snprintf(b, 32, "%d,%02d €", c / 100, std::abs(c % 100)); else std::snprintf(b, 32, "%d €", c / 100); return b; }

// ---------------------------------------------------------------- Niemand steht in jemand anderem
float Spiel::freierPlatz(int r, float x, float z, int ausser) const {
    float a = Viertel::minX() + 1.5f, b = Viertel::maxX() - 1.f; if (r) { const RaumInfo& i = raumInfo(Raum(r)); a = i.x0 + .6f; b = i.x1 - .6f; }
    auto frei = [&](float q) {
        if (int(raum()) == r && ausser != 0 && !ich.versteckt && std::abs(ich.pos.x - q) < .85f && std::abs(ich.pos.z - z) < .6f) return false;
        for (int i = 1; i < WER_ANZAHL; i++) { const Person& p = leute[i]; if (i == ausser || i == int(Wer::Hund) || !p.da || p.raum != r || p.hoch > 0) continue; if (std::abs(p.pos.x - q) < .85f && std::abs(p.pos.z - z) < .6f) return false; }
        return true; };
    for (int k = 0; k < 24; k++) for (float s : { 1.f, -1.f }) { float q = x + s * .3f * float(k); if (q >= a && q <= b && frei(q)) return q; }
    return std::clamp(x, a, b);
}

void Spiel::abstand(float dt, int fest, bool alleStehen) {
    const int H = int(Wer::Hund), A = int(Wer::Adomeit); const Raum hier = raum();
    // Wer gerade erst auftaucht (Tuer, Szene, Versammlung), bekommt gleich einen freien Platz
    for (int i = 1; i < WER_ANZAHL; i++) {
        Person& p = leute[i]; Vorher& v = vorher_[i]; const bool neu = p.da && (!v.da || v.raum != p.raum || std::abs(v.x - p.pos.x) > 1.f);
        if (neu && p.gang < 0 && p.pos.x < 89.5f + 60.f * float(p.raum) && i != H && i != fest && p.hoch <= 0) p.pos.x = freierPlatz(p.raum, p.pos.x, p.pos.z, i);
        v = { p.da, p.raum, p.pos.x };
    }
    struct K { vec3* pos; bool geht; float schwer; int raum; float hoch; int nr; }; std::vector<K> k;
    auto laeuft = [&](Tun t) { return !alleStehen && (t == Tun::Gehen || t == Tun::Rennen); };
    if (!ich.versteckt) k.push_back({ &ich.pos, laeuft(ich.tun), 1.f, int(hier), 0, 0 });
    for (int i = 1; i < WER_ANZAHL; i++) { Person& p = leute[i]; if (p.da && p.hoch <= 0 && p.gang < 0) k.push_back({ &p.pos, i == H || laeuft(p.tun), i == fest ? 1.f : p.tun == Tun::Sitzen || p.tun == Tun::Arbeiten ? .8f : 0.f, p.raum, 0, i }); }
    for (size_t i = 0; i < k.size(); i++) for (size_t j = i + 1; j < k.size(); j++) {
        K &a = k[i], &b = k[j]; if (a.raum != b.raum || (a.nr == A && b.nr == H) || (a.nr == H && b.nr == A)) continue;
        float dx = b.pos->x - a.pos->x, dz = b.pos->z - a.pos->z; const float seite = dx > .001f ? 1.f : dx < -.001f ? -1.f : 1.f;
        if (a.geht || b.geht) {     // im Vorbeigehen weicht man nach vorn oder hinten aus, schon ein Stueck vorher
            float u = std::abs(dx) / 1.35f; if (u >= 1) continue; float soll = .56f * std::min(1.f, 1.6f * (1 - u)); if (std::abs(dz) >= soll) continue;
            float s = std::abs(dz) > .02f ? (dz > 0 ? 1.f : -1.f) : 1.f; const float vorn = a.raum ? 1.2f : 1.3f, hinten = -1.5f;
            const bool nurB = !a.geht, nurA = !b.geht; if (nurB && ((s > 0 && a.pos->z + .56f > vorn) || (s < 0 && a.pos->z - .56f < hinten))) s = -s; if (nurA && ((s > 0 && b.pos->z - .56f < hinten) || (s < 0 && b.pos->z + .56f > vorn))) s = -s;
            float weg = std::min(soll - dz * s, 2.6f * dt); if (nurB) b.pos->z += s * weg; else if (nurA) a.pos->z -= s * weg; else { b.pos->z += s * weg * .5f; a.pos->z -= s * weg * .5f; }
            a.pos->z = std::clamp(a.pos->z, -1.75f, 1.4f); b.pos->z = std::clamp(b.pos->z, -1.75f, 1.4f);
        } else {
            if (std::abs(dx) >= .85f || std::abs(dz) >= .6f) continue; float weg = std::min(.86f - std::abs(dx), 2.2f * dt), ga = 1.02f - a.schwer, gb = 1.02f - b.schwer, sum = ga + gb;
            a.pos->x -= seite * weg * ga / sum; b.pos->x += seite * weg * gb / sum;
            for (K* q : { &a, &b }) if (q->raum) { const RaumInfo& i2 = raumInfo(Raum(q->raum)); q->pos->x = std::clamp(q->pos->x, i2.x0 + .5f, i2.x1 - .5f); }
        }
    }
}

// ---------------------------------------------------------------- Niemand kauft endlos
int Spiel::heuteGekauft(Wer w) const { return var.get(std::string("kh_") + profil(w).id); }
bool Spiel::mehrKauft(Wer w) const { return heuteGekauft(w) < (w == Wer::Sandmann || w == Wer::Juri ? 1 : 2); }
float Spiel::kaufLust(Wer w) const { return 1.f / (1.f + (w == Wer::Sandmann ? .30f : .05f) * float(var.get(std::string("kv_") + profil(w).id))); }
std::string Spiel::sattSatz(Wer w) const {
    static const char* T[9] = { "", "Heute hänge ich keins mehr auf. Der Hammer ist zu laut für die Nachbarn.", "Zwei am Tag reichen, sonst kann ich die Miete nicht zahlen.", "Für heute ist Schluss. Meine Wand ist voll.", "Kein Geld mehr für heute. Komm morgen wieder.", "Ich bin blank. Morgen vielleicht.", "Genug für heute. Sicherung will auch noch fressen.", "Ich nehme nur ein Bild am Tag. Wer alles kauft, sieht nichts mehr an.", "Mein Geld ist alle. Aber gucken darf ich, oder?" };
    return T[std::clamp(int(w), 1, 8)];
}

// ---------------------------------------------------------------- Das Brett am Mietshaus: jeden Tag drei neue Zettel
const std::vector<Vorlage>& vorlagen() {
    static const std::vector<Vorlage> V{
        { Wer::Nilay, "Ich brauche ein Schild für die Wäscherei. Blau, mit großen Flächen, damit man es von weitem sieht.", "blau>=0.35 flaechig>=0.35", 2200, "", 0 },
        { Wer::Tomek, "Mein Klo hat kein Fenster. Mal mir eins: grün und hell.", "gruen>=0.35 hell>=0.35", 1700, "", 0 },
        { Wer::Brzoska, "Meine Schwester wird 80. Ich möchte ihr etwas Gelbes schicken, etwas Ruhiges.", "gelb>=0.35 ruhig>=0.35", 1500, "", 0 },
        { Wer::Adomeit, "Die Hundehütte ist kahl. Sicherung mag Rot. Bitte auch sonst warme Farben.", "rot>=0.35 warm>=0.35", 1600, "", 0 },
        { Wer::Kiki, "Wir brauchen einen Zettel für die Party in Halle 9. Bunt und wild!!!", "bunt>=0.4 wild>=0.4", 1800, "", 0 },
        { Wer::Wuttke, "Am Kanal fällt nachts dauernd wer rein. Mal ein Warnbild. Hell gegen dunkel, mit Rot.", "kontrast>=0.4 rot>=0.3", 1900, "", 0 },
        { Wer::Juri, "Ich war noch nie am Meer. Kannst du mir eins malen? Blau, mit viel Platz. Ich habe lange gespart.", "blau>=0.35 leer>=0.3", 900, "", 0 },
        { Wer::Sandmann, "Für mein Büro. Kalte Farben, starker Kontrast. Pünktlich, bitte.", "kalt>=0.35 kontrast>=0.45", 4200, "", 0 },
        { Wer::Nilay, "Die Umkleide ist so kahl. Ein violettes Bild mit vielen Einzelheiten, bitte.", "violett>=0.35 detail>=0.35", 2100, "", 0 },
        { Wer::Tomek, "Der Kunde will ein Bild für seinen Laster. Orange und dunkel, sagt er.", "orange>=0.35 dunkel>=0.35", 2000, "", 0 },
        { Wer::Tomek, "Drei Radkappen wackeln. Komm zum Schrottplatz und zieh sie fest.", "", 800, "schrauben", 38.5f },
        { Wer::Nilay, "Das Fenster der Wäscherei ist blind vor Dampf. Wer putzt?", "", 700, "wischen", -8.f },
        { Wer::Brzoska, "Der Vorhang ist gerissen und meine Augen sind zu schlecht zum Nähen.", "", 600, "naehen", -30.f },
        { Wer::Adomeit, "Jemand hat alle Schlüsselmarken durcheinandergeworfen. Bitte nach Farbe sortieren.", "", 700, "sortieren", 27.5f },
        { Wer::Wuttke, "Ein Rohr am Kanal tropft. Schrauben nachziehen. Bar auf die Hand.", "", 1000, "schrauben", 64.f },
        { Wer::Kiki, "Mir sind drei Münzen in den Gully gefallen. Eine davon ist deine.", "", 500, "tasten", 57.5f },
        { Wer::Brzoska, "Suppentag im Hof! Wer schenkt aus, ohne zu kleckern?", "", 700, "giessen", -27.f },
        { Wer::Tomek, "Neue Kisten vom Hafen. Stapeln, aber gerade.", "", 900, "stapeln", 42.f },
        { Wer::Nilay, "Heute ist Sturm und die Leine hängt voll. Ich brauche jemanden mit schnellen Händen.", "", 800, "fangen", -10.f } };
    return V;
}
std::vector<int> Spiel::aushang() const {     // zwei Bilder und eine Arbeit, oder umgekehrt
    std::vector<int> r; uint32_t h = hashU(seed_ * 13u + uint32_t(tag) * 7919u); const int bilder = 10, arbeit = int(vorlagen().size()) - bilder, nb = tag % 2 ? 2 : 1;
    for (int i = 0, k = 0; k < 3 && i < 200; i++) { bool b = k < nb; int n = b ? int((h + uint32_t(i) * 7u) % uint32_t(bilder)) : bilder + int((h / 11u + uint32_t(i) * 5u) % uint32_t(arbeit)); const Vorlage& v = vorlagen()[size_t(n)];
        bool gut = std::find(r.begin(), r.end(), n) == r.end() && !(v.wer == Wer::Sandmann && tag < 6) && !(v.wer == Wer::Brzoska && (var.get("brzoska_weg") || var.get("brzoska_fort"))) && !(v.wer == Wer::Tomek && var.get("tomek_weg")); if (gut) { r.push_back(n); k++; } }
    return r;
}
int Spiel::lohnFuer(int n) const { return int(float(vorlagen()[size_t(n)].lohn) * (1.f + ruf / 120.f)) / 50 * 50; }
bool Spiel::nimmZettel(int n) {
    const Vorlage& v = vorlagen()[size_t(n)]; const bool bild = v.griff[0] == 0; if (var.get(bild ? "brett_bild" : "brett_job")) return false;
    var.set(bild ? "brett_bild" : "brett_job", n + 1); if (bild) var.set("brett_bis", tag + 2); var.set("zettel_" + std::to_string(n), tag); return true;
}
AuftragErgebnis Spiel::liefereBrett(int id) {
    Werk* b = werk(id); int n = var.get("brett_bild") - 1; if (!b || n < 0) return {}; const Vorlage& v = vorlagen()[size_t(n)]; auto e = pruefeAuftrag(b->g, leseWuensche(v.wunsch)); if (b->g.faul || b->g.kopie || b->g.leer) e.erfuellt = false; if (!e.erfuellt) return e;
    if (b->status == WerkStatus::Ausgelegt) for (int& s : auslageWerk) if (s == id) s = -1;
    int lohn = int(float(lohnFuer(n)) * (b->g.wert >= 60 ? 1.3f : b->g.wert >= 30 ? 1.f : .7f)) / 50 * 50; b->status = WerkStatus::Verkauft; b->an = int(v.wer); b->preisCent = lohn; gib(lohn); vertrauenPlus(v.wer, 6); ruf = std::min(100.f, ruf + 1.2f); var.set("brett_bild", 0); var.add("brett_fertig", 1);
    ereignisse.push_back({ Ereignis::Verkauft, "Auftrag vom Brett erledigt: " + euro(lohn), int(v.wer), lohn }); setzeVars(); return e;
}
void Spiel::jobFertig() {
    int n = var.get("brett_job") - 1; if (n < 0) return; const Vorlage& v = vorlagen()[size_t(n)]; int lohn = lohnFuer(n); gib(lohn); vertrauenPlus(v.wer, 5); stunde = std::min(24.5f, stunde + .8f); var.set("brett_job", 0); var.add("brett_fertig", 1); setzeVars();
    ereignisse.push_back({ Ereignis::Pfand, std::string(profil(v.wer).name) + " zahlt dir " + euro(lohn) + ".", int(v.wer), lohn });
}

// ---------------------------------------------------------------- Schnelles Portraet: 75 Sekunden, dann wird bezahlt
bool Spiel::magPortraet(Wer w) const { const Person& p = leute[int(w)]; return p.da && p.hoch <= 0 && phase() < 2 && !p.inSzene && p.modus == Person::Plan && kennt(w) && vertrauen(w) > -20 && var.get(std::string("pt_") + profil(w).id) != tag && var.get("pt_heute") < 3; }
int Spiel::portraetLohn(Wer w, const Gutachten& g) const {
    float q = .34f * std::min(1.f, float(g.striche) / 26.f) + .22f * std::min(1.f, float(g.farben) / 4.f) + .26f * std::min(1.f, g.bedeckt / .32f) + .18f * std::min(1.f, float(g.formen) / 5.f); if (g.leer) q = 0; if (g.kopie || g.gekritzel) q *= .4f;
    int voll = w == Wer::Sandmann ? 1800 : w == Wer::Juri ? 60 : 850; return int(float(voll) * q * (1.f + ruf / 130.f)) / 10 * 10;
}
void Spiel::portraetFertig(Wer w, int id, int lohn) {
    Werk* b = werk(id); if (!b) return; const std::string k = profil(w).id; b->status = WerkStatus::Verkauft; b->an = int(w); b->preisCent = lohn; var.set("pt_" + k, tag); var.add("pt_heute", 1); const bool gut = lohn * 10 >= portraetVoll(w) * 6, geht = lohn * 10 >= portraetVoll(w) * 3; vertrauenPlus(w, gut ? 5 : geht ? 2 : -1); ruf = std::min(100.f, ruf + (gut ? .8f : .3f));
    if (lohn > 0) { gib(lohn); ereignisse.push_back({ Ereignis::Verkauft, "Porträt für " + euro(lohn), int(w), lohn }); }
    if (geht && lieblingsfarbe(w) != ZUG_ANZAHL) farbFreude(w, b->g.zug[size_t(lieblingsfarbe(w))]);
    Person& p = leute[int(w)]; p.inSzene = false; p.blase = gut ? "Das bin wirklich ich! Sogar der Mund stimmt." : geht ? "Na ja. Die Farben kommen hin." : "Das soll ich sein? Da ist ja kaum was drauf."; p.blaseZeit = 6; p.miene = gut ? Miene::Staunen : geht ? Miene::Froh : Miene::Skeptisch; setzeVars();
}
int Spiel::portraetVoll(Wer w) const { return int(float(w == Wer::Sandmann ? 1800 : w == Wer::Juri ? 60 : 850) * (1.f + ruf / 130.f)); }

// ---------------------------------------------------------------- Leihbilder: haengen bei Leuten und bringen jeden Morgen etwas
Wer Spiel::wirt(Raum r) const { return r == Raum::Waschraum ? Wer::Nilay : r == Raum::Werkstatt ? Wer::Tomek : r == Raum::Pforte ? Wer::Adomeit : r == Raum::Halle9 ? Wer::Wuttke : r == Raum::Kaufhaus ? Wer::Ehmke : r == Raum::Stadt ? Wer::Vogt : Wer::Ich; }
int Spiel::leihZahl(Wer w) const { int n = 0; for (auto& b : werke) n += b.status == WerkStatus::Verliehen && b.an == int(w); return n; }
bool Spiel::leihe(Wer w, int id) {
    Werk* b = werk(id); if (!b || leihZahl(w) >= (w == Wer::Ehmke ? 4 : 2) || b->g.leer || b->g.faul || b->g.kopie || gefaellt(w, *b) < -.3f) return false; for (int& s : auslageWerk) if (s == id) s = -1;
    b->status = WerkStatus::Verliehen; b->an = int(w); b->preisCent = tag; setzeVars(); return true;       // preisCent merkt sich hier den Tag
}
void Spiel::holeLeihbilder(Wer w) { for (auto& b : werke) if (b.status == WerkStatus::Verliehen && b.an == int(w)) { b.status = WerkStatus::Eigen; b.an = -1; b.preisCent = 0; } setzeVars(); }
void Spiel::morgenGeld() {
    post.clear(); int sum = 0, alt = 0;
    for (auto& b : werke) if (b.status == WerkStatus::Verliehen) {
        int her = tag - b.preisCent; if (her > 6) { alt++; continue; } sum += std::max(20, wertFuer(Wer(b.an), b) * 9 / 100 / 10 * 10);
    }
    if (sum) { gib(sum); post.push_back("Deine Leihbilder haben " + euro(sum) + " gebracht."); } if (alt) post.push_back(alt == 1 ? "Ein Leihbild kennt jetzt jeder. Tausch es aus." : "Ein paar Leihbilder kennt jetzt jeder. Tausch sie aus.");
    if (auktionstag()) post.push_back("Heute ab 18 Uhr ist Versteigerung im Waschraum."); else if (tag > 1) post.push_back("Am Brett vor dem Mietshaus hängen neue Zettel.");
    if (var.get("brett_bild") && tag > var.get("brett_bis")) { int n = var.get("brett_bild") - 1; var.set("brett_bild", 0); vertrauenPlus(vorlagen()[size_t(n)].wer, -4); post.push_back("Der Auftrag vom Brett ist abgelaufen."); }
    var.set("brett_job", 0); var.set("pt_heute", 0);
    for (int i = 1; i <= int(Wer::Juri); i++) { std::string id = profil(Wer(i)).id; var.set("kh_" + id, 0); if (int v = var.get("kv_" + id)) var.set("kv_" + id, v - 1); }
}

// ---------------------------------------------------------------- Versteigerung im Waschraum
bool Spiel::auktionstag() const { return tag >= 4 && tag % 4 == 0; }
bool Spiel::auktionOffen() const { return auktionstag() && stunde >= 18 && stunde < 22 && var.get("aukt_tag") != tag; }
Auktion Spiel::auktionStart(int id) {
    versammle(Raum::Waschraum, false); ich.pos = { raumInfo(Raum::Waschraum).x0 + 1.4f, 0, .7f }; ich.yaw = 60; Auktion a; a.werk = id; const Werk* b = werk(id); if (!b) return a; var.set("aukt_tag", tag); Rng r(seed_ + uint32_t(tag * 91 + id));
    for (int i = 1; i <= int(Wer::Juri); i++) { const Person& p = leute[i]; if (!p.da || Raum(p.raum) != Raum::Waschraum || gefaellt(Wer(i), *b) < -.25f) continue; a.grenze[i] = std::min(int(float(wertFuer(Wer(i), *b)) * r.range(.85f, 1.25f)), profil(Wer(i)).budgetCent); }
    int best = 0; for (int i = 1; i < WER_ANZAHL; i++) if (i != int(Wer::Sandmann)) best = std::max(best, a.grenze[i]);
    if (int& g = a.grenze[int(Wer::Sandmann)]; best) g = std::min(g, int(float(best) * r.range(.8f, 1.5f))); else { best = g; }      // sie bietet mit, aber nicht mehr, als noetig ist
    a.gebot = std::max(50, best * 3 / 10 / 50 * 50); a.uhr = 1.6f;
    std::vector<int> da, weg; for (int i = 0; i < ZUG_ANZAHL; i++) (b->g.zug[size_t(i)] > .35f ? da : weg).push_back(i);
    for (int k = 0; k < 2 && !da.empty(); k++) { int q = r.i(int(da.size())); a.rede.push_back(da[size_t(q)]); da.erase(da.begin() + q); } while (a.rede.size() < 3 && !weg.empty()) { int q = r.i(int(weg.size())); a.rede.push_back(weg[size_t(q)]); weg.erase(weg.begin() + q); }
    std::swap(a.rede[0], a.rede[size_t(r.i(int(a.rede.size())))]); return a;
}
bool Spiel::auktionWeiter(Auktion& a, float dt) {      // wahr, wenn gerade etwas passiert ist
    if (a.ende || (a.uhr -= dt) > 0) return false; const int plus = a.gebot < 500 ? 50 : a.gebot < 2000 ? 100 : 300, next = a.wer ? a.gebot + plus : a.gebot; std::vector<int> k; for (int i = 1; i < WER_ANZAHL; i++) if (i != a.wer && a.grenze[i] >= next) k.push_back(i);
    if (!k.empty()) { a.gebot = next; a.wer = k[size_t(rng_.i(int(k.size())))]; a.hammer = 0; a.uhr = rng_.range(.9f, 1.6f); Person& p = leute[a.wer]; p.blase = euro(a.gebot) + "!"; p.blaseZeit = 1.5f; return true; }
    a.hammer++; a.uhr = 1.5f; if (a.hammer >= 3) { a.ende = true; if (a.wer) verkaufe(Wer(a.wer), a.werk, a.gebot); } return true;
}
std::string Spiel::auktionRede(Auktion& a, int zug) {
    const Werk* b = werk(a.werk); if (!b || a.ende) return ""; std::erase(a.rede, zug); a.hammer = 0; a.uhr = 1.8f;
    if (b->g.zug[size_t(zug)] <= .35f) { for (int& g : a.grenze) g = g * 9 / 10; return "Alle schauen auf das Bild. Das ist da gar nicht drauf. Jemand lacht."; }
    int auf = 0, ab = 0; for (int i = 1; i < WER_ANZAHL; i++) if (a.grenze[i]) { float s = profil(Wer(i)).geschmack[size_t(zug)]; if (s > .15f) { a.grenze[i] = std::min(profil(Wer(i)).budgetCent, int(float(a.grenze[i]) * (1.12f + .22f * s))); auf++; leute[i].miene = Miene::Staunen; } else if (s < -.15f) { a.grenze[i] = a.grenze[i] * 92 / 100; ab++; leute[i].miene = Miene::Skeptisch; } }
    return auf > ab ? "Das zieht. " + std::to_string(auf) + (auf == 1 ? " Person will" : " Leute wollen") + " jetzt mehr bieten." : ab > auf ? "Falsches Thema. Ein paar verschränken die Arme." : "Es wird kurz still. Mehr passiert nicht.";
}
