// Prueft das Dialogsystem und alle Gespraeche in data/dialoge.
//   dialog_test                     alles pruefen, Rueckgabe 1 bei Fehlern
//   dialog_test --lesen brzoska 5   fuenf zufaellige Gespraeche als Text (dritte Zahl: Startwert)
//   dialog_test --leben brzoska 7   ein ganzer Spielverlauf, nur diese Person als Text (Zahl: Startwert)
#include "core/Sprache.h"
#include "game/Dialog.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <windows.h>

namespace fs = std::filesystem;
static const std::vector<std::string> PERSONEN{ "brzoska", "nilay", "tomek", "wuttke", "kiki", "adomeit", "sandmann", "juri", "vogt", "quint", "pohl", "mara", "ehmke" };
static const std::vector<const char*> EXTRA{ "erzaehler", "geschichte", "szenen", "naehe", "schluss", "malen", "leben", "neues" };
static bool ist_extra(const std::string& p) { return std::find(EXTRA.begin(), EXTRA.end(), p) != EXTRA.end(); }
static int fehlerZahl = 0;
static void pruef(bool gut, const std::string& was) { if (!gut) { ++fehlerZahl; logLine("FEHLER: " + was); } }

// ---------------------------------------------------------------- Dateien nochmal unabhaengig lesen
struct Datei {
    std::vector<std::string> knoten; int zeilen = 0, wahlen = 0, sprueche = 0; size_t woerter = 0;
};
static std::map<std::string, Datei> dateien;
static size_t zeichen(const std::string& s) { size_t n = 0; for (char c : s) n += (uint8_t(c) & 0xC0) != 0x80; return n; }
static std::map<std::string, std::set<int>> grenzwerte;       // Variable -> Zahlen, mit denen sie verglichen wird
static size_t zaehleWoerter(const std::string& s) { size_t n = 0; bool in = false; for (char c : s) { bool l = c == ' '; if (!l && !in) ++n; in = !l; } return n; }
static void sammleBedingung(const std::string& b) {
    std::string letzte;
    for (size_t i = 0; i < b.size();) {
        char c = b[i];
        if (std::isalpha(uint8_t(c)) || c == '_') { size_t a = i; while (i < b.size() && (std::isalnum(uint8_t(b[i])) || b[i] == '_' || b[i] == '.')) ++i; letzte = b.substr(a, i - a); grenzwerte[letzte].insert(1); }
        else if (std::isdigit(uint8_t(c))) { int z = std::atoi(b.c_str() + i); if (i && b[i - 1] == '-') z = -z; while (i < b.size() && std::isdigit(uint8_t(b[i]))) ++i; if (!letzte.empty()) for (int e = -1; e <= 1; ++e) grenzwerte[letzte].insert(z + e); }
        else ++i;
    }
}
static void lesDatei(const std::string& p) {
    Datei& d = dateien[p]; std::string text = readText(dataPath("data/dialoge/" + p + ".txt")); bool spruch = false;
    for (size_t a = 0; a < text.size();) {
        size_t e = text.find('\n', a); if (e == std::string::npos) e = text.size();
        std::string s = text.substr(a, e - a); a = e + 1;
        size_t v = s.find_first_not_of(" \t"); if (v == std::string::npos || s[v] == '#' || s[v] == '@' || s[v] == '!') continue;
        s = s.substr(v);
        if (s.rfind("== ", 0) == 0) { d.knoten.push_back(s.substr(3)); spruch = false; continue; }
        if (s.rfind("%%", 0) == 0) { spruch = true; continue; }
        if (spruch) { ++d.sprueche; d.woerter += zaehleWoerter(s); continue; }
        if (s.rfind("wenn ", 0) == 0) { sammleBedingung(s.substr(5, s.find("->") - 5)); continue; }
        bool wahl = s[0] == '*'; if (wahl) s = s.substr(std::min(s.size(), size_t(2)));
        if (!s.empty() && s[0] == '{') { size_t z = s.find('}'); sammleBedingung(s.substr(1, z - 1)); s = s.substr(std::min(s.size(), z + 2)); }
        size_t dp = !wahl && std::isalpha(uint8_t(s.empty() ? ' ' : s[0])) ? s.find(": ") : std::string::npos;
        if (zeichen(dp == std::string::npos ? s : s.substr(dp + 2)) > 185) pruef(false, p + ": Zeile laenger als 185 Zeichen: " + s.substr(0, 60));
        if (wahl) { ++d.wahlen; d.woerter += zaehleWoerter(s); }
        else if (!s.empty() && std::isalpha(uint8_t(s[0])) && s.find(':') != std::string::npos) { ++d.zeilen; d.woerter += zaehleWoerter(s) - 1; }
    }
}

