#include "gfx/Vorschau.h"
#include "people/Figur.h"
#include "people/Kamera.h"
#include "people/Modell.h"
#include <chrono>
#include <cstring>
// Zeichnet alle Figuren in allen Lagen nach vorschau/figuren_*.png. Mit Argument nur die passenden Bilder.
static Vorschau v; static Figuren f; static std::string nur;
static const char* NAME[] = { "ich", "brzoska", "nilay", "tomek", "wuttke", "kiki", "adomeit", "sandmann", "juri", "hund", "vogt", "quint", "pohl", "mara", "ehmke", "zaehler", "kaefig", "mantel" };

struct Bild {
    FrameInfo fr; std::vector<Stroke> dyn;
    Bild(vec3 ziel, float zoom, float fill = 1.f, bool hell = false) {
        fr = spielKamera(ziel, zoom, float(v.r.width()) / float(v.r.height()), v.r.height(), 2.f); fr.ambTop = vec3(.20f, .20f, .34f); fr.ambBottom = vec3(.10f, .08f, .14f);
        if (hell) { fr.ambTop = vec3(.62f, .60f, .66f); fr.ambBottom = vec3(.34f, .30f, .36f); fr.sunDir = glm::normalize(vec3(0.5f, 0.8f, 0.6f)); fr.sunCol = vec3(.55f, .46f, .36f); }
        for (int i = 8; i < 16; i++) fr.zoneFill[i] = fill;
        figurenKamera(fr.cam);
    }
    void lampe(vec3 p, float r = 7, vec3 c = { 1.5f, 1.0f, .55f }) { fr.lights.push_back({ p, r, c }); }
    void los() {
        v.r.begin(fr); Geo b;      // ein Stueck Boden, damit man Fuesse und Schatten beurteilen kann
        Rng r(3); float cx = fr.cam.x; for (int i = 0; i < 500; i++) { vec3 p(cx + r.sym(9), 0.f, r.range(-1.6f, 1.6f)); float l = r.range(.1f, .35f); b.strokes.push_back(makeStroke(p, p + vec3(l, 0, 0), p + vec3(2 * l, 0, 0), .05f, { 0,1,0 }, hex(r.chance(.5f) ? 0x5A5668 : 0x484456), .6f, r.f() * 99, Kind::Fill)); }
        for (vec3 q : { vec3(cx - 9, 0, -1.6f), vec3(cx + 9, 0, -1.6f), vec3(cx + 9, 0, 1.6f), vec3(cx - 9, 0, -1.6f), vec3(cx + 9, 0, 1.6f), vec3(cx - 9, 0, 1.6f) }) b.solids.push_back({ q - vec3(0, .012f, 0), { 0,1,0 }, packRgba(hex(0x3A3848)) });
        v.r.drawDynamic(b.strokes, b.solids);
    }
    void figur(Wer w, const FigurZustand& z) { f.draw(v.r, w, z, dyn); }
    void fertig(const std::string& name) { v.r.drawDynamic(dyn, {}); v.r.end(1); v.save(std::string(RF_QUELLE) + "/vorschau/figuren_" + name + ".png"); logLine("  Striche im Bild: " + std::to_string(v.r.drawnStrokes) + ", dynamisch " + std::to_string(dyn.size())); }
};
static bool will(const std::string& n) { return nur.empty() || n.find(nur) != std::string::npos; }
static FigurZustand zu(float x, float yaw, Tun t = Tun::Stehen, Miene m = Miene::Neutral) { FigurZustand z; z.pos = { x, 0, 0 }; z.yaw = yaw; z.tun = t; z.miene = m; z.zeit = 2.7f; return z; }

