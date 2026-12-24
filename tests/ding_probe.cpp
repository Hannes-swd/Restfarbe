#include "gfx/Vorschau.h"
#include "gfx/Schrift.h"
#include "gfx/Png.h"
#include "world/Gegenstand.h"
#include <glad/glad.h>
#include <chrono>
#include <cstring>
// Zeichnet alle Gegenstaende auf Tafeln nach vorschau/ding_*.png. Argument: nur diese ids (einzeln gross, mehrere Drehungen), "welt" oder "hinten".
static Vorschau v; static Gegenstaende g;
static double jetzt() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static vec3 farbe(const std::string& id) { return id == "mischkreide" ? hex(0x3FA38A) : id == "kreide" ? hex(0xE8792A) : id == "spraydose" ? hex(0x4FA35A) : vec3(1); }
static std::string ort(const std::string& n) { return std::string(RF_QUELLE) + "/vorschau/ding_" + n + ".png"; }
struct Tafel {      // Bilder und Namen liegen wie im Spiel als Oberflaeche auf dem Papier
    UiList ui; std::vector<unsigned> eigen;
    void bild(unsigned t, vec4 r) { UiCmd c{ UiCmd::Picture }; c.tex = t; c.rect = r; ui.cmds.push_back(c); }
    void text(const std::string& s, vec2 mitte, float gr) { UiCmd c{ UiCmd::Strokes }; c.first = int(ui.strokes.size()); schrift::strichZeile(s, mitte - vec2(schrift::breite(s, gr) * 0.5f, 0), gr, hex(0xF0E4C8), 0, 1.f, ui.strokes); c.count = int(ui.strokes.size()) - c.first; ui.cmds.push_back(c); }
    void fertig(const std::string& n) { FrameInfo f; f.paper = vec3(.16f, .14f, .19f); v.r.begin(f); v.r.end(1); v.r.drawUi(ui, 1.f, 0.3f); v.save(ort(n)); }
};
static float durchsichtig(unsigned tex, float& voll) {      // Anteil leerer und deckender Punkte
    std::vector<uint8_t> p(512 * 512 * 4); glBindTexture(GL_TEXTURE_2D, tex); glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, p.data()); int leer = 0, v1 = 0; for (size_t i = 3; i < p.size(); i += 4) { leer += p[i] == 0; v1 += p[i] == 255; }
    voll = float(v1) / (512.f * 512.f); return float(leer) / (512.f * 512.f);
}
static void welt() {      // in Groesse und Licht der Strasse, dicht dran wie im Gespraech
    const auto& D = dinge(); for (int teil = 0; teil < 2; teil++) {
        float zoom = teil ? 2.4f : 7.f; FrameInfo f = spielKamera({ 0, teil ? 0.95f : 0.f, 0 }, zoom, 16.f / 9.f, 1080, 2.f); f.ambTop = vec3(.20f, .20f, .34f); f.ambBottom = vec3(.10f, .08f, .14f); f.lights.push_back({ { -1.2f, 1.9f, 2.2f }, 7, { 1.5f, 1.0f, .55f } }); f.lights.push_back({ { 1.8f, 1.6f, 2.0f }, 6, { .8f, .6f, .5f } });
        v.r.begin(f); std::vector<Stroke> dyn; int k = 0; float x = -2.75f;
        for (int i = 0; i < int(D.size()); i++) { bool gross = D[size_t(i)].groesse > 0.65f; if (gross != (teil == 1)) continue; mat4 M(1);
            if (!teil) { M = glm::translate(mat4(1), vec3((float(k % 8) - 3.5f) * 0.235f, 0.36f - 0.235f * float(k / 8), 0)); float s = std::min(1.f, 0.21f / D[size_t(i)].groesse); M = glm::scale(M, vec3(s)); M = glm::rotate(M, 0.35f, vec3(0, 1, 0)); }
            else { float b = D[size_t(i)].groesse * 0.42f; x += b * 0.62f; M = glm::translate(mat4(1), vec3(x, k % 2 ? 0.f : 0.1f, k % 2 ? 0.4f : -0.4f)); M = glm::rotate(M, 0.3f, vec3(0, 1, 0)); x += b * 0.62f; }
            g.draw(v.r, i, M, dyn, farbe(D[size_t(i)].id)); k++; }
        v.r.drawDynamic(dyn, {}); v.r.end(1); v.save(ort(teil ? "welt_gross" : "welt_klein"));
    }
}
int main(int n, char** a) {
    if (!v.open(1920, 1080)) return 1;
    double t0 = jetzt(); if (!g.init(v.r)) return 1; logLine("Start: " + std::to_string((jetzt() - t0) * 1000.0) + " ms");
    const auto& D = dinge(); logLine("Gegenstaende: " + std::to_string(D.size()));
    if (n > 1 && std::string(a[1]) == "welt") { welt(); return 0; }
    float dreh = -18.f; std::string art = "tafel"; if (n > 1 && std::string(a[1]) == "hinten") { dreh = 145.f; art = "hinten"; n = 1; }
    if (n > 1) {
        for (int i = 1; i < n; i++) { int d = dingIndex(a[i]); if (d < 0) { logLine(std::string("unbekannt: ") + a[i]); continue; } Tafel t; static const float W[] = { 0, 40, 90, 180, 230, 320 }; std::vector<Gegenstaende> eigen(6); for (int k = 0; k < 6; k++) { eigen[size_t(k)].init(v.r); t.bild(eigen[size_t(k)].bild(v.r, d, W[k], 1.f, farbe(a[i])), { 150.f + 540.f * float(k % 3), 10.f + 530.f * float(k / 3), 512, 512 }); } t.text(D[size_t(d)].name, { 960, 1066 }, 22); t.fertig(std::string("einzeln_") + a[i]); }
        return 0;
    }
    double laengste = 0;
    for (int s = 0; s * 12 < int(D.size()); s++) {
        Tafel t; for (int k = 0; k < 12 && s * 12 + k < int(D.size()); k++) {
            int d = s * 12 + k; double t1 = jetzt(); v.r.drawnStrokes = 0; unsigned b = g.bild(v.r, d, dreh, 1.f, farbe(D[size_t(d)].id)); double ms = (jetzt() - t1) * 1000.0; laengste = std::max(laengste, ms); float voll = 0, leer = durchsichtig(b, voll);
            logLine(std::string(D[size_t(d)].id) + ": " + std::to_string(int(ms)) + " ms, Striche " + std::to_string(v.r.drawnStrokes) + ", leer " + std::to_string(int(leer * 100)) + " %, deckend " + std::to_string(int(voll * 100)) + " %"); if (leer < 0.05f || voll < 0.03f) logLine("  FEHLER: Bild leer oder ohne Durchsicht");
            float x = 480.f * float(k % 4), y = 360.f * float(k / 4); t.bild(b, { x + 80, y + 4, 320, 320 }); t.text(D[size_t(d)].name, { x + 240, y + 350 }, 22);
        }
        t.fertig(art + std::to_string(s + 1));
    }
    logLine("Laengster Aufbau: " + std::to_string(int(laengste)) + " ms"); t0 = jetzt(); for (int i = 0; i < 100; i++) g.bild(v.r, 0, float(i), 1.f); glFinish(); logLine("Bild danach: " + std::to_string((jetzt() - t0) * 10.0) + " ms"); welt();
    if (GLenum e = glGetError()) { logLine("OpenGL-Fehler " + std::to_string(e)); return 1; } return 0;
}
