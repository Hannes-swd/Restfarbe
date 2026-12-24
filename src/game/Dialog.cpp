#include "game/Dialog.h"
#include "core/Sprache.h"
#include <filesystem>
#include <set>

namespace {
// ---------------------------------------------------------------- Ausdruecke
enum class T { Zahl, Name, Plus, Minus, Nicht, Und, Oder, Eq, Ne, Lt, Le, Gt, Ge };
struct DlgAusdruck {
    struct K { T t = T::Zahl; int a = -1, b = -1, zahl = 0; std::string name; };
    std::vector<K> k; int wurzel = -1;
    bool leer() const { return wurzel < 0; }
    int wert(const Variablen& v) const { return leer() ? 1 : wert(v, wurzel); }
    int wert(const Variablen& v, int i) const {
        const K& n = k[size_t(i)];
        switch (n.t) {
        case T::Zahl:  return n.zahl;
        case T::Name:  return v.get(n.name);
        case T::Plus:  return wert(v, n.a) + wert(v, n.b);
        case T::Minus: return wert(v, n.a) - wert(v, n.b);
        case T::Nicht: return !wert(v, n.a);
        case T::Und:   return wert(v, n.a) && wert(v, n.b);
        case T::Oder:  return wert(v, n.a) || wert(v, n.b);
        case T::Eq:    return wert(v, n.a) == wert(v, n.b);
        case T::Ne:    return wert(v, n.a) != wert(v, n.b);
        case T::Lt:    return wert(v, n.a) <  wert(v, n.b);
        case T::Le:    return wert(v, n.a) <= wert(v, n.b);
        case T::Gt:    return wert(v, n.a) >  wert(v, n.b);
        case T::Ge:    return wert(v, n.a) >= wert(v, n.b);
        }
        return 0;
    }
};

struct Leser {
    const std::string& s; DlgAusdruck& a; std::string err; size_t p = 0;
    static bool buchstabe(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
    static bool ziffer(char c) { return c >= '0' && c <= '9'; }
    void leer() { while (p < s.size() && (s[p] == ' ' || s[p] == '\t')) ++p; }
    bool hat(const char* z) { leer(); size_t n = std::char_traits<char>::length(z); if (s.compare(p, n, z) != 0) return false; p += n; return true; }
    int neu(T t, int x = -1, int y = -1) { DlgAusdruck::K k; k.t = t; k.a = x; k.b = y; a.k.push_back(k); return int(a.k.size()) - 1; }
    int fehler(const std::string& m) { if (err.empty()) err = m; return neu(T::Zahl); }
    int prim() {
        leer();
        if (p >= s.size()) return fehler("DlgAusdruck bricht ab");
        if (s[p] == '(') { ++p; int x = oder(); if (!hat(")")) return fehler("')' fehlt"); return x; }
        if (ziffer(s[p]) || (s[p] == '-' && p + 1 < s.size() && ziffer(s[p + 1]))) {
            bool neg = s[p] == '-'; if (neg) ++p;
            int z = 0; while (p < s.size() && ziffer(s[p])) z = std::min(z * 10 + (s[p++] - '0'), 100000000);
            int x = neu(T::Zahl); a.k[size_t(x)].zahl = neg ? -z : z; return x;
        }
        if (buchstabe(s[p])) {
            size_t q = p; while (p < s.size() && (buchstabe(s[p]) || ziffer(s[p]) || s[p] == '.')) ++p;
            int x = neu(T::Name); a.k[size_t(x)].name = s.substr(q, p - q); return x;
        }
        return fehler(std::string("unerwartetes Zeichen '") + s[p] + "'");
    }
    int nicht() {
        leer();
        if (p < s.size() && s[p] == '!' && !(p + 1 < s.size() && s[p + 1] == '=')) { ++p; return neu(T::Nicht, nicht()); }
        return prim();
    }
    int summe() {
        int x = nicht();
        for (;;) { leer(); if (hat("+")) x = neu(T::Plus, x, nicht()); else if (hat("-")) x = neu(T::Minus, x, nicht()); else return x; }
    }
    int vergleich() {
        int x = summe();
        if (hat("==")) return neu(T::Eq, x, summe());
        if (hat("!=")) return neu(T::Ne, x, summe());
        if (hat("<=")) return neu(T::Le, x, summe());
        if (hat(">=")) return neu(T::Ge, x, summe());
        if (hat("<"))  return neu(T::Lt, x, summe());
        if (hat(">"))  return neu(T::Gt, x, summe());
        return x;
    }
    int und()  { int x = vergleich(); while (hat("&")) { hat("&"); x = neu(T::Und, x, vergleich()); } return x; }
    int oder() { int x = und(); while (hat("|")) { hat("|"); x = neu(T::Oder, x, und()); } return x; }
};

bool lies(const std::string& s, DlgAusdruck& a, std::string& fehler) {
    Leser l{ s, a, {} };
    int w = l.oder(); l.leer();
    if (l.err.empty() && l.p < s.size()) l.err = "unerwartet: \"" + s.substr(l.p) + "\"";
    if (!l.err.empty()) { fehler = l.err + " in \"" + s + "\""; return false; }
    a.wurzel = w; return true;
}

// ---------------------------------------------------------------- Was es gibt
const std::set<std::string>& personen() {
    static const std::set<std::string> p{ "brzoska", "nilay", "tomek", "wuttke", "kiki", "adomeit", "sandmann", "juri", "vogt", "quint", "pohl", "mara", "ehmke", "zaehler", "kaefig", "mantel" }; return p;
}
bool istSprecher(const std::string& w) { return w == "ich" || w == "erzaehler" || personen().count(w) > 0; }
const std::set<std::string> MIENEN{ "neutral", "froh", "traurig", "wuetend", "muede", "staunen", "verlegen", "skeptisch" };
const std::set<std::string> FARBEN{ "kesselruss", "kalkweiss", "rostbraun", "werkrot", "orange", "schwefelgelb", "kanalgruen", "tuerkis", "nachtblau", "violett9", "hautrosa", "betongrau" };
const std::set<std::string> ZUEGE{ "dunkel", "hell", "bunt", "ruhig", "wild", "warm", "kalt", "detail", "leer", "flaechig", "rot", "orange", "gelb", "gruen", "blau", "violett", "symmetrie", "kontrast" };
// Dinge aus world/Gegenstand.h, Raeume aus world/Raum.h
const std::set<std::string> DINGE{ "brief", "suppe", "foto", "brille", "klinke", "schraube", "horn", "schluessel", "uhr", "quittung", "spraydose", "mietvertrag", "kanne", "kopfhoerer", "fahrrad", "kronkorken", "nagel", "visitenkarte", "plakat", "muetze", "jacke", "mantel", "hut", "lichterkette", "schild", "palette", "kreide", "mischkreide", "papier", "pinsel", "radierer", "geld", "lampe", "staffelei", "regal", "ofen", "sofa", "bauplan", "kassette", "teller", "wagenrad", "wasserhahn", "hundeleine" };
const std::set<std::string> RAEUME{ "strasse", "kueche", "waschraum", "werkstatt", "pforte", "halle", "hof", "halle9", "atelier", "laden", "stadt", "kaufhaus", "kopierladen" };
const std::set<std::string> HANDGRIFFE{ "schrauben", "wischen", "sortieren", "naehen", "tasten", "takt", "entwirren", "giessen", "fangen", "stapeln", "wellen", "puzzle", "merken" };
const std::vector<std::string> SPRUCHARTEN{ "bild_liebt", "bild_mag", "bild_egal", "bild_nichts", "bild_faul", "bild_gekritzel", "bild_kopie",
    "zug_dunkel", "zug_hell", "zug_bunt", "zug_ruhig", "zug_wild", "zug_detail", "zug_leer", "zug_rot", "zug_gelb", "zug_gruen", "zug_blau", "zug_violett",
    "handel_angebot", "handel_ja", "handel_nein", "handel_beleidigt", "handel_billiger", "handel_geschenk", "handel_zuarm", "vorbei", "betteln", "regen" };
bool spielVariable(const std::string& n) {
    static const std::set<std::string> f{ "tag", "phase", "stunde", "geld", "ruf", "bilder", "pleite", "wagen", "kleidung", "regen", "verkauft", "ergebnis" };
    if (f.count(n)) return true;
    if (n.rfind("spr_", 0) == 0 || n.rfind("bs_", 0) == 0 || n == "lehr_stufe" || n.rfind("ausst_", 0) == 0) return true;
    if (n == "schuld" || n == "mal_gut" || n == "mal_passt" || n == "mk_losung" || n == "mk_einkauf" || n == "mk_versteck" || n.rfind("lf_", 0) == 0 || n.rfind("lk_", 0) == 0 || n.rfind("gi_", 0) == 0 || n.rfind("geb_", 0) == 0 || (n.size() > 4 && n[0] == 's' && n[1] == 't' && n[2] >= '0' && n[2] <= '2' && (n.find("_ok_") == 3 || n.find("_gut") == 3)) || n == "freunde" || n.rfind("hier_", 0) == 0 || n == "kapitel" || n == "weg" || n == "runde" || n == "dreh" || n == "atelier" || n == "abend_fertig" || n == "stil_da" || n == "kf_hilfe" || n == "kf_bilder" || n == "kf_bereit" || n == "mara_da" || n == "kiki_kopie" || n == "faelschung" || n == "ton_offen" || n == "toepfe" || n.rfind("ton_passt_", 0) == 0 || n.rfind("ton_schoen_", 0) == 0 || n.rfind("sache_", 0) == 0 || (n.rfind("bz_", 0) == 0 && n.rfind("bz_h_", 0) != 0) || n.rfind("x_", 0) == 0 || n.rfind("ding_", 0) == 0 || n.rfind("war_", 0) == 0 || n.rfind("naehe_", 0) == 0) return true;
    for (const char* vor : { "auftrag_", "gespraeche_", "heute_", "ruhig_" })
        if (n.rfind(vor, 0) == 0) return personen().count(n.substr(std::char_traits<char>::length(vor))) > 0;
    if (n.rfind("hat_", 0) == 0) return FARBEN.count(n.substr(4)) > 0;
    if (n.rfind("v.", 0) == 0) return personen().count(n.substr(2)) > 0;
    return false;
}

std::string trimm(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
std::vector<std::string> teile(const std::string& s, char t) {
    std::vector<std::string> r; size_t a = 0;
    for (;;) {
        size_t b = s.find(t, a); std::string w = trimm(s.substr(a, b == std::string::npos ? b : b - a));
        if (!w.empty()) r.push_back(w);
        if (b == std::string::npos) return r;
        a = b + 1;
    }
}
bool istName(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return Leser::buchstabe(c) || Leser::ziffer(c); });
}
size_t zeichen(const std::string& s) { size_t n = 0; for (char c : s) n += (uint8_t(c) & 0xC0) != 0x80; return n; }

// ---------------------------------------------------------------- Programm einer DlgPerson
struct Option { DlgAusdruck bed; std::string text, hinweis; size_t start = 0; int zeile = 0; };
struct Op {
    enum Art { Zeile, Effekt, Sprung, Aktion, Wahl, Gehe, Ende } art = Ende;
    int zeile = 0; DlgAusdruck bed;
    DialogZeile text;                  // Zeile
    std::string var; char op = '='; DlgAusdruck wert;   // Effekt
    std::vector<std::string> ziele;    // Sprung: eins oder reihum mehrere
    std::string aktion;                // Aktion
    std::vector<Option> optionen;      // Wahl
    size_t nach = 0;                   // Gehe, Wahl
};
struct DlgPerson {
    std::string name, datei, auftrag; int auftragZeile = 0; std::vector<SzenenPlan> szenen;
    std::vector<Op> ops; std::map<std::string, size_t> knoten; std::vector<std::string> reihe; std::map<std::string, int> knotenZeile;
    std::map<std::string, std::vector<std::string>> sprueche; std::map<std::string, int> spruchZeile;
    std::vector<std::pair<std::string, int>> extern_;
};
constexpr const char* EINSTIEG = "@einstieg";

class Uebersetzer {
public:
    Uebersetzer(DlgPerson& p, std::vector<std::string>& f) : p_(p), f_(f) {}
    void lauf(const std::string& text) {
        size_t a = 0;
        while (a <= text.size()) {
            size_t b = text.find('\n', a); if (b == std::string::npos) b = text.size();
            ++nr_; zeile(text.substr(a, b - a)); a = b + 1;
        }
        knotenZu();
    }
private:
    DlgPerson& p_; std::vector<std::string>& f_; int nr_ = 0;
    bool offen_ = false; std::string liste_;                       // im Knoten / in einer Spruchliste
    size_t wahl_ = SIZE_MAX, einzug_ = 0; std::vector<size_t> gehe_;   // offene Wahlliste

