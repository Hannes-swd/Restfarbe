#include "art/Foto.h"
#include "gfx/Png.h"
#include <fstream>
#include <iterator>
#include "art/Auge.h"
#include "art/Messung.h"
#include "gfx/Png.h"
#include "../src/gfx/Png.cpp"
#include "../src/gfx/PngLesen.cpp"
#include <chrono>
#include <cstdio>
#include <filesystem>

using Uhr = std::chrono::steady_clock;
static double ms(Uhr::time_point a) { return std::chrono::duration<double, std::milli>(Uhr::now() - a).count(); }
static std::string bildPfad(const std::string& n) { return std::string(RF_QUELLE) + "/vorschau/kunst_" + n + ".png"; }
static vec3 F(const char* id) { return farbtoene()[size_t(farbtonIndex(id))].farbe; }

// Eine gedachte Hand: faehrt Punkte mit echtem Tempo ab, 60 Bilder pro Sekunde, ganze Mauspixel
struct Hand {
    Leinwand& l; Rng r; float zittern = 0.6f, pause = 0.22f;
    explicit Hand(Leinwand& x, uint32_t saat = 7) : l(x), r(saat) {}
    void strich(const std::vector<vec2>& p, Werkzeug w, vec3 f, float rad, float druck = 0.8f, float tempo = 700.f) {
        auto maus = [&](vec2 q) { return glm::floor(q + vec2(r.sym(zittern), r.sym(zittern))); };
        l.strichStart(maus(p[0]), w, f, rad, druck);
        size_t k = 1; vec2 ort = p[0];
        while (k < p.size()) {
            float weg = tempo / 60.f;
            while (k < p.size() && weg > 0) { float d = glm::length(p[k] - ort); if (d <= weg) { weg -= d; ort = p[k++]; } else { ort += (p[k] - ort) * (weg / d); weg = 0; } }
            l.strichWeiter(maus(ort), druck * (0.92f + 0.08f * std::sin(float(k) + ort.x * 0.02f))); l.tick(1.f / 60.f);
        }
        l.strichEnde(); warte(pause);
    }
    void linie(vec2 a, vec2 b, Werkzeug w, vec3 f, float rad, float druck = 0.8f, float tempo = 700.f) {
        vec2 d = b - a, n = glm::length(d) > 0 ? vec2(-d.y, d.x) / glm::length(d) : vec2(0.f); float bauch = r.sym(0.012f) * glm::length(d);
        std::vector<vec2> p; for (int i = 0; i <= 12; i++) { float t = float(i) / 12.f; p.push_back(a + d * t + n * bauch * std::sin(t * PI)); }
        strich(p, w, f, rad, druck, tempo);
    }
    // schraffieren wie von Hand: hin und her ohne abzusetzen
    void flaeche(vec2 lo, vec2 hi, Werkzeug w, vec3 f, float rad, float druck = 0.8f, float schritt = 1.3f, float tempo = 900.f) {
        std::vector<vec2> p; bool links = true;
        for (float y = lo.y + rad; y <= hi.y - rad * 0.6f; y += rad * schritt) { p.push_back({ links ? lo.x + rad : hi.x - rad, y }); p.push_back({ links ? hi.x - rad : lo.x + rad, y + rad * 0.3f }); links = !links; }
        if (p.size() > 1) strich(p, w, f, rad, druck, tempo);
    }
    void kreis(vec2 c, float rad, Werkzeug w, vec3 f, float dick, float druck = 0.8f) {
        std::vector<vec2> p; for (int i = 0; i <= 26; i++) { float a = float(i) / 25.f * 2.f * PI; p.push_back(c + vec2(std::cos(a), std::sin(a)) * rad); }
        strich(p, w, f, dick, druck, 320.f);
    }
    void warte(float s) { for (; s > 0; s -= 0.1f) l.tick(std::min(s, 0.1f)); }
};

static void speichere(const Leinwand& l, const std::string& n) { writePng(bildPfad(n), l.w(), l.h(), l.rgba().data()); }

// Kleines Bild in ein grosses kopieren, halb = 2x2 gemittelt
static void einsetzen(std::vector<uint8_t>& ziel, int zw, int zh, const Leinwand& l, int ox, int oy, int teiler) {
    for (int y = 0; y < l.h() / teiler; y++) for (int x = 0; x < l.w() / teiler; x++) {
        if (x + ox >= zw || y + oy >= zh) continue;
        for (int k = 0; k < 4; k++) { int s = 0; for (int b = 0; b < teiler; b++) for (int a = 0; a < teiler; a++) s += l.rgba()[(size_t(y * teiler + b) * l.w() + x * teiler + a) * 4 + k]; ziel[(size_t(y + oy) * zw + x + ox) * 4 + k] = uint8_t(s / (teiler * teiler)); }
    }
}

static void musterblatt() {
    // 1) alle Werkzeuge auf jedem Papier
    for (int p = 0; p < int(Papier::ANZAHL); p++) {
        Leinwand l; l.neu(Papier(p), 3); Hand h(l);
        vec3 a = p == int(Papier::Schwarz) ? F("schwefelgelb") : F("werkrot"), b = F("nachtblau");
        float y = 45; const float W = float(l.w());
        auto welle = [&](float x0, float x1, float yy) { std::vector<vec2> v; for (int i = 0; i <= 30; i++) { float t = i / 30.f; v.push_back({ lerp(x0, x1, t), yy + std::sin(t * 9.f) * 14.f }); } return v; };
        h.strich(welle(30, W * 0.45f, y), Werkzeug::Kreide, a, 14, 1.0f); h.strich(welle(W * 0.5f, W - 30, y), Werkzeug::Kreide, a, 14, 0.35f); y += 62;
        h.strich(welle(30, W * 0.45f, y), Werkzeug::Kreide, F("kalkweiss"), 5, 0.8f); h.strich(welle(W * 0.5f, W - 30, y), Werkzeug::Kreide, F("kanalgruen"), 24, 0.7f); y += 70;
        h.strich(welle(30, W * 0.45f, y), Werkzeug::Kohle, F("kesselruss"), 12, 0.9f); h.strich(welle(W * 0.5f, W - 30, y), Werkzeug::Kohle, F("kesselruss"), 12, 0.35f); y += 62;
        h.strich(welle(30, W - 30, y), Werkzeug::Pinsel, b, 13, 0.9f, 900); y += 62;
        h.strich(welle(30, W * 0.45f, y), Werkzeug::Pinsel, F("orange"), 13, 0.35f, 400); h.strich(welle(W * 0.5f, W - 30, y), Werkzeug::Pinsel, F("orange"), 13, 0.9f, 2600); y += 30;
        // Flaechen: Gelb und Blau uebereinander, Kohle verwischt, radiert
        float yf = y + 12, hf = float(l.h()) - yf - 20, bw = (W - 90) / 4.f;
        auto kasten = [&](int i) { return vec2(30 + (bw + 10) * i, yf); };
        h.flaeche(kasten(0), kasten(0) + vec2(bw, hf), Werkzeug::Kreide, F("schwefelgelb"), 15, 0.85f); h.flaeche(kasten(0) + vec2(0, hf * 0.4f), kasten(0) + vec2(bw, hf), Werkzeug::Kreide, b, 13, 0.6f);
        h.flaeche(kasten(1), kasten(1) + vec2(bw, hf), Werkzeug::Kohle, F("kesselruss"), 13, 0.7f, 1.1f);
        for (int i = 0; i < 4; i++) h.linie(kasten(1) + vec2(bw * 0.3f, hf * 0.3f + i * hf * 0.15f), kasten(1) + vec2(bw * 0.95f, hf * 0.35f + i * hf * 0.15f), Werkzeug::Finger, a, 20, 0.9f);
        h.flaeche(kasten(2), kasten(2) + vec2(bw, hf), Werkzeug::Kreide, F("violett9"), 16, 0.9f, 1.0f); h.linie(kasten(2) + vec2(20, hf * 0.3f), kasten(2) + vec2(bw - 20, hf * 0.45f), Werkzeug::Radierer, a, 14, 0.9f); h.linie(kasten(2) + vec2(20, hf * 0.7f), kasten(2) + vec2(bw - 20, hf * 0.7f), Werkzeug::Radierer, a, 6, 0.9f);
        h.flaeche(kasten(3), kasten(3) + vec2(bw, hf * 0.5f), Werkzeug::Pinsel, F("tuerkis"), 15, 0.9f, 1.2f); h.flaeche(kasten(3) + vec2(0, hf * 0.5f), kasten(3) + vec2(bw, hf), Werkzeug::Pinsel, a, 15, 0.9f, 1.2f);
        for (int i = 0; i < 5; i++) h.linie(kasten(3) + vec2(20 + i * bw * 0.18f, hf * 0.25f), kasten(3) + vec2(30 + i * bw * 0.18f, hf * 0.8f), Werkzeug::Finger, a, 9, 0.9f);
        speichere(l, std::string("papier_") + papierInfo(Papier(p)).id);
    }
    // 2) alle Farben, voll und leicht, auf Schwarz und Weiss
    std::vector<uint8_t> g(size_t(960) * 1400 * 4, 255);
    for (int p = 0; p < 2; p++) {
        Leinwand l; l.neu(p ? Papier::Weiss : Papier::Schwarz, 5); Hand h(l);
        for (int i = 0; i < 12; i++) { vec2 o(20.f + (i % 6) * 146.f, 20.f + (i / 6) * 325.f); h.flaeche(o, o + vec2(135, 190), Werkzeug::Kreide, farbtoene()[size_t(i)].farbe, 12, 0.95f, 1.1f); h.flaeche(o + vec2(0, 195), o + vec2(135, 300), Werkzeug::Kreide, farbtoene()[size_t(i)].farbe, 12, 0.4f, 1.4f); }
        einsetzen(g, 960, 1400, l, 0, p * 684, 1);
    }
    writePng(bildPfad("farben"), 960, 1400, g.data());
}

