// Bilder von Schrift und Oberflaeche nach vorschau/ui_*.png
// ui_probe                          alle Bilder
// ui_probe lupe NAME x y b h k      Ausschnitt eines Bildes k-fach vergroessert nach vorschau/ui_lupe.png
#include "gfx/Vorschau.h"
#include "gfx/Schrift.h"
#include "gfx/Ui.h"
#include "gfx/Png.h"
#include <cstdlib>
#include <functional>

static const vec3 KALK = hex(0xE9E2D2), GRAU = hex(0x9A94A0), GELB = hex(0xF2C14E), ROT = hex(0xD8553F), BLAU = hex(0x7C9BE0), GRUEN = hex(0x6FAE84), KOHLE = hex(0x1B1820);

static void alphabet(Ui& u) {
    const char* z[] = { "ABCDEFGHIJKLMNOPQRSTUVWXYZ ÄÖÜ", "abcdefghijklmnopqrstuvwxyz äöüß", "0123456789 .,:;!? ' \" „“ ‚‘’ -–— …", "( ) / + = * % & € # < > ° · ń ł é ☃" };
    float y = 120;
    for (float g : { 68.f, 40.f, 28.f, 22.f }) { for (const char* t : z) { u.text({ 50, y }, t, g, KALK); y += g * 1.72f; } y += g * 0.35f + 8.f; }
}
static void paare(Ui& u) {
    const char* z[] = { "Tomek To Ta Te Tr Ty Wäsche Wa We Va Vo Ya Yo AV AW AT Au Av LT LV Ly P. T. F, W, r. r, ra ro", "minimum nun null immer Villa will Illusion 1711 1l1 I1l rn m vr rv uv nu ao oa öa dd bb pp ff tt ss ll",
        "Rhythmus Quarz Jacke Fuchs Größe Straße Übermut Äpfel Öl xylofon wyz quak Zange", "180 € 7,50 € 12:45 Uhr 3. Tag 100 % 1/2 (früher) „So nicht“, sagt sie. ‚Na gut‘ – geht’s? Ja … doch!",
        "Brzoska Nilay Tomek Wuttke Kiki Adomeit Sandmann Juri Sicherung Zieliński", "FARBWERK HALLE 9 WÄSCHEREI AKSOY UNTERWERK KEIN ZUTRITT PFÖRTNER STRASSE" };
    float y = 90;
    for (float g : { 44.f, 24.f, 20.f }) { for (const char* t : z) for (const std::string& s : u.umbruch(t, g, 1840)) { u.text({ 40, y }, s, g, KALK); y += g * 1.75f; } y += 14; }
}
static void absaetze(Ui& u) {
    const std::string t = "Früher roch die ganze Straße nach Öl, Wachs und frischem Rot. Wenn der Wind drehte, hatte man abends einen Hauch Ocker auf der Fensterbank, und Frau Brzoska wischte ihn weg, als wäre er eine Beleidigung. "
        "Heute riecht es nach nassem Ziegel. „Das bisschen Grau“, sagt sie, „kriegen wir auch noch klein.“ Du überlegst: Karton kostet 2 €, Suppe nichts, Würde schwankt.\nJuri zählt 17 Kronkorken in deine Hand. Üblich wären zwölf.";
    float y = 80;
    for (float g : { 22.f, 26.f, 34.f }) { u.text({ 90, y }, std::to_string(int(g)), 22, GELB); y += u.absatz({ 170, y }, t, g, 1560, KALK) + 46; }
}
static const char* SYMBOLE[] = { "muenze", "herz", "herz_kaputt", "mond", "sonne", "daemmerung", "stern", "kreide", "kohle", "pinsel", "finger", "radierer", "auge", "faden", "hand", "suppe", "zeit", "schloss", "tasche", "haken", "kreuz",
    "pfeil_links", "pfeil_rechts", "pfeil_oben", "pfeil_unten", "zurueck", "diskette", "ton", "papier", "wagen", "frage", "ausruf", "hut", "gibtsnicht" };
