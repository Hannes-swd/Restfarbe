#include "art/Auge.h"
#include "art/Messung.h"

static const char* const ZUEGE[ZUG_ANZAHL] = { "dunkel", "hell", "bunt", "ruhig", "wild", "warm", "kalt", "detail", "leer", "flaechig", "rot", "orange", "gelb", "gruen", "blau", "violett", "symmetrie", "kontrast" };
const char* zugName(int z) { return z >= 0 && z < ZUG_ANZAHL ? ZUEGE[z] : ""; }
int zugIndex(const std::string& name) { for (int i = 0; i < ZUG_ANZAHL; i++) if (name == ZUEGE[i]) return i; return -1; }

// ---- Unterschrift: 16x12 Felder, je 5 Bit Helligkeit und 3 Bit Farbart (0 = blankes Papier) ----
static std::array<uint8_t, 192> unterschrift(const Messung& m) {
    std::array<uint8_t, 192> s{};
    for (int j = 0; j < 12; j++) for (int i = 0; i < 16; i++) {
        float L = 0, d = 0, n = 0; std::array<float, 8> art{};
        for (int y = m.h * j / 12; y < m.h * (j + 1) / 12; y++) for (int x = m.w * i / 16; x < m.w * (i + 1) / 16; x++) {
            const Feld& f = m.f[size_t(y) * m.w + x]; L += f.lab.x; d += f.deck; n += 1;
            float bunt = glm::clamp((f.bunt - 10.f) / 20.f, 0.f, 1.f) * f.deck; art[1] += f.deck - bunt;
            for (int k = 0; k < 6; k++) art[size_t(2 + k)] += bunt * f.ton[size_t(k)];
        }
        int a = 0; if (d / n > 0.12f) a = int(std::max_element(art.begin() + 1, art.end()) - art.begin());
        s[size_t(j) * 16 + i] = uint8_t(std::clamp(int(L / n * 0.32f), 0, 31) << 3 | a);
    }
    return s;
}

// Wie gleich sind zwei Bilder? Felder, die herausstechen, zaehlen mehr als Hintergrund. Kleine Verschiebungen sind erlaubt.
float bildGleichheit(const std::array<uint8_t, 192>& a, const std::array<uint8_t, 192>& b, bool gespiegelt) {
    auto gewicht = [](const std::array<uint8_t, 192>& s) {
        std::array<float, 192> g{}; std::array<int, 8> h{}; float mL = 0;
        for (uint8_t v : s) { h[v & 7]++; mL += float(v >> 3) / 192.f; }
        for (size_t i = 0; i < 192; i++) g[i] = 0.06f + std::min(std::abs(float(s[i] >> 3) - mL) * 0.07f, 0.6f) + 0.5f * (1.f - float(h[s[i] & 7]) / 192.f);
        return g;
    };
    auto ga = gewicht(a), gb = gewicht(b); float best = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        float s = 0, n = 0;
        for (int y = 0; y < 12; y++) for (int x = 0; x < 16; x++) {
            int bx = (gespiegelt ? 15 - x : x) + dx, by = y + dy; if (bx < 0 || by < 0 || bx > 15 || by > 11) continue;
            size_t i = size_t(y) * 16 + x, k = size_t(by) * 16 + bx; if ((a[i] & 7) == 0 && (b[k] & 7) == 0) continue;     // beide blank: sagt nichts
            float w = std::max(ga[i], gb[k]), dL = std::abs(float(a[i] >> 3) - float(b[k] >> 3));
            float u = clamp01(1.f - std::max(dL - 1.f, 0.f) / 7.f), art = (a[i] & 7) == (b[k] & 7) ? 1.f : ((a[i] & 7) == 0 || (b[k] & 7) == 0 ? 0.25f : 0.5f);
            s += w * u * art; n += w;
        }
        if (n > 1.2f) best = std::max(best, s / n - 0.015f * float(std::abs(dx) + std::abs(dy)));
    }
    return best;
}

// ---- Saetze ----
static std::string zahl(int n) {
    static const char* W[] = { "null", "ein", "zwei", "drei", "vier", "fünf", "sechs", "sieben", "acht", "neun", "zehn", "elf", "zwölf" };
    return n >= 0 && n <= 12 ? W[n] : std::to_string(n);
}
static std::string zeit(float s) {
    if (s < 1.5f) return "eine Sekunde";
    if (s < 90.f) return std::to_string(int(s + 0.5f)) + " Sekunden";
    int m = int(s / 60.f + 0.5f); return zahl(m) + " Minuten";
}
static std::string gross(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }

