#include "core/Sprache.h"
#include "core/Basis.h"
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include <unordered_map>
#include <windows.h>

namespace {
struct Muster { std::vector<std::string> teil; std::vector<bool> zahl; std::string neu; size_t laenge = 0; };
Sprache aktiv = Sprache::Deutsch; bool geladen = false;
std::unordered_map<std::string, std::string> worte, gemerkt; std::vector<Muster> muster;
std::set<std::string> fertig;                   // schon uebersetzte Texte
std::string ganzerText;                        // was gerade uebersetzt wird, fuers Protokoll
const char* protokoll() { static const char* p = std::getenv("RESTFARBE_TRLOG"); return p; }

std::string zeilenumbruch(std::string s) { for (size_t p = 0; (p = s.find("\\n", p)) != std::string::npos; ++p) s.replace(p, 2, "\n"); return s; }
Muster machMuster(const std::string& de, const std::string& en) {
    Muster m; m.neu = en; for (size_t p = 0; (p = m.neu.find("{n}", p)) != std::string::npos;) m.neu.erase(p + 1, 1); size_t a = 0;
    for (;;) {
        size_t b = de.find('{', a); bool z = false;
        while (b != std::string::npos && de.compare(b, 2, "{}") != 0 && de.compare(b, 3, "{n}") != 0) b = de.find('{', b + 1);
        m.teil.push_back(de.substr(a, b == std::string::npos ? b : b - a)); m.laenge += m.teil.back().size(); if (b == std::string::npos) break;
        z = de[b + 1] == 'n'; m.zahl.push_back(z); a = b + (z ? 3 : 2);
    }
    return m;
}
void laden() {
    if (geladen) return; geladen = true;
    std::string t = readText(dataPath("data/sprache/englisch.txt")), de; size_t a = 0;
    while (a < t.size()) {
        size_t b = t.find('\n', a); if (b == std::string::npos) b = t.size(); std::string z = t.substr(a, b - a); a = b + 1; if (!z.empty() && z.back() == '\r') z.pop_back();
        if (z.rfind("D ", 0) == 0) de = zeilenumbruch(z.substr(2));
        else if (z.rfind("E ", 0) == 0 && !de.empty()) { std::string en = zeilenumbruch(z.substr(2)); if (de.find("{}") != std::string::npos || de.find("{n}") != std::string::npos) muster.push_back(machMuster(de, en)); else worte[de] = en; de.clear(); }
    }
    std::stable_sort(muster.begin(), muster.end(), [](const Muster& x, const Muster& y) { return x.laenge > y.laenge; });
}
bool satzende(const std::string& s, size_t i) {  // steht vor dem Leerzeichen bei i ein Satzende?
    if (i == 0 || i >= s.size() || s[i] != ' ') return false; char c = s[i - 1];
    return c == '!' || c == '?' || (c == '.' && !(i >= 3 && s.compare(i - 3, 3, "Dr.") == 0) && !(i >= 3 && s.compare(i - 3, 3, "Nr.") == 0));
}
bool erlaubt(const std::string& f, bool zahl) {
    if (f.empty()) return false; if (worte.count(f)) return true; if (f.size() > 120) return false;
    if (zahl) { for (char c : f) if (!(c >= '0' && c <= '9')) return false; return true; }
    for (size_t i = 0; i < f.size(); i++) if (f[i] == '\n' || satzende(f, i)) return false;
    return true;
}
bool passt(const Muster& m, const std::string& s, size_t teil, size_t p, std::vector<std::string>& f) {   // ab Stelle p hinter teil
    if (teil + 1 == m.teil.size()) return p == s.size();
    const std::string& n = m.teil[teil + 1]; const bool letzter = teil + 2 == m.teil.size();
    if (letzter) { if (s.size() < p + n.size() || s.compare(s.size() - n.size(), n.size(), n) != 0) return false; std::string x = s.substr(p, s.size() - n.size() - p); if (!erlaubt(x, m.zahl[teil])) return false; f.push_back(x); return true; }
    for (size_t q = s.find(n, p); q != std::string::npos; q = s.find(n, q + 1)) {
        std::string x = s.substr(p, q - p); if (!erlaubt(x, m.zahl[teil])) { if (x.empty()) continue; return false; }
        f.push_back(x); if (passt(m, s, teil + 1, q + n.size(), f)) return true; f.pop_back();
    }
    return false;
}
std::string geld(std::string s) {               // "14,50 €" -> "€14.50", "45 %" -> "45%"
    for (size_t e = 0; (e = s.find(" €", e)) != std::string::npos;) {
        size_t a = e; while (a > 0 && ((s[a - 1] >= '0' && s[a - 1] <= '9') || s[a - 1] == ',')) --a; if (a == e) { e += 2; continue; }
        std::string z = s.substr(a, e - a); if (size_t k = z.find(','); k != std::string::npos) z[k] = '.';
        s.replace(a, e - a + 4, "€" + z); e = a + 3 + z.size();
    }
    for (size_t e = 1; (e = s.find(" %", e)) != std::string::npos; ++e) if (s[e - 1] >= '0' && s[e - 1] <= '9') s.erase(e, 1);
    return s;
}
std::string suche(const std::string& s, int tiefe);
bool buchstaben(const std::string& s);
std::string setze(const Muster& m, const std::vector<std::string>& f) {   // die Woerter in den englischen Satz einsetzen
    std::string r; size_t naechster = 0;
    for (size_t i = 0; i < m.neu.size(); i++) {
        if (m.neu.compare(i, 2, "{}") == 0) { if (naechster < f.size()) r += f[naechster++]; ++i; }
        else if (m.neu[i] == '{' && i + 2 < m.neu.size() && m.neu[i + 2] == '}' && m.neu[i + 1] >= '1' && m.neu[i + 1] <= '9') { size_t k = size_t(m.neu[i + 1] - '1'); if (k < f.size()) r += f[k]; i += 2; }
        else r += m.neu[i];
    }
    return r;
}
bool ganz(const std::string& s, std::string& aus, int tiefe, bool streng = false) {
    if (auto it = worte.find(s); it != worte.end()) { aus = it->second; return true; }
    if (tiefe > 3) return false;
    // Das genaueste Muster gewinnt, aber nur wenn auch alle eingesetzten Woerter bekannt sind. Sonst das erste, das passt.
    const Muster* erstes = nullptr; std::vector<std::string> erste;
    for (const Muster& m : muster) {
        if (m.laenge >= s.size() || s.compare(0, m.teil[0].size(), m.teil[0]) != 0) continue;
        std::vector<std::string> f; if (!passt(m, s, 0, m.teil[0].size(), f)) continue;
        std::vector<std::string> neu; bool alle = true;
        for (auto& x : f) { std::string y = x; if (buchstaben(x) && !ganz(x, y, tiefe + 1, true)) alle = false; neu.push_back(y); }
        if (alle) { aus = setze(m, neu); return true; }
        if (!erstes) { erstes = &m; erste = f; }
    }
    if (!erstes || streng) return false;
    for (auto& x : erste) x = suche(x, tiefe + 1);
    aus = setze(*erstes, erste); return true;
}
void vermisst(const std::string& s) {
    static std::set<std::string> da; if (!protokoll() || !da.insert(s).second) return;
    if (FILE* f = std::fopen(protokoll(), "ab")) { std::string t = s; for (size_t p = 0; (p = t.find('\n', p)) != std::string::npos; p += 2) t.replace(p, 1, "\\n"); std::fprintf(f, "%s\t%s\n", t.c_str(), ganzerText.c_str()); std::fclose(f); }
}
bool buchstaben(const std::string& s) { int n = 0; for (char c : s) if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || uint8_t(c) == 0xC3) { if (++n > 1) return true; } else n = 0; return false; }
std::string suche(const std::string& s, int tiefe) {
    if (!buchstaben(s)) return s;
    std::string r; if (ganz(s, r, tiefe)) return r;
    size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
    if (a != 0 || b + 1 != s.size()) return s.substr(0, a) + suche(s.substr(a, b - a + 1), tiefe) + s.substr(b + 1);
    if (size_t n = s.find('\n'); n != std::string::npos) return suche(s.substr(0, n), tiefe) + "\n" + suche(s.substr(n + 1), tiefe);
    // Mehrere Saetze hintereinander: immer das laengste bekannte Stueck nehmen
    std::vector<size_t> g{ 0 }; for (size_t i = 1; i < s.size(); i++) if (satzende(s, i)) g.push_back(i + 1); g.push_back(s.size() + 1);
    if (g.size() > 2) {
        std::string z; bool etwas = false;
        for (size_t i = 0; i + 1 < g.size();) {
            size_t j = g.size() - 1; std::string t; bool ok = false;
            for (; j > i && !ok; --j) if (!(i == 0 && j + 1 == g.size())) ok = ganz(s.substr(g[i], g[j] - 1 - g[i]), t, tiefe);
            if (ok) { ++j; etwas = true; } else { j = i + 1; t = s.substr(g[i], g[j] - 1 - g[i]); if (buchstaben(t)) vermisst(t); }
            z += (i ? " " : "") + t; i = j;
        }
        if (etwas) return z; return s;
    }
    vermisst(s); return s;
}
}   // namespace