// ---- Die Testbilder ----
using W = Werkzeug;
static void striche(Leinwand& l, int n) { l.neu(Papier::Karton, 11); Hand h(l, 3); for (int i = 0; i < n; i++) h.linie({ 150.f + 60.f * i, 150.f + 70.f * i }, { 560.f - 40.f * i, 260.f + 60.f * i }, W::Kreide, F("kalkweiss"), 9, 0.8f, 900); }

static void gekritzel(Leinwand& l, bool bunt, float tempo, uint32_t saat) {
    l.neu(Papier::Karton, 4); Hand h(l, saat); static const char* C[] = { "kalkweiss", "werkrot", "nachtblau", "schwefelgelb" };
    for (int k = 0; k < (bunt ? 6 : 3); k++) {
        std::vector<vec2> p; for (int i = 0; i < 26; i++) p.push_back({ (i & 1) ? h.r.range(420, 780) : h.r.range(20, 380), h.r.range(20, 580) });
        h.strich(p, W::Kreide, F(C[bunt ? k % 4 : 0]), 8, 0.8f, tempo);
    }
}
static void einfarbig(Leinwand& l) { l.neu(Papier::Weiss, 4); Hand h(l, 5); h.flaeche({ -10, -10 }, { 970, 730 }, W::Kreide, F("werkrot"), 26, 0.9f, 1.2f, 1300); }