struct Satz { float wichtig; std::string text; };

static void schreibeNotizen(Gutachten& g, const Messung& m, float gesamt, bool gespiegelt, uint32_t saat) {
    std::vector<Satz> S; uint32_t lauf = saat;
    auto eins = [&](std::initializer_list<std::string> v) { lauf = hashU(lauf + 91u); return *(v.begin() + ptrdiff_t(lauf % uint32_t(v.size()))); };
    auto sag = [&](float w, std::string t) { lauf = hashU(lauf + 17u); S.push_back({ w > 4.f && w < 8.f ? w + 1.6f * (hashF(lauf) - 0.5f) : w, std::move(t) }); };      // etwas Wuerfel, damit nicht immer dasselbe Lob gewinnt
    const std::string gemalt = zeit(g.aktivSekunden), davor = zeit(gesamt), prozent = std::to_string(int(g.bedeckt * 100.f + 0.5f)) + " %";
    const bool gewartet = gesamt > 45.f && g.aktivSekunden < gesamt * 0.12f;
    static const char* ORTE[3][3] = { { "links oben", "oben", "rechts oben" }, { "links", "in der Mitte", "rechts" }, { "links unten", "unten", "rechts unten" } };
    static const char* GEGEN[3][3] = { { "rechts unten", "unten", "links unten" }, { "rechts", "am Rand", "links" }, { "rechts oben", "oben", "links oben" } };

    if (g.leer) {
        sag(10, eins({ "Das Blatt ist leer.", "Da ist nichts drauf. Ich habe auch hinten nachgesehen.", "Noch ist das nur Papier." }));
        if (g.striche > 0) sag(8, zahl(g.striche) == "ein" ? "Einen Strich hast du gemacht, sehen kann man ihn nicht." : gross(zahl(g.striche)) + " Striche hast du gemacht, sehen kann man davon nichts.");
        if (gewartet) sag(9, "Du hast " + davor + " davor gesessen und nichts gemalt."); else sag(5, "Ein erster Strich reicht zum Anfangen.");
    } else {
        if (g.kopie) sag(20, gespiegelt ? eins({ "Das kenne ich schon, nur andersherum.", "Das ist dein altes Bild, einmal gespiegelt." }) : eins({ "Das hast du schon einmal gemalt, fast genauso.", "Dieses Bild kenne ich. Es sieht aus wie eins von deinen alten.", "Zweimal dasselbe Bild. Beim zweiten Mal staunt keiner mehr." }));
        if (g.faul) sag(18, g.striche == 1 ? eins({ "Das ist ein Strich. Einer.", "Ein einziger Strich. Mutig, aber es ist ein Strich." }) : eins({ "Das sind " + zahl(g.striche) + " Striche. Ich habe nachgezählt.", gross(zahl(g.striche)) + " Striche, dann war Schluss.", "Mit " + zahl(g.striche) + (g.striche > 4 ? "" : "") + " Strichen fängt ein Bild erst an." }));
        if (g.gekritzel) {
            std::string k = std::to_string(m.kehren);
            sag(18, eins({ k + "-mal hin und her, kreuz und quer. Das ist Gekritzel.", "Die Hand ist " + k + "-mal umgekehrt, der Kopf war dabei woanders.", "Viel Schwung, kein Plan: " + k + " Richtungswechsel und keine Form, die ich benennen könnte." }));
        }
        if (g.gekritzel) {
            if (g.farben >= 3) sag(10, eins({ gross(zahl(g.farben)) + " Farben durcheinander machen es nicht bunter, nur lauter.", "Die " + zahl(g.farben) + " Farben kommen sich ständig in die Quere." }));
            sag(6, eins({ "Such dir eine Form und mal die zuerst.", "Fang mit einer Sache an, die du wirklich siehst.", "Einmal langsam wäre mehr gewesen als zehnmal schnell." }));
        }
        if (gewartet) sag(17, eins({ "Du hast " + davor + " davor gesessen, aber nur " + gemalt + " gemalt.", "Vom Warten wird es nicht besser: " + davor + " insgesamt, davon " + gemalt + " gemalt." }));

        const bool arm = g.faul || g.gekritzel;
        // Farbe
        int stark = -1; float sv = 0; for (int z = Z_rot; z <= Z_violett; z++) if (g.zug[size_t(z)] > sv) { sv = g.zug[size_t(z)]; stark = z; }
        static const char* FARBWORT[6] = { "Rot", "Orange", "Gelb", "Grün", "Blau", "Violett" };
        if (!arm && g.farben <= 1 && g.bedeckt > 0.45f && m.formen < 3) sag(12, eins({ "Eine Farbe von Rand zu Rand. Das ist gestrichen, nicht gemalt.", prozent + " vom Blatt in einem Ton. So streicht man eine Wand." }));
        else if (!arm && sv > 0.62f) { std::string f = FARBWORT[stark - Z_rot]; sag(6.f + sv * 2.f, eins({ "Das " + f + " hält alles zusammen.", "Viel " + f + ". Danach sieht man es noch, wenn man wegschaut.", "Ein Bild ganz in " + f + ". Das traut man sich oder man lässt es." })); }
        else if (!arm && g.farben >= 6 && g.zug[Z_bunt] > 0.6f) sag(7, eins({ gross(zahl(g.farben)) + " Farben, und sie vertragen sich.", "Ich sehe " + zahl(g.farben) + " Farben. Keine davon steht nur so herum." }));
        else if (!arm && g.farben == 1 && g.zug[Z_detail] > 0.35f) sag(6, eins({ "Nur eine Farbe, und es fehlt keine zweite.", "Mit einem einzigen Ton gezeichnet. Das geht nur, wenn die Linien sitzen." }));

        // Hell und Dunkel
        float ko = g.zug[Z_kontrast];
        if (ko < 0.22f) sag(g.faul ? 4.f : 8.f, eins({ "Hell und dunkel liegen zu dicht beieinander. Aus drei Schritten sieht man kaum etwas.", "Dem Bild fehlt etwas richtig Helles oder richtig Dunkles." }));
        else if (ko > 0.75f && !arm) sag(5.5f, m.hellAufDunkel ? eins({ "Das Helle springt richtig aus dem Dunkeln heraus.", "Die hellen Stellen leuchten, weil du das Dunkle drumherum gelassen hast." }) : eins({ "Die dunklen Stellen geben dem Bild Halt.", "Hell gegen dunkel, das erkennt man von der anderen Straßenseite." }));

        // Wo schaut man zuerst hin?
        static const char* WORT[12] = { "Schwarz", "Weiß", "Braun", "Rot", "Orange", "Gelb", "Grün", "Türkis", "Blau", "Violett", "Rosa", "Grau" };
        if (!arm && m.blickFarbe >= 0 && m.formen >= 2 && m.blickStark > 26.f && m.blickAnteil < 0.35f) { std::string f = WORT[m.blickFarbe], o = ORTE[m.blickY][m.blickX]; sag(5.8f, eins({ "Zuerst sieht man das " + f + " " + o + ", dann erst den Rest.", "Das " + f + " " + o + " zieht den Blick an.", "Mein Auge landet immer wieder " + o + " beim " + f + "." })); }

        // Aufbau
        if (m.schief > 0.42f && m.formen >= 2 && !g.gekritzel) sag(7.5f, std::string("Alles drängt sich ") + ORTE[m.ortY][m.ortX] + ", " + GEGEN[m.ortY][m.ortX] + " passiert nichts.");
        else if (!arm && m.aufbau > 0.72f) sag(5, eins({ "Volle und ruhige Stellen wechseln sich ab, das Auge hat etwas zum Wandern.", "Der Platz ist gut verteilt. Nichts fällt vom Blatt." }));
        if (!arm && g.zug[Z_symmetrie] > 0.72f && m.formen >= 3) sag(7, eins({ "Links und rechts sind fast gleich. Das wirkt feierlich.", "Man könnte das Bild in der Mitte falten." }));
        if (g.zug[Z_leer] > 0.72f && !g.faul && !g.gekritzel) sag(g.koennen > 42 ? 5.f : 6.5f, g.koennen > 42 ? "Nur " + prozent + " vom Blatt sind bemalt, der Rest darf Luft sein." : "Nur " + prozent + " vom Blatt sind bemalt. Der Rest wirkt vergessen, nicht frei gelassen.");

        // Formen und Arbeit
        if (!arm && m.formen >= 15 && m.rang < 0.2f) sag(9, eins({ std::to_string(m.formen) + " einzelne Teile, alle gleich groß und verstreut. Keins gehört zum anderen.", "Das sieht aus wie ausgeschüttet: " + std::to_string(m.formen) + " Teile und keins davon ist wichtig." }));
        else if (!arm && m.formen >= 4) sag(m.formen >= 12 ? 7.f : 5.2f, m.formen >= 12 ? eins({ "Ich zähle " + zahl(m.formen) + " Formen. Man findet beim zweiten Hinsehen noch neue.", std::to_string(m.formen) + " einzelne Formen, da hat sich jemand Zeit genommen." }) : eins({ gross(zahl(m.formen)) + " klare Formen, mehr braucht es nicht.", "Man erkennt " + zahl(m.formen) + " Formen auf den ersten Blick." }));
        else if (!arm && m.formen <= 1 && g.striche > 6) sag(6, "Viele Striche, aber sie ergeben zusammen noch keine Form.");
        if (!arm && g.striche >= 12 && m.vielfalt > 0.62f) sag(4.6f, eins({ std::to_string(g.striche) + " Striche, lange und kurze, und kaum einer ist wie der andere.", "Deine Hand hat " + std::to_string(g.striche) + "-mal neu angesetzt. Das merkt man dem Bild an." }));
        else if (!arm && g.striche >= 14 && m.vielfalt < 0.34f) sag(5.4f, eins({ "Alle " + std::to_string(g.striche) + " Striche sind fast gleich. Etwas Abwechslung täte gut.", "Immer derselbe Strich, " + std::to_string(g.striche) + "-mal." }));
        if (!gewartet && g.aktivSekunden > 100.f && !arm) sag(4.4f, eins({ gross(gemalt) + " echte Arbeit. Das sieht man.", gross(gemalt) + " lang war der Stift in Bewegung." }));
        else if (!gewartet && g.aktivSekunden < 12.f && !g.kopie) sag(g.faul ? 9.f : 6.8f, eins({ gross(gemalt) + " gemalt. Der Kaffee war länger in der Tasse.", "Nach " + (g.aktivSekunden < 1.5f ? std::string("einer Sekunde") : gemalt) + " warst du fertig. Das Bild noch nicht.", "Nur " + gemalt + " Arbeit. Gib ihm mehr davon." }));
        if (m.hektik > 0.6f && !arm) sag(5.f, eins({ "Ein paar Flächen sind schnell hingewischt, da hättest du ruhiger sein können.", "Manche Striche waren in Eile." }));
        // Reserve, damit immer mindestens zwei Saetze da sind
        sag(1.f, prozent + " vom Blatt sind bemalt.");
        sag(0.9f, g.striche > 0 ? (g.striche == 1 ? std::string("Ein Strich, ") : std::to_string(g.striche) + " Striche, ") + gemalt + " gemalt." : std::string("Wie es entstanden ist, sehe ich dem Bild nicht mehr an."));
    }
    std::stable_sort(S.begin(), S.end(), [](const Satz& a, const Satz& b) { return a.wichtig > b.wichtig; });
    size_t n = 0; for (const Satz& s : S) if (n < 2 || (n < 4 && s.wichtig > 3.5f)) { g.notizen.push_back(s.text); n++; }
}