static void symbole(Ui& u) {
    int i = 0;
    for (const char* n : SYMBOLE) {
        float x = 130.f + float(i % 9) * 208.f, y = 90.f + float(i / 9) * 262.f; vec3 f = i % 4 == 1 ? GELB : (i % 4 == 3 ? BLAU : KALK);
        u.symbol(n, { x, y + 30 }, 100, f); u.symbol(n, { x - 42, y + 128 }, 64, f); u.symbol(n, { x + 34, y + 128 }, 40, f); u.text({ x, y + 200 }, n, 20, GRAU, Links::Mitte); i++;
    }
}
static void gespraech(Ui& u) {
    u.symbol("mond", { 70, 60 }, 52, KALK); u.text({ 110, 72 }, "Tag 3, 22:40", 24, GRAU); u.symbol("muenze", { 1700, 60 }, 52, GELB); u.text({ 1740, 74 }, "14 €", 30, GELB);
    u.papier({ 330, 110, 1260, 300 }, hex(0x2A2530), 11, 9, -0.6f);
    u.text({ 400, 178 }, "Helga Brzoska", 30, ROT); u.linie({ 400, 200 }, { 640, 197 }, 4, ROT, 0.8f);
    u.absatz({ 400, 256 }, "Ich hab das Rot gemischt, da waren Sie noch nicht mal eine Idee. Und jetzt sitzen Sie unter meinem Fenster und malen es falsch.", 28, 1120, KALK);
    const char* a[] = { "Dann zeigen Sie mir, wie es richtig geht.", "Falsch ist nur, was keiner kauft.", "(weitermalen und nichts sagen)" };
    for (int i = 0; i < 3; i++) u.knopf({ 470, 720.f + float(i) * 84.f, 980, 74 }, a[i], 30, i == 2 ? GRAU : KALK);
    u.knopf({ 1500, 980, 340, 60 }, "Gehen", 26, KALK, Links::Rechts); u.knopf({ 80, 980, 340, 60 }, "Verkaufen", 26, KALK, Links::Links, false);
}
static void titel(Ui& u) {
    u.text({ 960, 330 }, "Restfarbe", 190, KALK, Links::Mitte); u.text({ 960, 470 }, "Unterwerk, Tag 1", 60, GELB, Links::Mitte);
    const char* w[] = { "Weiter", "Neu anfangen", "Einstellungen", "Schluss für heute" };
    for (int i = 0; i < 4; i++) u.knopf({ 660, 560.f + float(i) * 92.f, 600, 84 }, w[i], 44, KALK, Links::Mitte);
    u.text({ 60, 1040 }, "Gespräch 30, Knopf 44, Fußnote 20", 20, GRAU);
}
static unsigned testbild = 0;
static void formen(Ui& u) {
    u.papier({ 60, 60, 520, 340 }, hex(0x3A3038), 1); u.papier({ 640, 50, 420, 360 }, hex(0xC9BFA8), 2, 14, 3); u.papier({ 1130, 80, 700, 110 }, hex(0x5A2B26), 3, 6, -1); u.papier({ 1130, 240, 200, 150 }, hex(0xD8CDB4), 4, 10, -4);
    u.absatz({ 690, 140 }, "Auf hellem Karton schreibt man mit Kohle.", 30, 320, KOHLE); u.text({ 1160, 150 }, "Zwangsräumung, Halle 9", 34, KALK);
    for (int i = 0; i < 5; i++) { u.kreis({ 130.f + float(i) * 95.f, 560 }, 14.f + float(i) * 8.f, 4.f + float(i), KALK); u.scheibe({ 130.f + float(i) * 95.f, 690 }, 4.f + float(i) * 11.f, i % 2 ? GELB : ROT); }
    u.linie({ 640, 480 }, { 1240, 470 }, 3, KALK); u.linie({ 640, 520 }, { 1240, 520 }, 6, GELB); u.linie({ 640, 565 }, { 1240, 560 }, 12, BLAU); u.linie({ 640, 610 }, { 760, 600 }, 6, ROT); u.linie({ 800, 640 }, { 830, 585 }, 6, ROT);
    u.kurve({ { 640, 760 }, { 740, 660 }, { 860, 770 }, { 980, 670 }, { 1100, 760 }, { 1230, 690 } }, 7, GRUEN); u.kurve({ { 1330, 480 }, { 1480, 460 }, { 1540, 560 }, { 1430, 650 }, { 1310, 590 } }, 7, GELB, 0.9f, true);
    u.rahmen({ 1620, 460, 220, 160 }, 5, KALK); u.schraffur({ 1640, 480, 180, 120 }, BLAU, -50, 14, 7); u.schraffur({ 100, 800, 420, 190 }, ROT, 20, 22, 26); u.rahmen({ 90, 790, 440, 210 }, 6, KALK);
    u.ausschnitt({ 640, 820, 400, 180 }); u.flaeche({ 600, 800, 600, 300 }, hex(0x201C2A)); u.absatz({ 660, 860 }, "Dieser Text wird unten und rechts abgeschnitten, weil hier ein Ausschnitt gilt und nichts darüber hinaus darf.", 28, 460, KALK); u.ausschnitt({ 0, 0, 0, 0 });
    u.bild(testbild, { 1130, 820, 240, 180 }); u.bild(testbild, { 1400, 820, 240, 180 }, 0.35f); u.rahmen({ 1130, 820, 240, 180 }, 5, KALK);
}

