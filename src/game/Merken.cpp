// Was man sich ueber Leute merken kann: Lieblingsfarbe, eine Kleinigkeit, ein besonderer Tag. Fragen und Antworten stehen in data/dialoge/leben.txt.
#include "game/Spiel.h"

struct Merk { Wer wer; Zug farbe[3]; const char* name[3]; const char* tag; const char* hinweis; };
static const Merk M[] = {
    { Wer::Juri, { Z_orange, Z_blau, Z_violett }, { "Orange", "Blau", "Violett" }, "Zum Geburtstag gratulieren", "Guck mal, %s! Das ist die beste von allen!" },
    { Wer::Brzoska, { Z_gelb, Z_gruen, Z_violett }, { "Gelb", "Grün", "Violett" }, "An den Hochzeitstag denken", "Schönes %s da drüben. So eines hatte ich mal." },
    { Wer::Nilay, { Z_rot, Z_orange, Z_blau }, { "Rot", "Orange", "Blau" }, "Zum Geburtstag gratulieren", "Das %s da macht mich richtig wach!" },
    { Wer::Tomek, { Z_gruen, Z_rot, Z_gelb }, { "Grün", "Rot", "Gelb" }, "An seinen Ankunftstag denken", "%s. Gute Farbe. Hält." },
    { Wer::Wuttke, { Z_violett, Z_gelb, Z_gruen }, { "Violett", "Gelb", "Grün" }, "Zum Dienstjubiläum gratulieren", "%s. Vorschriftsmäßig schön." },
    { Wer::Kiki, { Z_rot, Z_blau, Z_orange }, { "Rot", "Blau", "Orange" }, "An ihren Sprühtag denken", "Boah, dieses %s. Sowas brauch ich als Dose." },
    { Wer::Adomeit, { Z_blau, Z_gruen, Z_rot }, { "Blau", "Grün", "Rot" }, "Dem Hund gratulieren", "Das %s da. Da guckt sogar der Hund hin." },
    { Wer::Sandmann, { Z_violett, Z_gelb, Z_orange }, { "Violett", "Gelb", "Orange" }, "Zum Geburtstag gratulieren", "Dieses %s ist unvernünftig. Es gefällt mir." },
};
static const Merk* merk(Wer w) { for (auto& m : M) if (m.wer == w) return &m; return nullptr; }
static std::string id(Wer w) { return profil(w).id; }