// Jeder Text, den man in einem Gespräch sieht, braucht eine englische Zeile in data/sprache/englisch.txt
static void testEnglisch(const std::string& p) {
    std::string text = readText(dataPath("data/dialoge/" + p + ".txt")); bool spruch = false; int fehlt = 0;
    auto da = [&](std::string t) { size_t a = t.find_first_not_of(" \t\r"), b = t.find_last_not_of(" \t\r"); if (a == std::string::npos) return; t = t.substr(a, b - a + 1);
        if (!uebersetzt(t)) { ++fehlt; pruef(false, p + ": ohne englischen Text: " + t); } };
    for (size_t a = 0; a < text.size();) {
        size_t e = text.find('\n', a); if (e == std::string::npos) e = text.size();
        std::string s = text.substr(a, e - a); a = e + 1; size_t v = s.find_first_not_of(" \t\r"); if (v == std::string::npos) continue; s = s.substr(v);
        if (s.rfind("@auftrag", 0) == 0) { if (size_t t = s.find('|'); t != std::string::npos) da(s.substr(t + 1)); continue; }
        if (s[0] == '!') { size_t q = s.find_first_not_of(' ', 1); if (q == std::string::npos) continue; s = s.substr(q);
            if (s.rfind("thema ", 0) == 0) da(s.substr(6)); else if (s.rfind("handgriff ", 0) == 0) { if (size_t l = s.find(' ', 10); l != std::string::npos) da(s.substr(l)); } continue; }
        if (s[0] == '#' || s[0] == '@') continue;
        if (s.rfind("== ", 0) == 0) { spruch = false; continue; }
        if (s.rfind("%%", 0) == 0) { spruch = true; continue; }
        if (spruch) { da(s); continue; }
        if (s.rfind("wenn ", 0) == 0 || s.rfind("->", 0) == 0) continue;
        const bool wahl = s[0] == '*'; if (wahl) s = s.substr(1); if (size_t q = s.find_first_not_of(' '); q != std::string::npos) s = s.substr(q);
        if (!s.empty() && s[0] == '{' && s.rfind("{preis}", 0) != 0) { size_t z = s.find('}'); s = s.substr(std::min(s.size(), z + 1)); if (size_t q = s.find_first_not_of(' '); q != std::string::npos) s = s.substr(q); }
        if (s.rfind("->", 0) == 0) continue;
        if (wahl) { while (!s.empty() && (s.back() == ' ' || s.back() == '\r')) s.pop_back(); if (!s.empty() && s.back() == ']') if (size_t k = s.rfind('['); k != std::string::npos && k > 0) { da(s.substr(k + 1, s.size() - k - 2)); s = s.substr(0, k); } da(s); }
        else if (size_t dp = s.find(':'); dp != std::string::npos) da(s.substr(dp + 1));
    }
    if (fehlt) logLine(p + ": " + std::to_string(fehlt) + " Texte ohne Englisch");
}

