// Der lange Schluss: was man getan hat, entscheidet, wie es ausgeht. Kapitel 8 bis 10 und neun Enden.
#include "game/Spiel.h"

static std::string id(Wer w) { return profil(w).id; }

const std::array<EndeInfo, 9>& enden() {
    static const std::array<EndeInfo, 9> E{ {
        { "Die zehnte Klingel", "Ein sehr gutes Ende", "Du bist geblieben, und viele Leute sind deine Freunde." },
        { "Ein Teller mehr", "Ein gutes Ende", "Du bist geblieben. Es sind wenige Freunde, aber echte." },
        { "Der Zug um 21 Uhr 40", "Ein trauriges, schönes Ende", "Du bist gegangen, und jemand vermisst dich." },
        { "Hin und zurück", "Ein sehr gutes Ende", "Du bist gegangen und wiedergekommen. Die Tonne brannte noch." },
        { "Keiner winkt", "Ein trauriges Ende", "Du bist gegangen, ohne dass dich jemand richtig kannte." },
        { "Zwölf Stühle", "Ein trauriges Ende", "Du hast viel verkauft, aber kaum jemand saß je bei dir." },
        { "Übermalt", "Ein schlechtes Ende", "Du hast zu viele Leute verletzt und es nicht gutgemacht." },
        { "Ein leerer Teller", "Ein trauriges Ende", "Du hast Freunde. Aber jemand fehlt, und das liegt an dir." },
        { "Noch einmal klingeln", "Ein gutes Ende", "Du hast Fehler gemacht und dich entschuldigt." } } };
    return E;
}

bool Spiel::gegangen(Wer w) const {      // kommt nicht mehr
    const std::string n = id(w); return n == "brzoska" ? var.get("brzoska_weg") != 0 : n == "kiki" ? var.get("kiki_nie") != 0 : n == "tomek" && var.get("tomek_verraten") == 1 && var.get("sorry_tomek") != 2;
}
bool Spiel::verletzt(Wer w) const {
    auto g = [&](const char* k) { return var.get(k); }; const std::string n = id(w);
    if (n == "brzoska" && g("brzoska_weg")) return true;      // das laesst sich nicht mehr gutmachen
    if (g(("sorry_" + n).c_str()) == 2) return false;
    if (n == "brzoska" && (g("brzoska_post") == 3 || g("brief_gelesen") == 2 || g("sandmann_augen"))) return true;
    if (n == "nilay" && (g("nilay_erpresst") || g("nilay_zu") == 2 || g("nilay_rat") == 4 || g("kleid_verdacht"))) return true;
    if (n == "tomek" && (g("tomek_verraten") == 1 || g("tomek_belogen"))) return true;
    if (n == "kiki" && (g("kiki_nie") || g("kiki_verraten") == 1 || g("kiki_erpresst"))) return true;
    if (n == "adomeit" && (g("adomeit_verraten") || g("adomeit_belogen"))) return true;
    if (n == "juri" && (g("juri_geklaut") == 1 || (g("juri_wahrheit") == 2 && vertrauen(w) < 40))) return true;
    return kennt(w) && vertrauen(w) <= -15;
}
bool Spiel::freund(Wer w) const { return !verletzt(w) && !gegangen(w) && ((vertrauen(w) >= 35 && naehe(w) >= 2) || (vertrauen(w) >= 70 && naehe(w) >= 1)); }
int Spiel::zaehle(bool (Spiel::*f)(Wer) const) const { int n = 0; for (int i = 1; i <= int(Wer::Juri); i++) n += (this->*f)(Wer(i)); return n; }

int Spiel::endeNummer() const {
    const int schuld = zaehle(&Spiel::verletzt), fr = zaehle(&Spiel::freund), weg = zaehle(&Spiel::gegangen); int gut = 0; for (int i = 1; i <= int(Wer::Juri); i++) gut += var.get("sorry_" + id(Wer(i))) == 2;
    const bool bleibt = var.get("entschluss") != 2, zu = var.get("frost") == 3;
    if (schuld >= 4 || (schuld >= 2 && fr <= 1) || (zu && schuld >= 1 && fr <= 1)) return 7;
    if (zu && fr < 4) return bleibt ? 6 : 5;
    if (!bleibt) return fr >= 5 && schuld < 2 ? 4 : fr >= 2 ? 3 : 5;
    if ((weg > 0 || schuld >= 2) && fr >= 2) return 8;
    if (gut >= 1 && schuld == 0 && fr >= 2) return 9;
    return fr >= 5 ? 1 : fr >= 2 ? 2 : 6;
}