void Spiel::merkStart() {       // je Durchgang anders, im selben Spielstand immer gleich
    for (auto& m : M) { const std::string n = id(m.wer); const uint32_t h = hashU(seed_ * 41u + uint32_t(m.wer) * 613u); var.set("lf_" + n, 1 + int(h % 3u)); var.set("lk_" + n, 1 + int((h >> 6) % 3u)); var.set("gi_" + n, 3 + int((h >> 12) % 3u)); }
    const uint32_t h = hashU(seed_ * 7u + 99u); var.set("mk_losung", 1 + int(h % 3u)); var.set("mk_einkauf", 1 + int((h >> 5) % 3u)); var.set("mk_versteck", 1 + int((h >> 10) % 3u));
}
void Spiel::merkMorgen() {      // nur an manchen Tagen hat jemand Lust auf eine Frage
    merkStart();
    for (auto& m : M) { const std::string n = id(m.wer); const int offen = !var.get("fw_" + n) + !var.get("kw_" + n) + !var.get("gb_" + n); const uint32_t h = hashU(seed_ * 13u + uint32_t(tag) * 389u + uint32_t(m.wer) * 57u) % 12u; var.set("laune_" + n, h < 4 && offen ? 1 : h > 8 ? 2 : 0); }
}
void Spiel::merkNach(Wer w) {   // nach einer Frage: wann war das?
    if (!merk(w)) return; const std::string n = id(w); int zahl = 0;
    for (const char* k : { "fw", "kw", "gb" }) { const std::string v = std::string(k) + "_" + n, t = std::string(k) + "t_" + n; if (!var.get(v)) continue; zahl++; if (!var.get(t)) var.set(t, tag); }
    var.set("fr_n_" + n, zahl); if (var.get("gb_" + n) && !var.get("geb_" + n)) var.set("geb_" + n, tag + var.get("gi_" + n));
}
Zug Spiel::lieblingsfarbe(Wer w) const { const Merk* m = merk(w); return m ? m->farbe[std::clamp(var.get("lf_" + id(w)), 1, 3) - 1] : ZUG_ANZAHL; }
void Spiel::farbFreude(Wer w, float anteil) {
    if (!merk(w) || anteil < .3f || !kennt(w) || gegangen(w) || var.get("ff_" + id(w)) == tag) return;
    const bool gewusst = var.get("fw_" + id(w)) != 0; var.set("ff_" + id(w), tag); vertrauenPlus(w, gewusst ? 9 : 5); if (gewusst) var.add("gemerkt", 1); freude = int(w);
    ereignisse.push_back({ Ereignis::Hinweis, std::string(gewusst ? "Du hast dran gedacht! " : "Glückstreffer! ") + profil(w).name + " bekommt die Lieblingsfarbe.", int(w), 0 });
}
void Spiel::farbFreude(Wer w, const std::vector<Tupfer>& t) {
    const Zug z = lieblingsfarbe(w); if (t.empty() || z == ZUG_ANZAHL) return; float da = 0, alle = 0;
    for (auto& q : t) {
        const float hoch = std::max({ q.f.r, q.f.g, q.f.b }), tief = std::min({ q.f.r, q.f.g, q.f.b }), s = hoch - tief, g = q.r * q.r; alle += g; if (s < .15f) continue;
        float h = hoch == q.f.r ? (q.f.g - q.f.b) / s : hoch == q.f.g ? 2.f + (q.f.b - q.f.r) / s : 4.f + (q.f.r - q.f.g) / s; h *= 60.f; if (h < 0) h += 360.f;
        const Zug f = h < 14 || h >= 335 ? Z_rot : h < 40 ? Z_orange : h < 68 ? Z_gelb : h < 175 ? Z_gruen : h < 252 ? Z_blau : Z_violett; if (f == z) da += g;
    }
    farbFreude(w, da / std::max(alle, 1e-6f));
}
void Spiel::merkGruss(int i) {  // wer gut aufpasst, hoert die Lieblingsfarbe auch ohne zu fragen
    Person& p = leute[i]; const Merk* m = merk(Wer(i)); if (!m || !p.da || p.inSzene || p.modus != Person::Plan || !p.blase.empty() || ich.versteckt || p.raum != int(raum()) || std::abs(p.pos.x - ich.pos.x) > 2.8f || !kennt(m->wer)) return;
    const std::string n = "mh_" + id(m->wer); if (var.get("mh_tag") == tag || (var.get(n) && tag - var.get(n) < 7) || hashU(seed_ + uint32_t(tag * 53 + i * 11)) % 4u) return;
    char b[200]; std::snprintf(b, sizeof b, m->hinweis, m->name[std::clamp(var.get("lf_" + id(m->wer)), 1, 3) - 1]); var.set(n, tag); var.set("mh_tag", tag); p.blase = b; p.blaseZeit = 6.5f; p.miene = Miene::Froh;
}
void Spiel::merkTaten(std::vector<Moeglich>& m, int wer) const {      // der Tag steht nirgends: man muss ihn wissen
    const Merk* k = merk(Wer(wer)); if (!k || gegangen(k->wer)) return; const std::string n = id(k->wer);
    if (const int g = var.get("geb_" + n); g > 0 && tag <= g && tag > var.get("gbt_" + n) && !var.get("gr_" + n) && var.get("gv_" + n) != tag) m.push_back({ Tat::Gratulieren, wer, k->tag });
}
std::string Spiel::gratuliere(Wer w) { const std::string n = id(w); var.set("gv_" + n, tag); if (tag == var.get("geb_" + n)) { var.set("gr_" + n, 1); return "tag_ja_" + n; } vertrauenPlus(w, -1); return "tag_nein_" + n; }