// Nacht, Mond, Haus, Zaun. fremd: andere Aufteilung, damit es wirklich ein anderes Bild ist
static void landschaft(Leinwand& l, uint32_t saat, bool fremd = false, float himmelTempo = 1000.f, bool zusatz = false, float himmelLuft = 1.3f, float schief = 0.f) {
    l.neu(Papier::Karton, 9); Hand h(l, saat); const float hx = (fremd ? 250.f : 430.f) + schief, mx = (fremd ? 60.f : 170.f) - schief * 0.8f;
    h.flaeche({ 0, 0 }, { 800, 200 }, W::Kreide, F("nachtblau"), 22, 0.8f, himmelLuft, himmelTempo); h.flaeche({ 0, 190 }, { 800, 390 }, W::Kreide, F("nachtblau"), 22, 0.6f, himmelLuft + 0.1f, himmelTempo);
    for (int i = 0; i < 4; i++) h.kreis({ mx, 120 }, 8.f + 11.f * i, W::Kreide, F("kalkweiss"), 8, 0.95f);
    h.flaeche({ 0, 380 }, { 800, 600 }, W::Kreide, F("kanalgruen"), 24, 0.8f, 1.3f, himmelTempo);
    h.flaeche({ hx, 260 }, { hx + 220, 440 }, W::Kreide, F("rostbraun"), 12, 0.95f); h.flaeche({ hx, 262 }, { hx + 218, 438 }, W::Kreide, F("rostbraun"), 12, 0.95f);
    for (int i = 0; i < 7; i++) h.linie({ hx - 20 + i * 15.f, 262 - i * 14.f }, { hx + 240 - i * 15.f, 262 - i * 14.f }, W::Kreide, F("werkrot"), 9, 0.95f);
    h.flaeche({ hx + 40, 310 }, { hx + 85, 355 }, W::Kreide, F("schwefelgelb"), 7, 1.f); h.flaeche({ hx + 135, 310 }, { hx + 180, 355 }, W::Kreide, F("schwefelgelb"), 7, 1.f);
    h.flaeche({ hx + 95, 360 }, { hx + 128, 440 }, W::Kreide, F("kesselruss"), 7, 1.f);
    for (int i = 0; i < 11; i++) { float x = 30.f + i * 74.f; h.linie({ x, 470 }, { x + h.r.sym(4), 560 }, W::Kreide, F("kalkweiss"), 6, 0.95f, 500); }
    h.linie({ 10, 492 }, { 790, 496 }, W::Kreide, F("kalkweiss"), 5, 0.9f); h.linie({ 10, 532 }, { 790, 530 }, W::Kreide, F("kalkweiss"), 5, 0.9f);
    if (zusatz) { h.linie({ 20, 575 }, { 300, 580 }, W::Kreide, F("orange"), 8); h.kreis({ 690, 90 }, 20, W::Kreide, F("schwefelgelb"), 8); h.linie({ 300, 60 }, { 420, 70 }, W::Kreide, F("betongrau"), 9); }
}
// Ein Hof bei Nacht mit vielen Einzelheiten
static void detailreich(Leinwand& l, uint32_t saat) {
    landschaft(l, saat, true); Hand h(l, saat + 100); const float o = 160.f;
    for (int i = 0; i < 24; i++) { vec2 p(h.r.range(20, 780), h.r.range(12, 170)); h.linie(p, p + vec2(3, 2), W::Kreide, F("schwefelgelb"), h.r.range(2, 4), 1.f, 200); }
    for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) { vec2 p(98.f + o + i * 23.f + (j & 1) * 10.f, 272.f + j * 18.f); if (p.y > 295 && p.x - o > 112 && p.x - o < 275) continue; h.linie(p, p + vec2(15, h.r.sym(2)), W::Kreide, i % 3 ? F("werkrot") : F("orange"), 4, 0.8f, 300); }
    h.linie({ 520, 420 }, { 520, 210 }, W::Pinsel, F("kesselruss"), 9, 0.9f); h.linie({ 516, 216 }, { 580, 202 }, W::Pinsel, F("kesselruss"), 6, 0.8f);
    for (int i = 0; i < 4; i++) h.kreis({ 585, 218 }, 5.f + i * 8.f, W::Kreide, F(i < 2 ? "kalkweiss" : "schwefelgelb"), 5, i < 2 ? 1.f : 0.5f);
    h.flaeche({ 600, 330 }, { 740, 430 }, W::Kreide, F("betongrau"), 10, 0.9f); h.flaeche({ 615, 345 }, { 650, 385 }, W::Kreide, F("tuerkis"), 6, 1.f); h.flaeche({ 680, 345 }, { 720, 385 }, W::Kreide, F("tuerkis"), 6, 1.f);
    for (int i = 0; i < 5; i++) h.linie({ 595.f + i * 32.f, 325 }, { 615.f + i * 32.f, 300 }, W::Kohle, F("kesselruss"), 7, 0.9f);
    for (int i = 0; i < 45; i++) { vec2 p(h.r.range(10, 790), h.r.range(445, 590)); h.linie(p, p + vec2(h.r.sym(6), -h.r.range(10, 24)), W::Kreide, i % 3 ? F("kanalgruen") * 0.6f : F("schwefelgelb"), 3, 0.8f, 350); }
    h.flaeche({ 330, 470 }, { 400, 540 }, W::Kreide, F("violett9"), 9, 0.95f); h.kreis({ 365, 452 }, 14, W::Kreide, F("hautrosa"), 11, 1.f); h.linie({ 345, 540 }, { 342, 582 }, W::Kreide, F("kesselruss"), 7); h.linie({ 385, 540 }, { 390, 582 }, W::Kreide, F("kesselruss"), 7);
    for (int i = 0; i < 4; i++) h.linie({ 400.f - i * 6.f, 150.f - i * 22.f }, { 430.f + i * 14.f, 140.f - i * 24.f }, W::Finger, vec3(0), 14, 0.8f, 300);
}
static void blau(Leinwand& l, uint32_t saat) {
    l.neu(Papier::Weiss, 2); Hand h(l, saat);
    h.flaeche({ -10, -10 }, { 970, 330 }, W::Kreide, F("nachtblau"), 26, 0.9f, 1.15f, 900); h.flaeche({ -10, 320 }, { 970, 730 }, W::Pinsel, F("nachtblau") * 0.72f, 34, 0.9f, 0.7f, 600);
    for (int i = 0; i < 6; i++) h.linie({ 0, 340.f + i * 62.f }, { 960, 336.f + i * 64.f }, W::Pinsel, F("nachtblau") * 0.75f, 32, 0.9f, 600);
    for (int i = 0; i < 4; i++) h.kreis({ 650, 170 }, 10.f + i * 14.f, W::Kreide, F("kalkweiss"), 10, 1.f);
    for (int i = 0; i < 5; i++) h.linie({ 610.f - i * 8.f, 380.f + i * 45.f }, { 690.f + i * 8.f, 382.f + i * 45.f }, W::Kreide, F("tuerkis"), 6, 0.8f, 350);
    h.linie({ 150, 420 }, { 330, 425 }, W::Kreide, F("kesselruss"), 14, 1.f, 350); h.linie({ 240, 415 }, { 238, 290 }, W::Kreide, F("kesselruss"), 5, 1.f, 350);
}
// Maske auf schwarzem Papier: dunkel, bunt, links wie rechts
static void maske(Leinwand& l, uint32_t saat) {
    l.neu(Papier::Schwarz, 6); Hand h(l, saat); const float m = 450;
    for (float s : { -1.f, 1.f }) {
        auto P = [&](float x, float y) { return vec2(m + s * x, y); };
        h.strich({ P(0, 90), P(120, 110), P(210, 220), P(200, 400), P(110, 540), P(0, 600) }, W::Kreide, F("violett9"), 15, 0.95f, 500);
        for (int i = 0; i < 4; i++) h.kreis(P(92, 270), 8.f + i * 10.f, W::Kreide, F(i < 2 ? "schwefelgelb" : "tuerkis"), 7, 1.f);
        for (int i = 0; i < 5; i++) h.linie(P(50.f + i * 24.f, 180.f - i * 4.f), P(60.f + i * 30.f, 130.f + i * 8.f), W::Kreide, F(i & 1 ? "werkrot" : "orange"), 7, 0.95f, 400);
        for (int i = 0; i < 5; i++) h.linie(P(40, 350.f + i * 17.f), P(160.f - i * 14.f, 340.f + i * 22.f), W::Kreide, F(i & 1 ? "kanalgruen" : "werkrot"), 7, 0.9f, 400);
        h.strich({ P(0, 470), P(50, 462), P(95, 440) }, W::Kreide, F("werkrot"), 10, 1.f, 400); h.linie(P(4, 300), P(20, 400), W::Kreide, F("orange"), 8, 0.9f, 400);
    }
}
static void schlicht(Leinwand& l) {     // wenige, gut gesetzte Formen
    l.neu(Papier::Schwarz, 21); Hand h(l, 9); h.pause = 1.f;
    h.linie({ 0, 500 }, { 900, 470 }, W::Kreide, F("betongrau"), 22, 0.9f, 200); h.linie({ 0, 535 }, { 900, 505 }, W::Kreide, F("betongrau"), 22, 0.8f, 200);
    for (int i = 0; i < 4; i++) h.kreis({ 640, 190 }, 10.f + i * 14.f, W::Kreide, F("orange"), 10, 1.f);
    for (int i = 0; i < 4; i++) h.linie({ 200.f + i * 17.f, 480 }, { 202.f + i * 17.f, 250 }, W::Kreide, F("werkrot"), 11, 0.95f, 150);
    h.linie({ 226, 240 }, { 250, 120 }, W::Kohle, F("kalkweiss"), 14, 0.6f, 300); h.linie({ 226, 245 }, { 260, 110 }, W::Kreide, F("betongrau"), 14, 0.5f, 300);
}
static void strichmaennchen(Leinwand& l) {     // duenne Linien, wie viele zuerst zeichnen
    l.neu(Papier::Weiss, 13); Hand h(l, 8); vec3 k = F("kesselruss"); auto L = [&](float a, float b, float c, float d) { h.linie({ a, b }, { c, d }, W::Kreide, k, 4, 0.9f, 300); };
    L(520, 560, 520, 330); L(520, 330, 800, 325); L(800, 325, 805, 560); L(805, 560, 515, 560); L(505, 335, 660, 190); L(660, 190, 820, 330); L(570, 390, 630, 390); L(630, 390, 630, 450); L(630, 450, 570, 450); L(570, 450, 570, 390); L(690, 560, 690, 430); L(690, 430, 750, 430); L(750, 430, 750, 560);
    h.kreis({ 250, 330 }, 38, W::Kreide, k, 4, 0.9f); L(250, 368, 250, 480); L(250, 400, 190, 440); L(250, 400, 310, 430); L(250, 480, 210, 570); L(250, 480, 295, 570); L(40, 575, 900, 572);
    h.kreis({ 120, 110 }, 45, W::Kreide, F("schwefelgelb"), 6, 1.f); for (int i = 0; i < 8; i++) { float a = i * PI / 4; h.linie(vec2(120, 110) + vec2(std::cos(a), std::sin(a)) * 60.f, vec2(120, 110) + vec2(std::cos(a), std::sin(a)) * 95.f, W::Kreide, F("schwefelgelb"), 5, 1.f, 300); }
}
static void blauAnders(Leinwand& l) {        // auch blau, auch still, aber ein anderes Bild
    l.neu(Papier::Weiss, 5); Hand h(l, 40);
    h.flaeche({ -10, -10 }, { 970, 500 }, W::Kreide, F("nachtblau"), 28, 0.9f, 1.1f, 900); for (int i = 0; i < 4; i++) h.linie({ 0, 520.f + i * 58.f }, { 960, 530.f + i * 55.f }, W::Pinsel, F("nachtblau") * 0.6f, 32, 0.9f, 600);
    for (int i = 0; i < 3; i++) h.kreis({ 210, 330 }, 10.f + i * 13.f, W::Kreide, F("hautrosa"), 10, 1.f); for (int i = 0; i < 5; i++) h.linie({ 560.f + i * 60.f, 500 }, { 575.f + i * 60.f, 300.f - (i % 3) * 60.f }, W::Kreide, F("kesselruss"), 15, 1.f, 300);
}
static void linienbild(Leinwand& l) {    // ein Gesicht in einem Zug, langsam
    l.neu(Papier::Weiss, 8); Hand h(l, 4); std::vector<vec2> p;
    for (int i = 0; i <= 40; i++) { float a = i / 40.f * 2 * PI - 1.5f; p.push_back(vec2(480, 360) + vec2(std::cos(a) * 190, std::sin(a) * 250)); }
    p.insert(p.end(), { { 500, 200 }, { 470, 300 }, { 455, 400 }, { 490, 415 }, { 440, 470 }, { 480, 480 }, { 540, 465 }, { 490, 490 }, { 580, 420 } });
    for (int i = 0; i <= 14; i++) { float a = i / 14.f * 2 * PI; p.push_back(vec2(560, 310) + vec2(std::cos(a) * 34, std::sin(a) * 18)); }
    p.push_back({ 480, 250 }); for (int i = 0; i <= 14; i++) { float a = i / 14.f * 2 * PI; p.push_back(vec2(400, 310) + vec2(std::cos(a) * 34, std::sin(a) * 18)); }
    h.strich(p, W::Kohle, F("kesselruss"), 7, 0.9f, 130);
}
static void kohlebild(Leinwand& l) {     // so faengt jeder an: Kohle und Kalkweiss auf Karton
    l.neu(Papier::Karton, 30); Hand h(l, 12); vec3 k = F("kesselruss"), w = F("kalkweiss");
    h.strich({ { 60, 470 }, { 60, 200 }, { 180, 90 }, { 330, 60 }, { 480, 90 }, { 600, 200 }, { 600, 470 } }, W::Kohle, k, 16, 0.95f, 500);
    h.flaeche({ 80, 230 }, { 580, 470 }, W::Kohle, k, 18, 0.7f, 1.1f, 700); for (int i = 0; i < 5; i++) h.linie({ 120, 250.f + i * 40.f }, { 540, 255.f + i * 40.f }, W::Finger, k, 22, 0.9f, 500);
    h.flaeche({ 260, 360 }, { 330, 470 }, W::Kohle, k, 9, 1.f); h.kreis({ 295, 335 }, 16, W::Kohle, k, 12, 1.f);
    for (int i = 0; i < 9; i++) h.linie({ 400.f + i * 9.f, 465 }, { 415.f + i * 6.f + h.r.sym(12), 380 + h.r.sym(20) }, W::Kreide, w, 5, 0.9f, 350);
    for (int i = 0; i < 8; i++) h.linie({ 0, 490.f + i * 13.f }, { 800, 488.f + i * 13.f }, W::Kohle, k, 6, 0.6f, 600);
    for (int i = 0; i < 12; i++) h.linie({ 80.f + i * 42.f, 200.f - 90.f * std::sin(i / 11.f * PI) }, { 100.f + i * 41.f, 180.f - 90.f * std::sin(i / 11.f * PI) }, W::Kreide, w, 5, 0.7f, 350);
}
// Hausfront mit der Feder: viele ruhige, geplante Linien und fast keine Flaeche
static void federzeichnung(Leinwand& l, bool farbe) {
    l.neu(Papier::Weiss, 21); Hand h(l, 9); const vec3 T = F("kesselruss"); auto L = [&](float a, float b, float c, float d, float r = 3.f) { h.linie({ a, b }, { c, d }, W::Feder, T, r, .75f, 420.f); };
    if (farbe) { l.fuellen({ { 230, 190 }, { 480, 80 }, { 730, 190 } }, W::Kreide, F("werkrot"), 11, .7f, 4); l.fuellen({ { 0, 610 }, { 960, 600 }, { 960, 720 }, { 0, 720 } }, W::Kreide, F("kanalgruen"), 14, .7f, 5); }
    L(230, 190, 230, 610, 4); L(730, 190, 730, 610, 4); L(230, 190, 730, 190, 4); L(230, 190, 480, 80, 4); L(480, 80, 730, 190, 4); L(20, 612, 940, 606, 4);
    for (int j = 0; j < 3; j++) for (int i = 0; i < 4; i++) { float x = 262.f + 118.f * i, y = 220.f + 120.f * j; if (j == 2 && i == 1) { L(x, y, x, 610); L(x + 80, y, x + 80, 610); L(x, y, x + 80, y); h.kreis({ x + 66, y + 80 }, 5, W::Feder, T, 2); continue; } L(x, y, x + 74, y); L(x + 74, y, x + 74, y + 82); L(x + 74, y + 82, x, y + 82); L(x, y + 82, x, y); L(x + 37, y, x + 37, y + 82, 2); L(x, y + 40, x + 74, y + 40, 2); }
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4 + j * 3; i++) { float y = 110.f + 20.f * j, b = (y - 80) * 2.2f; float x = 480 - b + 2 * b * (float(i) + .5f) / float(4 + j * 3); L(x, y, x + 5, y + 14, 2); }
    L(850, 610, 846, 380, 6); for (int i = 0; i < 16; i++) { float a = i * .39f; vec2 c(846, 330); L(c.x + std::cos(a) * 30, c.y + std::sin(a) * 30, c.x + std::cos(a) * (70 + 12 * (i % 3)), c.y + std::sin(a) * (70 + 12 * (i % 3)), 2.5f); }
    h.kreis({ 110, 130 }, 44, W::Feder, T, 3); L(60, 610, 60, 480, 3); L(180, 610, 180, 480, 3); L(60, 500, 180, 500, 3); L(60, 540, 180, 540, 3);
}
static void rueckgaengigBetrug(Leinwand& l) { l.neu(Papier::Karton, 11); Hand h(l, 3); for (int i = 0; i < 60; i++) h.linie({ 100, 50.f + i * 8.f }, { 700, 55.f + i * 8.f }, W::Kreide, F("werkrot"), 8); while (l.log().size() > 2) l.zurueck(); }
static void striche_viele(Leinwand& l) { l.neu(Papier::Weiss, 11); Hand h(l, 3); for (int i = 0; i < 60; i++) { vec2 p(h.r.range(50, 900), h.r.range(40, 680)); float a = h.r.range(0, 6.f); h.linie(p, p + vec2(std::cos(a), std::sin(a)) * 110.f, W::Kreide, farbtoene()[size_t(h.r.i(12))].farbe, 7); } }