static vec2 MAUS{ 700, 830 };   // Entwurf: auf der zweiten Antwort
static void male(Vorschau& v, int w, int h, const std::function<void(Ui&)>& f) {
    v.r.resize(w, h, 1); float s = std::min(float(w) / 1920.f, float(h) / 1080.f); UiEingabe e; e.maus = vec2((float(w) - 1920.f * s) * 0.5f, (float(h) - 1080.f * s) * 0.5f) + MAUS * s;
    if (!testbild) { std::vector<uint8_t> p; for (int y = 0; y < 48; y++) for (int x = 0; x < 64; x++) { bool k = ((x / 8) + (y / 8)) & 1; p.insert(p.end(), { uint8_t(k ? 200 : 60), uint8_t(x * 4), uint8_t(y * 5), 255 }); } testbild = v.r.makeTexture(64, 48, p.data()); }
    static Ui u; u.beginn(w, h, e, 1.f); u.beginn(w, h, e, 1.f); f(u);
    FrameInfo fi = spielKamera({ 0, 1, 0 }, 1.f, float(w) / float(h), h, 1.f); v.r.begin(fi); v.r.end(1); v.r.drawUi(u.liste(), 1.f, 1.f);
    logLine("  Striche " + std::to_string(u.liste().strokes.size()) + ", Befehle " + std::to_string(u.liste().cmds.size()));
}
static void wand3d(Vorschau& v) {
    v.r.resize(1600, 900, 1); Geo g; Rng r(5);
    for (int y = 0; y < 26; y++) for (int x = -26; x < 26; x++) {   // Ziegelwand: ein Ziegel = ein Strich
        vec3 a(float(x) * 0.27f + (y & 1) * 0.13f, float(y) * 0.13f - 0.2f, 0); vec3 c = a + vec3(0.24f, r.sym(0.01f), 0); g.strokes.push_back(makeStroke(a, (a + c) * 0.5f, c, 0.12f, { 0, 0, 1 }, Pigment(0x6A3A34, 0x4A3040).pick(r), 0.75f, r.f() * 900, Kind::Fill, 0));
    }
    auto platte = [&](vec2 a, vec2 b, vec3 c, float z) { const vec2 q[6] = { a, { b.x, a.y }, b, a, b, { a.x, b.y } }; for (vec2 p : q) { SolidVertex s{}; s.p = vec3(p, z); s.n = vec3(0, 0, 1); s.rgba = packRgba(c, 0.8f); g.solids.push_back(s); } };
    platte({ -4.2f, 2.0f }, { -0.9f, 2.75f }, hex(0x1D2A3C), 0.05f); schrift::wand("WÄSCHEREI", { -4.0f, 2.2f, 0.07f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.42f, hex(0xBFD4F0), 0.055f, 1.f, Kind::Text, 0, g.strokes);
    schrift::wand("Halle 9", { 0.2f, 1.9f, 0.05f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.7f, hex(0xE9E2D2), 0.10f, 0.95f, Kind::Line, 0, g.strokes);
    schrift::wand("NACHTSCHICHT", { -3.9f, 0.95f, 0.05f }, glm::normalize(vec3(1, 0.05f, 0)), glm::normalize(vec3(-0.05f, 1, 0)), 0.5f, hex(0x6FD08A), 0.09f, 1.f, Kind::Glow, 0, g.strokes);
    schrift::wand("Betteln verboten. Sitzen auch.", { 0.6f, 1.2f, 0.05f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.16f, hex(0xF0E0B0), 0.022f, 1.f, Kind::Text, 0, g.strokes);
    schrift::wand("Kiki war hier (nicht)", { 0.6f, 0.65f, 0.05f }, { 1, 0, 0 }, { 0, 1, 0 }, 0.26f, hex(0xD8553F), 0.045f, 0.9f, Kind::Fill, 0, g.strokes);
    FrameInfo f = spielKamera({ 0.1f, 1.6f, 0 }, 1.55f, 16.f / 9, 900, 1.f); f.ambTop = vec3(.20f, .20f, .34f); f.ambBottom = vec3(.10f, .08f, .14f); f.lights.push_back({ { 0, 2.6f, 2.4f }, 7, { 1.5f, 1.0f, .55f } });
    GpuGeo m = v.r.upload(g); v.r.begin(f); v.r.drawStatic(m); v.r.end(1); v.r.release(m);
}

// Verhalten ohne Bild: Umbruch, Knopf, Ausschnitt, Zusammenfassen
static bool pruefe() {
    int schlecht = 0; auto ist = [&](bool ok, const char* was) { if (!ok) { schlecht++; logLine(std::string("FEHLER: ") + was); } };
    Ui u; UiEingabe e; e.maus = { 100, 60 }; e.geklickt = true; u.beginn(1280, 720, e, 0.f);                 // Entwurf: 150, 90
    ist(glm::distance(u.maus(), vec2(150, 90)) < 0.01f, "Maus in Entwurfskoordinaten");
    ist(u.knopf({ 100, 60, 200, 60 }, "Ja", 30, KALK), "Knopf unter der Maus"); ist(!u.knopf({ 400, 60, 200, 60 }, "Nein", 30, KALK), "Knopf daneben");
    ist(!u.knopf({ 100, 60, 200, 60 }, "Aus", 30, KALK, Links::Links, false), "Knopf nicht aktiv");
    u.ausschnitt({ 600, 0, 100, 100 }); ist(!u.ueber({ 100, 60, 200, 60 }), "Maus ausserhalb des Ausschnitts"); u.text({ 600, 50 }, "x", 20, KALK);
    ist(u.liste().cmds.back().clip == vec4(400, 0, 67, 67), "Ausschnitt in Fensterpixeln"); u.ausschnitt(vec4(0));
    size_t n = u.liste().cmds.size(); u.text({ 0, 50 }, "a", 20, KALK); u.text({ 0, 90 }, "b", 20, KALK); u.linie({ 0, 0 }, { 50, 0 }, 4, KALK); ist(u.liste().cmds.size() == n + 1, "gleiche Befehle zusammengefasst");
    int sum = 0; for (auto& c : u.liste().cmds) if (c.type == UiCmd::Strokes) { ist(c.first == sum, "Befehle lueckenlos"); sum += c.count; } ist(sum == int(u.liste().strokes.size()), "alle Striche gezeichnet");
    auto z = u.umbruch("Eins zwei\n\nÄÖÜäöüßÄÖÜäöüßÄÖÜäöüß drei", 30, 160); ist(z.size() >= 5 && z[1].empty(), "leere Zeile und langes Wort"); std::string alles;
    for (auto& s : z) { ist(u.textBreite(s, 30) <= 161, "Zeile passt"); ist(s.empty() || (uint8_t(s[0]) & 0xC0) != 0x80, "Umlaut nicht zerschnitten"); alles += s; } ist(alles.find("ÄÖÜäöüßÄÖÜäöüßÄÖÜäöüß") != std::string::npos, "nichts verloren");
    ist(u.umbruch("", 30, 100).size() == 1 && u.absatz({ 0, 0 }, "a\nb", 20, 500, KALK) == 70.f, "Hoehe");
    ist(schrift::breite("AV", 100) < schrift::breite("A", 100) + schrift::breite("V", 100) + 10, "Unterschneidung"); ist(schrift::breite("\xC3", 20) > 0, "kaputtes UTF-8");
    if (!schlecht) logLine("Verhalten: alles in Ordnung"); return schlecht == 0;
}

int main(int n, char** arg) {
    Vorschau v; if (!v.open(1920, 1080)) return 1;
    const std::string ziel = std::string(RF_QUELLE) + "/vorschau/ui_";
    struct Seite { const char* name; std::function<void()> mal; };
    auto flach = [&](int w, int h, void (*f)(Ui&)) { return [&v, w, h, f] { male(v, w, h, f); }; };
    const std::vector<Seite> seiten = {
        { "alphabet", flach(1920, 1080, alphabet) }, { "paare", flach(1920, 1080, paare) }, { "absatz", flach(1920, 1080, absaetze) }, { "absatz_720", flach(1280, 720, absaetze) }, { "titel", flach(1920, 1080, titel) }, { "symbole", flach(1920, 1080, symbole) },
        { "gespraech", flach(1920, 1080, gespraech) }, { "gespraech_720", flach(1280, 720, gespraech) }, { "gespraech_1440", flach(2560, 1440, gespraech) }, { "gespraech_4zu3", flach(1280, 960, gespraech) }, { "gespraech_ultrabreit", flach(2560, 1080, gespraech) },
        { "formen", flach(1920, 1080, formen) }, { "formen_720", flach(1280, 720, formen) }, { "wand", [&] { wand3d(v); } } };
    if (n >= 8 && std::string(arg[1]) == "lupe") {
        for (auto& s : seiten) if (std::string(arg[2]) == s.name) {
            s.mal(); auto px = v.r.readFinal(); int W = v.r.width(), H = v.r.height(), x0 = std::atoi(arg[3]), y0 = std::atoi(arg[4]), b = std::atoi(arg[5]), h = std::atoi(arg[6]), k = std::max(1, std::atoi(arg[7]));
            std::vector<uint8_t> o(size_t(b * k) * size_t(h * k) * 4, 255);
            for (int y = 0; y < h * k; y++) for (int x = 0; x < b * k; x++) { int sx = x0 + x / k, sy = y0 + y / k; if (sx < W && sy < H) for (int c = 0; c < 3; c++) o[(size_t(y) * size_t(b * k) + size_t(x)) * 4 + size_t(c)] = px[(size_t(sy) * size_t(W) + size_t(sx)) * 4 + size_t(c)]; }
            writePng(ziel + "lupe.png", b * k, h * k, o.data());
        }
        return 0;
    }
    for (auto& s : seiten) if (n < 2 || std::string(arg[1]) == s.name) { s.mal(); v.save(ziel + s.name + ".png"); }
    return pruefe() ? 0 : 1;
}