// ---------------------------------------------------------------- Grundfunktionen
static void testBedingungen() {
    Variablen v; v.set("a", 1); v.set("b", 5); v.set("v.brzoska", -20); v.set("tag", 4);
    auto ja = [&](const char* s) { std::string f; bool r = bedingung(s, v, &f); pruef(r && f.empty(), std::string("sollte stimmen: ") + s + " " + f); };
    auto nein = [&](const char* s) { std::string f; bool r = bedingung(s, v, &f); pruef(!r && f.empty(), std::string("sollte nicht stimmen: ") + s + " " + f); };
    auto kaputt = [&](const char* s) { std::string f; bedingung(s, v, &f); pruef(!f.empty(), std::string("sollte einen Fehler melden: ") + s); };
    ja("a"); ja("!c"); nein("!a"); ja("a==1 & b>=5"); ja("a==2 | b!=4"); nein("(a==2 | b==4) & a"); ja("a==2 & b==9 | a"); nein("a==2 & (b==9 | a)");
    ja("v.brzoska<=-15"); nein("v.brzoska>-20"); ja("!(a==2)"); ja("tag>=b-1"); ja("tag<b+1"); ja("a&!c&b>4"); ja(""); ja("!!a");
    kaputt("a=="); kaputt("(a"); kaputt("a b"); kaputt("a && | b"); kaputt("a = 1"); kaputt("$a");
}