struct Bild { std::string name; Leinwand l; Gutachten g; double msAuge = 0; };
static int fehler = 0, geprueft = 0;
static void pruefe(bool ok, const std::string& was) { geprueft++; if (!ok) { fehler++; std::printf("FEHLER  %s\n", was.c_str()); } }

static void leinwandPruefen() {
    // Rueckgaengig: Pixel genau wie vorher, Protokoll kuerzer, Zeit bleibt
    Leinwand l; l.neu(Papier::Leinen, 4); Hand h(l); const auto blank = l.rgba();
    h.linie({ 100, 100 }, { 900, 500 }, W::Kreide, F("werkrot"), 20); const auto eins = l.rgba(); const float zeit1 = l.aktivSekunden();
    for (int w = 0; w < 5; w++) h.linie({ 120, 480 }, { 900, 120.f + w * 40.f }, W(w), F("tuerkis"), 25);
    pruefe(l.log().size() == 6, "sechs Striche im Protokoll"); const float zeit2 = l.aktivSekunden();
    for (int w = 0; w < 5; w++) pruefe(l.zurueck(), "zurueck geht");
    pruefe(l.rgba() == eins, "nach zurueck ist das Bild Pixel fuer Pixel wie vorher"); pruefe(l.log().size() == 1, "Protokoll ist mit zurueckgenommen"); pruefe(l.aktivSekunden() == zeit2 && zeit2 > zeit1, "verbrauchte Zeit bleibt");
    l.leeren(); pruefe(l.rgba() == blank && l.log().empty(), "leeren macht das Blatt leer"); pruefe(l.zurueck() && l.rgba() == eins && l.log().size() == 1, "leeren laesst sich zuruecknehmen");
    pruefe(l.zurueck() && l.rgba() == blank, "letzter Strich weg = leeres Papier"); pruefe(!l.zurueck(), "mehr gibt es nicht zurueckzunehmen");
    { Leinwand q; q.neu(Papier::Karton, 6); auto leer = q.rgba(); q.gerade({ 60, 60 }, { 500, 300 }, W::Feder, F("nachtblau"), 4, .8f, 1.f); auto a = q.rgba(); q.fuellen({ { 100, 100 }, { 400, 120 }, { 300, 400 } }, W::Kreide, F("werkrot"), 10, .8f, 2.f); auto b = q.rgba();
      pruefe(a != leer && b != a && q.log().size() == 2, "gerade und fuellen malen je einen Strich"); pruefe(q.zurueck() && q.rgba() == a && q.zurueck() && q.rgba() == leer && !q.kannZurueck(), "beide lassen sich zuruecknehmen");
      pruefe(q.wieder() && q.rgba() == a && q.wieder() && q.rgba() == b && q.log().size() == 2 && !q.wieder(), "wiederholen bringt beide zurueck"); q.zurueck(); q.gerade({ 10, 10 }, { 90, 90 }, W::Kreide, F("orange"), 5, .8f, 1.f); pruefe(!q.wieder(), "nach neuem Strich gibt es nichts zu wiederholen");
      q.leeren(); q.zurueck(); pruefe(q.wieder() && q.rgba() == leer && q.log().empty() && q.zurueck() && q.log().size() == 2, "leeren und wiederholen"); q.fuellen({ { 5, 5 } }, W::Kreide, F("orange"), 5, .8f, 1.f); q.fuellen({ { -900, -900 }, { 5000, 10 }, { 300, 9000 } }, W::Pinsel, F("orange"), 40, 1, 1.f); pruefe(q.log().size() == 3, "zu kleine Flaeche zaehlt nicht, riesige stuerzt nicht ab"); }
    l.strichStart({ 50, 50 }, W::Kreide, F("orange"), 10, 1); l.strichWeiter({ 200, 80 }, 1); pruefe(l.zurueck() && !l.amZeichnen() && l.rgba() == blank && l.log().empty(), "zurueck mitten im Strich");

    // Protokoll
    l.neu(Papier::Weiss, 1); l.strichStart({ 100, 100 }, W::Kreide, F("orange"), 8, 1); l.tick(1.f);
    for (int k = 0; k < 6; k++) for (int i = 1; i <= 10; i++) { float t = i / 10.f; l.strichWeiter({ (k & 1) ? 400 - 300 * t : 100 + 300 * t, 100.f + k * 4 + t * 4 }, 1); l.tick(1.f / 60.f); }
    pruefe(l.tempo() > 1000.f, "tempo folgt der Maus"); for (int i = 0; i < 120; i++) { l.strichWeiter({ 100, 124 }, 1); l.tick(1.f / 60.f); } pruefe(l.tempo() < 5.f, "tempo faellt in Ruhe"); l.strichEnde();
    const StrichLog& s = l.log()[0]; pruefe(s.kehren == 5, "fuenf Richtungswechsel, gezaehlt: " + std::to_string(s.kehren)); pruefe(s.laenge > 1700 && s.laenge < 1900, "Laenge " + std::to_string(s.laenge)); pruefe(s.dauer > 3.9f && s.dauer < 4.1f, "Dauer " + std::to_string(s.dauer));
    pruefe(s.lo.x == 100 && s.hi.x == 400 && s.lo.y == 100 && s.hi.y == 124, "Bereich"); pruefe(l.aktivSekunden() > 0.9f && l.aktivSekunden() < 1.3f, "nur Bewegung ist aktiv: " + std::to_string(l.aktivSekunden())); pruefe(l.gesamtSekunden() > 3.9f, "gesamt laeuft durch");
    // Langsame Maus in ganzen Pixeln darf keine Richtungswechsel erfinden
    l.neu(Papier::Weiss, 1); l.strichStart({ 100, 100 }, W::Kreide, F("orange"), 8, 1); for (int i = 1; i < 400; i++) l.strichWeiter({ 100 + i, 100 + int(i * 0.37f) }, 1); l.strichEnde(); pruefe(l.log()[0].kehren == 0, "ruhige Linie hat keine Richtungswechsel");

    // dirty bleibt klein
    int a, b, c, d; l.neu(Papier::Weiss, 1); pruefe(l.dirty(a, b, c, d) && a == 0 && b == 0 && c == l.w() && d == l.h(), "neues Blatt ist ganz neu"); pruefe(!l.dirty(a, b, c, d), "danach nichts");
    l.strichStart({ 300, 300 }, W::Kreide, F("orange"), 8, 1); l.strichWeiter({ 330, 300 }, 1); pruefe(l.dirty(a, b, c, d) && c - a < 70 && d - b < 45, "kleiner Strich, kleiner Bereich"); l.strichEnde();

    // Druck
    auto deckt = [](float druck, W w) { Leinwand q; q.neu(Papier::Packpapier, 2); Hand h2(q); h2.linie({ 100, 300 }, { 860, 300 }, w, F("kalkweiss"), 20, druck); return begutachte(q, {}).bedeckt; };
    pruefe(deckt(0.2f, W::Kreide) < deckt(0.5f, W::Kreide) * 0.75f && deckt(0.5f, W::Kreide) < deckt(1.f, W::Kreide) && deckt(0.2f, W::Kreide) > 0.0005f, "mehr Druck, mehr Kreide");
    pruefe(deckt(0.2f, W::Pinsel) < deckt(1.f, W::Pinsel) * 0.7f, "Pinsel wird mit Druck breiter");

    // Laden: Bild gleich, Papier wiedererkannt, weitermalen und radieren geht
    for (int p = 0; p < int(Papier::ANZAHL); p++) {
        Leinwand q; q.neu(Papier(p), 1234u + uint32_t(p)); const auto leeresBlatt = q.rgba(); Hand h2(q); h2.flaeche({ 100, 100 }, { 400, 300 }, W::Kreide, F("werkrot"), 14);
        Leinwand r; r.setzeRgba(q.rgba(), Papier(p)); pruefe(r.rgba() == q.rgba() && r.w() == q.w() && r.papier() == Papier(p), std::string("Laden ") + papierInfo(Papier(p)).id);
        Leinwand le; le.setzeRgba(leeresBlatt, Papier(p)); Gutachten g = begutachte(le, {}); pruefe(g.leer && g.bedeckt == 0, std::string("leeres Blatt bleibt nach Laden leer ") + papierInfo(Papier(p)).id);
        float vorher = begutachte(r, {}).bedeckt; Hand h3(r); h3.linie({ 500, 400 }, { 700, 420 }, W::Kreide, F("tuerkis"), 14); pruefe(begutachte(r, {}).bedeckt > vorher, "nach dem Laden weitermalen"); const auto gemalt = r.rgba();
        h3.flaeche({ 80, 80 }, { 420, 320 }, W::Radierer, vec3(0), 20, 1.f, 0.8f); h3.flaeche({ 80, 80 }, { 420, 320 }, W::Radierer, vec3(0), 20, 1.f, 0.8f); pruefe(begutachte(r, {}).bedeckt < vorher * 0.45f, std::string("radieren nach dem Laden ") + papierInfo(Papier(p)).id); r.zurueck(); r.zurueck(); pruefe(r.rgba() == gemalt, "zurueck nach dem Laden");
    }
    Leinwand kaputt; kaputt.setzeRgba({ 1, 2, 3 }, Papier::Karton); pruefe(kaputt.w() == 800 && begutachte(kaputt, {}).leer, "falsche Groesse ergibt leeres Blatt");
    Leinwand nichts; pruefe(begutachte(nichts, {}).leer && !nichts.zurueck(), "ohne Papier kein Absturz"); nichts.strichStart({ 1, 1 }, W::Kreide, vec3(1), 5, 1); nichts.strichWeiter({ 5, 5 }, 1); nichts.strichEnde(); nichts.leeren(); nichts.tick(0.1f);
    l.neu(Papier::Karton, 1); l.strichStart({ -5000, 90000 }, W::Finger, vec3(1), 500, 3); l.strichWeiter({ 1e9f, -1e9f }, -2); l.strichWeiter({ NAN, 3 }, 1); l.strichEnde(); pruefe(l.log().size() == 1, "wilde Eingaben werden ausgehalten");

    // Farben und Namen
    static const char* IDS[] = { "kesselruss", "kalkweiss", "rostbraun", "werkrot", "orange", "schwefelgelb", "kanalgruen", "tuerkis", "nachtblau", "violett9", "hautrosa", "betongrau" };
    pruefe(farbtoene().size() == 12 && farbtonIndex("gibtsnicht") == -1, "zwoelf Farben"); for (int i = 0; i < 12; i++) { pruefe(farbtonIndex(IDS[i]) == i, IDS[i]); int p = farbtoene()[size_t(i)].preisCent; pruefe(p >= 200 && p <= 900, "Preis"); }
    for (int i = 0; i < ZUG_ANZAHL; i++) pruefe(zugIndex(zugName(i)) == i, zugName(i)); pruefe(zugIndex("quatsch") == -1 && std::string(zugName(99)).empty(), "unbekannter Zug");
    // Gelb und Blau verwischt muss gruen werden
    l.neu(Papier::Weiss, 1); Hand h4(l); for (int k = 0; k < 2; k++) h4.flaeche({ 200, 200 }, { 500, 400 }, W::Kreide, F("schwefelgelb"), 20, 1, 0.8f); h4.flaeche({ 200, 200 }, { 500, 400 }, W::Kreide, F("nachtblau"), 12, 0.35f, 1.2f); for (int k = 0; k < 4; k++) h4.flaeche({ 220, 220 }, { 480, 380 }, W::Finger, vec3(0), 26, 1, 0.8f);
    speichere(l, "mischen"); vec3 m(0); for (int y = 270; y < 330; y++) for (int x = 300; x < 400; x++) for (int k = 0; k < 3; k++) m[k] += l.rgba()[(size_t(y) * l.w() + x) * 4 + k] / 6000.f;
    pruefe(m.g > m.r && m.g > m.b * 1.15f, "Gelb und Blau verwischt ergibt Gruen: " + std::to_string(int(m.r)) + " " + std::to_string(int(m.g)) + " " + std::to_string(int(m.b)));
}

