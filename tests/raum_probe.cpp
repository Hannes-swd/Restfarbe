// Rendert die Innenraeume als Bilder nach vorschau/raum_*.png und misst. Aufruf: raum_probe [filter ...]
#include "gfx/Vorschau.h"
#include "people/Figur.h"
#include "people/Kamera.h"
#include "world/Raum.h"
#include <glad/glad.h>
#include <chrono>

int main(int argc, char** argv) {
    auto jetzt = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    Vorschau v; if (!v.open(1920, 1080)) return 1;
    Raeume welt; double t0 = jetzt(); if (!welt.init(v.r)) { logLine("init fehlgeschlagen"); return 1; } glFinish(); logLine("init: " + std::to_string(int((jetzt() - t0) * 1000)) + " ms");
    Figuren leute; if (!leute.init(v.r)) return 1;
    std::vector<uint8_t> px(64 * 64 * 4); for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) { uint8_t* q = &px[size_t(y * 64 + x) * 4]; bool ra = x < 3 || y < 3 || x > 60 || y > 60; q[0] = ra ? 240 : uint8_t(60 + x * 3); q[1] = ra ? 235 : uint8_t(40 + y * 3); q[2] = ra ? 220 : 150; q[3] = 255; }
    unsigned tex = v.r.makeTexture(64, 64, px.data()); int fehler = 0;

    struct Gast { Wer w; float x, yaw; Tun t = Tun::Stehen; };
    auto dran = [&](const std::string& n) { if (argc < 2) return true; for (int i = 1; i < argc; i++) if (n.find(argv[i]) != std::string::npos) return true; return false; };
    auto bild = [&](const std::string& name, Raum r, float x, float y, float zoom, RaumZustand w, const std::vector<Gast>& g, bool bilder = false) {
        if (!dran(name)) return;
        const RaumInfo& in = raumInfo(r); float cx = in.x0 + x; FrameInfo f = spielKamera({ cx, y, 0 }, zoom, 16.f / 9.f, 1080, w.zeit); figurenKamera(f.cam); std::vector<Stroke> s; std::vector<SolidVertex> k; double a = jetzt(); int striche = 0;
        for (int i = 0; i < 5; i++) {
            if (i == 1) { glFinish(); a = jetzt(); } s.clear(); k.clear(); f.lights.clear(); welt.licht(f, cx, w); welt.dynamisch(cx, w, s, k); v.r.begin(f); welt.draw(v.r, cx, w); if (i == 4) { glFinish(); double ms = (jetzt() - a) * 1000.0 / 4; logLine(name + ": " + std::to_string(ms).substr(0, 4) + " ms, dynamisch " + std::to_string(s.size()) + ", Lampen " + std::to_string(f.lights.size())); if (ms > 5) fehler++; }
            v.r.drawDynamic(s, k); striche = v.r.drawnStrokes; if (i < 4) v.r.end(1.f);
        }
        if (bilder) for (int i = 0; i < Raeume::wandZahl(r); i++) { Rahmen q = Raeume::wand(r, i, i % 2 ? .8f : 1.33f); v.r.drawPicture(tex, q.ecke, q.normale); }
        std::vector<Stroke> dyn; for (const Gast& q : g) { FigurZustand z; z.pos = { in.x0 + q.x, 0, 0 }; z.yaw = q.yaw; z.tun = q.t; z.zeit = 2.7f; leute.draw(v.r, q.w, z, dyn); } v.r.drawDynamic(dyn, {});
        v.r.end(1.f); logLine("  Striche: " + std::to_string(striche)); v.save(std::string(RF_QUELLE) + "/vorschau/raum_" + name + ".png");
    };
    auto z = [](float stunde, float fuell = 1.f) { RaumZustand w; w.stunde = stunde; w.zeit = 12.3f; for (float& q : w.zoneFill) q = fuell; return w; };
    struct { Raum r; float x, y, zoom; std::vector<Gast> g; } orte[] = {
        { Raum::Kueche, 5.f, 1.45f, 1.75f, { { Wer::Brzoska, 4.2f, 30 }, { Wer::Ich, 2.4f, 60 } } }, { Raum::Waschraum, 6.f, 1.45f, 1.5f, { { Wer::Nilay, 8.3f, -40 }, { Wer::Ich, 5.4f, 70 } } }, { Raum::Werkstatt, 5.5f, 1.45f, 1.6f, { { Wer::Tomek, 6.7f, -20 }, { Wer::Ich, 2.6f, 60 } } }, { Raum::Pforte, 4.f, 1.45f, 1.85f, { { Wer::Adomeit, 5.0f, -30 }, { Wer::Hund, 5.9f, -50 }, { Wer::Ich, 1.9f, 60 } } },
        { Raum::Hof, 8.f, 2.4f, 1.05f, { { Wer::Juri, 10.6f, -30 }, { Wer::Ich, 7.4f, 60 }, { Wer::Brzoska, 4.4f, 40 } } }, { Raum::Halle9, 7.f, 1.45f, 1.35f, { { Wer::Wuttke, 5.6f, 20 }, { Wer::Kiki, 11.6f, -30 }, { Wer::Ich, 2.4f, 60 } } }, { Raum::Atelier, 6.f, 1.5f, 1.45f, { { Wer::Ich, 5.f, 30 } } } };
    for (auto& o : orte) { std::string n = raumInfo(o.r).id; RaumZustand w = z(22.f); w.feuer = 1; bild(n + "_nacht", o.r, o.x, o.y, o.zoom, w, o.g); bild(n + "_tag", o.r, o.x, o.y, o.zoom, z(12.5f), o.g); bild(n + "_bilder", o.r, o.x, o.y, o.zoom, z(18.4f), {}, true); }
    for (int i = 0; i < 3; i++) for (int t = 0; t < 2; t++) { RaumZustand w = z(t ? 12.5f : 22.f); w.halle = i; std::string n = "halle" + std::string(1, char('A' + i)) + (t ? "_tag" : "_nacht"); bild(n, Raum::Halle, 10.f, 3.1f, .95f, w, { { Wer::Ich, 7.f, 40 }, { Wer::Adomeit, 12.f, -30 } }, i == 2); }
    { RaumZustand w = z(22.f); w.halle = 1; bild("halle_links", Raum::Halle, 4.f, 2.3f, 1.4f, w, { { Wer::Ich, 5.f, 30 } }); bild("halle_rechts", Raum::Halle, 16.f, 2.3f, 1.4f, w, { { Wer::Ich, 15.f, 30 } }); }
    for (int m : { 1, 63 }) for (int t = 0; t < 2; t++) { RaumZustand w = z(t ? 12.5f : 22.f); w.atelier = m; bild("atelier_ausbau" + std::to_string(m) + (t ? "_tag" : "_nacht"), Raum::Atelier, 6.f, 1.5f, 1.45f, w, { { Wer::Ich, 5.f, 30 } }, m == 63); }
    { RaumZustand w = z(20.f); w.regen = 1; w.feuer = 1; bild("hof_regen", Raum::Hof, 8.f, 2.4f, 1.05f, w, {}); } bild("skizze_kueche", Raum::Kueche, 5.f, 1.45f, 1.75f, z(20.f, .1f), {});
    // Nahaufnahmen und Raender
    bild("nah_herd", Raum::Kueche, 3.4f, 1.3f, 3.2f, z(20.f), {}); bild("nah_buffet", Raum::Kueche, 8.6f, 1.3f, 3.2f, z(20.f), {}); bild("nah_klinken", Raum::Werkstatt, 5.f, 1.4f, 3.f, z(20.f), {}); bild("nah_bank", Raum::Waschraum, 9.8f, 1.3f, 3.f, z(20.f), {}); bild("nah_schluessel", Raum::Pforte, 2.6f, 1.4f, 3.f, z(20.f), {}); bild("nah_korb", Raum::Pforte, 6.2f, 1.3f, 3.f, z(20.f), {}); bild("nah_akten", Raum::Halle9, 7.8f, 1.4f, 2.8f, z(20.f), {}); bild("nah_schicht", Raum::Halle9, 12.f, 1.4f, 2.6f, z(20.f), {});
    bild("rand_kueche_links", Raum::Kueche, 0.f, 1.45f, 1.75f, z(20.f), {}); bild("rand_hof_rechts", Raum::Hof, 16.f, 2.4f, 1.05f, z(20.f), {}); bild("rand_atelier_rechts", Raum::Atelier, 12.f, 1.5f, 1.45f, z(20.f), {}, true); bild("rand_pforte_links", Raum::Pforte, 0.f, 1.45f, 1.85f, z(20.f), {}, true); bild("zoom1_kueche", Raum::Kueche, 5.f, 2.1f, 1.f, z(20.f), {});
    // Tabelle pruefen
    for (int i = 1; i < int(Raum::ANZAHL); i++) { const RaumInfo& in = raumInfo(Raum(i)); if (raumVonX(in.x0) != Raum(i) || raumVonX(in.x1) != Raum(i) || raumVonId(in.id) != Raum(i)) { logLine(std::string("Tabelle falsch: ") + in.id); fehler++; } } if (raumVonX(20) != Raum::Strasse || raumVonId("xyz") != Raum::Strasse) fehler++;
    logLine(fehler ? "FEHLER: " + std::to_string(fehler) : "alles in Ordnung"); return fehler ? 1 : 0;
}