// ---- Urteil ----
Gutachten begutachte(const Leinwand& l, const std::vector<std::array<uint8_t, 192>>& fruehere) {
    Gutachten g; Messung m = messe(l);
    g.aktivSekunden = l.aktivSekunden(); g.striche = int(l.log().size()); g.bedeckt = m.bedeckt; g.farben = m.farben; g.formen = m.formen;
    if (m.w == 0) { g.leer = true; g.notizen = { "Da liegt gar kein Papier.", "Hol dir erst ein Blatt." }; return g; }
    g.signatur = unterschrift(m);
    g.leer = m.bedeckt < 0.0012f;

    // Wie viel wurde wirklich getan? Zwei Striche bleiben zwei Striche, auch wenn sie lang sind.
    const float diag = std::sqrt(float(l.w()) * l.w() + float(l.h()) * l.h()); const bool ohneLog = l.log().empty();
    float tun = float(g.striche) / 9.f + float(m.kehren) / 30.f + m.weg / (9.f * diag) + m.arbeit / 45.f;
    g.faul = !g.leer && !ohneLog && tun < 1.f;

    // Merkmale
    auto& z = g.zug; float da = smooth01(0.004f, 0.05f, m.bedeckt);
    z[Z_dunkel] = smooth01(56.f, 20.f, m.mittelL); z[Z_hell] = smooth01(48.f, 82.f, m.mittelL);
    z[Z_bunt] = clamp01((m.tonVielfalt - 1.f) / 3.2f) * smooth01(0.02f, 0.13f, m.bunteFlaeche);
    z[Z_wild] = clamp01(0.35f * smooth01(4.f, 14.f, m.unruhe) + 0.42f * std::max(m.hektik, m.chaos) + 0.25f * smooth01(0.45f, 0.95f, m.richtungen) * smooth01(3.f, 9.f, m.unruhe)) * da;
    z[Z_ruhig] = clamp01(1.f - 1.35f * z[Z_wild]) * (1.f - 0.45f * smooth01(8.f, 18.f, m.unruhe)) * smooth01(0.02f, 0.12f, m.bedeckt);
    for (int k = 0; k < 6; k++) z[size_t(Z_rot + k)] = clamp01(0.65f * (1.f - std::exp(-2.4f * m.farbFlaeche[size_t(k)])) + 0.35f * m.farbAnteil[size_t(k)] * smooth01(0.f, 0.05f, m.bunteFlaeche));
    z[Z_warm] = clamp01(0.55f * (1.f - std::exp(-2.6f * m.warmFlaeche)) + 0.45f * m.warmAnteil * smooth01(0.f, 0.05f, m.bunteFlaeche));
    z[Z_kalt] = clamp01(0.55f * (1.f - std::exp(-2.6f * m.kaltFlaeche)) + 0.45f * m.kaltAnteil * smooth01(0.f, 0.05f, m.bunteFlaeche));
    z[Z_leer] = 1.f - smooth01(0.06f, 0.50f, m.bedeckt);
    z[Z_flaechig] = m.ruhigeFlaeche * smooth01(0.10f, 0.45f, m.bedeckt);
    z[Z_kontrast] = smooth01(14.f, 72.f, m.spanne) * smooth01(0.002f, 0.02f, m.bedeckt);
    z[Z_symmetrie] = m.spiegel * smooth01(0.01f, 0.06f, m.bedeckt);
    float fo = 1.f - std::exp(-m.formenWert / 9.f), kurz = ohneLog ? fo : 1.f - std::exp(-float(m.kurze) / 45.f);
    z[Z_detail] = clamp01((0.45f * fo + 0.25f * smooth01(0.05f, 0.40f, m.kantenAnteil) + 0.30f * kurz) * 1.08f) * (1.f - 0.65f * m.hektik * (1.f - m.ordnung)) * da;
    if (g.leer) { float d = z[Z_dunkel], h = z[Z_hell]; z = {}; z[Z_leer] = 1.f; z[Z_dunkel] = d; z[Z_hell] = h; }

    // Koennen: was man sieht
    float formen = 0.45f * smooth01(0.4f, 3.2f, m.formenWert) + 0.55f * (1.f - std::exp(-m.formenWert / 14.f)), farbe = clamp01(std::max(m.farbKlang, 0.85f * m.tonStufen));
    float bild = 0.30f * formen + 0.19f * smooth01(10.f, 70.f, m.spanne) + 0.16f * farbe + 0.17f * m.aufbau + 0.18f * m.ordnung;
    float reicht = smooth01(0.001f, 0.025f, m.bedeckt) * (ohneLog ? 1.f : 1.f - std::exp(-0.9f * tun));
    // Eine Flaeche ohne Form ist Anstrich, ein Haufen Linien ohne Ordnung ist Gekritzel
    float sinn = 0.30f + 0.70f * smooth01(0.4f, 3.2f, m.formenWert), halt = 0.30f + 0.70f * smooth01(0.10f, 0.62f, m.ordnung);
    g.koennen = 100.f * clamp01(bild * sinn * halt * reicht * (1.f - 0.55f * m.chaos));

    // Zeichnung: viele ruhige Linien, die zusammen Formen umschliessen, brauchen weder Flaeche noch zweite Farbe. Verstreute Striche umschliessen nichts.
    if (!ohneLog) g.koennen += (92.f - g.koennen) * std::max(0.f, 0.62f * smooth01(3.f, 12.f, m.loecher) * smooth01(20.f, 60.f, m.ruhigeStriche) * (1.f - m.chaos) * (1.f - smooth01(0.16f, 0.40f, m.bedeckt)) * (g.koennen < 92.f ? 1.f : 0.f));

    // Muehe: was getan wurde. Zeit saettigt, Warten zaehlt nicht, Hektik kaum.
    float tz = 1.f - std::exp(-m.arbeit / 70.f), ts = 1.f - std::exp(-std::min(m.striche, m.arbeit * 1.5f) / 38.f);
    g.muehe = ohneLog ? std::min(g.koennen, 55.f) : 100.f * clamp01((0.44f * tz + 0.32f * ts + 0.24f * m.vielfalt * clamp01(tun * 0.5f)) * smooth01(0.f, 0.06f, m.bedeckt) * (1.f - 0.45f * m.hektik));
    if (g.leer) g.koennen = g.muehe = 0;

    g.gekritzel = !g.leer && !g.faul && !ohneLog && m.chaos > 0.45f;
    g.wert = 0.5f * std::sqrt(g.koennen * g.muehe) + 0.32f * g.koennen + 0.18f * g.muehe;
    if (!ohneLog) g.wert *= 0.45f + 0.55f * (1.f - std::exp(-m.arbeit / 18.f));      // in zehn Sekunden entsteht kein grosses Bild
    if (g.gekritzel) g.wert = std::min(g.wert * 0.62f, 26.f);
    if (g.faul) g.wert = std::min(g.wert, 9.f) * 0.8f;

    // Alte Bilder: auch gespiegelt und leicht verschoben. Zwei Striche sind keine Kopie, nur zwei Striche.
    bool gespiegelt = false;
    if (!g.leer && !g.faul && !g.gekritzel) {
        float best = 0; for (const auto& f : fruehere) { float a = bildGleichheit(g.signatur, f, false), b = bildGleichheit(g.signatur, f, true); if (std::max(a, b) > best) { best = std::max(a, b); gespiegelt = b > a + 0.01f; } }
        m.aehnlich = best; g.kopie = best > 0.885f;
    }
    if (g.kopie) g.wert *= 0.35f;
    float kleb = 0; int teile = 0; for (auto& q : l.log()) if (q.kleb > 0) { kleb += q.kleb; teile++; }
    if (teile) {      // ein aufgeklebtes Foto ist noch keine Collage
        const int gemalt = int(l.log().size()) - teile; if (teile < 3 && kleb > .35f && gemalt < 12) { g.wert = std::min(g.wert, 16.f + 4.f * float(teile)); g.notizen.insert(g.notizen.begin(), "Das ist fast nur ein Foto. Kleb mehr Teile dazu oder mal etwas darüber."); }
        else { g.faul = g.gekritzel = false; g.wert += std::min(10.f, float(teile)) * .9f + (gemalt >= 8 ? 5.f : 0.f); g.notizen.insert(g.notizen.begin(), gemalt >= 8 ? "Geklebt und darüber gemalt. Man will jedes Teil einzeln anschauen." : std::to_string(teile) + " Teile. Ein paar Striche darüber würden sie noch verbinden."); }
    }
    g.wert = std::clamp(g.wert, 0.f, 100.f);

    uint32_t saat = uint32_t(g.striche) * 31u + uint32_t(l.aktivSekunden()); for (uint8_t v : g.signatur) saat = saat * 16777619u ^ v;
    schreibeNotizen(g, m, l.gesamtSekunden(), gespiegelt, hashU(saat));
    return g;
}

AuftragErgebnis pruefeAuftrag(const Gutachten& g, const std::vector<Wunsch>& w) {
    AuftragErgebnis e; e.erfuellt = !g.leer;
    for (const Wunsch& x : w) {
        float v = x.zug >= 0 && x.zug < ZUG_ANZAHL ? g.zug[size_t(x.zug)] : 0.f;
        bool ok = !g.leer && (x.nicht ? v < x.min : v >= x.min);
        e.einzeln.push_back(ok); e.erfuellt = e.erfuellt && ok;
    }
    return e;
}