    void fehler(const std::string& m) { f_.push_back(p_.datei + ":" + std::to_string(nr_) + ": " + m); }
    Op& neu(Op::Art a) { Op o; o.art = a; o.zeile = nr_; p_.ops.push_back(o); return p_.ops.back(); }
    void wahlZu() {
        if (wahl_ == SIZE_MAX) return;
        gehe_.push_back(p_.ops.size()); neu(Op::Gehe);
        for (size_t g : gehe_) p_.ops[g].nach = p_.ops.size();
        p_.ops[wahl_].nach = p_.ops.size();
        wahl_ = SIZE_MAX; gehe_.clear();
    }
    void knotenZu() { if (offen_) { wahlZu(); neu(Op::Ende); offen_ = false; } }
    void knotenAuf(const std::string& n) {
        knotenZu(); liste_.clear();
        if (p_.knoten.count(n)) fehler("Knoten \"" + n + "\" gibt es schon in Zeile " + std::to_string(p_.knotenZeile[n]));
        p_.knoten[n] = p_.ops.size(); p_.knotenZeile[n] = nr_; p_.reihe.push_back(n); offen_ = true;
    }
    bool ausdruck(const std::string& s, DlgAusdruck& a) { std::string e; if (lies(s, a, e)) return true; fehler(e); return false; }