void spracheSetzen(Sprache s) { aktiv = s; gemerkt.clear(); fertig.clear(); if (s != Sprache::Deutsch) laden(); }
void trFertig(const std::string& s) { if (aktiv != Sprache::Deutsch && s.size() > 1) { if (fertig.size() > 20000) fertig.clear(); fertig.insert(s); } }
Sprache sprache() { return aktiv; }
Sprache spracheVomSystem() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN ? Sprache::Deutsch : Sprache::Englisch; }
bool uebersetzt(const std::string& s) { laden(); return worte.count(s) > 0; }
std::string trFest(const std::string& s) { if (aktiv == Sprache::Deutsch) return s; auto it = worte.find(s); return it == worte.end() ? s : it->second; }
std::string tr(const std::string& s) {
    if (aktiv == Sprache::Deutsch || s.size() < 2) return s;
    if (auto it = gemerkt.find(s); it != gemerkt.end()) return it->second;
    // Anfang eines Textes, der gerade Buchstabe fuer Buchstabe erscheint
    if (auto it = fertig.lower_bound(s); it != fertig.end() && it->compare(0, s.size(), s) == 0 && !worte.count(s)) return s;
    ganzerText = s; std::string r = geld(suche(s, 0)); if (gemerkt.size() > 20000) gemerkt.clear();
    trFertig(r);
    gemerkt[r] = r; return gemerkt[s] = r;
}