static std::string probierOrdner() {
    static const std::string o = (fs::temp_directory_path() / "restfarbe_dialog_test").string();
    std::error_code ec; fs::remove_all(o, ec); fs::create_directories(o, ec); return o;
}
static bool ladeText(Dialoge& d, const std::string& text, std::string& f, const char* name = "brzoska.txt") {
    std::string o = probierOrdner(); { std::ofstream s(fs::path(o) / name, std::ios::binary); s << text; }
    return d.laden(o, f);
}
static void testSystem() {
    std::string f; Variablen v;
    {
        Dialoge d;
        pruef(ladeText(d, "@auftrag rot>=0.5 | Rot halt.\n@einstieg\n  wenn !kennt_brzoska -> eins\n  sonst -> zwei\n"
            "== eins\nbrzoska/froh: Hallo.\n~ kennt_brzoska = 1\n~ v.brzoska += 250\n* Ja\n    ~ x = tag+6\n    ich: Gut.\n* {geld>=2} Kauf\n    -> zwei\n{x>5} brzoska: Weiter.\n! zeigen\nwenn ergebnis==1 -> zwei\n-> ende\n"
            "== zwei\n~ v.brzoska -= 500\n-> a | b | c\n== a\nbrzoska: A\n== b\nbrzoska: B\n== c\nbrzoska: C\n%% regen\nNass.\nSehr nass.\n", f), "Beispiel laden: " + f);
        Gespraech g; v.set("tag", 3); g.start(d, "brzoska", "", v);
        pruef(g.art() == Gespraech::Art::Zeile && g.zeile().text == "Hallo." && g.zeile().miene == "froh", "erste Zeile"); g.weiter();
        pruef(v.get("v.brzoska") == 100, "Vertrauen wird bei 100 begrenzt");
        pruef(g.art() == Gespraech::Art::Wahl && g.wahlen().size() == 1, "Wahl mit Bedingung ausgeblendet"); g.waehle(7); pruef(g.art() == Gespraech::Art::Wahl, "ungueltige Wahl wird ignoriert"); g.waehle(0);
        pruef(g.art() == Gespraech::Art::Zeile && g.zeile().wer == "ich" && v.get("x") == 9, "Wahl-Rumpf und Rechnung"); g.weiter();
        pruef(g.art() == Gespraech::Art::Zeile && g.zeile().text == "Weiter.", "laeuft nach der Wahl weiter"); g.weiter();
        pruef(g.art() == Gespraech::Art::Aktion && g.aktion() == "zeigen", "Aktion"); g.aktionFertig(1);
        pruef(g.art() == Gespraech::Art::Zeile && g.zeile().text == "A" && v.get("v.brzoska") == -100, "Sprung nach Ergebnis, Grenze unten"); g.weiter(); pruef(g.art() == Gespraech::Art::Ende, "Ende");
        std::string r; for (int i = 0; i < 5; ++i) { g.start(d, "brzoska", "", v); r += g.zeile().text; } pruef(r == "BCABC", "reihum: " + r);
        pruef(d.spruch("brzoska", "regen", 3) == "Sehr nass." && d.spruch("brzoska", "nix", 0).empty() && d.spruch("wer", "regen", 0).empty(), "Sprueche");
        pruef(d.auftrag("brzoska") == "rot>=0.5 | Rot halt." && d.auftrag("wer").empty(), "Auftrag"); v.set("v.juri", 150); v.add("v.juri", -300); pruef(v.get("v.juri") == -100, "Grenzen auch ausserhalb der Dialoge"); pruef(d.hatKnoten("brzoska", "zwei") && !d.hatKnoten("brzoska", "vier"), "hatKnoten");
        g.start(d, "wer", "", v); pruef(g.art() == Gespraech::Art::Ende, "unbekannte Person endet sofort");
    }
    {   // Endlosschleife wird abgebrochen
        Dialoge d; pruef(ladeText(d, "@einstieg\n-> a\n== a\n~ x += 1\n-> b\n== b\n-> a\n", f), f); Gespraech g; logLine("(die naechste Meldung ist gewollt)"); Variablen w; g.start(d, "brzoska", "", w);
        pruef(g.art() == Gespraech::Art::Ende && w.get("_dialog_fehler") == 1, "Endlosschleife erkannt");
    }
    auto meldet = [&](const std::string& text, const std::string& soll) { Dialoge d; bool r = ladeText(d, text, f); pruef(!r && f.find(soll) != std::string::npos, "Meldung \"" + soll + "\" erwartet, bekommen: " + f); };
    meldet("@einstieg\n-> a\n== a\nbrzoska Hallo\n", "brzoska.txt:4:"); meldet("@einstieg\nwenn (x -> a\n== a\nich: Hm\n", "brzoska.txt:2:"); meldet("@einstieg\n-> a\n== a\nich: Hm\n== a\nich: Hm\n", "brzoska.txt:5:");
    meldet("@einstieg\n-> a\n== a\nhelga: Hm\n", "unbekannter Sprecher"); meldet("Text\n", "außerhalb"); meldet("@einstieg\n-> a\n== a\n* Eins\n    * Zwei\n", "brzoska.txt:5:"); meldet("@einstieg\n-> a\n== a\n~ x\n", "Effekt ohne");
    auto findet = [&](const std::string& text, const std::string& soll) { Dialoge d; pruef(ladeText(d, text, f), f); for (auto& m : d.pruefe()) if (m.find(soll) != std::string::npos) return; pruef(false, "pruefe() findet nicht: " + soll); };
    findet("@einstieg\n-> weg\n", "gibt es nicht"); findet("@einstieg\n-> a\n== a\nich: Hm\n== b\nich: Hm\n", "nie erreichbar"); findet("@einstieg\n-> a\n== a\nich/satt: Hm\n", "unbekannte Miene");
    findet("@einstieg\n-> a\n== a\nich: Hm\n! tanzen\n", "unbekannte Aktion"); findet("@einstieg\n-> a\n== a\n! farbe pink\n", "unbekannte Aktion"); findet("@einstieg\n-> a\n== a\n* Ja\n    ~ x = 1\n", "Wahl ohne Ziel");
    findet("@einstieg\n-> a\n== a\n* {geld>=2} Ja\n    -> ende\n* {geld<1} Nein\n    -> ende\n", "keine Wahl"); findet("@einstieg\n-> a\n== a\nich: " + std::string(140, 'x') + "\n", "140 Zeichen");
    findet("@einstieg\nwenn quatsch==1 -> a\n-> a\n== a\nich: Hm\n", "nirgends gesetzt"); findet("@einstieg\n-> a\n== a\nich: Hm\n-> a\n", "kein Weg zum Ende");
    { Dialoge d; ladeText(d, "@einstieg\n-> a\n== a\n* {geld>=2} Ja\n    -> ende\n* {geld<2} Nein\n    -> ende\n", f); for (auto& m : d.pruefe()) pruef(m.find("keine Wahl") == std::string::npos, "falscher Alarm bei geld>=2 / geld<2"); }
    std::error_code ec; fs::remove_all(probierOrdner(), ec);
}

