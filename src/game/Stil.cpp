// Woran man deine Bilder erkennt. Gemessen an dem, was du wirklich gemalt hast, nichts davon ist eingestellt.
#include "game/Spiel.h"

static bool zaehlt(const Werk& w) { return !w.g.leer && !w.g.faul && !w.g.gekritzel && !w.g.kopie; }
Stil Spiel::stil() const {
    Stil s; float m[ZUG_ANZAHL]{}, q[ZUG_ANZAHL]{}; int n = 0;
    for (auto it = werke.rbegin(); it != werke.rend() && n < 10; ++it) if (zaehlt(*it) && !(it->status == WerkStatus::Wand && it->an >= SCHUELER && it->an < 1000)) { for (size_t i = 0; i < ZUG_ANZAHL; i++) { m[i] += it->g.zug[i]; q[i] += it->g.zug[i] * it->g.zug[i]; } n++; }
    s.zahl = n; if (n < 4) return s; float p[2]{}; auto gleich = [](int a, int b) { static const int G[][2] = { { Z_dunkel, Z_hell }, { Z_ruhig, Z_wild }, { Z_warm, Z_kalt }, { Z_warm, Z_rot }, { Z_warm, Z_orange }, { Z_warm, Z_gelb }, { Z_kalt, Z_blau }, { Z_leer, Z_detail }, { Z_ruhig, Z_leer }, { Z_ruhig, Z_flaechig } }; for (auto& g : G) if ((a == g[0] && b == g[1]) || (a == g[1] && b == g[0])) return true; return false; };
    for (int k = 0; k < 2; k++) for (int i = 0; i < ZUG_ANZAHL; i++) {
        if (i == Z_symmetrie || (k == 1 && (i == s.a || gleich(i, s.a)))) continue; const float d = m[i] / float(n), streu = std::sqrt(std::max(0.f, q[i] / float(n) - d * d)); const float w = (d - .28f) * (i >= Z_rot && i <= Z_violett ? 1.25f : 1.f) - streu * .55f;
        if (w > p[k] + .04f) { p[k] = w; (k ? s.b : s.a) = i; if (!k) s.staerke = clamp01(w / .42f); s.m[k] = d; }
    }
    return s;
}
float Spiel::stilPasst(const Werk& b, const Stil& s) const {
    if (s.a < 0 || !zaehlt(b)) return 0; const float x = clamp01(b.g.zug[size_t(s.a)] / std::max(.05f, s.m[0])), y = s.b >= 0 ? clamp01(b.g.zug[size_t(s.b)] / std::max(.05f, s.m[1])) : x; return clamp01((x * .65f + y * .35f - .35f) / .55f);
}
std::string Spiel::stilWort() const { const Stil s = stil(); static const char* W[ZUG_ANZAHL] = { "dunkel", "hell", "bunt", "ruhig", "wild", "warm", "kalt", "voller Kleinigkeiten", "mit viel Platz", "in großen Flächen", "rot", "orange", "gelb", "grün", "blau", "violett", "gleichmäßig", "hart hell gegen dunkel" }; return s.a < 0 ? "ganz eigen" : std::string(W[s.a]) + (s.b >= 0 ? std::string(" und ") + W[s.b] : ""); }

void Spiel::stilMorgen() {      // ein Kind malt dich nach, spaeter tut es noch jemand
    const Stil s = stil(); const bool da = s.staerke > .30f; var.set("stil_da", da); if (!da) return;
    if (!var.get("kiki_kopie") && tag >= 6 && kennt(Wer::Kiki) && vertrauen(Wer::Kiki) >= 10 && !gegangen(Wer::Kiki)) var.set("kiki_kopie", tag);
    if (!var.get("faelschung") && var.get("war_stadt") && ruf >= 25) var.set("faelschung", tag);
}
void Spiel::stilGruss(int i) {      // einmal am Tag erkennt dich jemand an deinen Bildern
    Person& p = leute[i]; const Wer w = Wer(i); if (ruf < 9 || var.get("stil_gruss") == tag || !var.get("stil_da") || !kennt(w) || !p.da || p.inSzene || p.modus != Person::Plan || !p.blase.empty() || ich.versteckt || p.raum != int(raum()) || std::abs(p.pos.x - ich.pos.x) > 2.8f || vertrauen(w) < 5 || hashU(seed_ + uint32_t(tag * 31 + i * 7)) % 3u) return;
    static const char* T[] = { "", "Bei der Frau Klein hängt ein Bild. {}. Ich hab gleich gesagt: Das ist von Ihnen!", "Ich hab eins von dir gesehen, von ganz weit weg! {}. Das macht sonst keiner!", "Bild gesehen. {}. War deins.", "An der Haltestelle hing etwas. {}. Kein Name drauf. Das war von Ihnen.", "{}. Klar, dass das von dir war. Ich seh das sofort.", "Ein Bild im Schaukasten. {}. Die Kollegin hat gebellt. Sie kennt Ihren Strich.", "Ich habe Ihre Arbeit unter elf Bildern erkannt. {}.", "Ich weiß immer, welche von dir sind! {}!", "", "Drei Leute haben heute gefragt, von wem das ist. {}. Ich habe Ihren Namen genannt.", "In meiner Bahn hat jemand eins von dir getragen. {}!", "{}. Ja. Das kann ich inzwischen auswendig.", "{}. Ich erkenn deins schneller als meins. Nervig.", "Im Aufzug hat jemand von Ihnen geredet. {}, hieß es." };
    std::string t = T[std::min(i, 14)], z = stilWort(); if (!z.empty()) { z = (z[0] == 'g' && z.rfind("ganz", 0) == 0 ? "Ganz" + z.substr(4) : std::string(1, char(std::toupper(uint8_t(z[0])))) + z.substr(1)); } if (size_t q = t.find("{}"); q != std::string::npos) t.replace(q, 2, z);
    var.set("stil_gruss", tag); p.blase = t; p.blaseZeit = 7.5f; p.miene = Miene::Froh; ruf = std::min(100.f, ruf + .4f);
}
