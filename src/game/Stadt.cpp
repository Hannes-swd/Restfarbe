// Die Innenstadt hinter der Bruecke: fuenf Leute, die dich nicht kennen, ein Schaufenster und ein Kopierladen
#include "game/Spiel.h"

static std::string euro(int c) { char b[32]; if (c % 100) std::snprintf(b, 32, "%d,%02d €", c / 100, std::abs(c % 100)); else std::snprintf(b, 32, "%d €", c / 100); return b; }

std::string Spiel::stadtZu() const {
    if (!wagen) return "Hinter der Brücke liegt die Innenstadt. Zu Fuß ist das zu weit. Du brauchst einen Wagen."; if (ruf < 18) return "In der Innenstadt kennt dich keiner. Mach dir erst hier einen Namen.";
    if (stunde < 7 || stunde >= 18) return "Die Innenstadt schläft um diese Zeit. Fahr zwischen 7 und 18 Uhr."; return "";
}
void Spiel::stadtLeute(float dt) {
    const Raum hr = raum(); const bool hier = inStadt(hr), paar = paarStand(4) == 2; const int kh = var.get("kh");
    for (int i = int(Wer::Vogt); i <= int(Wer::Ehmke); i++) {
        Person& p = leute[i]; const Wer w = Wer(i); p.hoch = 0; if (p.blaseZeit > 0 && (p.blaseZeit -= dt) <= 0) p.blase.clear(); p.bettelPause -= dt; p.spruchPause -= dt;
        if (p.inSzene) { p.gang = -1; continue; } if (!hier && p.modus != Person::Plan) p.modus = Person::Plan;
        if (w == Wer::Mara && maraDa()) { maraStrasse(p, dt); if (p.modus == Person::Plan) { p.miene = var.get("mara") == 3 ? Miene::Wuetend : var.get("mara") == 2 ? Miene::Froh : Miene::Skeptisch; if (p.spruchPause <= 0 && !p.raum && hr == Raum::Strasse && std::abs(p.pos.x - ich.pos.x) < 2.2f && p.blase.empty()) { p.spruchPause = 50; sage(w, "vorbei"); } } continue; }
        // Wo jemand gerade hingehoert
        Raum r = Raum::Stadt; float x = 566.f, yaw = 20; Tun tun = Tun::Stehen; bool da = true;
        if (w == Wer::Vogt) { da = stunde >= 8 && stunde < 21.5f; x = stunde < 11 ? 567.6f : stunde < 12.5f ? 571.9f : stunde < 15.2f ? 574.2f : 567.4f; tun = stunde >= 14 && stunde < 15.2f ? Tun::Betrachten : Tun::Arbeiten; yaw = tun == Tun::Betrachten ? 70.f : 25.f; if (kh != 6 && ((stunde >= 12.5f && stunde < 14) || stunde >= 17)) { r = Raum::Kaufhaus; x = 645.6f; tun = Tun::Arbeiten; } }
        else if (w == Wer::Quint) { da = stunde >= 8.5f && stunde < 20; x = paar && stunde >= 14 && stunde < 15.2f ? 575.5f : stunde < 12 ? 578.6f : 581.2f; tun = stunde < 12 ? Tun::Sitzen : Tun::Stehen; yaw = paar && stunde >= 14 && stunde < 15.2f ? -60.f : -15.f; }
        else if (w == Wer::Pohl) { da = stunde >= 8 && stunde < 19.5f; const bool pause = (stunde >= 12 && stunde < 13.5f) || stunde >= 18; if (pause) x = 588.8f; else { r = Raum::Kopierladen; x = 696.4f; tun = Tun::Arbeiten; } }
        else if (w == Wer::Mara) { da = stunde >= 8.5f && stunde < 20; x = stunde < 14 ? 594.2f : 584.2f; tun = Tun::Zeichnen; yaw = 30; }
        else { da = stunde >= 8 && stunde < 21; r = Raum::Kaufhaus; x = 651.0f; tun = Tun::Stehen; yaw = -20; if (kh == 6) { r = Raum::Stadt; x = 580.0f; tun = Tun::Sitzen; da = da && stunde < 19; } else if (stunde >= 13 && stunde < 14) { r = Raum::Stadt; x = 571.6f; yaw = 20; } }
        const float rand = raumInfo(Raum::Stadt).x1 + 1.6f; auto sicht = [&](Raum q, float a) { return hr == q && std::abs(a - ich.pos.x) < 13.f; };
        if (!hier || !inStadt(Raum(p.raum))) { p.raum = int(r); p.da = da; p.gang = -1; p.pos = { x, 0, -.8f }; p.pos.y = 0; p.tun = tun; p.yaw = yaw; continue; }
        if (gangTick(p, dt) || p.modus != Person::Plan) continue;
        if (!p.da) { if (!da) continue; p.da = true; p.raum = int(r); p.pos = { x, 0, -.8f }; if (r != Raum::Stadt) { if (sicht(r, raumInfo(r).tuerX)) starteGang(p, r, true, true, -2); } else if (sicht(r, x)) { if (w == Wer::Vogt) starteGang(p, Raum::Kaufhaus, false, true, -2); else if (w == Wer::Pohl) starteGang(p, Raum::Kopierladen, false, true, -2); else p.pos.x = std::max(rand, ich.pos.x + 10.f); } continue; }
        if (!da || int(r) != p.raum) {      // weg oder in einen anderen Raum: immer durch eine Tuer, wenn du zuschaust
            const Raum jetzt = Raum(p.raum); const bool drin = jetzt != Raum::Stadt; const Raum tuer = drin ? jetzt : r != Raum::Stadt ? r : w == Wer::Pohl ? Raum::Kopierladen : w == Wer::Vogt && kh != 6 ? Raum::Kaufhaus : Raum::Stadt; const float tx = tuer == Raum::Stadt ? rand : drin ? raumInfo(tuer).tuerX : raumInfo(tuer).strasseX;
            if (!sicht(jetzt, p.pos.x)) { if (!da) { p.da = false; continue; } p.raum = int(r); p.pos = { x, 0, -.8f }; const Raum t2 = r != Raum::Stadt ? r : jetzt; const bool innen = r != Raum::Stadt; if (sicht(r, innen ? raumInfo(t2).tuerX : raumInfo(t2).strasseX)) starteGang(p, t2, innen, true, -2); continue; }
            if (std::abs(p.pos.x - tx) > .15f) { geheZu(p, tx, -.9f, profil(w).tempo, dt); continue; } if (tuer == Raum::Stadt) p.da = false; else starteGang(p, tuer, drin, false, !da ? -1 : drin ? 0 : int(r)); continue;
        }
        const bool laeuft = p.tun == Tun::Gehen || p.tun == Tun::Rennen; if (std::abs(p.pos.x - x) > (laeuft ? .1f : 1.6f)) geheZu(p, x, -.8f, profil(w).tempo, dt); else { const bool nah = hr == Raum(p.raum) && std::abs(ich.pos.x - p.pos.x) < 1.8f; p.tun = nah && tun != Tun::Sitzen ? Tun::Stehen : tun; p.yaw = approach(p.yaw, nah ? (ich.pos.x > p.pos.x ? 45.f : -45.f) : yaw, 5, dt); }
        p.miene = vertrauen(w) < -25 || (w == Wer::Mara && var.get("mara") == 3) ? Miene::Wuetend : w == Wer::Ehmke && (kh == 1 || kh == 2 || kh == 6) ? Miene::Traurig : vertrauen(w) > 40 ? Miene::Froh : Miene::Neutral; if (hr != Raum(p.raum)) continue; lebenGruss(i); stilGruss(i);
        if (p.spruchPause <= 0 && std::abs(p.pos.x - ich.pos.x) < 1.8f && kennt(w) && p.blase.empty()) { p.spruchPause = 60; sage(w, regen > .4f ? "regen" : "vorbei"); }
    }
    if (hr != Raum::Stadt || !auslage) return; if ((stadtUhr_ -= dt) > 0) return; stadtUhr_ = rng_.range(6, 11);
    std::vector<int> k; for (int i = int(Wer::Vogt); i <= int(Wer::Ehmke); i++) { Person& p = leute[i]; if (!p.da || p.gang >= 0 || p.raum != int(Raum::Stadt) || p.modus != Person::Plan || p.inSzene || !mehrKauft(Wer(i))) continue; for (int id : auslageWerk) if (id >= 0 && std::find(p.gesehen.begin(), p.gesehen.end(), id) == p.gesehen.end()) { k.push_back(i); break; } }
    if (!k.empty()) { Person& p = leute[k[size_t(rng_.i(int(k.size())))]]; p.modus = Person::ZurAuslage; p.ziel = auslageX + rng_.range(-.6f, 1.1f); p.uhr = 60; }
}
void Spiel::stadtMorgen() {
    if (int n = var.get("druck_rest")) { const Werk* b = werk(var.get("druck_bild")); const int c = b ? std::max(60, int(b->g.wert * (2.f + ruf / 40.f))) / 10 * 10 : 60; gib(c); post.push_back("Deine Postkarten aus dem Kopierladen haben " + euro(c) + " gebracht."); var.set("druck_rest", n - 1); ruf = std::min(100.f, ruf + .3f); }
}
void Spiel::drucke(int id) { if (var.get("druck_rest") || !werk(id) || !kaufe(800)) return; var.set("druck_bild", id); var.set("druck_rest", 5); vertrauenPlus(Wer::Pohl, 2); }