    void zeile(const std::string& roh) {
        size_t einzug = 0; for (char c : roh) { if (c == ' ') ++einzug; else if (c == '\t') einzug += 4; else break; }
        std::string s = trimm(roh);
        if (s.empty() || s[0] == '#') return;
        if (s[0] == '@') { anweisung(s); return; }
        if (s.rfind("==", 0) == 0) {
            std::string n = trimm(s.substr(2));
            if (!istName(n) || n == "ende") fehler("ungültiger Knotenname \"" + n + "\"");
            knotenAuf(n); return;
        }
        if (s.rfind("%%", 0) == 0) {
            knotenZu(); liste_ = trimm(s.substr(2));
            if (liste_.empty()) fehler("Spruchliste ohne Namen");
            if (p_.sprueche.count(liste_)) fehler("Spruchliste \"" + liste_ + "\" gibt es schon");
            p_.sprueche[liste_]; p_.spruchZeile[liste_] = nr_; return;
        }
        if (!liste_.empty()) { p_.sprueche[liste_].push_back(s); return; }
        if (!offen_) { fehler("Text außerhalb eines Knotens"); return; }
        if (s[0] == '*') { wahl(s, einzug); return; }
        if (wahl_ != SIZE_MAX && einzug <= einzug_) wahlZu();
        befehl(s);
    }
    void anweisung(const std::string& s) {
        if (s == EINSTIEG) { knotenAuf(EINSTIEG); return; }
        if (s.rfind("@auftrag", 0) == 0) {
            if (!p_.auftrag.empty()) fehler("zweite @auftrag-Zeile");
            p_.auftrag = trimm(s.substr(8)); p_.auftragZeile = nr_; return;
        }
        if (s.rfind("@szene", 0) == 0) {      // @szene knoten ort von bis bedingung wer,wer
            auto t = teile(s.substr(6), ' '); SzenenPlan z; z.datei = p_.name; z.zeile = nr_;
            if (t.size() != 6) { fehler("@szene braucht: knoten ort von bis bedingung wer,wer"); return; }
            z.knoten = t[0]; z.ort = t[1]; z.von = float(std::atof(t[2].c_str())); z.bis = float(std::atof(t[3].c_str())); z.bed = t[4] == "immer" ? "" : t[4]; z.wer = teile(t[5], ',');
            DlgAusdruck a; if (!z.bed.empty()) ausdruck(z.bed, a); if (z.bis <= z.von) fehler("@szene: bis muss nach von liegen");
            for (auto& w : z.wer) if (!personen().count(w)) fehler("@szene: unbekannte DlgPerson \"" + w + "\"");
            p_.extern_.push_back({ z.knoten, nr_ }); p_.szenen.push_back(z); return;
        }
        if (s.rfind("@extern", 0) == 0) { for (auto& n : teile(s.substr(7), ' ')) p_.extern_.push_back({ n, nr_ }); return; }
        fehler("unbekannte Anweisung \"" + s + "\"");
    }
    // {bedingung} am Anfang abtrennen
    bool vorne(std::string& s, DlgAusdruck& a) {
        if (s.empty() || s[0] != '{') return true;
        size_t z = s.find('}'); if (z == std::string::npos) { fehler("'}' fehlt"); return false; }
        std::string b = s.substr(1, z - 1); s = trimm(s.substr(z + 1));
        return ausdruck(b, a);
    }
    void wahl(const std::string& roh, size_t einzug) {
        if (wahl_ != SIZE_MAX && einzug > einzug_) { fehler("Wahl innerhalb einer Wahl geht nicht, bitte eigenen Knoten nehmen"); return; }
        if (wahl_ != SIZE_MAX && einzug < einzug_) wahlZu();
        if (wahl_ == SIZE_MAX) { wahl_ = p_.ops.size(); einzug_ = einzug; neu(Op::Wahl); }
        else { gehe_.push_back(p_.ops.size()); neu(Op::Gehe); }
        std::string s = trimm(roh.substr(1)); Option o; o.zeile = nr_;
        vorne(s, o.bed);
        if (s.empty()) fehler("Wahl ohne Text");
        if (s.back() == ']') if (size_t k = s.rfind('['); k != std::string::npos && k > 0) { o.hinweis = trimm(s.substr(k + 1, s.size() - k - 2)); s = trimm(s.substr(0, k)); }
        o.text = s; o.start = p_.ops.size(); p_.ops[wahl_].optionen.push_back(o);
    }
    void ziele(const std::string& s, Op& o) {
        o.ziele = teile(s, '|');
        if (o.ziele.empty()) fehler("Sprung ohne Ziel");
        for (auto& z : o.ziele) if (!istName(z)) fehler("ungültiges Sprungziel \"" + z + "\"");
    }
    void befehl(std::string s) {
        DlgAusdruck bed; if (!vorne(s, bed)) return;
        if (s.rfind("->", 0) == 0) { Op& o = neu(Op::Sprung); o.bed = bed; ziele(s.substr(2), o); return; }
        if (s.rfind("wenn ", 0) == 0) {
            size_t z = s.find("->"); if (z == std::string::npos) { fehler("wenn ohne ->"); return; }
            DlgAusdruck b; if (!ausdruck(trimm(s.substr(5, z - 5)), b)) return;
            if (!bed.leer()) { fehler("{...} vor wenn bitte zusammenfassen"); return; }
            Op& o = neu(Op::Sprung); o.bed = b; ziele(s.substr(z + 2), o); return;
        }
        if (s.rfind("sonst", 0) == 0) {
            size_t z = s.find("->"); if (z == std::string::npos) { fehler("sonst ohne ->"); return; }
            Op& o = neu(Op::Sprung); o.bed = bed; ziele(s.substr(z + 2), o); return;
        }
        if (s[0] == '!') {
            std::string a = trimm(s.substr(1)); if (a.empty()) { fehler("leere Aktion"); return; }
            Op& o = neu(Op::Aktion); o.bed = bed; o.aktion = a; return;
        }
        if (s[0] == '~') {
            size_t g = s.find('='); if (g == std::string::npos) { fehler("Effekt ohne '='"); return; }
            char op = '='; size_t e = g; if (g > 0 && (s[g - 1] == '+' || s[g - 1] == '-')) { op = s[g - 1]; --e; }
            std::string var = trimm(s.substr(1, e - 1)); DlgAusdruck w;
            if (var.empty() || !Leser::buchstabe(var[0])) { fehler("ungültiger Variablenname \"" + var + "\""); return; }
            if (!ausdruck(trimm(s.substr(g + 1)), w)) return;
            Op& o = neu(Op::Effekt); o.bed = bed; o.var = var; o.op = op; o.wert = w; return;
        }
        size_t dp = s.find(':');
        if (dp == std::string::npos) { fehler("nicht verstanden: \"" + s + "\""); return; }
        std::string wer = trimm(s.substr(0, dp)), miene = "neutral", text = trimm(s.substr(dp + 1));
        if (size_t q = wer.find('/'); q != std::string::npos) { miene = wer.substr(q + 1); wer = wer.substr(0, q); }
        if (!istSprecher(wer)) { fehler("unbekannter Sprecher \"" + wer + "\""); return; }
        if (text.empty()) { fehler("leere Zeile von " + wer); return; }
        Op& o = neu(Op::Zeile); o.bed = bed; o.text = { wer, miene, text };
    }
};
}   // namespace

