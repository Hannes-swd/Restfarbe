// Zeit miteinander verbringen und jemandem eine Erinnerung malen
#include "ui/App.h"

static const vec3 MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), DUNKEL(.065f, .055f, .085f);

bool App::bleibNoch(int w) { const std::string k = s_.gemeinsam(Wer(w)); if (k.empty() || (!s_.schwererTag(Wer(w)) && s_.lust(Wer(w)) != Lust::Zeit)) return false; s_.var.add("bot_zeit", 1); starteGespraech("naehe", k, w); return true; }

void App::starteErinnerung(int w) {
    portraets(); titel_.clear(); nachtWand_ = malort_ = -1; lw_.neu(w == int(Wer::Adomeit) ? Papier::Weiss : Papier::Packpapier, uint32_t(s_.tag * 91 + w)); leinwandTextur();
    geliehen_ = -1; const int f = farbtonIndex(erinnerung(Wer(w)).farbe); if (f >= 0) { if (!s_.farben[size_t(f)]) { s_.farben[size_t(f)] = 1; geliehen_ = f; } farbe_ = f; }      // die Person leiht dir ihre Farbe
    wechsel(Schirm::Atelier); erinnert_ = w;
}
void App::erinnerungEnde(bool fertig) {
    malt_ = false; lw_.strichEnde(); const int w = erinnert_; int erg = 0;
    if (fertig && !lw_.log().empty()) {
        std::vector<std::array<uint8_t, 192>> alt; for (auto& b : s_.werke) alt.push_back(b.g.signatur); Gutachten g = begutachte(lw_, alt);
        if (g.leer || g.faul) { hinweis("Das ist noch zu wenig. Nimm dir Zeit dafür.", GELB); return; }
        gut_ = g; s_.papier[int(lw_.papier())]++; erg = s_.erinnerungGemalt(Wer(w), s_.fertig(lw_, "Erinnerung")) ? 2 : 1; ton_.spiele(Klang::Farbe);
    }
    if (geliehen_ >= 0) { s_.farben[size_t(geliehen_)] = 0; geliehen_ = -1; farbe_ = 0; } erinnert_ = 0; fertigAktion(erg);
}
void App::erinnerungTafel() {
    const Erinnerung& e = erinnerung(Wer(erinnert_)); ui_.papier({ 1130, 130, 420, 420 }, DUNKEL, 33, 9); ui_.bild(portrait_[erinnert_], { 1140, 140, 400, 400 }, 2.f);
    float y = 610; y += ui_.absatz({ 1130, y }, std::string("„") + e.text + "“", 27, 420, Figuren::kreide(Wer(erinnert_))) + 24; if (geliehen_ >= 0) ui_.absatz({ 1130, y }, std::string("Die Kreide „") + farbtoene()[size_t(geliehen_)].name + "“ ist dafür geliehen.", 23, 420, MATT * 1.25f);
}

// Wer dich am Feuer besucht hat, laesst etwas an deinem Schlafplatz zurueck
void App::andenken(std::vector<Stroke>& dyn) {
    auto war = [&](const char* k) { return s_.var.get(std::string("sz_b_") + k) != 0; };
    auto ding = [&](const char* id, vec3 p, float gross, float dreh = 0) { ding_.draw(r_, dingIndex(id), glm::translate(mat4(1), p) * glm::rotate(mat4(1), glm::radians(dreh), vec3(0, 1, 0)) * glm::scale(mat4(1), vec3(gross)), dyn); };
    if (war("tomek")) ding("klinke", { -57.75f, 1.10f, -3.02f }, 1.5f);
    if (war("adomeit")) ding("papier", { -57.95f, 2.02f, -3.05f }, 1.15f);
    if (war("wuttke")) ding("quittung", { -57.50f, 1.72f, -3.05f }, 1.7f);
    if (war("nilay")) ding("kassette", { -53.42f, 1.00f, -3.10f }, 1.9f, 12);
    if (war("brzoska")) ding("teller", { -53.10f, .06f, -2.45f }, 1.2f);
    if (war("juri")) for (int i = 0; i < 3; i++) ding("kronkorken", { -53.72f + .10f * float(i), .67f, -3.05f }, 1.2f, float(i * 40));
    auto st = [&](vec3 a, vec3 b, float d, vec3 c) { dyn.push_back(makeStroke(a, (a + b) * .5f, b, d, { 0, 0, 1 }, c, .92f, a.x * 7 + a.y * 13, Kind::Line)); };
    if (war("sandmann")) for (int i = 0; i < 2; i++) { const vec3 o(-54.35f + .20f * float(i), 0, -2.28f); for (int k = 0; k < 4; k++) st(o + vec3(-.06f + .04f * float(k), .03f, .12f), o + vec3(-.06f + .04f * float(k), .10f, -.08f), .045f, k % 2 ? hex(0xE8E2D8) : hex(0xC8C4D4)); st(o + vec3(-.07f, .11f, 0), o + vec3(.07f, .11f, 0), .04f, hex(0xA97FD6)); }
    if (war("kiki")) {      // Kikis Zug ueber der Matratze
        const float x = -56.75f, y = 2.78f, z = -5.40f; const vec3 G = hex(0x7FB65A), GE = hex(0xF4C948), W = hex(0xF0ECE4);
        for (int w = 0; w < 3; w++) { const float a = x + 1.16f * float(w); for (int k = 0; k < 5; k++) st({ a, y + .07f * float(k), z }, { a + 1.04f, y + .07f * float(k) + .01f, z }, .075f, k > 1 && k < 4 ? G * .75f : G); for (int f = 0; f < 3; f++) for (int q = 0; q < 2; q++) st({ a + .12f + .32f * float(f), y + .17f + .07f * float(q), z + .03f }, { a + .30f + .32f * float(f), y + .17f + .07f * float(q), z + .03f }, .07f, GE); st({ a + .15f, y - .08f, z + .02f }, { a + .32f, y - .08f, z + .02f }, .07f, W); st({ a + .72f, y - .08f, z + .02f }, { a + .89f, y - .08f, z + .02f }, .07f, W); }
        const float k = x + 1.16f * 2 + .85f; st({ k - .06f, y + .20f, z + .06f }, { k + .06f, y + .20f, z + .06f }, .11f, hex(0x3A3440)); st({ k + .05f, y + .22f, z + .07f }, { k + .16f, y + .36f, z + .07f }, .035f, hex(0x3A3440));
    }
}