// ---------------------------------------------------------------- Durchspielen
struct Spieler {
    const Dialoge& d; Rng& z; Variablen& v; std::set<std::string>* besucht = nullptr; bool laut = false; float nett = 0; int lohn = -1;    // nett: wie oft die freundlichste Wahl
    int schritte = 0; std::string ersteZeile, letzterWitz;
    void sag(const std::string& s) const { if (laut) logLine(s); }
    int spielAktion(const std::string& a, const std::string& person) {   // Geld und Vertrauen wie Spiel::verkaufe, verschenke, liefere
        int bilder = v.get("bilder"), geld = v.get("geld"); auto g = [&](float p) { return z.chance(p); };
        if (a == "zeigen") { if (bilder <= 0) return 0; int r = g(.45f) ? 1 : g(.12f) ? 2 : g(.15f) ? 3 : 0; if (r == 1 || r == 2) { v.add("bilder", -1); v.add("verkauft", 1); } if (r == 1) v.add("geld", 5 + z.i(40)); if (r == 1 || r == 2) v.add("v." + person, r == 1 ? 3 : 8); return r; }
        if (a == "schenken") { if (bilder <= 0 || g(.1f)) return 0; v.add("bilder", -1); v.add("v." + person, 8); return 1; }
        if (a == "bild_weg") { if (bilder > 0) v.add("bilder", -1); return bilder > 0; }
        if (a == "quittung") { if (geld < 5) return 0; v.add("geld", -5); return 1; }
        if (a == "wagen_kaufen") { if (geld < 180 || v.get("wagen")) return 0; v.add("geld", -180); v.set("wagen", 1); return 1; }
        if (a.rfind("auftrag ", 0) == 0) { v.set("auftrag_" + a.substr(8), 1); return 1; }
        if (a.rfind("abliefern ", 0) == 0) { if (bilder <= 0 || g(.1f)) return 2; if (g(.5f)) { v.add("bilder", -1); v.add("geld", lohn >= 0 ? lohn : z.i(20)); v.add("v." + person, 15); v.set("auftrag_" + a.substr(10), 3); return 1; } return 0; }
        if (a.rfind("bekommen ", 0) == 0) { v.set("ding_" + a.substr(9), 1); return 1; }
        if (a.rfind("geben ", 0) == 0) { v.set("ding_" + a.substr(6), 0); return 1; }
        if (a.rfind("weg ", 0) == 0) { v.set("weg", std::atoi(a.c_str() + 4)); return 1; }
        if (a.rfind("handgriff ", 0) == 0) return g(.85f);
        if (a.rfind("farbe ", 0) == 0) { v.set("hat_" + a.substr(6), 1); return 1; }
        return 1;
    }
    void spiel(const std::string& person, const std::string& knoten) {
        Gespraech g; g.start(d, person, knoten, v); schritte = 0; ersteZeile.clear();
        if (g.art() == Gespraech::Art::Ende) pruef(false, person + ": Gespraech beginnt gar nicht (" + knoten + ")");
        while (g.art() != Gespraech::Art::Ende) {
            if (++schritte > 400) { pruef(false, person + ": Gespraech hoert nicht auf, zuletzt in " + g.knoten()); return; }
            pruef(v.get("geld") >= 0, person + ": Geld unter null in " + g.knoten());
            if (g.art() == Gespraech::Art::Zeile) {
                if (ersteZeile.empty()) ersteZeile = g.zeile().text;
                sag("  " + g.zeile().wer + (g.zeile().miene == "neutral" ? "" : " (" + g.zeile().miene + ")") + ": " + g.zeile().text); g.weiter();
            } else if (g.art() == Gespraech::Art::Aktion) {
                std::string a = g.aktion(); int e = spielAktion(a, person); sag("  [" + a + " = " + std::to_string(e) + "]"); g.aktionFertig(e);
            } else {
                int n = int(g.wahlen().size()); if (n < 1 || n > 6) pruef(false, person + ": " + std::to_string(n) + " Wahlen in " + g.knoten());
                int w = z.i(n);
                if (nett != 0 && z.chance(std::abs(nett))) {      // eine Wahl weit vorausschauen: was macht sie mit dem Vertrauen?
                    int best = -1000; for (int i = 0; i < n; ++i) { Variablen vorher = v; Gespraech h = g; h.waehle(i); int x = v.get("v." + person); v = vorher; x = (nett > 0 ? 1 : -1) * x * 8 + z.i(8); if (x > best) { best = x; w = i; } }
                }
                if (laut) for (int i = 0; i < n; ++i) sag(std::string(i == w ? "  > " : "    ") + g.wahlen()[size_t(i)]);
                g.waehle(w);
            }
        }
        if (besucht) besucht->insert(g.spur().begin(), g.spur().end());
        pruef(v.get("_dialog_fehler") == 0, person + ": Dialogfehler nach " + g.knoten()); v.set("_dialog_fehler", 0);
        for (auto& p : PERSONEN) pruef(std::abs(v.get("v." + p)) <= 100, "Vertrauen ausserhalb der Grenzen");
    }
};