static void tempoPruefen() {
    const char* namen[] = { "Kreide", "Kohle", "Pinsel", "Finger", "Radierer" };
    for (int w = 0; w < 5; w++) {
        Leinwand l; l.neu(Papier::Weiss, 1); Hand h(l); h.flaeche({ 0,0 }, { 960,720 }, W::Kreide, F("orange"), 40, 1, 1, 4000);
        double best = 1e9, ende = 1e9; for (int k = 0; k < 7; k++) { l.strichStart({ 100, 60 + k * 10 }, W(w), F("nachtblau"), 40, 0.9f); auto a = Uhr::now(); l.strichWeiter({ 760, 560 }, 0.9f); l.strichWeiter({ 762, 562 }, 0.9f); best = std::min(best, ms(a)); a = Uhr::now(); l.strichEnde(); ende = std::min(ende, ms(a)); }
        std::printf("%-9s 830 px in einem Bild, Radius 40: %.2f ms, Absetzen %.2f ms\n", namen[w], best, ende); pruefe(best < 8.0, std::string(namen[w]) + " ist zu langsam");       // Ziel 4 ms, Reserve fuer volle Rechner
    }
    auto t = Uhr::now(); Leinwand l; l.neu(Papier::Leinen, 77); std::printf("Neues Blatt (Bogen schon da): %.1f ms\n", ms(t));
}

