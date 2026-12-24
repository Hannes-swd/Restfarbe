// Malaufgaben: echte Flaechen in der Welt, die jemandem gehoeren. Was man malt, bleibt dort (Werk mit status Wand, an = 10 + Nummer).
#include "game/Spiel.h"

static std::string id(Wer w) { return profil(w).id; }
const std::vector<Malort>& malorte() {      // Mitte in Weltkoordinaten, Breite, Hoehe
    static const std::vector<Malort> M = {
        { Wer::Juri, 2, Raum::Hof, { 406.75f, 1.62f, -2.86f }, 1.75f, 1.12f, Papier::Packpapier, "Die Hofmauer bemalen", "Bemal für Juri die Mauer im Hinterhof (über der grünen Bank)", "gruen>=0.2" },
        { Wer::Nilay, 3, Raum::Waschraum, { 247.87f, .50f, -2.20f }, .90f, .94f, Papier::Schwarz, "Maschine sieben bemalen", "Bemal für Nilay die blaue Maschine im Waschraum", "bunt>=0.3" },
        { Wer::Brzoska, 3, Raum::Kueche, { 200.80f, 1.04f, -2.90f }, .86f, 2.0f, Papier::Weiss, "Die Küchentür bemalen", "Bemal für Frau Brzoska ihre weiße Küchentür", "gelb>=0.2" },
        { Wer::Tomek, 4, Raum::Strasse, { 53.35f, 1.08f, -2.80f }, 2.85f, 1.75f, Papier::Karton, "Den Zaun aus Türen bemalen", "Bemal für Tomek den Zaun aus alten Türen (Schrottplatz)", "orange>=0.2" },
        { Wer::Kiki, 5, Raum::Hof, { 402.95f, .58f, -2.02f }, 1.42f, .92f, Papier::Schwarz, "Die Mülltonnen bemalen", "Bemal für Kiki die zwei Mülltonnen im Hinterhof", "wild>=0.3" },
        { Wer::Adomeit, 5, Raum::Pforte, { 327.0f, .74f, -2.86f }, 1.40f, .80f, Papier::Schwarz, "Die Wand am Hundekorb bemalen", "Bemal für Herrn Adomeit die Wand am Hundekorb (Pförtnerhaus)", "rot>=0.2" },
        { Wer::Wuttke, 6, Raum::Strasse, { 76.0f, 1.90f, -2.86f }, 2.95f, 2.35f, Papier::Karton, "Das Tor von Halle 9 bemalen", "Bemal für Herrn Wuttke das Tor mit der großen 9", "blau>=0.2" },
        { Wer::Sandmann, 7, Raum::Strasse, { 82.85f, 4.15f, -3.62f }, 4.9f, 2.32f, Papier::Weiss, "Das große Schild übermalen", "Übermal für Frau Sandmann das große Schild an der Ausfahrt", "warm>=0.25" },
        // Zwei Leute, eine Wand
        { Wer::Juri, 3, Raum::Strasse, { 84.42f, 1.02f, -2.89f }, 1.9f, 1.5f, Papier::Packpapier, "Den Bauzaun bemalen", "Bemal den Bauzaun rechts unter dem großen Schild", "gruen>=0.2", Wer::Sandmann, "ruhig>=0.6", "Juri: ein grüner Drache.   Frau Sandmann: ruhig, nichts Wildes.", "Den Bauzaun neu bemalen" },
        { Wer::Nilay, 4, Raum::Strasse, { 3.45f, 4.14f, -3.22f }, 4.0f, 2.0f, Papier::Karton, "Die alte Werbung bemalen", "Bemal die alte Werbung über dem Kleiderladen", "rot>=0.2", Wer::Adomeit, "leer>=0.1", "Nilay: rot.   Herr Adomeit: Die alte Schrift soll man noch lesen, also viel frei lassen.", "Die alte Werbung neu bemalen" },
        { Wer::Kiki, 5, Raum::Strasse, { 71.50f, 1.90f, -3.07f }, 3.7f, 2.9f, Papier::Schwarz, "Den halben Reiher bemalen", "Bemal die Wand mit Kikis halbem Vogel (neben dem Tor mit der 9)", "wild>=0.28", Wer::Wuttke, "blau>=0.25", "Kiki: wild.   Herr Wuttke: blau.", "Die Wand mit dem Vogel neu bemalen" } };
    return M;
}
Rahmen malRahmen(int i) {
    const Malort& o = malorte()[size_t(i)]; Rahmen r; const vec3 U(o.b * .5f, 0, 0), V(0, o.h * .5f, 0); r.ecke[0] = o.m - U + V; r.ecke[1] = o.m + U + V; r.ecke[2] = o.m + U - V; r.ecke[3] = o.m - U - V; r.normale = { 0, 0, 1 }; return r;
}
vec4 malFeld(int i, int w, int h) {         // der Teil der Leinwand mit den Massen der Flaeche: x, y, Breite, Hoehe
    const Malort& o = malorte()[size_t(i)]; float b = float(w), k = b * o.h / o.b; if (k > float(h)) { k = float(h); b = k * o.b / o.h; } return { (float(w) - b) * .5f, (float(h) - k) * .5f, b, k };
}

