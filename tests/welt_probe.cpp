// Rendert die Strasse als Bilder nach vorschau/ und misst. Aufruf: welt_probe [filter ...]
#include "gfx/Vorschau.h"
#include "world/Viertel.h"
#include <glad/glad.h>
#include <chrono>
#include <cstring>

int main(int argc, char** argv) {
    auto jetzt = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    Vorschau v; if (!v.open(1920, 1080)) return 1;
    Viertel welt; double t0 = jetzt(); if (!welt.init(v.r)) { logLine("init fehlgeschlagen"); return 1; } glFinish();
    logLine("init: " + std::to_string(int((jetzt() - t0) * 1000)) + " ms, Striche: " + std::to_string(welt.striche()) + ", Dreiecke: " + std::to_string(welt.dreiecke()));

    auto dran = [&](const std::string& n) { if (argc < 2) return true; for (int i = 1; i < argc; i++) if (n.find(argv[i]) != std::string::npos) return true; return false; };
    auto bild = [&](const std::string& name, float x, WeltZustand w, float zoom = 1.f, float y = 2.1f) {
        if (!dran(name)) return;
        FrameInfo f = spielKamera({ x, y, 0 }, zoom, 16.f / 9.f, 1080, w.zeit); std::vector<Stroke> s; std::vector<SolidVertex> k; double a = jetzt();
        for (int i = 0; i < 3; i++) { if (i == 1) { glFinish(); a = jetzt(); } s.clear(); k.clear(); f.lights.clear(); welt.licht(f, x, w); welt.dynamisch(x, w, s, k); v.r.begin(f); welt.draw(v.r, x, w); v.r.drawDynamic(s, k); v.r.end(1.f); }
        glFinish(); double ms = (jetzt() - a) * 500.0;
        logLine(name + ": " + std::to_string(v.r.drawnStrokes) + " Striche, " + std::to_string(f.lights.size()) + " Lampen, " + std::to_string(ms).substr(0, 4) + " ms"); v.save(std::string(RF_QUELLE) + "/vorschau/welt_" + name + ".png");
    };
    auto zustand = [](float stunde, float fuell = 1.f) { WeltZustand w; w.stunde = stunde; w.zeit = 12.3f; for (float& z : w.zoneFill) z = fuell; return w; };
    struct { const char* n; float x; } orte[] = { { "bogen1", -55.5f }, { "bogen2", -45.f }, { "haus1", -31.f }, { "haus2", -20.f }, { "waesche1", -8.f }, { "waesche2", 2.f }, { "tor1", 11.5f }, { "tor2", 21.f }, { "tor3", 30.f }, { "schrott1", 39.f }, { "schrott2", 50.f }, { "kanal1", 62.f }, { "kanal2", 74.f }, { "ausfahrt", 86.f } };
    for (auto& o : orte) { bild(std::string("nacht_") + o.n, o.x, zustand(23.2f)); bild(std::string("tag_") + o.n, o.x, zustand(12.5f)); }
    bild("skizze_bogen", -53.f, zustand(22.f, 0.1f)); bild("satt_bogen", -53.f, zustand(22.f, 1.f)); bild("skizze_haus", -24.f, zustand(12.f, 0.1f)); bild("skizze_tor", 18.f, zustand(20.f, 0.1f));
    { WeltZustand w = zustand(22.5f); w.regen = 1; bild("regen", -26.f, w); w.stunde = 14; bild("regen_tag", 18.f, w); }
    { WeltZustand w = zustand(22.5f); w.zugX = -46.f; bild("zug_vorn", -53.f, w); w.zugX = 9.f; bild("zug_hinten", -4.f, w); }
    for (float h : { 7.2f, 9.f, 17.8f, 18.8f, 20.2f, 0.8f }) bild("stunde_" + std::to_string(int(h * 10)), -46.f, zustand(h));
    bild("morgen_ausfahrt", 86.f, zustand(7.3f)); bild("abend_kanal", 64.f, zustand(18.6f)); bild("abend_schrott", 46.f, zustand(18.6f)); bild("morgen_haus", -26.f, zustand(7.4f));
    bild("nah_automat", 12.5f, zustand(22.f), 2.4f, 1.5f); bild("nah_bogen", -54.5f, zustand(22.f), 1.9f, 1.4f); bild("nah_uhr", 20.f, zustand(22.f), 1.9f, 3.6f); bild("nah_brzoska", -25.f, zustand(20.f), 2.1f, 2.0f);
    bild("rand_links", -60.f, zustand(23.f)); bild("rand_rechts", 90.f, zustand(23.f));
    for (int i = 0; i < 3; i++) { WeltZustand w = zustand(21.5f); w.wagenGekauft = true; w.wagenX = -10.f; w.wagenAusbau = i; w.decke = true; w.deckeX = -5.2f; bild("wagen" + std::to_string(i), -8.5f, w, 1.5f, 1.8f); }
    { WeltZustand w = zustand(22.f); w.decke = true; bild("decke", -44.f, w, 1.6f, 1.7f); }
    // Bilderplaetze: ein helles Testbild an jede Stelle
    if (dran("plaetze")) {
        std::vector<uint8_t> px(64 * 48 * 4); for (int y = 0; y < 48; y++) for (int x = 0; x < 64; x++) { uint8_t* q = &px[size_t(y * 64 + x) * 4]; bool ra = x < 3 || y < 3 || x > 60 || y > 44; q[0] = ra ? 240 : uint8_t(60 + x * 3); q[1] = ra ? 235 : uint8_t(40 + y * 4); q[2] = ra ? 220 : 150; q[3] = 255; }
        unsigned tex = v.r.makeTexture(64, 48, px.data()); const float xs[] = { -22.5f, -0.7f, 43.f, 25.7f, 78.5f, 82.7f, -46.1f, -44.f, 47.f };
        for (int i = 0; i < 9; i++) {
            WeltZustand w = zustand(21.f); if (i == 7) w.decke = true; if (i == 8) w.wagenGekauft = true; FrameInfo f = spielKamera({ xs[i], 2.1f, 0 }, 1.6f, 16.f / 9.f, 1080, w.zeit); std::vector<Stroke> s; std::vector<SolidVertex> k; welt.licht(f, xs[i], w); welt.dynamisch(xs[i], w, s, k); v.r.begin(f); welt.draw(v.r, xs[i], w); v.r.drawDynamic(s, k);
            auto zeig = [&](const Rahmen& ra) { v.r.drawPicture(tex, ra.ecke, ra.normale); }; if (i < 7) zeig(Viertel::wandPlatz(i, 4.f / 3)); else if (i == 7) for (int n = 0; n < 3; n++) zeig(Viertel::deckenPlatz(-44.f, n, n == 1 ? 0.75f : 4.f / 3)); else for (int n = 0; n < 6; n++) zeig(Viertel::wagenHaken(47.f, n, n % 2 ? 1.f : 4.f / 3));
            v.r.end(1.f); v.save(std::string(RF_QUELLE) + "/vorschau/welt_plaetze" + std::to_string(i) + ".png");
        }
    }
    return 0;
}
