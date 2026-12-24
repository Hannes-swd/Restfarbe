// Tiere auf der Strasse, die Laune im Viertel und die drei, die nur nachts unterwegs sind
#include "game/Spiel.h"

// ---------------------------------------------------------------- Laune: -1 trist, +1 lebendig
bool Spiel::wuetend(Wer w) const { return kennt(w) && !gegangen(w) && (vertrauen(w) < -25 || verletzt(w)); }
float Spiel::launeZiel() const {
    float s = 0; int n = 0, boese = 0; for (int i = 1; i <= int(Wer::Juri); i++) { const Wer w = Wer(i); if (!kennt(w)) continue; n++; s += std::clamp(float(vertrauen(w)) / 50.f, -1.f, 1.f); boese += wuetend(w); }
    return std::clamp(-.30f + (n ? .55f * s / float(n) : 0.f) + .07f * float(kapitel() - 1) - .24f * float(boese), -1.f, 1.f);
}
float Spiel::tuerX(Wer w) {      // hier zeigt die Strasse, wie es dieser Person geht
    switch (w) { case Wer::Sandmann: return 82.f; case Wer::Juri: return -34.5f; case Wer::Kiki: return 62.f; case Wer::Adomeit: return 25.6f; default: break; }
    const int r = profil(w).raum; return (r ? raumInfo(Raum(r)).strasseX : 0.f) + 1.9f;
}
void Spiel::launeTick(float dt) {
    const float z = launeZiel(); if (!launeDa_) { laune = z; launeDa_ = true; } laune = moveTo(laune, z, dt * .06f);
    int neu = 0; for (int i = 1; i <= int(Wer::Juri); i++) { const Wer w = Wer(i); const std::string k = std::string("kr_") + profil(w).id; const bool b = wuetend(w); if (b == (var.get(k) != 0)) continue; var.set(k, b); if (neu++) continue;      // eine Meldung reicht, die Kraehen sieht man
        ereignisse.push_back({ Ereignis::Hinweis, std::string(profil(w).name) + (b ? " ist wütend. Eine Krähe sitzt vor der Tür, und die Straße wird grauer." : " ist nicht mehr wütend. Die Krähe fliegt weg."), i, 0 }); }
}

// ---------------------------------------------------------------- Tiere
void Spiel::tiereTick(float dt) {
    const bool hier = raum() == Raum::Strasse, rennt = ich.tun == Tun::Rennen, still = ich.tun != Tun::Rennen && ich.tun != Tun::Gehen; const float h = stunde;
    if (tierTag_ != tag) { tierTag_ = tag; stillUhr_ = 0; tierNah_ = false; for (auto& t : tiere) t = Tier(); }
    auto lauf = [&](Tier& t, float x, float v) { const float d = x - t.x; if (std::abs(d) < .08f) { t.tun = 0; return true; } t.ri = d > 0 ? 1.f : -1.f; const float s = std::min(std::abs(d), v * dt); t.x += s * t.ri; t.schritt += s; t.tun = v > 2.f ? 2 : 1; return false; };
    // Der Dachs: kommt, wenn die Strasse leer ist. Er sucht an den Muelltonnen.
    { Tier& t = tiere[0]; const bool zeit = hier && h >= 21.3f; if (!t.da) { if (zeit && !t.fort) { t.da = true; t.x = -24.f; t.ziel = -36.f; t.z = -.75f; } }
      else if (!zeit) t.da = false;
      else { const float d = std::abs(ich.pos.x - t.x); const int zahm = var.get("dachs_zahm");
        if (!tierNah_ && d < 9.f) { tierNah_ = true; if (zahm < 3) ereignisse.push_back({ Ereignis::Hinweis, "Ein Dachs! Bleib still stehen, dann kommt er vielleicht näher.", 0, 0 }); }
        if (t.fort) { if (lauf(t, t.ziel, 4.2f)) t.da = false; }
        else if ((rennt && d < 6.f) || (!still && d < (zahm >= 3 ? .5f : 2.3f))) { t.fort = true; t.ziel = t.x + (t.x > ich.pos.x ? 16.f : -16.f); stillUhr_ = 0; }
        else if (still && d < 7.5f && stillUhr_ < 90.f) { stillUhr_ += dt; const float hin = ich.pos.x + (t.x > ich.pos.x ? 1.15f : -1.15f); if (stillUhr_ > 3.f) { if (lauf(t, hin, .85f)) { t.ri = ich.pos.x > t.x ? 1.f : -1.f; t.tun = 3; if ((t.uhr += dt) > 2.2f && var.get("dachs_tag") != tag) { var.set("dachs_tag", tag); var.add("dachs_zahm", 1); const int n = var.get("dachs_zahm");
                ereignisse.push_back({ Ereignis::Hinweis, n == 1 ? "Der Dachs schnuppert an deinem Schuh. Morgen Nacht kennt er dich schon." : n == 2 ? "Der Dachs setzt sich neben dich. Er kennt deinen Geruch." : n == 3 ? "Der Dachs hat dir etwas ausgegraben: eine alte Dose mit 4 €." : "Der Dachs bleibt eine Weile bei dir.", 0, 0 }); if (n == 3) gib(400); stillUhr_ = 82.f; } } } else t.tun = 0; }
        else { if (!still) stillUhr_ = 0; if ((t.uhr -= dt) > 0) t.tun = 3; else if (lauf(t, t.ziel, .75f)) { t.uhr = rng_.range(3, 7); t.ziel = rng_.range(-41.f, -20.f); } } } }
    // Frau Brzoskas Katze: rot, tagsueber. Ist Frau Brzoska wuetend, bleibt sie drin.
    { Tier& t = tiere[1]; const bool allein = var.get("brzoska_weg") || var.get("brzoska_fort") || var.get("brzoska_ausgezogen"); const float heim = allein ? -52.5f : -24.5f; const bool zeit = hier && h > 7.5f && h < 20.8f && regen < .3f && (allein || !wuetend(Wer::Brzoska));
      if (t.da != zeit) { t.da = zeit; t.x = t.ziel = heim; t.z = -1.35f; t.uhr = 6; t.tun = 3; }
      if (t.da) { if (rennt && std::abs(ich.pos.x - t.x) < 1.6f) t.ziel = std::clamp(t.x + (t.x > ich.pos.x ? 5.f : -5.f), heim - 6.f, heim + 6.f), t.uhr = 0; if ((t.uhr -= dt) > 0) t.tun = 3; else if (lauf(t, t.ziel, rennt ? 3.f : .8f)) { t.uhr = rng_.range(8, 20); t.ziel = heim + rng_.sym(4.f); } } }
    // Tauben picken vor dem Automaten und fliegen auf, wenn man hineinrennt
    for (int i = 2; i < 6; i++) { Tier& t = tiere[size_t(i)]; const bool zeit = hier && h > 7.8f && h < 18.6f && regen < .25f; if (!zeit) { t.da = false; t.hoch = 0; t.fort = false; continue; } const float hx = 6.4f + 1.0f * float(i - 2);
      if (!t.da) { t.da = true; t.x = t.ziel = hx; t.z = -.2f + .35f * float((i * 3) % 4); t.uhr = float(i); }
      if (t.fort) { t.uhr -= dt; if (t.uhr > 9.f) { t.x += t.ri * 4.2f * dt; t.hoch += 2.6f * dt; t.tun = 2; } else if (t.uhr <= 0) { t.fort = false; t.hoch = 0; t.x = t.ziel = hx; } continue; }
      const float d = std::abs(ich.pos.x - t.x); if (d < (rennt ? 2.6f : .8f)) { t.fort = true; t.hoch = .05f; t.ri = t.x > ich.pos.x ? 1.f : -1.f; t.uhr = 13.f; continue; }
      if ((t.uhr -= dt) > 0) t.tun = 3; else if (lauf(t, t.ziel, .5f)) { t.uhr = rng_.range(2, 6); t.ziel = hx + rng_.sym(1.1f); } }
    // Der Reiher am Kanal: nur frueh, steht ganz still
    { Tier& t = tiere[6]; const bool zeit = hier && h > 7.f && h < 10.5f; if (!zeit) { t = Tier(); } else if (t.fort) { if (t.hoch < 8.f) { t.x += 3.4f * dt; t.hoch += 1.9f * dt; t.tun = 2; } else t.da = false; } else { t.da = true; t.x = 58.6f; t.z = -1.45f; t.ri = 1; if (std::abs(ich.pos.x - t.x) < (rennt ? 5.f : 2.0f)) t.fort = true; } }
}