bool bedingung(const std::string& ausdruck, const Variablen& v, std::string* fehler) {
    DlgAusdruck a; std::string e;
    if (trimm(ausdruck).empty()) return true;
    if (!lies(ausdruck, a, e)) { if (fehler) *fehler = e; return false; }
    if (fehler) fehler->clear();
    return a.wert(v) != 0;
}

struct Dialoge::Daten { std::map<std::string, DlgPerson> p; };
Dialoge::Dialoge() : d(std::make_unique<Daten>()) {}
Dialoge::~Dialoge() = default;

bool Dialoge::laden(const std::string& ordner, std::string& fehler) {
    namespace fs = std::filesystem;
    d->p.clear(); fehler.clear();
    std::vector<std::string> f; std::error_code ec; std::vector<fs::path> dateien;
    for (fs::directory_iterator it(ordner, ec), end; !ec && it != end; it.increment(ec))
        if (it->path().extension() == ".txt") dateien.push_back(it->path());
    if (dateien.empty()) { fehler = "keine Gespräche gefunden in " + ordner; return false; }
    std::sort(dateien.begin(), dateien.end());
    for (auto& w : dateien) {
        std::string name = w.stem().string(); DlgPerson& p = d->p[name];
        p.name = name; p.datei = w.filename().string();
        std::string text = readText(w.string());
        if (text.empty()) f.push_back(p.datei + ":1: Datei ist leer oder nicht lesbar");
        Uebersetzer(p, f).lauf(text);
    }
    for (auto& m : f) fehler += (fehler.empty() ? "" : "\n") + m;
    return f.empty();
}