int main(int n, char** a) {
    if (n > 1) nur = a[1];
    if (!v.open(1920, 1080)) return 1;
    auto t0 = std::chrono::steady_clock::now(); if (!f.init(v.r)) return 1;
    logLine("Aufbau: " + std::to_string(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()) + " s");
    static const float xs[] = { -4.02f, -3.12f, -2.22f, -1.24f, -0.22f, 0.70f, 1.58f, 2.44f, 3.20f, 3.90f };
    for (int i = 0; i < 3; i++) { static const char* nm[] = { "alle_nacht", "alle_tag", "alle_skizze" }; if (!will(nm[i])) continue; Bild b({ -0.05f, 0.95f, 0 }, 1.56f, i == 2 ? 0.1f : 1.f, i == 1); if (i != 1) { b.lampe({ -2.2f, 2.9f, 1.6f }); b.lampe({ 2.4f, 2.9f, 1.6f }); } b.los(); for (int w = 0; w < WER_ANZAHL; w++) b.figur(Wer(w), zu(xs[w], w == 9 ? 55.f : (w % 2 ? 22.f : -14.f))); b.fertig(nm[i]); }
    if (will("lagen")) { Bild b({ 0, 1.0f, 0 }, 1.9f); b.lampe({ -2.2f, 2.9f, 2.4f }); b.lampe({ 2.4f, 2.9f, 2.4f }); b.los(); static const Wer W[] = { Wer::Brzoska, Wer::Nilay, Wer::Tomek, Wer::Wuttke, Wer::Kiki, Wer::Adomeit, Wer::Sandmann, Wer::Juri }; for (int i = 0; i < 8; i++) { FigurZustand z = zu(-3.5f + float(i), i % 2 ? 40.f : -15.f); z.schal = 1 + i % 2; z.blume = i % 2 == 0; z.baender = W[i] == Wer::Wuttke || W[i] == Wer::Kiki; z.schirm = i == 0 || i == 6; b.figur(W[i], z); } b.fertig("lagen"); }
    if (will("nachtvolk")) { Bild b({ 0, 1.1f, 0 }, 2.4f); b.lampe({ -2.2f, 2.9f, 2.4f }); b.lampe({ 2.4f, 2.9f, 2.4f }); b.los(); for (int i = 0; i < 6; i++) { FigurZustand z = zu(-2.6f + 1.05f * float(i), i % 2 ? 60.f : 0.f); z.schirm = i / 2 < 2; b.figur(Wer(int(Wer::Zaehler) + i / 2), z); } b.fertig("nachtvolk"); }
    if (will("spielzoom")) { Bild b({ 0, 2.2f, 0 }, 1.f); b.lampe({ -2.5f, 3.4f, 1.f }); b.lampe({ 4.f, 3.4f, 1.f }); b.los(); for (int w = 0; w < WER_ANZAHL; w++) { FigurZustand z = zu(-6.f + 1.3f * float(w), w % 2 ? 90.f : -90.f, Tun::Gehen); z.schritt = 0.3f * float(w); z.lampe = w == 4 || w == 5 || w == 6; b.figur(Wer(w), z); } b.fertig("spielzoom"); }
    for (int w = 0; w < WER_ANZAHL; w++) {
        std::string nm = std::string("dreh_") + NAME[w]; if (!will(nm)) continue; float g = f.groesse(Wer(w)); Bild b({ 0, g * 0.52f, 0 }, 5.6f / std::max(0.75f, g)); b.lampe({ -1.2f, g + 0.9f, 2.0f }); b.lampe({ 2.6f, g + 0.7f, 1.4f }, 6, { .7f, .55f, .45f }); b.los();
        float ab = 0.78f * std::max(0.72f, g / 1.7f); for (int i = 0; i < 5; i++) b.figur(Wer(w), zu((float(i) - 2.f) * ab, i == 0 ? -90.f : i == 1 ? -35.f : i == 2 ? 0.f : i == 3 ? 60.f : 180.f)); b.fertig(nm);
    }
    for (int w = 0; w < WER_ANZAHL; w++) {
        std::string nm = std::string("mienen_") + NAME[w]; if (!will(nm)) continue; bool hu = w == 9; float k = hu ? 0.42f : 0.60f, zo = hu ? 8.f : 5.1f; Bild b({ 0, 0, 0 }, zo); FigurZustand p = zu(0, 0); vec3 K = f.kopf(Wer(w), p);
        b = Bild({ 0, K.y - 0.02f, 0 }, zo); b.lampe({ -1.0f, K.y + 1.0f, 2.0f }); b.lampe({ 2.4f, K.y + 0.6f, 1.6f }, 6, { .8f, .62f, .5f }); b.los();
        for (int m = 0; m < 8; m++) { FigurZustand z = zu((float(m % 4) - 1.5f) * k * 1.1f, m % 2 ? 24.f : -12.f, Tun::Stehen, Miene(m)); z.pos.y = m < 4 ? k * 0.60f : -k * 0.58f; z.pos.z = m < 4 ? 0.f : 0.5f; if (m >= 4) z.pos.x *= 0.84f; b.figur(Wer(w), z); } b.fertig(nm);
    }
    if (will("gespraech")) for (int i = 0; i < 4; i++) { static const int paar[4][2] = { { 0, 1 }, { 2, 3 }, { 5, 4 }, { 8, 7 } }; Bild b({ 0, 1.22f, 0 }, 3.0f); b.lampe({ 0.3f, 2.9f, 1.4f }); b.los(); FigurZustand p = zu(-0.62f, 62, Tun::Reden, i == 1 ? Miene::Verlegen : Miene::Neutral), q = zu(0.62f, -62, Tun::Reden, i == 0 ? Miene::Skeptisch : i == 2 ? Miene::Wuetend : Miene::Froh); q.sprechen = 0.8f; b.figur(Wer(paar[i][0]), p); b.figur(Wer(paar[i][1]), q); b.fertig("gespraech" + std::to_string(i)); }
    for (int w = 0; w < WER_ANZAHL; w++) {
        std::string nm = std::string("gang_") + NAME[w]; if (!will(nm)) continue; float g = f.groesse(Wer(w)); Bild b({ 0, g * 0.52f, 0 }, 5.0f / std::max(0.75f, g)); b.lampe({ -1.4f, g + 0.9f, 2.0f }); b.lampe({ 2.2f, g + 0.9f, 1.6f }); b.los();
        for (int i = 0; i < 8; i++) { bool re = i >= 6; FigurZustand z = zu((float(i) - 3.5f) * 0.68f * std::max(0.7f, g / 1.7f), 90, re ? Tun::Rennen : Tun::Gehen); static const float L[] = { 1.12f, 0.56f, 1.06f, 1.52f, 1.26f, 1.28f, 1.34f, 1.36f, 0.86f, 0.46f }; z.schritt = re ? (i == 6 ? 0.3f : 1.1f) * g / 1.7f : L[w] * float(i) / 6.f; z.lampe = i >= 4 && (w == 4 || w == 5 || w == 6); b.figur(Wer(w), z); } b.fertig(nm);
    }
    for (int w = 0; w < WER_ANZAHL; w++) {
        std::string nm = std::string("tun_") + NAME[w]; if (!will(nm)) continue; float g = f.groesse(Wer(w)); Bild b({ 0, g * 0.52f, 0 }, 4.4f / std::max(0.75f, g)); b.lampe({ -1.6f, g + 0.9f, 2.2f }); b.lampe({ 2.0f, g + 0.9f, 2.0f }); b.los();
        static const Tun T[] = { Tun::Sitzen, Tun::Betteln, Tun::Reden, Tun::Zeichnen, Tun::Verstecken, Tun::Betrachten, Tun::Winken, Tun::Arbeiten }; static const float y[] = { 30, 25, -35, 40, 0, 50, 10, 45 };
        for (int i = 0; i < 8; i++) { FigurZustand z = zu((float(i) - 3.5f) * 0.80f * std::max(0.7f, g / 1.7f), y[i], T[i]); z.sprechen = i == 2 ? 0.8f : 0.f; b.figur(Wer(w), z); } b.fertig(nm);
    }
    if (will("kleidung")) { Bild b({ 0, 0.9f, 0 }, 2.1f); b.lampe({ -1.8f, 2.6f, 2.0f }); b.lampe({ 2.2f, 2.6f, 2.0f }); b.los(); for (int i = 0; i < 8; i++) { FigurZustand z = zu((float(i) - 3.5f) * 0.82f, i % 2 ? 35.f : -20.f, i >= 4 ? Tun::Gehen : Tun::Stehen); z.kleidung = i % 4; z.hut = i % 3; z.schritt = 0.25f * float(i); b.figur(Wer::Ich, z); } b.fertig("kleidung"); }
    if (will("fenster")) { Bild b({ 0, 1.5f, 0 }, 3.2f); b.lampe({ -0.8f, 2.8f, 2.0f }); b.los(); FigurZustand z = zu(0, 12); z.hoch = 0.7f; b.figur(Wer::Brzoska, z); z = zu(1.2f, -30, Tun::Reden, Miene::Froh); z.hoch = 0.7f; z.sprechen = 1; b.figur(Wer::Brzoska, z); b.fertig("fenster"); }
    if (will("kreide")) { v.r.resize(1920, 1080, 1); Bild b({ 0, 1.f, 0 }, 1.7f); b.los(); for (int w = 0; w < WER_ANZAHL; w++) for (int j = 0; j < 5; j++) { vec3 p(-3.6f + 0.8f * float(w), 0.5f + 0.09f * float(j), 0); b.dyn.push_back(makeStroke(p - vec3(.3f, 0, 0), p, p + vec3(.3f, 0, 0), 0.06f, { 0,0,1 }, Figuren::kreide(Wer(w)), 1.f, float(w * 7 + j), Kind::Sky)); } b.fertig("kreide"); }
    if (will("tempo")) {      // Zeichendauer und Uebergaenge im Lauf der Zeit
        std::vector<Stroke> d; auto t1 = std::chrono::steady_clock::now(); for (int i = 0; i < 200; i++) { d.clear(); for (int w = 0; w < WER_ANZAHL; w++) { FigurZustand z = zu(float(w), 90, (i / 40) % 2 ? Tun::Gehen : Tun::Reden); z.zeit = float(i) / 60.f; z.schritt = z.zeit; f.draw(v.r, Wer(w), z, d); } }
        logLine("CPU pro Bild fuer alle 10: " + std::to_string(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count() / 200.0) + " ms, dyn " + std::to_string(d.size()));
    }
    if (will("pruefung")) {      // Zahlen statt Bilder: Striche pro Figur, Fussrutschen, Knochenlaengen
        for (int w = 0; w < WER_ANZAHL; w++) {
            Entwurf e; entwirf(e, Wer(w)); size_t leib = 0, kopf = 0; for (auto& h : e.leib) leib = std::max(leib, h.geo.strokes.size()); for (auto& h : e.kopf) kopf = std::max(kopf, h.geo.strokes.size());
            float rutsch = 0, luft = 0; Haltung h, h0; const int N = 400; static const int FM[2] = { FussL, FussR }, FH[4] = { HPfoteVL, HPfoteVR, HPfoteHL, HPfoteHR }; bool hu = Wer(w) == Wer::Hund; float zyk = hu ? 0.46f : e.g.L;
            for (int i = 0; i <= N; i++) { FigurZustand z; z.tun = Tun::Gehen; z.schritt = zyk * float(i) / float(N); Ausdruck au = ausdruck(e, z); stelle(e, z, au, h); float tief = 9;
                for (int j = 0; j < (hu ? 4 : 2); j++) { int k = hu ? FH[j] : FM[j]; tief = std::min(tief, (h.P[k] + h.W[k] * vec3(0, -e.s.p[k].y, 0)).y); if (i > 0) { mat3 W = h.W[k]; vec3 so(0, -e.s.p[k].y, hu ? 0.f : 0.02f), p = h.P[k] + W * so + vec3(0, 0, z.schritt), q = h0.P[k] + h0.W[k] * so + vec3(0, 0, z.schritt - zyk / float(N)); if (std::max(p.y, q.y) < (hu ? 0.0121f : 0.0002f) && (hu || std::abs(W[2].y) < 0.02f)) rutsch = std::max(rutsch, std::abs(p.z - q.z) / (zyk / float(N))); } }
                luft = std::max(luft, tief); h0 = h; }
            logLine(std::string(NAME[w]) + ": Striche " + std::to_string(leib + kopf) + " (Kopf " + std::to_string(kopf) + "), Knochen " + std::to_string(e.s.n) + ", Rutschen " + std::to_string(rutsch * 100.f) + " % der Strecke, tiefster Fuss hoechstens " + std::to_string(luft * 100.f) + " cm ueber Boden");
        }
    }
    return 0;
}