// ---------------------------------------------------------------- Nachtgestalten: jede Nacht genau eine
Wer Spiel::nachtGast() const { return tag < 2 ? Wer::ANZAHL : Wer(int(Wer::Zaehler) + tag % 3); }
void Spiel::nachtLeute(float dt) {
    static const float VON[] = { -39.5f, 63.f, -18.f }, BIS[] = { -29.f, 72.f, -8.f };
    for (int k = 0; k < 3; k++) { const Wer w = Wer(int(Wer::Zaehler) + k); Person& p = leute[int(w)]; if (p.blaseZeit > 0 && (p.blaseZeit -= dt) <= 0) p.blase.clear(); if (p.inSzene) continue;
        const bool da = nachtGast() == w && stunde >= 21.8f && raum() == Raum::Strasse; p.raum = 0; p.hoch = 0; p.modus = Person::Plan;
        if (!da) { p.da = false; continue; } if (!p.da) { p.da = true; p.pos = { VON[k], 0, -.55f }; p.ziel = BIS[k]; p.miene = k == 1 ? Miene::Muede : k == 2 ? Miene::Skeptisch : Miene::Neutral; }
        const float d = std::abs(ich.pos.x - p.pos.x); if (d < 2.4f) { p.tun = Tun::Stehen; p.yaw = approach(p.yaw, ich.pos.x > p.pos.x ? 45.f : -45.f, 5, dt); if (p.blase.empty() && p.spruchPause <= 0) { p.spruchPause = 40; static const char* S[] = { "Siebzehn. Achtzehn. Moment.", "Pst. Er schläft.", "Guten Abend. Ich bin ein normaler Mann." }; p.blase = S[k]; p.blaseZeit = 5; } p.spruchPause -= dt; continue; }
        p.spruchPause -= dt; geheZu(p, p.ziel, -.55f, profil(w).tempo, dt); if (std::abs(p.pos.x - p.ziel) < .15f) p.ziel = p.ziel == BIS[k] ? VON[k] : BIS[k]; }
}
std::string Spiel::nachtRede(Wer w) { const std::string id = profil(w).id; const int n = std::min(4, var.get("ng_" + id) + 1); var.set("ng_" + id, n); var.set("ng_tag_" + id, tag); return "ng_" + id + std::to_string(n); }
void Spiel::streicheln() { var.set("katze_tag", tag); tiere[1].uhr = 10; if (kennt(Wer::Brzoska) && !gegangen(Wer::Brzoska)) { vertrauenPlus(Wer::Brzoska, 1); ereignisse.push_back({ Ereignis::Hinweis, "Die Katze schnurrt. Frau Brzoska hat es vom Fenster aus gesehen.", int(Wer::Brzoska), 0 }); } else ereignisse.push_back({ Ereignis::Hinweis, "Die Katze schnurrt.", 0, 0 }); }