// Was aus jemandem wird. 2 = ihr seid Freunde, 1 = es blieb beim Gruessen, 0 = du hast ihn oder sie verletzt
Nachher Spiel::nachher(Wer w) const {
    static const char* T[9][3] = { { "", "", "" },
        { "Kocht weiter für vier. Den Teller am Rand deckt sie nicht mehr.", "Winkt aus dem Fenster, wenn sie dich hört. Sie sieht ja so schlecht.", "Hat dir einen eigenen Löffel hingelegt. Dein Name steht drauf, mit Nagellack." },
        { "Erzählt ihren Maschinen, was du getan hast. Maschine vier glaubt es nicht.", "Sagt Hallo und hat noch dreißig Sätze übrig.", "Hat Maschine vier nach dir benannt. Sie tropft." },
        { "Repariert alles im Viertel. Deine Tür lässt er aus.", "Hebt die Hand, wenn du vorbeigehst. Ungefähr drei Zentimeter.", "Klopft jeden Sonntag. Sagt, er muss nach dem Scharnier sehen." },
        { "Grüßt dich korrekt. Mehr steht nicht in der Vorschrift.", "Hat deine Standgebühr vergessen. Zum ersten Mal in elf Jahren.", "Hat eine neue Mappe. Darauf steht: Freunde. Es ist schon ein Blatt drin." },
        { "Sprüht überall in Unterwerk. Um deine Wand macht sie einen Bogen.", "Gibt dir neuerdings Punkte. Verrät aber nicht, wie viele.", "Sprüht jetzt mit Genehmigung. Ganz unten in der Ecke steht dein Name." },
        { "Hat deine Seite im Buch mit einer Klammer zugeklemmt.", "Schreibt dich jeden Tag ein und jeden Abend aus.", "Hat dir den zweiten Stuhl im Pförtnerhaus gegeben. Der Hund war einverstanden." },
        { "Wohnt noch in Zimmer 412. Dein Bild steht mit dem Gesicht zur Wand.", "Fragt manchmal, ob du neue Bilder hast. Und bleibt dann noch kurz.", "Ist aus dem Hotel ausgezogen. In ihrer Küche steht ein Topf, der viel zu groß ist." },
        { "Zählt wieder Züge. Dir sagt er die Zahl nicht mehr.", "Winkt dir von der Treppe. Mit der Hand, die gerade klebt.", "Hat ein Fahrrad. Es ist zu groß, und er fährt trotzdem jeden Tag bei dir vorbei." } };
    if (w == Wer::Juri && freund(w) && var.get("entschluss") == 2) return { 2, "Zählt jeden Zug. Bei dem um 21 Uhr 40 winkt er, auch wenn er leer ist." };
    if (w == Wer::Brzoska && var.get("brzoska_weg")) return { 0, "Ist fort. Die Gardine hängt noch. Keiner hat ihre Adresse." };
    const int s = verletzt(w) ? 0 : freund(w) ? 2 : 1; return { s, kennt(w) ? T[int(w)][s] : "Ihr habt nie miteinander geredet." };
}