static void zufallsStand(Variablen& v, Rng& z) {
    for (auto it = v.v.begin(); it != v.v.end();) it = it->first[0] == '_' ? std::next(it) : v.v.erase(it);   // "_dreh..." bleibt
    float dichte = z.range(.05f, .6f);
    for (auto& [n, w] : grenzwerte) if (z.chance(dichte)) { auto it = w.begin(); std::advance(it, z.i(int(w.size()))); v.set(n, *it); }
    v.set("tag", 1 + z.i(20)); v.set("phase", z.i(4)); v.set("geld", z.chance(.3f) ? z.i(6) : z.i(260)); v.set("bilder", z.i(4)); v.set("pleite", v.get("geld") < 3);
    for (auto& p : PERSONEN) if (z.chance(.8f)) v.set("v." + p, z.i(161) - 60);
}

// Ein ganzer Spielverlauf ueber viele Tage, wie ihn das Spiel fuehren wuerde
struct Leben {
    std::map<std::string, std::vector<std::string>> erste; int dreimal = 0;
    void spiel(const Dialoge& d, uint32_t saat, std::map<std::string, std::set<std::string>>& besucht, const std::string& laut = "") {
        Rng z(saat); Variablen v; erste.clear(); float nett = z.chance(.25f) ? 0.f : z.chance(.8f) ? z.range(.3f, 1.f) : z.range(-1.f, -.2f); int tage = 14 + z.i(20);
        std::map<std::string, int> ab;         std::map<std::string, float> lust; for (auto& p : PERSONEN) lust[p] = z.range(.3f, 1.f);
        v.set("geld", z.i(10)); v.set("dreh", 1 + int(saat % 3)); v.set("runde", int(saat % 5 == 0)); int weg = 1 + z.i(3);
        for (int tag = 1; tag <= tage; ++tag) {
            v.set("tag", tag); v.set("standgebuehr", 0); for (auto& p : PERSONEN) { v.set("heute_" + p, 0); v.set("ruhig_" + p, z.chance(.5f)); }
            v.add("bilder", 1 + z.i(3)); v.set("bilder", std::min(v.get("bilder"), 6)); v.add("geld", z.i(30)); v.set("regen", z.chance(.25f)); v.set("ruf", std::min(100, tag * 3)); v.set("kapitel", std::min(7, 1 + tag / 3)); if (tag >= 14) v.set("weg", weg);
            for (int phase = 0; phase < 4; ++phase) {
                v.set("phase", phase); v.set("stunde", phase == 0 ? 8 : phase == 1 ? 13 : phase == 2 ? 18 : 22); v.set("pleite", v.get("geld") < 3);
                if (phase >= 2 && z.chance(.35f)) einmal(d, z, v, "wuttke", "kontrolle", nett, besucht, laut);
                for (auto& p : PERSONEN) if (z.chance(lust[p] * .45f)) einmal(d, z, v, p, "", nett, besucht, laut);
            }
            for (auto& p : PERSONEN) for (int g : { 30, 60 }) if (v.get("v." + p) >= g && !ab.count(p + std::to_string(g))) ab[p + std::to_string(g)] = tag;
        }
        if (nett > .6f) for (auto& p : PERSONEN) for (int g : { 30, 60 }) { std::string k = p + std::to_string(g); freundAb[k].push_back(ab.count(k) ? ab[k] : 999); }
        for (const char* k : { "paar", "haus_durch", "brzoska_fort", "brzoska_weg", "tomek_schulden", "tomek_verraten", "kiki_verraten", "kiki_wand", "kiki_lehre", "wuttke_schichtende", "adomeit_uhr", "adomeit_verraten", "adomeit_angestellt", "nilay_weg", "nilay_bleibt", "sandmann_wand", "juri_rad", "juri_mutter" }) if (v.get(k)) enden[std::string(k) + "=" + std::to_string(v.get(k))]++;
    }
    void einmal(const Dialoge& d, Rng& z, Variablen& v, const std::string& p, const std::string& k, float nett, std::map<std::string, std::set<std::string>>& besucht, const std::string& laut) {
        Spieler s{ d, z, v, &besucht[p] }; s.nett = nett; s.laut = laut == p;
        if (s.laut) logLine("\n--- Tag " + std::to_string(v.get("tag")) + ", Phase " + std::to_string(v.get("phase")) + ", Vertrauen " + std::to_string(v.get("v." + p)) + ", " + std::to_string(v.get("geld")) + " Euro" + (k.empty() ? "" : " (" + k + ")"));
        s.spiel(p, k); if (!v.get("heute_" + p)) v.add("v." + p, 1); v.add("gespraeche_" + p, 1); v.add("heute_" + p, 1);
        auto& e = erste[p + k]; e.push_back(s.ersteZeile); size_t n = e.size(); if (n >= 3 && e[n - 1] == e[n - 2] && e[n - 2] == e[n - 3]) { ++dreimal; wieder[p + ": " + e[n - 1]]++; }
    }
    std::map<std::string, int> wieder, enden; std::map<std::string, std::vector<int>> freundAb;     // Tag, an dem jemand 30 / 60 erreicht (nur freundliche Verlaeufe)
    void auswertung(int n) {
        logLine("Ausgang der Spielverläufe (von " + std::to_string(n) + "):"); std::string s; for (auto& [k, z] : enden) s += "  " + k + ": " + std::to_string(z); logLine(s);
        s = "Freundliche Verläufe, mittlerer Tag für Vertrauen 30 / 60:"; for (auto& [k, t] : freundAb) { std::sort(t.begin(), t.end()); s += "  " + k + " " + std::to_string(t[t.size() / 2]) + (t[t.size() / 2] > 900 ? " (nie)" : ""); } logLine(s);
    }
};

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8); auto start = std::chrono::steady_clock::now();
    Dialoge d; std::string f; bool gut = d.laden(dataPath("data/dialoge"), f);
    if (!gut) { logLine(f); logLine("Laden fehlgeschlagen"); return 1; }
    for (auto& p : PERSONEN) lesDatei(p);
    for (const char* n : EXTRA) lesDatei(n);
    if (argc >= 3) {
        std::string p = argv[2]; int n = argc >= 4 ? std::atoi(argv[3]) : 3;
        if (!std::strcmp(argv[1], "--leben")) { Leben l; std::map<std::string, std::set<std::string>> b; l.spiel(d, uint32_t(n), b, p); return 0; }
        Rng z(uint32_t(argc >= 5 ? std::atoi(argv[4]) : 1)); Variablen v;
        for (int i = 0; i < n; ++i) { zufallsStand(v, z); logLine("\n--- Gespräch " + std::to_string(i + 1)); Spieler s{ d, z, v }; s.laut = true; s.spiel(p, ist_extra(p) ? dateien[p].knoten[size_t(z.i(int(dateien[p].knoten.size())))] : ""); }
        return 0;
    }
    testBedingungen(); testSystem();
    for (auto& p : PERSONEN) testEnglisch(p); for (const char* n : EXTRA) testEnglisch(n);
    for (auto& m : d.pruefe()) pruef(false, m);
    for (auto& p : PERSONEN) pruef(!d.auftrag(p).empty() || p == "wuttke", p + " hat keinen Auftrag");

    // Versprochener Lohn stimmt genau, egal ob das Spiel beim Abliefern selbst schon etwas zahlt
    for (auto [p, soll] : { std::pair{ "brzoska", 12 }, { "nilay", 22 }, { "tomek", 35 }, { "kiki", 25 }, { "adomeit", 28 }, { "sandmann", 90 }, { "juri", 5 } })
        for (int lohn : { 0, 4 }) for (uint32_t s = 1; s < 30; ++s) {
            Rng z(s); Variablen v; v.set("geld", 7); v.set("bilder", 1); v.set(std::string("auftrag_") + p, 1); Spieler sp{ d, z, v }; sp.lohn = lohn; sp.spiel(p, "abliefern");
            if (v.get(std::string("auftrag_") + p) == 3) pruef(v.get("geld") == 7 + soll, std::string(p) + ": Lohn " + std::to_string(v.get("geld") - 7) + " statt " + std::to_string(soll));
        }

    // 1. Zufaellige Staende, zufaellige Wahlen: alles muss erreichbar sein, nichts darf haengen
    std::map<std::string, std::set<std::string>> zufall, leben; int gespraeche = 0;
    for (auto& p : PERSONEN) { Rng z(p == "nilay" ? 78 : 77); Variablen v; for (int i = 0; i < (p == "nilay" ? 70000 : 16000); ++i) { zufallsStand(v, z); Spieler s{ d, z, v, &zufall[p] }; s.spiel(p, p == "wuttke" && i % 4 == 0 ? "kontrolle" : ""); ++gespraeche; } }
    for (std::string e : EXTRA) { Rng z(5); Variablen v; for (int i = 0; i < 3000 && !dateien[e].knoten.empty(); ++i) { zufallsStand(v, z); Spieler s{ d, z, v, &zufall[e] }; s.spiel(e, dateien[e].knoten[size_t(i) % dateien[e].knoten.size()]); } }
    // 2. Ganze Spielverlaeufe ab Tag 1: kommt man auch ehrlich ueberall hin?
    Leben l; const int LEBEN = 1000; for (int i = 0; i < LEBEN; ++i) l.spiel(d, uint32_t(i + 1), leben);
    for (auto& [p, dt] : dateien) for (auto& k : dt.knoten) pruef(zufall[p].count(k) + leben[p].count(k) > 0, p + ": Knoten \"" + k + "\" beim Durchspielen nie erreicht");
    for (auto& p : PERSONEN) for (auto& k : dateien[p].knoten) if (!leben[p].count(k)) logLine("Hinweis: " + p + ": Knoten \"" + k + "\" kommt in " + std::to_string(LEBEN) + " Spielverläufen ab Tag 1 nie vor");
    l.auswertung(LEBEN);
    logLine("Gleicher Anfang dreimal hintereinander: " + std::to_string(l.dreimal)); { std::vector<std::pair<int, std::string>> w; for (auto& [t, n] : l.wieder) w.push_back({ n, t }); std::sort(w.rbegin(), w.rend()); for (size_t i = 0; i < std::min(w.size(), size_t(8)); ++i) logLine("   " + std::to_string(w[i].first) + "x " + w[i].second); }

    logLine("Person       Knoten Zeilen Wahlen Sprüche Wörter"); Datei su;
    for (auto& [p, dt] : dateien) { char b[128]; std::snprintf(b, sizeof b, "%-12s %6d %6d %6d %7d %6d", p.c_str(), int(dt.knoten.size()), dt.zeilen, dt.wahlen, dt.sprueche, int(dt.woerter)); logLine(b); su.zeilen += dt.zeilen; su.wahlen += dt.wahlen; su.sprueche += dt.sprueche; su.woerter += dt.woerter; su.knoten.insert(su.knoten.end(), dt.knoten.begin(), dt.knoten.end()); }
    { char b[128]; std::snprintf(b, sizeof b, "%-12s %6d %6d %6d %7d %6d", "zusammen", int(su.knoten.size()), su.zeilen, su.wahlen, su.sprueche, int(su.woerter)); logLine(b); }
    logLine(std::to_string(gespraeche) + " Zufallsgespräche, " + std::to_string(LEBEN) + " Spielverläufe, " + std::to_string(int(std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count())) + " s");
    logLine(fehlerZahl ? std::to_string(fehlerZahl) + " Fehler" : "Alles in Ordnung"); return fehlerZahl ? 1 : 0;
}