static std::string sk(int i) { return "st" + std::to_string(i - MAL_EINZEL); }      // st<k>_a, st<k>_b: 1 angehoert, 2 versprochen
int Spiel::streitOffen() const {            // Nummer des Malorts, um den gerade gestritten wird, oder -1
    auto da = [&](Wer w) { return kennt(w) && !gegangen(w) && !verletzt(w) && !(w == Wer::Tomek && var.get("tomek_weg")); };
    for (int runde = 0; runde < 2; runde++) for (int i = MAL_EINZEL; i < int(malorte().size()); i++) {
        const Malort& o = malorte()[size_t(i)]; const std::string s = sk(i); const int st = var.get(s); if (st >= 2 || !da(o.wer) || !da(o.gegen)) continue; if (runde == 0) { if (st == 1) return i; continue; }
        if (kapitel() >= o.ab && vertrauen(o.wer) >= 8 && vertrauen(o.gegen) >= 5 && tag >= var.get("st_tag") + 4 && tag >= var.get("mal_tag") + 2) return i;
    }
    return -1;
}
std::string Spiel::streitKnoten(Wer w) const {
    if (const int i = streitOffen(); i >= 0) { const Malort& o = malorte()[size_t(i)]; const std::string s = sk(i); if (w == o.wer && !var.get(s + "_a")) return s + "_erst"; if (w == o.gegen && var.get(s + "_a") && !var.get(s + "_b")) return s + "_zweit"; }
    for (int i = MAL_EINZEL; i < int(malorte().size()); i++) { const Malort& o = malorte()[size_t(i)]; const std::string s = sk(i); if (var.get(s) != 2 || var.get(s + "_wann") >= tag) continue; if (w == o.wer && !var.get(s + "_da_a")) return s + "_da_a"; if (w == o.gegen && !var.get(s + "_da_b")) return s + "_da_b"; }
    return "";
}
int Spiel::malAufgabe() const {             // immer nur eine offene Bitte: Nummer oder -1
    int n = 0; for (auto& o : malorte()) { if (n >= MAL_EINZEL) break; if (var.get("mal_" + id(o.wer)) == 1) return n; n++; }
    if (var.get("mal_tag") && tag < var.get("mal_tag") + 2 + int(hashU(seed_ + uint32_t(var.get("mal_tag")) * 61u) % 3u)) return -1; if (streitOffen() >= 0) return -1;      // zwei bis vier Tage Luft
    n = 0; for (auto& o : malorte()) { if (n >= MAL_EINZEL) break; if (!var.get("mal_" + id(o.wer)) && kapitel() >= o.ab && kennt(o.wer) && vertrauen(o.wer) >= 12 && !gegangen(o.wer) && !verletzt(o.wer) && var.get("mal_tag") != tag) return n; n++; }
    return -1;
}
std::string Spiel::malText() const {
    const int i = malAufgabe(); const bool laeuft = i >= 0 && var.get("mal_" + id(malorte()[size_t(i)].wer)) == 1;
    if (const int q = streitOffen(); q >= 0 && !laeuft) { const Malort& o = malorte()[size_t(q)]; const std::string s = sk(q); return !var.get(s + "_a") ? std::string("Rede mit ") + profil(o.wer).name + ": Es geht um eine Wand" : !var.get(s + "_b") ? std::string("Hör dir auch ") + (o.gegen == Wer::Adomeit || o.gegen == Wer::Wuttke ? "Herrn " : "") + (o.gegen == Wer::Adomeit ? "Adomeit" : o.gegen == Wer::Wuttke ? "Wuttke" : profil(o.gegen).name) + " an, bevor du malst" : o.ziel; }
    if (i < 0) { const int kh = var.get("kh"); auto z = [&](const char* k, int soll) { return std::to_string(std::min(soll, var.get(k))) + " von " + std::to_string(soll); }; if (kh == 1) return "Innenstadt: Rede mit Herrn Vogt über das Kaufhaus"; if (kh == 2) return var.get("kf_bilder") >= 3 && var.get("kf_hilfe") >= 2 ? "Kaufhaus: Alles ist bereit. Rede mit Frau Ehmke" : "Kaufhaus: " + z("kf_bilder", 3) + " Bildern hängen, " + z("kf_hilfe", 2) + " Helfern (Pohl, Quint, Mara)"; if (kh == 3) return "Kaufhaus: Ab 17 Uhr beginnt die Nacht der Fenster"; return ""; } const Malort& o = malorte()[size_t(i)]; return var.get("mal_" + id(o.wer)) == 1 ? o.ziel : std::string("Rede mit ") + profil(o.wer).name + ": eine Bitte an dich";
}
std::string Spiel::malKnoten(Wer w) const { // was diese Person gerade zum Malen sagen will, leer = nichts
    const Person& p = leute[int(w)]; if (p.inSzene || p.hoch > 0 || p.modus != Person::Plan) return ""; const std::string n = id(w); const int st = var.get("mal_" + n);
    if (st == 2 && var.get("erlebt_" + n) != tag && var.get("mal_tag_" + n) < tag && var.get("mal_gut_" + n) > 0) return "danach_" + n;
    if (const int i = malAufgabe(); st == 0 && i >= 0 && malorte()[size_t(i)].wer == w && var.get("mal_nein_" + n) != tag) return "bitte_" + n; return streitKnoten(w);
}
void Spiel::malTaten(std::vector<Moeglich>& m, int wer) const {
    if (wer > 0) { const std::string k = malKnoten(Wer(wer)); if (!k.empty() && (k.rfind("danach_", 0) || (lust(Wer(wer)) == Lust::Bitte && extraRoh(Wer(wer)) < 0))) m.insert(m.begin(), { Tat::MalRede, wer, k[0] == 'b' ? "Hat eine Bitte an dich" : k.find("_erst") != k.npos || k.find("_zweit") != k.npos ? "Über die Wand reden" : "Will dir etwas erzählen" }); return; }
    int n = 0; for (auto& o : malorte()) { const int st = n < MAL_EINZEL ? var.get("mal_" + id(o.wer)) : var.get(sk(n)) == 2 ? 2 : n == streitOffen() && var.get(sk(n) + "_a") && var.get(sk(n) + "_b") ? 1 : 0; if (st && raum() == o.raum && std::abs(ich.pos.x - o.m.x) < std::max(1.1f, o.b * .5f)) { if (st == 1) m.insert(m.begin(), { Tat::Malort, n, o.tat }); else m.push_back({ Tat::Malort, n, o.neu }); } n++; }
}
void wandBild(Werk& b, const Leinwand& l, vec4 f) {
    const float k = std::min(1.f, 720.f / std::max(f.z, f.w)); b.w = std::max(1, int(f.z * k)); b.h = std::max(1, int(f.w * k)); b.rgba.assign(size_t(b.w) * b.h * 4, 255);
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {      // nur die Farbe zaehlt, wo keine liegt, schaut die Wand durch (Rosa 255 0 255 heisst leer)
        const int x0 = int(f.x + float(x) / k), y0 = int(f.y + float(y) / k), x1 = std::max(x0 + 1, int(f.x + float(x + 1) / k)), y1 = std::max(y0 + 1, int(f.y + float(y + 1) / k)); int s[3]{}, an = 0, alle = 0;
        for (int v = y0; v < std::min(y1, l.h()); v++) for (int u = x0; u < std::min(x1, l.w()); u++) { alle++; if (l.farbeAuf(u, v) < .10f) continue; const uint8_t* q = &l.rgba()[(size_t(v) * l.w() + u) * 4]; for (int c = 0; c < 3; c++) s[c] += q[c]; an++; }
        uint8_t* d = &b.rgba[(size_t(y) * b.w + x) * 4]; if (an * 2 >= std::max(1, alle)) for (int c = 0; c < 3; c++) d[c] = uint8_t(s[c] / an); else { d[0] = 255; d[1] = 0; d[2] = 255; }
    }
}
int Spiel::malortFertig(int i, const Leinwand& l) {
    const Malort& o = malorte()[size_t(i)]; const bool streit = i >= MAL_EINZEL; const std::string n = id(o.wer); papier[int(l.papier())]++; const int wid = fertig(l, streit ? "Zwei Leute, eine Wand" : std::string("Für ") + profil(o.wer).name); Werk* b = werk(wid); if (!b) return -1;
    for (auto& w : werke) if (w.status == WerkStatus::Wand && w.an == 10 + i) { w.status = WerkStatus::Verloren; w.an = -1; }       // liegt jetzt unter der neuen Farbe
    const vec4 f = malFeld(i, l.w(), l.h()); wandBild(*b, l, f);
    erlebnis("wand", wid); b->status = WerkStatus::Wand; b->an = 10 + i; const float anteil = std::sqrt(f.z * f.w / float(l.w() * l.h()));      // schmale Flaechen haben weniger Platz fuer Punkte
    const int gut = b->g.striche < 5 || b->g.wert < (streit ? 9 : 14) * anteil ? 0 : b->g.wert < 48 * anteil ? 1 : 2, passt = pruefeAuftrag(b->g, leseWuensche(o.wunsch)).erfuellt; const bool neu = streit ? var.get(sk(i)) != 2 : var.get("mal_" + n) == 1;
    if (streit) {
        size_t frei = 0; for (size_t q = 0; q < b->rgba.size(); q += 4) frei += b->rgba[q] == 255 && b->rgba[q + 1] == 0 && b->rgba[q + 2] == 255; const float luft = float(frei) * 4.f / float(std::max<size_t>(1, b->rgba.size()));
        const std::string s = sk(i); const bool ok[2] = { gut > 0 && passt, gut > 0 && (o.gegen == Wer::Adomeit ? luft > .42f && luft < .97f : pruefeAuftrag(b->g, leseWuensche(o.wunsch2)).erfuellt) };
        for (int q = 0; q < 2; q++) {      // wer bekommt, was er wollte? Ein gebrochenes Versprechen wiegt schwerer
            const Wer w = q ? o.gegen : o.wer; const std::string okk = q ? "_ok_b" : "_ok_a"; const bool vor = var.get(s + okk) != 0, wort = var.get(s + (q ? "_b" : "_a")) == 2;
            if (neu) vertrauenPlus(w, ok[q] ? (ok[1 - q] ? 11 : 8) : wort ? -12 : -4); else if (ok[q] != vor) { vertrauenPlus(w, ok[q] ? 6 : -6); ereignisse.push_back({ Ereignis::Hinweis, std::string(profil(w).name) + (ok[q] ? " mag die Wand jetzt lieber." : " fand die alte Wand besser."), int(w), 0 }); }
            var.set(s + okk, ok[q]);
        }
        var.set(s + "_gut", gut); if (neu) { var.set(s, 2); var.set(s + "_wann", tag); var.set("st_tag", tag); ruf = std::min(100.f, ruf + (ok[0] && ok[1] ? 7.f : ok[0] || ok[1] ? 4.f : 1.f)); if (i == MAL_EINZEL + 2 && var.get("bz_0") < 2) var.add("bz_h_0", ok[0] && ok[1] ? 1 : -1); }
    } else {
    var.set("mal_gut", gut); var.set("mal_passt", passt); var.set("mal_gut_" + n, gut); if (neu) { var.set("mal_" + n, 2); var.set("mal_tag_" + n, tag); var.set("mal_tag", tag); ruf = std::min(100.f, ruf + 2.f + 2.f * float(gut)); }
    }
    stunde = std::min(24.5f, stunde + 1.f); setzeVars(); if (!neu) return wid;
    Person& p = leute[int(o.wer)]; szeneFertig(); p.modus = Person::Plan; p.da = p.inSzene = true; p.raum = int(raum()); p.hoch = 0; const bool drin = o.raum != Raum::Strasse; const RaumInfo& ri = raumInfo(o.raum); auto rand = [&](float x) { return drin ? std::clamp(x, ri.x0 + .05f, ri.x1 - .05f) : x; };      // links und rechts daneben, damit man das Bild sieht
    ich.pos = { rand(o.m.x - o.b * .5f - .55f), 0, -.6f }; ich.yaw = 40; p.pos = { rand(o.m.x + o.b * .5f + .55f), 0, -.6f }; p.yaw = -40; p.tun = Tun::Stehen; p.blase.clear();
    if (gut > 0) for (Wer w : { o.gegen, o.wer }) if (const Zug lf = lieblingsfarbe(w); w != Wer::Ich && lf != ZUG_ANZAHL) farbFreude(w, b->g.zug[size_t(lf)]);
    if (streit) { Person& g = leute[int(o.gegen)]; g.modus = Person::Plan; g.da = g.inSzene = true; g.raum = int(raum()); g.hoch = 0; g.pos = p.pos + vec3(1.15f, 0, .1f); g.yaw = -40; g.tun = Tun::Stehen; g.blase.clear(); }
    return wid;
}