bool Dialoge::hatKnoten(const std::string& person, const std::string& knoten) const {
    auto it = d->p.find(person); return it != d->p.end() && it->second.knoten.count(knoten) > 0;
}
std::string Dialoge::spruch(const std::string& person, const std::string& art, uint32_t zufall) const {
    auto it = d->p.find(person); if (it == d->p.end()) return {};
    auto l = it->second.sprueche.find(art); if (l == it->second.sprueche.end() || l->second.empty()) return {};
    return tr(l->second[zufall % l->second.size()]);
}
std::vector<SzenenPlan> Dialoge::szenen() const { std::vector<SzenenPlan> r; for (auto& [n, p] : d->p) r.insert(r.end(), p.szenen.begin(), p.szenen.end()); return r; }
std::string Dialoge::auftrag(const std::string& person) const {
    auto it = d->p.find(person); return it == d->p.end() ? std::string() : it->second.auftrag;
}

// ---------------------------------------------------------------- Pruefung
std::vector<std::string> Dialoge::pruefe() const {
    std::vector<std::string> r;
    std::set<std::string> gesetzt; std::map<std::string, std::string> gelesen;    // Variable -> erste Fundstelle
    for (auto& [n, p] : d->p) {
        auto melde = [&](int z, const std::string& m) { r.push_back(p.datei + ":" + std::to_string(z) + ": " + m); };
        auto merke = [&](const DlgAusdruck& a, int z) {
            for (auto& k : a.k) if (k.t == T::Name && !gelesen.count(k.name)) gelesen[k.name] = p.datei + ":" + std::to_string(z);
        };
        auto lang = [&](const std::string& t, int z) { if (zeichen(t) > 130) melde(z, "Zeile hat " + std::to_string(zeichen(t)) + " Zeichen (höchstens 130)"); };
        bool person = personen().count(n) > 0;
        if (!person && n != "erzaehler" && n != "geschichte" && n != "szenen" && n != "naehe" && n != "schluss" && n != "malen" && n != "leben" && n != "neues") melde(1, "unbekannte DlgPerson \"" + n + "\"");
        if (person && !p.knoten.count(EINSTIEG)) melde(1, "@einstieg fehlt");

        for (const Op& o : p.ops) {
            merke(o.bed, o.zeile); merke(o.wert, o.zeile);
            if (o.art == Op::Zeile) {
                if (!MIENEN.count(o.text.miene)) melde(o.zeile, "unbekannte Miene \"" + o.text.miene + "\"");
                lang(o.text.text, o.zeile);
            } else if (o.art == Op::Effekt) {
                gesetzt.insert(o.var);
                if (o.var.rfind("v.", 0) == 0 && !spielVariable(o.var)) melde(o.zeile, "unbekannte DlgPerson in \"" + o.var + "\"");
                else if (o.var != "geld" && o.var.rfind("v.", 0) != 0 && spielVariable(o.var)) melde(o.zeile, "\"" + o.var + "\" setzt nur das Spiel");
                if (o.var == "geld" && o.op == '=') melde(o.zeile, "geld nur mit += und -= ändern");
            } else if (o.art == Op::Sprung) {
                for (auto& z : o.ziele) if (z != "ende" && !p.knoten.count(z)) melde(o.zeile, "Knoten \"" + z + "\" gibt es nicht");
            } else if (o.art == Op::Aktion) {
                auto t = teile(o.aktion, ' '); std::string arg = t.size() > 1 ? t[1] : "";
                static const std::set<std::string> ohne{ "zeigen", "schenken", "kleidung", "wagen_kaufen", "essen", "pause", "bild_weg", "quittung", "topf", "topf_geben", "topf_weg", "graffiti_weg", "bs_bild", "schueler_bild", "bs_verkauf", "bs_schenken" };
                bool gut = false;
                if (ohne.count(t[0])) gut = t.size() == 1;
                else if (t[0] == "bemalen") gut = t.size() == 2 && DINGE.count(arg) > 0;
                else if (t[0] == "erinnerung") gut = t.size() == 2 && personen().count(arg) > 0;
                else if (t[0] == "auftrag" || t[0] == "abliefern") {
                    gut = t.size() == 2 && personen().count(arg) > 0;
                    if (gut && (!d->p.count(arg) || d->p.at(arg).auftrag.empty())) melde(o.zeile, "Aktion \"" + o.aktion + "\", aber " + arg + " hat keine @auftrag-Zeile");
                } else if (t[0] == "farbe") gut = t.size() == 2 && FARBEN.count(arg) > 0;
                else if (t[0] == "ding") gut = t.size() == 2 && (arg == "weg" || DINGE.count(arg));
                else if (t[0] == "bekommen" || t[0] == "geben") gut = t.size() == 2 && DINGE.count(arg) > 0;
                else if (t[0] == "rein") gut = t.size() == 2 && RAEUME.count(arg) > 0; else if (t[0] == "raus") gut = t.size() == 1;
                else if (t[0] == "handgriff") gut = t.size() >= 3 && HANDGRIFFE.count(arg) > 0;
                else if (t[0] == "thema") { gut = t.size() >= 2 && t.size() <= 8; if (zeichen(o.aktion) > 48) melde(o.zeile, "Thema zu lang"); }
                else if (t[0] == "blick") gut = t.size() == 2; else if (t[0] == "weg" || t[0] == "bild_zeig") gut = t.size() == 2 && !arg.empty() && Leser::ziffer(arg[0]);
                else if (t[0] == "zeit") gut = t.size() == 2 && !arg.empty() && std::all_of(arg.begin(), arg.end(), Leser::ziffer);
                if (!gut) melde(o.zeile, "unbekannte Aktion oder falscher Parameter: \"" + o.aktion + "\"");
            } else if (o.art == Op::Wahl) {
                bool immer = false; if (o.optionen.size() > 7) melde(o.zeile, "zu viele Antworten in einer Liste");
                for (auto& w : o.optionen) { merke(w.bed, w.zeile); lang(w.text, w.zeile); if (zeichen(w.hinweis) > 50) melde(w.zeile, "Hinweis in [] zu lang (höchstens 50)"); immer |= w.bed.leer(); }
                if (!immer) {
                    // alle Grenzwerte der beteiligten Variablen durchprobieren: gibt es einen Stand ohne jede Wahl?
                    std::map<std::string, std::set<int>> werte; std::set<int> zahlen{ 0, 1 };
                    for (auto& w : o.optionen) for (auto& k : w.bed.k) { if (k.t == T::Name) werte[k.name]; if (k.t == T::Zahl) for (int e = -1; e <= 1; ++e) zahlen.insert(k.zahl + e); }
                    std::vector<std::string> nam; for (auto& [k, x] : werte) nam.push_back(k);
                    std::vector<int> z(zahlen.begin(), zahlen.end()); Variablen probe; bool leer = false; int runden = 0;
                    std::vector<size_t> st(nam.size(), 0);
                    for (; !leer && ++runden < 200000;) {
                        for (size_t i = 0; i < nam.size(); ++i) probe.set(nam[i], z[st[i]]);
                        leer = std::none_of(o.optionen.begin(), o.optionen.end(), [&](const Option& w) { return w.bed.wert(probe) != 0; });
                        size_t i = 0; while (i < st.size() && ++st[i] == z.size()) st[i++] = 0;
                        if (i == st.size()) break;
                    }
                    if (leer) melde(o.zeile, "hier kann es passieren, dass keine Wahl übrig bleibt");
                }
                for (auto& w : o.optionen) {      // laeuft der Rumpf ins Leere?
                    size_t e = w.start; while (p.ops[e].art != Op::Gehe) ++e;
                    bool springt = e > w.start && p.ops[e - 1].art == Op::Sprung && p.ops[e - 1].bed.leer();
                    if (!springt && p.ops[p.ops[e].nach].art == Op::Ende) melde(w.zeile, "Wahl ohne Ziel: \"" + w.text + "\"");
                }
            }
        }
        // toter Text hinter einem unbedingten Sprung
        for (size_t i = 0; i + 1 < p.ops.size(); ++i)
            if (p.ops[i].art == Op::Sprung && p.ops[i].bed.leer() && p.ops[i + 1].art != Op::Gehe && p.ops[i + 1].art != Op::Ende)
                melde(p.ops[i + 1].zeile, "wird nie erreicht, davor steht ein Sprung");

        // Erreichbarkeit und: kommt man von ueberall wieder heraus?
        std::map<std::string, std::set<std::string>> kante; std::set<std::string> raus;
        for (size_t i = 0; i < p.reihe.size(); ++i) {
            const std::string& k = p.reihe[i];
            for (size_t j = p.knoten.at(k); p.ops[j].art != Op::Ende; ++j) if (p.ops[j].art == Op::Sprung) for (auto& z : p.ops[j].ziele) { if (z == "ende") raus.insert(k); else kante[k].insert(z); }
            size_t e = p.knoten.at(k); while (p.ops[e].art != Op::Ende) ++e;
            if (e == p.knoten.at(k)) melde(p.knotenZeile.at(k), "Knoten \"" + k + "\" ist leer");
            else if (!(p.ops[e - 1].art == Op::Sprung && p.ops[e - 1].bed.leer()) && !(p.ops[e - 1].art == Op::Gehe)) raus.insert(k);
        }
        std::set<std::string> da; std::vector<std::string> offen;
        auto geh = [&](const std::string& k) { if (p.knoten.count(k) && da.insert(k).second) offen.push_back(k); };
        geh(EINSTIEG); for (auto& z : p.szenen) if (z.ort.empty() || !(RAEUME.count(z.ort) || Leser::ziffer(z.ort[0]) || z.ort[0] == '-')) melde(z.zeile, "@szene: unbekannter Ort \"" + z.ort + "\"");
        for (auto& [k, z] : p.extern_) { if (!p.knoten.count(k)) melde(z, "@extern: Knoten \"" + k + "\" gibt es nicht"); geh(k); }
        while (!offen.empty()) { std::string k = offen.back(); offen.pop_back(); for (auto& z : kante[k]) geh(z); }
        for (auto& k : p.reihe) if (!da.count(k)) melde(p.knotenZeile.at(k), "Knoten \"" + k + "\" ist nie erreichbar");
        for (bool neu = true; neu;) { neu = false; for (auto& [k, zz] : kante) if (!raus.count(k)) for (auto& z : zz) if (raus.count(z)) { raus.insert(k); neu = true; break; } }
        for (auto& k : p.reihe) if (!raus.count(k)) melde(p.knotenZeile.at(k), "aus Knoten \"" + k + "\" führt kein Weg zum Ende");

        // Spruchlisten
        for (auto& [a, l] : p.sprueche) {
            int z = p.spruchZeile.at(a);
            if (std::find(SPRUCHARTEN.begin(), SPRUCHARTEN.end(), a) == SPRUCHARTEN.end()) melde(z, "unbekannte Spruchliste \"" + a + "\"");
            if (l.size() < 2) melde(z, "Spruchliste \"" + a + "\" braucht mindestens 2 Zeilen");
            for (auto& s : l) { lang(s, z); if (a == "handel_angebot" && s.find("{preis}") == std::string::npos) melde(z, "handel_angebot ohne {preis}: \"" + s + "\""); }
        }
        if (person) for (auto& a : SPRUCHARTEN) if (!p.sprueche.count(a)) melde(1, "Spruchliste \"" + a + "\" fehlt");

        // Auftrag: merkmal>=zahl ... | Beschreibung
        if (!p.auftrag.empty()) {
            size_t t = p.auftrag.find('|');
            if (t == std::string::npos || trimm(p.auftrag.substr(t + 1)).empty()) melde(p.auftragZeile, "@auftrag ohne Beschreibung hinter '|'");
            auto w = teile(p.auftrag.substr(0, t), ' '); if (w.empty()) melde(p.auftragZeile, "@auftrag ohne Wünsche");
            for (auto& x : w) {
                size_t o = x.find_first_of("<>"); if (o == std::string::npos) { melde(p.auftragZeile, "@auftrag: \"" + x + "\" ist kein Wunsch"); continue; }
                size_t zb = o + 1 + (o + 1 < x.size() && x[o + 1] == '=');
                std::string z = x.substr(zb); bool zahl = !z.empty() && std::all_of(z.begin(), z.end(), [](char c) { return Leser::ziffer(c) || c == '.'; });
                if (!ZUEGE.count(x.substr(0, o))) melde(p.auftragZeile, "@auftrag: unbekanntes Merkmal \"" + x.substr(0, o) + "\"");
                if (!zahl) melde(p.auftragZeile, "@auftrag: \"" + x + "\" ohne Zahl");
            }
        }
    }
    for (auto& [v, wo] : gelesen) if (!spielVariable(v) && !gesetzt.count(v)) r.push_back(wo + ": Variable \"" + v + "\" wird gefragt, aber nirgends gesetzt");
    return r;
}

