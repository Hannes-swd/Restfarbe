// Die Karte am Ende: wie es ausging, was aus den Leuten wurde und welche Enden man schon kennt
#include "ui/App.h"
#include <GLFW/glfw3.h>
static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), DUNKEL(.065f, .055f, .085f);

int App::endenGesehen() const { return std::atoi(readText(savePath("enden.txt")).c_str()); }
void App::endeZeigen(int nr) {
    endeNr_ = nr; endeSeite_ = 0; const int b = endenGesehen() | 1 << (nr - 1); if (FILE* f = std::fopen(savePath("enden.txt").c_str(), "wb")) { std::fprintf(f, "%d\n", b); std::fclose(f); } notizen_.clear(); kette_.clear(); ton_.spiele(Klang::Kapitel); wechsel(Schirm::Ende);
}
void App::sEnde() {
    const float t = schirmZeit_; const EndeInfo& e = enden()[size_t(std::clamp(endeNr_, 1, 9) - 1)]; ui_.papier({ -40, -40, 2000, 1160 }, DUNKEL, 91, 4);
    const bool weiter = t > 1.2f && (ui_.geklickt() || taste(GLFW_KEY_E) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER));
    if (endeSeite_ == 0) {
        ui_.text({ 960, 330 }, e.art, 36, HELL, Links::Mitte, clamp01(t * 2)); ui_.text({ 960, 480 }, e.name, 104, GELB, Links::Mitte, clamp01(t * 2 - .5f));
        for (int i = 1; i <= 8; i++) { const float u = smooth01(.3f + .1f * float(i), 1.f + .1f * float(i), t); const Nachher n = s_.nachher(Wer(i)); if (u > 0) ui_.linie({ 420, 540 + 15.f * float(i) }, { 420 + (n.stand == 2 ? 1080.f : n.stand ? 540.f : 120.f) * u, 535 + 15.f * float(i) }, 13, n.stand ? Figuren::kreide(Wer(i)) : MATT * .6f, .95f); }      // ein Strich pro Mensch, so lang wie die Freundschaft
        ui_.text({ 960, 790 }, e.grund, 32, HELL, Links::Mitte, clamp01(t - .8f)); if (weiter) { endeSeite_ = 1; schirmZeit_ = 0; }
    } else if (endeSeite_ == 1) {
        ui_.text({ 960, 130 }, "Was aus ihnen wurde", 56, GELB, Links::Mitte, clamp01(t * 2)); float y = 230;
        for (int i = 1; i <= 8; i++, y += 94) { const float a = clamp01(t * 2.2f - .16f * float(i)); if (a <= 0) continue; const Nachher n = s_.nachher(Wer(i)); ui_.text({ 470, y }, s_.kennt(Wer(i)) ? profil(Wer(i)).name : "?", 32, Figuren::kreide(Wer(i)), Links::Rechts, a); ui_.text({ 510, y }, n.text, 28, n.stand ? HELL : MATT, Links::Links, a); }
        if (weiter) { endeSeite_ = 2; schirmZeit_ = 0; }
    } else {
        const int b = endenGesehen(); int n = 0; for (int i = 0; i < 9; i++) n += b >> i & 1; ui_.text({ 960, 130 }, "Enden: " + std::to_string(n) + " von 9", 56, GELB, Links::Mitte); float y = 225;
        for (int i = 0; i < 9; i++, y += 68) { const bool g = b >> i & 1; if (g) ui_.symbol("haken", { 560, y - 10 }, 32, GELB); else ui_.kreis({ 560, y - 10 }, 10, 3, MATT); ui_.text({ 600, y }, g ? enden()[size_t(i)].name : "Noch nicht gesehen", 32, g ? i + 1 == endeNr_ ? GELB : HELL : MATT * .8f); }
        ui_.text({ 960, 870 }, "Was du tust und wem du zuhörst, entscheidet, wie es ausgeht.", 28, HELL, Links::Mitte);
        ui_.text({ 960, 910 }, "Dein Spielstand steht vor dem letzten Abend. Du kannst dort weitermachen oder neu anfangen.", 26, MATT, Links::Mitte);
        if (ui_.knopf({ 660, 950, 600, 66 }, "Zum Titel", 40, GELB, Links::Mitte) || (t > .6f && (taste(GLFW_KEY_ENTER) || taste(GLFW_KEY_E)))) { endeNr_ = 0; wechsel(Schirm::Titel); s_.neu(1); s_.stunde = 21.5f; for (auto& [id, x] : tex_) r_.dropTexture(x); tex_.clear(); }
    }
}
