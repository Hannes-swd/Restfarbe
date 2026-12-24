#include "ui/App.h"
#include <cmath>

unsigned App::werkTextur(int id) {
    if (auto it = tex_.find(id); it != tex_.end()) return it->second;
    const Werk* b = s_.werk(id); if (!b || b->rgba.empty()) return 0;
    if (b->status == WerkStatus::Wand && b->an >= 10) {       // Rosa wird durchsichtig, am Rand mit der Farbe der Nachbarn, damit nichts rosa schimmert
        std::vector<uint8_t> t = b->rgba; const int W = b->w, H = b->h; auto leer = [&](int x, int y) { const uint8_t* q = &b->rgba[(size_t(y) * W + x) * 4]; return q[0] == 255 && q[1] == 0 && q[2] == 255; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (leer(x, y)) { int s[3]{}, n = 0; for (int v = std::max(0, y - 2); v <= std::min(H - 1, y + 2); v++) for (int u = std::max(0, x - 2); u <= std::min(W - 1, x + 2); u++) if (!leer(u, v)) { for (int c = 0; c < 3; c++) s[c] += b->rgba[(size_t(v) * W + u) * 4 + c]; n++; } uint8_t* d = &t[(size_t(y) * W + x) * 4]; for (int c = 0; c < 3; c++) d[c] = uint8_t(n ? s[c] / n : 70); d[3] = 0; }
        return tex_[id] = r_.makeTexture(W, H, t.data(), false);
    }
    return tex_[id] = r_.makeTexture(b->w, b->h, b->rgba.data());
}

vec2 App::aufSchirm(vec3 p) const {    // Welt -> Entwurfskoordinaten 1920x1080
    vec4 c = vp_ * vec4(p, 1); if (c.w < .01f) return { -999, -999 };
    vec2 px((c.x / c.w * .5f + .5f) * float(w_), (1 - (c.y / c.w * .5f + .5f)) * float(h_));
    float s = std::min(float(w_) / 1920.f, float(h_) / 1080.f); return (px - vec2(float(w_) - 1920 * s, float(h_) - 1080 * s) * .5f) / s;
}

void App::zeichneWelt(float dt, int w, int h) {
    if (imGespraech_ || schirm_ == Schirm::Handel || schirm_ == Schirm::Auktion) s_.abstand(dt, partner_, true);     // auch im Gespraech steht niemand in jemand anderem
    // Kamera: folgt weich, im Gespraech rueckt sie nah heran
    vec3 ziel(s_.ich.pos.x + (s_.ich.yaw > 20 ? .9f : s_.ich.yaw < -20 ? -.9f : 0), 2.1f, 0); float z = 1.f; bool gespraech = partner_ > 0 && schirm_ != Schirm::Welt && schirm_ != Schirm::Titel && schirm_ != Schirm::Nacht;
    float einSeiten = 1.15f;
    const Raum hier = schirm_ == Schirm::Titel ? Raum::Strasse : s_.raum(); if (schirm_ == Schirm::Moment) s_.ich.tun = mo_.art == 1 && schirmZeit_ > .55f && schirmZeit_ < 1.2f ? Tun::Verstecken : mo_.art < 2 ? Tun::Winken : Tun::Stehen;
    if (schirm_ == Schirm::Titel) { ziel = { -44.f + 34.f * std::sin(zeit_ * .035f), 2.35f, 0 }; z = 1.04f; }
    else if (gespraech) {
        Person& p = s_.leute[partner_]; bool fenster = p.hoch > 0; float zPl = fenster ? -1.6f : std::clamp(p.pos.z + .12f, -1.5f, 1.2f);
        s_.ich.pos.x = approach(s_.ich.pos.x, p.pos.x + seite_ * (fenster ? 1.05f : einSeiten), 9, dt); s_.ich.pos.z = approach(s_.ich.pos.z, zPl, 9, dt); s_.ich.tun = Tun::Reden; s_.ich.yaw = approach(s_.ich.yaw, seite_ > 0 ? -48.f : 48.f, 9, dt); p.yaw = approach(p.yaw, (seite_ > 0 ? 48.f : -48.f) * (fenster ? .25f : 1.f), 9, dt); if (!fenster) p.tun = Tun::Reden; if (zeitMit_ > 0 && !fenster) p.tun = s_.ich.tun = Tun::Sitzen;
        ziel = { p.pos.x + seite_ * .55f, (fig_.groesse(Wer(partner_)) + fig_.groesse(Wer::Ich)) * .5f * .74f + p.hoch * .62f, (p.pos.z + s_.ich.pos.z) * .5f }; z = schirm_ == Schirm::BildWahl ? 1.8f : fenster ? 1.75f : 2.35f; if (zeitMit_ > 0 && !fenster) { ziel.y *= .62f; z = 2.6f; }
    } else if (schirm_ == Schirm::Atelier || schirm_ == Schirm::PapierWahl || schirm_ == Schirm::Gutachten) z = 1.12f;
    else if (schirm_ == Schirm::Automat) { ziel.x = Viertel::ort(Punkt::Automat).x; z = 1.3f; }
    else if (schirm_ == Schirm::Kleidung) z = 2.2f;
    if (hier != Raum::Strasse) {       // Zimmer sind klein: naeher heran und nicht durch die Wand schauen
        const RaumInfo& ri = raumInfo(hier); float breit = ri.x1 - ri.x0 + 1.6f; static const float ZOOM[] = { 1, 1.7f, 1.5f, 1.55f, 1.8f, .98f, 1.05f, 1.35f, 1.42f, 1.6f, 1.02f, 1.18f, 1.72f }; z = std::max(z, ZOOM[int(hier)]); float halb = 6.9f / z, mitte = (ri.x0 + ri.x1) * .5f; if (!gespraech) { ziel.y = hier == Raum::Halle ? 3.f : hier == Raum::Hof ? 2.35f : hier == Raum::Stadt ? 2.2f : hier == Raum::Kaufhaus ? 2.0f : 1.48f; } ziel.x = halb * 2 >= breit ? (gespraech ? glm::mix(mitte, ziel.x, .8f) : mitte) : std::clamp(ziel.x, ri.x0 - .8f + halb, ri.x1 + .8f - halb);
    }
    if (gangT_ >= 0 && schirm_ == Schirm::Welt && (hier == Raum::Strasse || hier == Raum::Stadt)) { z = 1.4f; ziel.y = 1.75f; }
    if (schirm_ == Schirm::Deko) { ziel = { dekoX_, .92f, 0 }; z = 1.45f; }
    if (schirm_ == Schirm::Kleidung) { ziel = { s_.ich.pos.x + 1.55f, 1.12f, 0 }; z = 2.3f; }
    if (schirm_ == Schirm::Gespraech && partner_ < 0) { if (blick_ > -9000) ziel.x = blick_; else if (!redner_.empty() && werVonId(redner_) < Wer::ANZAHL && redner_ != "ich") { ziel.x = glm::mix(s_.ich.pos.x, s_.leute[int(werVonId(redner_))].pos.x, .7f); z = std::max(z, 1.55f); ziel.y = 1.55f; } else if (hier != Raum::Strasse) z = std::max(z, 1.2f); }
    if (schirm_ == Schirm::Moment) { if (mo_.art == 2) { ziel = { s_.wagenX, 1.9f, 0 }; z = 1.75f; if (schirmZeit_ < .1f) kam_.x = ziel.x; } else if (mo_.art < 2) { ziel = { s_.ich.pos.x, 1.45f, 0 }; z = 2.05f; } }
    if (schirm_ == Schirm::Kamera) {      // der Sucher: frei schwenken, aber nicht hinter die Kulisse
        const bool strasse = hier == Raum::Strasse; const float mitteY = strasse ? 2.4f : ziel.y, weitest = strasse ? .75f : z; if (kamZoom_ <= 0) { kamZoom_ = std::max(weitest, 1.5f); kamZiel_.y = 1.5f; } kamZoom_ = std::clamp(kamZoom_, weitest, 6.f);
        const float dy = 3.86f * (1 / weitest - 1 / kamZoom_), halb = 6.9f / kamZoom_; const float l = (strasse ? Viertel::minX() + 6.f : raumInfo(hier).x0 - .8f + halb), r = (strasse ? Viertel::maxX() - 5.f : raumInfo(hier).x1 + .8f - halb);
        kamZiel_.x = l < r ? std::clamp(kamZiel_.x, l, r) : (l + r) * .5f; kamZiel_.y = std::clamp(kamZiel_.y, mitteY - dy, mitteY + dy); ziel = kamZiel_; z = kamZoom_; zoom_ = approach(zoom_, z, 8.f, dt); kam_ = vec3(approach(kam_.x, ziel.x, 12.f, dt), approach(kam_.y, ziel.y, 12.f, dt), approach(kam_.z, 0.f, 12.f, dt));
    }
    if (std::abs(kam_.x - ziel.x) > 30 && blick_ < -9000) { kam_ = ziel; zoom_ = z; }
    kam_.x = approach(kam_.x, ziel.x, gespraech ? 5.f : 3.2f, dt); kam_.y = approach(kam_.y, ziel.y, 4.5f, dt); kam_.z = approach(kam_.z, ziel.z, 4.5f, dt); zoom_ = approach(zoom_, z, 4.f, dt);
    if (schirm_ != Schirm::Titel && hier == Raum::Strasse) kam_.x = std::clamp(kam_.x, Viertel::minX() + 6.f, Viertel::maxX() - 5.f);

    if (film_.kam) { film_.t += dt; float u = film_.d > 0 ? clamp01(film_.t / film_.d) : 1.f; u = u * u * (3 - 2 * u); kam_ = glm::mix(film_.a, film_.b, u); zoom_ = glm::mix(film_.za, film_.zb, u); }
    FrameInfo f = spielKamera(kam_, zoom_, float(w) / float(h), int(float(h) * opt_.schaerfe), zeit_); f.jitter = opt_.zittern ? 1.f : 0.f; vp_ = f.viewProj;
    WeltZustand wz; wz.stunde = s_.stunde; wz.regen = schirm_ == Schirm::Gespraech && startKnoten_.rfind("schluss_", 0) == 0 ? .8f : s_.regen; wz.schnee = s_.winter(); wz.zeit = zeit_; for (int i = 0; i < 16; i++) wz.zoneFill[i] = s_.zoneFill[i];
    if (schirm_ == Schirm::Titel) { float t = .55f + .45f * std::sin(zeit_ * .11f - 1.2f); for (int i = 1; i < 16; i++) wz.zoneFill[i] = t; }
    wz.wagenGekauft = s_.wagen; wz.wagenX = s_.wagenX; wz.wagenAusbau = schirm_ == Schirm::Moment && mo_.art == 2 && schirmZeit_ < 1.1f && mo_.alt >= 0 ? mo_.alt : s_.wagenAusbau; wz.decke = s_.auslage && !s_.auslageWagen; wz.deckeX = s_.auslageX; wz.zugX = s_.zugX;
    const Raum bild = raumVonX(kam_.x); RaumZustand rz; rz.stunde = wz.stunde; rz.regen = wz.regen; rz.schnee = wz.schnee; rz.zeit = zeit_; for (int i = 0; i < 16; i++) rz.zoneFill[i] = wz.zoneFill[i]; rz.atelier = schirm_ == Schirm::Moment && mo_.art == 3 && schirmZeit_ < 1.f ? mo_.alt : s_.atelier; rz.halle = s_.halle; for (int i = 1; i < KLEID_ZAHL; i++) rz.kleider |= int(s_.kleidungHat[i]) << i; for (int i = 1; i < HUT_ZAHL; i++) rz.kleider |= int(s_.hutHat[i]) << (8 + i); rz.feuer = s_.phase() >= 2; rz.scheibe = s_.var.get("scheibe"); rz.kaufhaus = s_.var.get("kh") == 5; if (inStadt(bild)) { int v = 0; for (Wer x : { Wer::Vogt, Wer::Quint, Wer::Pohl, Wer::Mara, Wer::Ehmke }) v += std::max(0, s_.vertrauen(x)); rz.zoneFill[6] = std::clamp(.05f + float(v) / 90.f, 0.f, 1.f); }
    if (bild == Raum::Strasse) { welt_.licht(f, kam_.x, wz); projektLicht(s_.projektBits(), wz.stunde, kam_.x, f.lights); } else raeume_.licht(f, kam_.x, rz);

    // Wer ist zu sehen?
    struct Auftritt { Wer w; FigurZustand z; }; std::vector<Auftritt> da; float weit = (film_.kam ? 20.f : 11.5f) / std::min(1.f, zoom_) + 1.5f;
    auto wackel = [&](int i) { return sprechen_ * (.5f + .5f * std::sin(zeit_ * 19.f + float(i) * 3.f)); };
    const bool redet = schirm_ == Schirm::Gespraech && g_.art() == Gespraech::Art::Zeile; const std::string redner = redet ? g_.zeile().wer : ""; if (redet) { redner_ = redner == "erzaehler" ? "" : redner; Wer rw = redner_.empty() || redner_ == "ich" ? Wer::ANZAHL : werVonId(redner_);     // wer spricht, ist auch zu sehen
        if (rw < Wer::ANZAHL && int(rw) > 0) { Person& p = s_.leute[int(rw)]; if (!p.da || p.raum != int(s_.raum())) { float x = s_.ich.pos.x + (partner_ > 0 && int(rw) != partner_ ? -1.5f : 1.3f); p.da = p.inSzene = true; p.raum = int(s_.raum()); p.hoch = 0; p.pos = { x, 0, -.5f }; p.yaw = x > s_.ich.pos.x ? -45.f : 45.f; p.tun = Tun::Stehen; } } } static const char* M[] = { "neutral", "froh", "traurig", "wuetend", "muede", "staunen", "verlegen", "skeptisch" };
    for (int i = 0; i < WER_ANZAHL; i++) {
        if (i == 0 && (schirm_ == Schirm::Titel || schirm_ == Schirm::Deko || (schirm_ == Schirm::Kamera && !kamIch_))) continue;
        if (i == 0 ? gangT_ >= 0 && gangWeg(gangT_, gangDa_) : s_.leute[i].gang >= 0 && gangWeg(s_.leute[i].gang, s_.leute[i].gangRaus)) continue;
        FigurZustand z2; z2.zeit = zeit_ + float(i) * 1.37f;
        if (i == 0) { z2.pos = s_.ich.pos; z2.yaw = s_.ich.yaw; z2.tun = s_.ich.tun; z2.schritt = s_.ich.schritt; z2.kleidung = probeKleid_ >= 0 ? probeKleid_ : s_.kleidung; z2.hut = probeHut_ >= 0 ? probeHut_ : s_.hut; z2.kleidFarbe = probeKleid_ >= 0 ? probeKF_ : s_.kleidFarbe[s_.kleidung]; z2.hutFarbe = probeHut_ >= 0 ? probeHF_ : s_.hutFarbe[s_.hut]; if (schirm_ == Schirm::Kleidung) { z2.yaw = probeDreh_; z2.tun = Tun::Stehen; } if (redner == "ich") z2.sprechen = wackel(0); }
        else { const Person& p = s_.leute[i]; if (!p.da || (p.raum != int(bild))) continue; z2.pos = p.pos; z2.yaw = p.yaw; z2.tun = p.tun; z2.miene = p.miene; z2.schritt = p.schritt; z2.hoch = p.hoch; z2.lampe = bild == Raum::Strasse && !p.inSzene && s_.phase() >= 2 && (i == int(Wer::Wuttke) || i == int(Wer::Kiki) || (i == int(Wer::Adomeit) && s_.stunde > 20)); if (p.blaseZeit > .8f) z2.sprechen = .5f + .5f * std::sin(zeit_ * 17.f + float(i));
            if ((i == partner_ || (partner_ < 0 && redner == profil(Wer(i)).id)) && imGespraech_) { if (redet && redner == profil(Wer(i)).id) { z2.sprechen = wackel(i); for (int k = 0; k < 8; k++) if (g_.zeile().miene == M[k]) z2.miene = Miene(k); } else z2.sprechen = 0; } }
        if (std::abs(z2.pos.x - kam_.x) > weit) continue; lagenKleidung(Wer(i), z2, bild); da.push_back({ Wer(i), z2 });
    }
    for (auto& a : da) if (a.z.lampe && bild == Raum::Strasse && !s_.leute[int(a.w)].inSzene) {   // Taschenlampen
        Light l; l.pos = fig_.hand(a.w, a.z); float r = glm::radians(a.z.yaw); l.dir = glm::normalize(vec3(std::sin(r), -.16f + .03f * std::sin(a.z.zeit * 1.3f), std::cos(r) * .55f)); l.radius = 9.5f; l.col = vec3(1.9f, 1.75f, 1.3f); l.cosCone = .90f; if (f.lights.size() >= 32) f.lights.pop_back(); f.lights.push_back(l);
    }

    for (auto& a : da) if (a.w > Wer::Ehmke && f.lights.size() < 30) lagenStriche(a.w, a.z, bild, blickLeer_, &f.lights);
    if (bild == Raum::Strasse && s_.tiere[0].da && f.lights.size() < 31) { Light q; q.pos = { s_.tiere[0].x + .3f, 1.3f, .9f }; q.radius = 2.8f; q.col = vec3(.62f, .68f, .80f); f.lights.push_back(q); }
    if (bild == Raum::Strasse) f.fogDensity *= 1.f + .9f * std::max(0.f, -s_.laune);
    r_.begin(f); if (bild == Raum::Strasse) welt_.draw(r_, kam_.x, wz); else raeume_.draw(r_, kam_.x, rz);
    auto haenge = [&](const Rahmen& ra, int id) { if (unsigned t = werkTextur(id)) r_.drawPicture(t, ra.ecke, ra.normale); };
    if (bild == Raum::Stadt) { const float x = raumInfo(Raum::Stadt).x0 + 2.9f; welt_.wagen(r_, x, s_.wagenAusbau); if (s_.auslage) { int n = 0; for (int id : s_.auslageWerk) { if (id >= 0) if (const Werk* b = s_.werk(id)) haenge(Viertel::wagenHaken(x, n, b->seiten()), id); n++; } } }
    for (auto& b : s_.werke) if (b.status == WerkStatus::Wand && b.an >= 10 && b.an - 10 < int(malorte().size()) && malorte()[size_t(b.an - 10)].raum == bild && std::abs(malorte()[size_t(b.an - 10)].m.x - kam_.x) < 26) haenge(malRahmen(b.an - 10), b.id);
    if (bild == Raum::Strasse) for (auto& b : s_.werke) if (b.status == WerkStatus::Wand && b.an >= 1000 && std::abs(graffitiX(b) - kam_.x) < 26) haenge(graffitiRahmen(graffitiX(b)), b.id);
    if (bild == Raum::Halle9 || bild == Raum::Kueche) for (auto& b : s_.werke) if (b.status == WerkStatus::Wand && b.an == SCHUELER + int(bild == Raum::Halle9 ? Wer::Kiki : Wer::Juri)) haenge(Raeume::wand(bild, 99, b.seiten()), b.id);
    if (schirm_ == Schirm::Schau && schauLaeuft_) { int n = 0; for (int id : schau_.bilder) if (const Werk* b = s_.werk(id)) haenge(Raeume::wand(Raum::Atelier, n++, b->seiten()), id); }
    else if (bild != Raum::Strasse && !(bild == Raum::Atelier && s_.var.get("deko_an"))) {     // Bilder haengen da, wo die Leute sie haben wollten: bei sich zu Hause
        int n = 0, max = Raeume::wandZahl(bild) - (s_.var.get("lehr_stufe") > 0 && int(bild) == (s_.var.get("lehrling") == int(Wer::Kiki) ? 7 : 1)); for (auto it = s_.werke.rbegin(); it != s_.werke.rend() && n < max; ++it) { const Werk& b = *it; bool ja = bild == Raum::Atelier ? b.status == WerkStatus::Eigen : bild == Raum::Halle ? b.status == WerkStatus::Wand && b.an < 0 : b.an > 0 && (b.status == WerkStatus::Verkauft || b.status == WerkStatus::Verschenkt || b.status == WerkStatus::Verliehen) && profil(Wer(b.an)).raum == int(bild); if (ja) haenge(Raeume::wand(bild, n++, b.seiten()), b.id); }
    } else if (bild == Raum::Strasse) {
    for (auto& b : s_.werke) if (b.status == WerkStatus::Wand && b.an >= 0 && b.an < 3) { static const int P[] = { 6, 4, 5 }; if (unsigned t = werkTextur(b.id)) rahmenGross(Viertel::wandPlatz(P[b.an], b.seiten()), 2.1f, t); }
    if (s_.auslage) { int n = 0; for (int id : s_.auslageWerk) { if (id >= 0) if (const Werk* b = s_.werk(id)) haenge(s_.auslageWagen ? Viertel::wagenHaken(s_.wagenX, n, b->seiten()) : Viertel::deckenPlatz(s_.auslageX, n, b->seiten()), id); n++; } }
    int haengt[7]{ -1,-1,-1,-1,-1,-1,-1 }; for (auto& b : s_.werke) if (b.an > 0 && (b.status == WerkStatus::Verkauft || b.status == WerkStatus::Verschenkt)) { int p = profil(Wer(b.an)).wandPlatz; if (p >= 0 && (haengt[p] < 0 || s_.werk(haengt[p])->g.wert <= b.g.wert)) haengt[p] = b.id; }
    for (int i = 0; i < 7; i++) if (haengt[i] >= 0) haenge(Viertel::wandPlatz(i, s_.werk(haengt[i])->seiten()), haengt[i]);
    }
    std::vector<Stroke> dyn; std::vector<SolidVertex> sol; if (bild == Raum::Strasse) welt_.dynamisch(kam_.x, wz, dyn, sol); else raeume_.dynamisch(kam_.x, rz, dyn, sol);
    tuerenWelt(bild, dyn); if (schirm_ == Schirm::Moment) momentWelt(dyn);
    if (zeigDing_ >= 0 && imGespraech_) for (auto& a : da) if (int(a.w) == partner_ || (partner_ < 0 && redner_ == profil(a.w).id)) { vec3 h2 = fig_.hand(a.w, a.z) + vec3(0, .06f, .10f); float g = std::min(1.f, .34f / std::max(.02f, dinge()[size_t(zeigDing_)].groesse)); ding_.draw(r_, zeigDing_, glm::translate(mat4(1), h2) * glm::scale(mat4(1), vec3(g)), dyn); }
    if (bild == Raum::Strasse && kam_.x < -38) andenken(dyn);
    if (bild == Raum::Atelier && s_.var.get("deko_an") && !(schirm_ == Schirm::Schau && schauLaeuft_)) dekoWelt(dyn);
    if (const Person& ma = s_.leute[int(Wer::Mara)]; bild == Raum::Strasse && s_.maraStandX() > -900) { maraStand({ s_.maraStandX(), 0, -1.75f }, dyn, s_.var.get("mara") == 2); (void)ma; } if (bild == Raum::Strasse) projektWelt(s_.projektBits(), wz.stunde, kam_.x, zeit_, dyn); handwerkWelt(bild, dyn); lebenWelt(bild, dyn); for (auto& a : da) lagenStriche(a.w, a.z, bild, dyn, nullptr);
    for (auto& a : da) fig_.draw(r_, a.w, a.z, dyn);
    for (auto& a : da) if (a.z.lampe) {   // der Lichtkegel als ein paar lange, duenne Kreidestriche
        vec3 h2 = fig_.hand(a.w, a.z); float r = glm::radians(a.z.yaw); Rng q(uint32_t(a.w) * 77u); for (int i = 0; i < 9; i++) { float hh = -.17f + .055f * float(i) + q.sym(.02f); vec3 d = glm::normalize(vec3(std::sin(r), hh, std::cos(r) * .5f)); vec3 p0 = h2 + d * q.range(.2f, .7f), p1 = h2 + d * q.range(2.6f, 5.4f); if (p1.y < .02f) p1 = h2 + d * ((h2.y - .03f) / -std::min(-.02f, d.y)); dyn.push_back(makeStroke(p0, (p0 + p1) * .5f, p1, .07f, { 0, 0, 1 }, { 1, .93f, .68f }, .20f, q.f() * 50, Kind::Glow, 0, 0, 1)); }
    }
    if (s_.zufall >= 0 && zwischenfaelle()[size_t(s_.zufall)].wer == Wer::Ich) {      // Papierfetzen oder ein Glitzern im Gully
        Rng q(uint32_t(s_.zufall) * 91u + 5u); const vec3 o(s_.zufallX, .03f, .15f); if (std::string(zwischenfaelle()[size_t(s_.zufall)].griff) == "puzzle") for (int i = 0; i < 11; i++) { const vec3 a = o + vec3(q.sym(.55f), .01f * float(i % 3), q.sym(.25f)), d(q.range(.06f, .11f), 0, q.sym(.05f)); for (int k = 0; k < 3; k++) dyn.push_back(makeStroke(a - d + vec3(0, .018f * float(k), .02f * float(k)), a + vec3(0, .02f * float(k) + .01f, .02f * float(k)), a + d + vec3(0, .018f * float(k), .02f * float(k)), .026f, { 0, .5f, .8f }, vec3(.92f, .87f, .74f) * q.range(.85f, 1.05f), 1.f, q.f() * 50, Kind::Fill)); }
        else { for (int i = 0; i < 7; i++) { const float x = -.36f + .12f * float(i); dyn.push_back(makeStroke(o + vec3(x, .01f, -.14f), o + vec3(x, .015f, 0), o + vec3(x, .01f, .14f), .02f, { 0, .7f, .7f }, vec3(.45f, .45f, .52f), 1.f, q.f() * 50, Kind::Line)); } for (int i = 0; i < 4; i++) { const float s = .5f + .5f * std::sin(zeit_ * 3 + float(i) * 1.9f); const vec3 a = o + vec3(q.sym(.3f), .04f, q.sym(.1f)); dyn.push_back(makeStroke(a - vec3(.05f * s, 0, 0), a, a + vec3(.05f * s, 0, 0), .03f, { 0, .5f, .8f }, vec3(1, .85f, .4f), .5f + .5f * s, 3, Kind::Glow, 0, 0, 1)); } }
    }
    for (auto& p : s_.pfand) {            // Pfandflaschen
        Rng q(uint32_t(p.x * 100.f)); vec3 o(p.x, .03f, p.y); vec3 gr(.45f, .85f, .55f); for (int i = 0; i < 5; i++) dyn.push_back(makeStroke(o + vec3(-.12f, .02f + .016f * float(i), 0), o + vec3(0, .025f + .016f * float(i), 0), o + vec3(.09f, .02f + .016f * float(i), 0), .018f, { 0, .5f, .8f }, gr * q.range(.8f, 1.1f), .9f, q.f() * 50, Kind::Fill)); dyn.push_back(makeStroke(o + vec3(.09f, .05f, 0), o + vec3(.14f, .05f, 0), o + vec3(.2f, .05f, 0), .022f, { 0, .5f, .8f }, gr, 1.f, 3, Kind::Line)); dyn.push_back(makeStroke(o + vec3(-.05f, .09f, .02f), o + vec3(0, .1f, .02f), o + vec3(.03f, .09f, .02f), .012f, { 0, .5f, .8f }, vec3(1), 1.f, 5, Kind::Glow, 0, 0, .7f));
    }
    r_.drawDynamic(dyn, sol);
    float zd = 1; switch (schirm_) { case Schirm::Schau: zd = schauLaeuft_ ? 1.f : .16f; break; case Schirm::Projekte: zd = .25f; break; case Schirm::PapierWahl: case Schirm::Collage: case Schirm::Atelier: zd = .42f; break; case Schirm::Gutachten: case Schirm::Automat: case Schirm::Wagen: zd = .32f; break; case Schirm::BildWahl: case Schirm::Buch: case Schirm::Pause: case Schirm::Optionen: zd = .22f; break; case Schirm::Nacht: case Schirm::Kapitel: zd = 0; break; case Schirm::Mischen: zd = .15f; break; case Schirm::Handgriff: zd = .30f; break; case Schirm::Toepfern: case Schirm::Bemalen: zd = .20f; break; case Schirm::Brett: case Schirm::Plan: zd = .25f; break; case Schirm::Foto: case Schirm::Album: zd = .12f; break; case Schirm::Auktion: zd = .9f; break; case Schirm::Einrichten: zd = .8f; break; default: break; }
    dunkel_ = approach(dunkel_, zd, 6, dt); if (gangT_ >= 0 && schirm_ == Schirm::Welt) dunkel_ = gangDa_ ? smooth01(0.f, .28f, gangT_) : 1 - smooth01(.80f, 1.f, gangT_); const Blick zb = weltBlick(bild); const bool sprung = !blickDa_ || blickRaum_ != bild; blickDa_ = true; blickRaum_ = bild; auto hin = [&](float& a, float b) { a = sprung ? b : approach(a, b, 2.5f, dt); }; hin(blickJetzt_.satt, zb.satt); hin(blickJetzt_.hell, zb.hell); hin(blickJetzt_.rand, zb.rand); hin(blickJetzt_.licht, zb.licht); for (int i = 0; i < 3; i++) hin(blickJetzt_.ton[i], zb.ton[i]); r_.end(dunkel_, blickJetzt_);
}

void App::blasen() {    // was Leute im Vorbeigehen sagen
    if (schirm_ == Schirm::Welt && s_.zufall >= 0) {      // ein huepfendes Ausrufezeichen, dort wo dich jemand braucht
        const Wer w = zwischenfaelle()[size_t(s_.zufall)].wer; const Person& p = s_.leute[int(w)]; if (w == Wer::Ich || p.blase.empty()) { vec3 k(s_.zufallX, .7f, .1f); if (w != Wer::Ich) { FigurZustand z; z.pos = p.pos; z.yaw = p.yaw; z.tun = p.tun; k = fig_.kopf(w, z) + vec3(0, .55f, 0); } const vec2 o = aufSchirm(k) + vec2(0, -14 * std::abs(std::sin(zeit_ * 3.4f))); if (o.x > 20 && o.x < 1900) { ui_.linie(o + vec2(2, -46), o + vec2(0, -14), 15, hex(0xF4C948), 1, 0); ui_.scheibe(o + vec2(0, 6), 8, hex(0xF4C948)); } }
    }
    for (int i = 1; i < WER_ANZAHL; i++) {
        const Person& p = s_.leute[i]; if (p.blase.empty() || !p.da || p.raum != int(s_.raum()) || (schirm_ == Schirm::Gespraech)) continue; if (schirm_ == Schirm::Atelier || schirm_ == Schirm::Collage) continue;
        FigurZustand z; z.pos = p.pos; z.yaw = p.yaw; z.tun = p.tun; z.hoch = p.hoch; vec2 k = aufSchirm(fig_.kopf(Wer(i), z) + vec3(0, .32f, 0)); if (k.x < -200 || k.x > 2120) continue;
        auto l = ui_.umbruch(p.blase, 25, 430); float br = 0; for (auto& t : l) br = std::max(br, ui_.textBreite(t, 25)); float hoehe = float(l.size()) * 42.f + 26.f; float x = std::clamp(k.x - br * .5f, 40.f, 1880.f - br), y = std::max(130.f, k.y - hoehe - 20.f); vec3 c = Figuren::kreide(Wer(i));
        ui_.papier({ x - 24, y - 6, br + 48, hoehe }, vec3(.065f, .055f, .085f), uint32_t(i * 13 + int(p.blase.size())), 7); ui_.linie({ k.x - 8, y + hoehe + 2 }, { k.x + 2, k.y - 4 }, 5, c, .8f); for (size_t j = 0; j < l.size(); j++) ui_.text({ x, y + 36 + float(j) * 42 }, l[j], 25, c);
    }
}

void App::portraets() {     // Koepfe fuer den Verbindungsbaum, frisch gezeichnet
    for (int i = 0; i < WER_ANZAHL; i++) {
        if (i == int(Wer::Hund)) continue; r_.dropTexture(portrait_[i]); Wer w = Wer(i); FigurZustand z; z.zeit = 2.f + float(i); z.yaw = i % 2 ? 28.f : -24.f; z.kleidung = s_.kleidung; z.hut = s_.hut; z.kleidFarbe = s_.kleidFarbe[s_.kleidung]; z.hutFarbe = s_.hutFarbe[s_.hut]; int v = s_.vertrauen(w); z.miene = i == 0 ? Miene::Neutral : v < -20 ? Miene::Wuetend : v > 30 ? Miene::Froh : Miene::Neutral;
        vec3 k = fig_.kopf(w, z); FrameInfo f = spielKamera(k + vec3(0, -.06f, 0), 8.2f, 1.f, 420, 3.f); mat4 spiegel(1); spiegel[1][1] = -1; f.viewProj = spiegel * f.viewProj; f.ambTop = vec3(.42f, .42f, .55f); f.ambBottom = vec3(.2f, .17f, .26f); f.fogDensity = 0; f.jitter = 0; f.lights.push_back({ k + vec3(1.2f, .8f, 1.6f), 4.5f, { 1.6f, 1.2f, .8f } }); for (int q = 0; q < 16; q++) f.zoneFill[q] = i == 0 ? 1.f : s_.zoneFill[q];
        portrait_[i] = r_.renderToTexture(f, 420, 420, [&] { std::vector<Stroke> d; fig_.draw(r_, w, z, d); r_.drawDynamic(d, {}); });
    }
}