// ---------------------------------------------------------------- Gespraech
void Gespraech::start(const Dialoge& d, const std::string& person, const std::string& knoten, Variablen& v) {
    d_ = &d; v_ = &v; person_ = person; art_ = Art::Ende; wahlText_.clear(); wahlIdx_.clear(); hinweise_.clear(); aktion_.clear(); spur_.clear();
    if (d.d->p.count(person) && springe(knoten.empty() ? EINSTIEG : knoten)) lauf();
}
bool Gespraech::springe(const std::string& ziel) {
    if (ziel == "ende") { art_ = Art::Ende; return false; }
    const DlgPerson& p = d_->d->p.at(person_); auto it = p.knoten.find(ziel);
    if (it == p.knoten.end()) { logLine("Dialog: " + person_ + " hat keinen Knoten \"" + ziel + "\""); v_->set("_dialog_fehler", 1); art_ = Art::Ende; return false; }
    knoten_ = ziel; pos_ = it->second; if (spur_.size() < 1000) spur_.push_back(ziel); return true;
}
void Gespraech::lauf() {
    const DlgPerson& p = d_->d->p.at(person_);
    for (int schutz = 0; schutz < 5000; ++schutz) {
        const Op& o = p.ops[pos_];
        if (!o.bed.leer() && !o.bed.wert(*v_)) { ++pos_; continue; }
        switch (o.art) {
        case Op::Zeile: zeile_ = o.text; zeile_.text = tr(zeile_.text); art_ = Art::Zeile; return;
        case Op::Effekt: {
            int w = o.wert.wert(*v_), n = o.op == '=' ? w : v_->get(o.var) + (o.op == '+' ? w : -w);
            if (o.var.rfind("v.", 0) == 0) n = std::clamp(n, -100, 100);
            v_->set(o.var, n); ++pos_; break;
        }
        case Op::Sprung: {
            std::string z = o.ziele[0];
            if (o.ziele.size() > 1) {      // reihum, damit nichts zweimal hintereinander kommt
                std::string k = "_dreh." + person_ + "." + z; int i = v_->get(k);
                z = o.ziele[size_t(i) % o.ziele.size()]; v_->set(k, (i + 1) % int(o.ziele.size()));
            }
            if (!springe(z)) return;
            break;
        }
        case Op::Aktion: aktion_ = o.aktion; art_ = Art::Aktion; return;
        case Op::Wahl:
            wahlText_.clear(); wahlIdx_.clear(); hinweise_.clear();
            for (auto& w : o.optionen) if (w.bed.leer() || w.bed.wert(*v_)) { wahlText_.push_back(tr(w.text)); wahlIdx_.push_back(w.start); hinweise_.push_back(tr(w.hinweis)); }
            if (wahlText_.empty()) { pos_ = o.nach; break; }
            art_ = Art::Wahl; return;
        case Op::Gehe: pos_ = o.nach; break;
        case Op::Ende: art_ = Art::Ende; return;
        }
    }
    logLine("Dialog: Endlosschleife bei " + person_ + " in Knoten \"" + knoten_ + "\", Gespräch beendet");
    v_->set("_dialog_fehler", 1); art_ = Art::Ende;
}
void Gespraech::weiter() { if (art_ == Art::Zeile) { ++pos_; lauf(); } }
void Gespraech::waehle(int i) { if (art_ == Art::Wahl && i >= 0 && i < int(wahlIdx_.size())) { pos_ = wahlIdx_[size_t(i)]; lauf(); } }
void Gespraech::aktionFertig(int ergebnis) { if (art_ == Art::Aktion) { if (ergebnis >= 0) v_->set("ergebnis", ergebnis); ++pos_; lauf(); } }