int main(int argc, char**) {
    const bool laut = argc > 1; std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::filesystem::create_directories(std::string(RF_QUELLE) + "/vorschau"); auto start = Uhr::now();
    for (int p = 0; p < int(Papier::ANZAHL); p++) { auto t = Uhr::now(); Leinwand l; l.neu(Papier(p), 1); std::printf("Erstes Blatt %-10s %dx%d: %.0f ms\n", papierInfo(Papier(p)).id, l.w(), l.h(), ms(t)); }
    musterblatt(); leinwandPruefen(); tempoPruefen();
    std::vector<Bild> B; std::vector<std::array<uint8_t, 192>> alte;
    auto bild = [&](const std::string& n, auto malen, bool merken = false) {
        B.push_back({ n, {}, {}, 0 }); Bild& b = B.back(); malen(b.l); auto t = Uhr::now(); b.g = begutachte(b.l, alte); b.msAuge = ms(t);
        speichere(b.l, n); if (merken) alte.push_back(b.g.signatur);
    };
    B.reserve(64);
    bild("leer", [](Leinwand& l) { l.neu(Papier::Karton, 1); });
    bild("leer_gewartet", [](Leinwand& l) { l.neu(Papier::Schwarz, 1); for (int i = 0; i < 300; i++) l.tick(1.f); });
    bild("zwei_striche", [](Leinwand& l) { striche(l, 2); });
    bild("zwei_striche_warten", [](Leinwand& l) { striche(l, 2); for (int i = 0; i < 6000; i++) l.tick(0.1f); });
    bild("fuenf_striche", [](Leinwand& l) { striche(l, 5); });
    bild("betrug_zurueck", [](Leinwand& l) { rueckgaengigBetrug(l); });
    bild("gekritzel", [](Leinwand& l) { gekritzel(l, false, 3000, 5); });
    bild("gekritzel_langsam", [](Leinwand& l) { gekritzel(l, false, 900, 6); });
    bild("gekritzel_bunt", [](Leinwand& l) { gekritzel(l, true, 3000, 7); });
    bild("einfarbig", [](Leinwand& l) { einfarbig(l); });
    bild("linienbild", [](Leinwand& l) { linienbild(l); });
    bild("federzeichnung", [](Leinwand& l) { federzeichnung(l, false); });
    bild("federzeichnung_farbe", [](Leinwand& l) { federzeichnung(l, true); }, true);
    bild("feder_streu", [](Leinwand& l) { l.neu(Papier::Weiss, 4); Hand h(l, 5); for (int i = 0; i < 110; i++) { vec2 a(h.r.range(20, 940), h.r.range(20, 700)); h.linie(a, a + vec2(h.r.sym(90), h.r.sym(90)), W::Feder, F("kesselruss"), 3); } });
    bild("fuellungen", [](Leinwand& l) { l.neu(Papier::Karton, 5); const char* f[] = { "werkrot", "nachtblau", "schwefelgelb", "kanalgruen" }; for (int i = 0; i < 4; i++) { std::vector<vec2> p; vec2 c(120.f + 185.f * i, 300); for (int k = 0; k < 40; k++) { float a = float(k) * .157f; p.push_back(c + vec2(std::cos(a), std::sin(a)) * (60.f + 26.f * std::sin(a * (3 + i)))); } l.fuellen(p, i == 1 ? W::Pinsel : i == 3 ? W::Kohle : W::Kreide, F(f[i]), 10, .85f, 1.5f); l.tick(.5f); } });
    bild("streustriche", [](Leinwand& l) { striche_viele(l); });
    bild("strichmaennchen", [](Leinwand& l) { strichmaennchen(l); });
    bild("schlicht", [](Leinwand& l) { schlicht(l); });
    bild("kohle_anfang", [](Leinwand& l) { kohlebild(l); });
    bild("landschaft", [](Leinwand& l) { landschaft(l, 1); }, true);
    bild("landschaft_hastig", [](Leinwand& l) { landschaft(l, 77, true, 3400.f, false, 2.3f); });
    bild("detailreich", [](Leinwand& l) { detailreich(l, 1); }, true);
    bild("kopie", [](Leinwand& l) { landschaft(l, 2); });
    bild("kopie_veraendert", [](Leinwand& l) { landschaft(l, 3, false, 1000.f, true); });
    bild("kopie_ungenau", [](Leinwand& l) { landschaft(l, 4, false, 1000.f, false, 1.5f, 28.f); });
    bild("kopie_gespiegelt", [](Leinwand& l) { Leinwand q; landschaft(q, 1); auto px = q.rgba(); for (int y = 0; y < q.h(); y++) for (int x = 0; x < q.w(); x++) for (int k = 0; k < 4; k++) px[(size_t(y) * q.w() + x) * 4 + k] = q.rgba()[(size_t(y) * q.w() + q.w() - 1 - x) * 4 + k]; l.setzeRgba(px, Papier::Karton); });
    bild("blau", [](Leinwand& l) { blau(l, 1); }, true);
    bild("blau_anders", [](Leinwand& l) { blauAnders(l); });
    bild("maske", [](Leinwand& l) { maske(l, 1); }, true);

    std::printf("\n%-20s %5s %5s %5s %4s %4s %4s %4s %4s %5s\n", "Bild", "wert", "koenn", "muehe", "bed%", "zeit", "stri", "farb", "form", "ms");
    for (const Bild& b : B) {
        const Gutachten& g = b.g; std::printf("%-20s %5.1f %5.1f %5.1f %4.0f %4.0f %4d %4d %4d %5.1f  %s%s%s%s\n", b.name.c_str(), g.wert, g.koennen, g.muehe, g.bedeckt * 100, g.aktivSekunden, g.striche, g.farben, g.formen, b.msAuge, g.leer ? "leer " : "", g.faul ? "faul " : "", g.gekritzel ? "gekritzel " : "", g.kopie ? "kopie " : "");
        if (laut) {
            Messung m = messe(b.l);
            std::printf("    fWert %.1f (fest %.1f linien %d loch %.1f) spanne %.0f ordnung %.2f aufbau %.2f klang %.2f stufen %.2f hektik %.2f wirr %.2f eile %.2f chaos %.2f unruhe %.2f kanten %.2f koh %.2f tief %.2f arbeit %.0f vielf %.2f kehr %d schief %.2f richt %.2f ruhfl %.2f rang %.2f\n   ", m.formenWert, m.fest, m.linien, m.loecher, m.spanne, m.ordnung, m.aufbau, m.farbKlang, m.tonStufen, m.hektik, m.wirr, m.eile, m.chaos, m.unruhe, m.kantenAnteil, m.zusammenhang, m.tief, m.arbeit, m.vielfalt, m.kehren, m.schief, m.richtungen, m.ruhigeFlaeche, m.rang);
            for (int i = 0; i < ZUG_ANZAHL; i++) std::printf(" %s %.2f", zugName(i), g.zug[size_t(i)]);
            std::printf("\n"); for (auto& s : g.notizen) std::printf("     - %s\n", s.c_str());
        }
    }
    auto G = [&](const char* n) -> const Gutachten& { for (const Bild& b : B) if (b.name == n) return b.g; std::printf("Bild %s fehlt\n", n); std::exit(2); };
    if (laut) for (const char* a : { "kopie", "kopie_veraendert", "kopie_ungenau", "kopie_gespiegelt", "landschaft_hastig", "detailreich", "blau_anders" }) for (const char* b : { "landschaft", "blau" }) std::printf("aehnlich %s / %s: %.3f, gespiegelt %.3f\n", a, b, bildGleichheit(G(a).signatur, G(b).signatur, false), bildGleichheit(G(a).signatur, G(b).signatur, true));

    // Reihenfolge und Grenzen
    auto unter = [&](const char* a, const char* b, float abstand) { pruefe(G(a).wert + abstand <= G(b).wert, std::string(a) + " muss unter " + b + " liegen"); };
    pruefe(G("leer").wert == 0 && G("leer").leer && G("leer_gewartet").wert == 0 && G("leer_gewartet").leer, "leer ist leer");
    unter("leer", "zwei_striche", 0.2f); unter("zwei_striche", "gekritzel", 1.f); unter("gekritzel", "strichmaennchen", 5.f); unter("gekritzel_langsam", "schlicht", 15.f); unter("gekritzel_bunt", "schlicht", 15.f); unter("einfarbig", "schlicht", 20.f); unter("streustriche", "schlicht", 4.f); unter("strichmaennchen", "landschaft", 10.f);
    unter("schlicht", "federzeichnung", 4.f); unter("feder_streu", "federzeichnung", 20.f); unter("federzeichnung", "federzeichnung_farbe", 5.f); unter("streustriche", "federzeichnung", 12.f); unter("federzeichnung", "detailreich", 5.f);
    unter("schlicht", "landschaft", 8.f); unter("landschaft", "detailreich", 5.f); unter("fuenf_striche", "strichmaennchen", 10.f); unter("betrug_zurueck", "schlicht", 25.f);
    pruefe(std::abs(G("zwei_striche").wert - G("zwei_striche_warten").wert) < 0.01f && std::abs(G("zwei_striche").muehe - G("zwei_striche_warten").muehe) < 0.01f, "Warten aendert nichts");
    pruefe(G("schlicht").wert > 35 && G("landschaft").wert > 52 && G("detailreich").wert > 65 && G("zwei_striche").wert < 5 && G("gekritzel").wert < 20, "Groessenordnung");
    for (const Bild& b : B) {
        const std::string& n = b.name; const Gutachten& g = b.g; auto in = [&](std::initializer_list<const char*> v) { for (auto x : v) if (n == x) return true; return false; };
        pruefe(g.leer == in({ "leer", "leer_gewartet" }), n + ": leer falsch"); pruefe(g.faul == in({ "zwei_striche", "zwei_striche_warten", "fuenf_striche", "betrug_zurueck", "fuellungen" }), n + ": faul falsch");
        pruefe(g.gekritzel == in({ "gekritzel", "gekritzel_langsam", "gekritzel_bunt" }), n + ": gekritzel falsch"); pruefe(g.kopie == in({ "kopie", "kopie_veraendert", "kopie_ungenau", "kopie_gespiegelt" }), n + ": kopie falsch");
        pruefe(g.notizen.size() >= 2 && g.notizen.size() <= 5, n + ": Anzahl Notizen"); for (float z : g.zug) pruefe(z >= 0 && z <= 1, n + ": Merkmal ausserhalb 0..1"); pruefe(b.msAuge < 120, n + ": Auge zu langsam");
    }
    for (const char* k : { "kopie", "kopie_veraendert", "kopie_gespiegelt" }) pruefe(G(k).wert < G("landschaft").wert * 0.5f, std::string(k) + " ist weniger wert");
    // Merkmale
    auto Z = [&](const char* n, Zug z) { return G(n).zug[size_t(z)]; };
    pruefe(Z("blau", Z_blau) > 0.6f && Z("blau_anders", Z_blau) > 0.6f, "blaues Bild ist blau"); pruefe(Z("streustriche", Z_blau) < 0.4f && Z("maske", Z_blau) < 0.4f && Z("strichmaennchen", Z_blau) < 0.1f, "wenig Blau bleibt wenig");
    pruefe(Z("gekritzel_bunt", Z_blau) > 0.08f && Z("gekritzel_bunt", Z_blau) < 0.45f, "etwas Blau"); pruefe(Z("einfarbig", Z_rot) > 0.8f && Z("einfarbig", Z_warm) > 0.7f && Z("einfarbig", Z_bunt) < 0.2f, "rot ist rot"); pruefe(Z("blau", Z_kalt) > 0.7f && Z("blau", Z_warm) < 0.2f, "blau ist kalt");
    pruefe(Z("blau", Z_ruhig) > 0.55f && Z("schlicht", Z_ruhig) > 0.6f && Z("gekritzel_bunt", Z_ruhig) < 0.2f, "ruhig"); pruefe(Z("gekritzel_bunt", Z_wild) > 0.7f && Z("gekritzel", Z_wild) > 0.5f && Z("blau", Z_wild) < 0.35f, "wild");
    pruefe(Z("maske", Z_symmetrie) > 0.8f && Z("landschaft", Z_symmetrie) < 0.4f && Z("schlicht", Z_symmetrie) < 0.3f && Z("einfarbig", Z_symmetrie) < 0.3f, "symmetrie"); pruefe(Z("maske", Z_dunkel) > 0.7f && Z("maske", Z_bunt) > 0.5f, "Maske ist dunkel und bunt");
    pruefe(Z("detailreich", Z_detail) > 0.8f && Z("schlicht", Z_detail) < 0.4f && Z("zwei_striche", Z_detail) < 0.15f, "detail"); pruefe(Z("schlicht", Z_leer) > 0.6f && Z("landschaft", Z_leer) < 0.1f, "leer als Merkmal"); pruefe(Z("einfarbig", Z_flaechig) > 0.8f && Z("maske", Z_flaechig) < 0.3f, "flaechig");
    pruefe(Z("einfarbig", Z_kontrast) < 0.2f && Z("landschaft", Z_kontrast) > 0.7f, "kontrast"); pruefe(Z("strichmaennchen", Z_hell) > 0.8f, "hell");
    // Auftraege
    AuftragErgebnis e = pruefeAuftrag(G("blau"), { { Z_blau, 0.6f, false }, { Z_wild, 0.5f, true } }); pruefe(e.erfuellt && e.einzeln.size() == 2 && e.einzeln[0] && e.einzeln[1], "Auftrag blau und nicht wild");
    e = pruefeAuftrag(G("blau"), { { Z_blau, 0.6f, false }, { Z_symmetrie, 0.6f, false } }); pruefe(!e.erfuellt && e.einzeln[0] && !e.einzeln[1], "halb erfuellter Auftrag"); pruefe(!pruefeAuftrag(G("leer"), { { Z_leer, 0.5f, false } }).erfuellt, "ein leeres Blatt erfuellt keinen Auftrag");

    {   // Fotos: schreiben, lesen, filtern, zuschneiden, kaputte Dateien
        FotoBild b; b.w = 240; b.h = 160; b.px.resize(240 * 160 * 4); for (int y = 0; y < 160; y++) for (int x = 0; x < 240; x++) { uint8_t* p = &b.px[size_t(y * 240 + x) * 4]; const bool kasten = x > 60 && x < 180 && y > 40 && y < 120; p[0] = uint8_t(kasten ? 210 : 40); p[1] = uint8_t(kasten ? 120 : 45 + x % 3); p[2] = uint8_t(kasten ? 50 : 70); p[3] = 255; }
        const std::string f = "build/teststand/probe.png"; pruefe(writePng(f, b.w, b.h, b.px.data()), "PNG schreiben"); FotoBild c; pruefe(readPng(f, c.w, c.h, c.px) && c.w == b.w && c.h == b.h && c.px == b.px, "PNG wieder lesen");
        FotoBild n; pruefe(readPng(std::string(RF_QUELLE) + "/tests/probe_net.png", n.w, n.h, n.px) && n.px == b.px, "gepackte PNG aus anderem Programm");
        for (int i = 0; i < int(Filter::ANZAHL); i++) { const FotoBild q = filtern(b, Filter(i)); pruefe(q.w == b.w && q.h == b.h && q.px.size() == b.px.size() && (i == 0) == (q.px == b.px), "Filter"); }
        const FotoBild z = zuschneiden(b, { .25f, .25f, .5f, .5f }); pruefe(z.w == 120 && z.h == 80 && z.px[0] == b.px[size_t(40 * 240 + 60) * 4], "Zuschneiden"); pruefe(verkleinern(b, 60).w == 60 && verkleinern(b, 60).h == 40, "Verkleinern"); pruefe(!zuschneiden(b, { .99f, .99f, 1, 1 }).leer(), "Rand");
        const auto u = umrisse(b); float rand = 0, mitte = 0; for (int y = 60; y < 100; y++) { float r = 0; for (int x = 55; x < 66; x++) r = std::max(r, u[size_t(y * 240 + x)]); rand += r; mitte += u[size_t(y * 240 + 120)]; } pruefe(rand > 30 && mitte < 1, "Umrisse am Kasten, nicht mittendrin");
        std::ifstream ein(f, std::ios::binary); std::string d((std::istreambuf_iterator<char>(ein)), {}); int gelesen = 0; Rng q(5); for (int i = 0; i < 200; i++) { std::string k = d; if (i % 2) k.resize(size_t(q.i(int(d.size())))); else for (int j = 0; j < 6; j++) k[size_t(8 + q.i(200))] = char(q.i(256)); { std::ofstream o("build/teststand/kaputt.png", std::ios::binary); o << k; } FotoBild x; gelesen += readPng("build/teststand/kaputt.png", x.w, x.h, x.px); } pruefe(gelesen < 200, "kaputte Dateien werfen nichts um");
    }
    double sek = ms(start) / 1000.; pruefe(sek < 60, "Test dauert zu lange");
    std::printf("\n%d Pruefungen, %d Fehler, %.1f s\n", geprueft, fehler, sek);
    return fehler ? 1 : 0;
}
