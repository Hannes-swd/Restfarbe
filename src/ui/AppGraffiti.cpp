// Nachts an der Wand: malen, und wenn die Lampen kommen, ducken
#include "ui/App.h"
#include "ui/Wissen.h"
#include <GLFW/glfw3.h>
static const vec3 HELL(.93f, .89f, .81f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), DUNKEL(.03f, .028f, .05f);

void App::starteSpruehen() {
    spruehX_ = s_.ich.pos.x; sprueh_ = true; s_.spruehen = true; nachtWand_ = malort_ = -1; titel_.clear(); lampe_ = -1; lampeRuhe_ = 16 + 10 * hashF(uint32_t(s_.tag * 7 + s_.var.get("spr_zahl"))); lampeZahl_ = 0; geduckt_ = false; s_.ich.pos.z = -1.1f; s_.ich.yaw = 180;
    lw_.neu(Papier::Platte, uint32_t(s_.tag * 13 + 3)); leinwandTextur(); wechsel(Schirm::Atelier);
}
void App::spruehEnde(bool erwischt) {
    sprueh_ = false; s_.spruehen = false; geduckt_ = false; lw_.strichEnde(); malt_ = false; zieh_ = 0; umriss_.clear(); s_.ich.pos.z = -.4f; s_.ich.yaw = 20; const bool leer = lw_.log().empty();
    if (!leer) { std::vector<std::array<uint8_t, 192>> alt; for (auto& b : s_.werke) alt.push_back(b.g.signatur); neuesWerk_ = s_.graffitiFertig(lw_, spruehX_, erwischt); ereignisse(); }
    if (erwischt) { ton_.spiele(Klang::Schreck); s_.var.set("spr_leer", leer); wechsel(Schirm::Welt); starteGespraech("neues", "erwischt", int(Wer::Wuttke), false); return; }
    if (!leer) { ton_.spiele(Klang::Farbe); hinweis(s_.var.get("spr_gut") ? "Es bleibt an der Wand. Morgen sehen es alle." : "Das ist nur Geschmier. Jemand wird es wegwischen.", s_.var.get("spr_gut") ? hex(0x9BD37A) : ROT); } wechsel(Schirm::Welt);
}
bool App::spruehWache(float dt) {      // true: Bildschirm gewechselt
    const bool frieden = s_.vertrauen(Wer::Wuttke) >= 60 || s_.var.get("wuttke_schichtende"); geduckt_ = e_ && e_->halt[GLFW_KEY_S]; if (geduckt_ && zieh_) { if (zieh_ == 1) lw_.strichEnde(); zieh_ = 0; umriss_.clear(); malt_ = false; }
    if (frieden) ui_.text({ 960, 48 }, "Wuttke lässt dich in Ruhe. Du hast die ganze Nacht.", 25, HELL, Links::Mitte);
    else if (lampe_ < 0) { ui_.text({ 960, 48 }, "Sprüh, solange es dunkel ist. Kommt die Lampe, halt S zum Ducken.", 25, HELL, Links::Mitte); if ((lampeRuhe_ -= dt) <= 0) { lampe_ = 0; lampeZahl_++; lampeSeite_ = lampeZahl_ % 2 == 0; ton_.spiele(Klang::Funk, lampeSeite_ ? -.8f : .8f, .5f); } }
    else {
        lampe_ += dt / std::max(5.5f, 9.f - .7f * float(lampeZahl_)); const float x = 380 + 1160 * (lampeSeite_ ? lampe_ : 1 - lampe_); const bool nah = lampe_ > .36f && lampe_ < .64f;
        ui_.linie({ x - 60, 74 }, { x + 60, 74 }, 26, hex(0xFFE9A8), .35f, 0); ui_.scheibe({ x, 60 }, 17, hex(0xFFF2C4)); ui_.linie({ 380 + 1160 * .36f, 88 }, { 380 + 1160 * .64f, 88 }, 5, nah ? ROT : GELB, .9f, 0); ui_.text({ 960, 48 }, nah ? geduckt_ ? "Ganz still ..." : "DUCK DICH! Halt S!" : lampe_ < .5f ? "Da kommt jemand mit einer Lampe." : "Sie gehen vorbei.", 27, nah ? ROT : GELB, Links::Mitte);
        if (nah && !geduckt_ && lampe_ > .42f) { spruehEnde(true); return true; }
        if (lampe_ >= 1) { lampe_ = -1; lampeRuhe_ = std::max(9.f, 20.f - 2.f * float(lampeZahl_)) + 6 * hashF(uint32_t(lampeZahl_ * 17 + s_.tag)); }
    }
    if (geduckt_) ui_.papier({ 372, 100, 1176, 850 }, DUNKEL, 7, 6);
    return false;
}