// ---------------------------------------------------------------- Kapitel 8 bis 10
static bool frei(const Spiel& s, Wer w) { return s.kennt(w) && !s.gegangen(w) && s.vertrauen(w) >= -40 && !(id(w) == "brzoska" && s.var.get("brzoska_fort")); }
std::vector<Ziel> Spiel::zieleSchluss() const {
    std::vector<Ziel> z; const int k = kapitel(), ab = var.get("k" + std::to_string(k) + "_tag");
    if (k == 8) {
        int da = 0, geht = 0; for (int i = 1; i <= int(Wer::Juri); i++) { Wer w = Wer(i); const bool schon = var.get("da_" + id(w)) >= std::max(1, ab); da += schon; geht += schon || frei(*this, w); }
        if (int soll = std::min(5, geht)) z.push_back({ "Frag Leute, wie es ihnen geht (rede mit ihnen)", da, soll });
        z.push_back({ "Kauf Holz für den Winter (an deinem Schlafplatz, einmal am Tag)", var.get("holz"), 5 });
        z.push_back({ "Sei ab 19 Uhr in deinem Atelier und mach Feuer", var.get("frost") != 0, 1 });
    } else if (k == 9) {
        int n = 0, geht = 0; for (int i = 1; i <= int(Wer::Juri); i++) { bool schon = var.get("brief_" + id(Wer(i))) != 0; n += schon; geht += schon || frei(*this, Wer(i)); }
        if (int soll = std::min(5, geht)) z.push_back({ "Erzähl anderen von dem Brief (höchstens zwei am Tag)", n, soll });
        z.push_back({ "Entscheide dich am vierten Abend an deinem Schlafplatz", var.get("entschluss") != 0, 1 });
    } else if (k == 10) {
        int neu = 0; for (auto& w : werke) neu += w.id > var.get("k10_werk"); z = { { "Mal ein letztes Bild für Unterwerk", neu, 1 }, { "Drei Tage bis zum letzten Abend", tag - ab, 3 }, { "Geh ab 19 Uhr in den Hinterhof", 0, 1 } };
    }
    return z;
}
void Spiel::schlussTaten(std::vector<Moeglich>& m, int wer) const {
    const int k = kapitel(); if (k < 8) return; auto z = zieleSchluss(); auto fertigBis = [&](size_t letzte) { bool a = true; for (size_t i = 0; i + letzte < z.size(); i++) a &= z[i].fertig(); return a; };
    if (wer > 0) {
        const std::string n = id(Wer(wer)); if (leute[wer].inSzene || leute[wer].modus != Person::Plan || leute[wer].hoch > 0) return;
        if (verletzt(Wer(wer)) && (!var.get("sorry_" + n) || var.get("sorry_tag_" + n) + 2 <= tag)) m.push_back({ Tat::Sorry, wer, "Dich entschuldigen" });
        if (k == 9 && !var.get("brief_" + n) && kennt(Wer(wer)) && var.get("brief_heute_" + std::to_string(tag)) < 2) m.push_back({ Tat::Brief, wer, "Vom Brief erzählen" });
        return;
    }
    const bool lager = raum() == Raum::Strasse && std::abs(Viertel::ort(Punkt::Schlafplatz).x - ich.pos.x) < 1.6f;
    if (k == 8 && lager && var.get("holz") < 5 && var.get("holz_tag") != tag) m.insert(m.begin(), { Tat::Holz, 0, "Holz kaufen (20 €)" });
    if (k == 8 && raum() == Raum::Atelier && stunde >= 19 && fertigBis(1)) m.insert(m.begin(), { Tat::Frost, 0, "Feuer machen und warten" });
    if (k == 9 && lager && stunde >= 18 && tag >= var.get("k9_tag") + 3 && fertigBis(1) && var.get("brief_warten") != tag) m.insert(m.begin(), { Tat::Entscheiden, 0, "Den Brief beantworten" });
    if (k == 10 && raum() == Raum::Hof && stunde >= 19 && fertigBis(1)) m.insert(m.begin(), { Tat::Schluss, 0, "Der letzte Abend beginnt" });
}
void Spiel::hierVars() { for (int i = 1; i <= int(Wer::Juri); i++) { const Person& p = leute[i]; var.set("hier_" + id(Wer(i)), p.da && p.inSzene); } }
void Spiel::frostAbend() {
    std::vector<int> l; for (int i = 1; i <= int(Wer::Juri); i++) if (frei(*this, Wer(i)) && vertrauen(Wer(i)) >= -10) l.push_back(i);
    if (l.empty()) l.push_back(int(Wer::Juri));      // Juri kommt immer
    stelle(Raum::Atelier, l); hierVars();
}
int Spiel::letzterAbend() {
    setzeVars(); const int e = endeNummer(); std::vector<int> l; auto da = [&](const char* n) { Wer w = werVonId(n); if (!gegangen(w) && !verletzt(w)) l.push_back(int(w)); };
    if (e == 5) { for (auto n : { "juri", "brzoska", "adomeit" }) if (kennt(werVonId(n)) && naehe(werVonId(n)) > 0) da(n); }
    else if (e == 6) { for (auto n : { "brzoska", "sandmann", "juri" }) if (kennt(werVonId(n)) && vertrauen(werVonId(n)) >= 20) da(n); }
    else if (e == 7) { for (auto n : { "sandmann", "juri" }) if (!gegangen(werVonId(n))) l.push_back(int(werVonId(n))); }
    else for (int i = 1; i <= int(Wer::Juri); i++) { Wer w = Wer(i); if (gegangen(w) || verletzt(w) || !kennt(w)) continue; if (e == 2 || e == 3 ? freund(w) : vertrauen(w) >= 10) l.push_back(i); }
    int haengt = 0; Werk* neu = nullptr; for (auto& w : werke) { haengt += w.status == WerkStatus::Wand && w.an < 0; if (w.id > var.get("k10_werk") && w.status == WerkStatus::Eigen) neu = &w; } if (neu && haengt < 8) { neu->status = WerkStatus::Wand; neu->an = -1; }
    stelle(Raum::Hof, l); hierVars(); return e;
}
