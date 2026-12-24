// Der Malplatz: Blatt mit Lupe, Farben links, Werkzeuge rechts. Hier wird aus Mausbewegung eine Hand.
#include "ui/App.h"
#include "ui/Wissen.h"
#include <GLFW/glfw3.h>

static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f);
constexpr float FEDER_BREIT = .24f;      // dieselbe Breite am Regler ist bei der Feder viel duenner

bool App::strgHalt() const { return e_ && (e_->halt[GLFW_KEY_LEFT_CONTROL] || e_->halt[GLFW_KEY_RIGHT_CONTROL]); }
float App::malRadius(float sk) const { return std::max(.8f, radius_ * (wz_ == Werkzeug::Feder && !flaeche_ ? FEDER_BREIT : 1.f) * sk); }

// Wo das ganze Blatt laege, wenn der Ausschnitt r durch die Lupe schaut
vec4 App::malRechteck(vec4 r) const { const vec2 g = vec2(r.z, r.w) * lupe_; return vec4(r.x + r.z * .5f - lupeMitte_.x * g.x, r.y + r.w * .5f - lupeMitte_.y * g.y, g.x, g.y); }
void App::lupeStellen(float neu, vec2 um, vec4 r) {      // der Punkt unter der Maus bleibt, wo er ist
    const vec4 v = malRechteck(r); const vec2 u = (um - vec2(v.x, v.y)) / vec2(v.z, v.w); lupe_ = std::clamp(neu, 1.f, 5.f); if (lupe_ < 1.04f) lupe_ = 1;
    const vec2 g = vec2(r.z, r.w) * lupe_, halb = vec2(.5f / lupe_); lupeMitte_ = glm::clamp(u - (um - vec2(r.x, r.y) - vec2(r.z, r.w) * .5f) / g, halb, 1.f - halb);
}

void App::malfeld(vec4 r, float dt) {
    vec4 v = malRechteck(r); const vec2 m = ui_.maus(); const bool drauf = ui_.ueber({ r.x - 6, r.y - 6, r.z + 12, r.w + 12 });
    // Lupe: Strg und Mausrad, verschieben mit Leertaste oder mittlerer Maustaste
    const bool leer = e_ && e_->halt[GLFW_KEY_SPACE], schieben = !zieh_ && lupe_ > 1 && ((leer && ui_.gedrueckt()) || (e_ && e_->mitte));
    if (!zieh_ && ui_.rad() != 0) { if (strgHalt()) lupeStellen(lupe_ * (ui_.rad() > 0 ? 1.25f : .8f), drauf ? m : vec2(r.x + r.z * .5f, r.y + r.w * .5f), r); else radius_ = std::clamp(radius_ * (ui_.rad() > 0 ? 1.13f : .885f), 2.f, 40.f); }
    if (schieben) { const vec2 halb = vec2(.5f / lupe_); lupeMitte_ = glm::clamp(lupeMitte_ - (m - schiebe_) / (vec2(r.z, r.w) * lupe_), halb, 1.f - halb); } schiebe_ = m; v = malRechteck(r);
    const float sk = float(lw_.w()) / v.z; auto blatt = [&](vec2 q) { return (q - vec2(v.x, v.y)) * sk; }; auto schirm = [&](vec2 q) { return q / sk + vec2(v.x, v.y); };

    // Rechtsklick nimmt die Farbe auf, die dort liegt. Es wird die aehnlichste, die du besitzt.
    if (e_ && e_->rechts && drauf && !zieh_) {
        const vec2 q = blatt(m); const int x = std::clamp(int(q.x), 0, lw_.w() - 1), y = std::clamp(int(q.y), 0, lw_.h() - 1); vec3 c(0); float n = 0;
        for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { const int a = std::clamp(x + i, 0, lw_.w() - 1), b = std::clamp(y + j, 0, lw_.h() - 1); if (lw_.farbeAuf(a, b) < .12f) continue; const uint8_t* p = &lw_.rgba()[(size_t(b) * size_t(lw_.w()) + size_t(a)) * 4]; c += vec3(p[0], p[1], p[2]) / 255.f; n += 1; }
        if (n > 0) {
            c /= n; const auto& F = farbtoene(); float best = 1e9f; int wahl = farbe_; auto pruef = [&](vec3 f, int nr) { const vec3 d = f - c; const float w = glm::dot(d * d, vec3(.9f, 1.4f, .7f)); if (w < best) { best = w; wahl = nr; } };
            for (size_t i = 0; i < F.size(); i++) if (s_.farben[i]) pruef(F[i].farbe, int(i)); for (size_t i = 0; i < s_.misch.size(); i++) pruef(s_.misch[i].farbe, int(F.size() + i));
            farbe_ = wahl; if (!maltFarbe(int(wz_))) wz_ = Werkzeug::Kreide; ton_.spiele(Klang::Auswahl, -.4f, .6f);
        }
    }

    // Druck: der Stift misst ihn selbst. Bei der Maus drueckt eine langsame Hand fester als eine schnelle.
    const bool stift = e_ && e_->stift; float druck = stift ? std::clamp(e_->druck * (.55f + .6f * fest_), .05f, 1.f) : fest_;
    const bool um = e_ && (e_->halt[GLFW_KEY_LEFT_SHIFT] || e_->halt[GLFW_KEY_RIGHT_SHIFT]);
    if (!zieh_ && !leer && ui_.geklickt() && drauf && schirmZeit_ > .15f) {
        ziehVon_ = spitzeM_ = blatt(m); ziehZeit_ = 0; mausTempo_ = 0;
        if (flaeche_) { zieh_ = 3; umriss_.assign(1, ziehVon_); } else if (um && wz_ != Werkzeug::Finger) zieh_ = 2;
        else { zieh_ = 1; lw_.strichStart(ziehVon_, wz_, malFarbe(), malRadius(sk), stift ? druck : druck * .72f); }
    }
    malt_ = zieh_ == 1; ziehZeit_ += dt; const vec2 p = blatt(m);
    if (zieh_ == 1) {
        const float weg = glm::length(p - spitzeM_); static const float ZEIT[3] = { 0.f, .030f, .085f };      // so lange braucht die Hand, bis sie bei der Maus ist
        const vec2 alt = spitzeM_; spitzeM_ = ruhig_ ? spitzeM_ + (p - spitzeM_) * (1.f - std::exp(-dt / ZEIT[ruhig_])) : p; if (weg < 1.2f) spitzeM_ = p;
        const float tempo = glm::length(spitzeM_ - alt) / std::max(dt, .002f) / std::max(sk, .01f); mausTempo_ = approach(mausTempo_, tempo, 9.f, dt);
        if (!stift) druck = std::clamp(druck * (1.10f - .42f * smooth01(150.f, 2400.f, mausTempo_)) * lerp(.72f, 1.f, clamp01(ziehZeit_ / .09f)), .05f, 1.f);
        if (ui_.gedrueckt()) lw_.strichWeiter(spitzeM_, druck);
        else { if (glm::length(p - spitzeM_) > 1.f) lw_.strichWeiter(p, druck * .8f); lw_.strichEnde(); zieh_ = 0; malt_ = false; }
    } else if (zieh_ == 2) {
        vec2 q = p; if (strgHalt()) { const vec2 d = q - ziehVon_; const float w = std::round(std::atan2(d.y, d.x) / (PI / 12)) * (PI / 12); q = ziehVon_ + vec2(std::cos(w), std::sin(w)) * glm::length(d); }
        if (!ui_.gedrueckt()) { if (glm::length(q - ziehVon_) > 2.f) lw_.gerade(ziehVon_, q, wz_, malFarbe(), malRadius(sk), druck, ziehZeit_); zieh_ = 0; }
        else { ui_.ausschnitt(r); ui_.linie(schirm(ziehVon_), schirm(q), 5, DUNKEL, .8f, 0); ui_.linie(schirm(ziehVon_), schirm(q), 2.5f, HELL, 1, 0); ui_.ausschnitt(vec4(0)); }
    } else if (zieh_ == 3) {
        if (glm::length(p - umriss_.back()) > 3.f * sk && umriss_.size() < 4000) umriss_.push_back(p);
        if (!ui_.gedrueckt()) { lw_.fuellen(umriss_, int(wz_) <= int(Werkzeug::Pinsel) ? wz_ : Werkzeug::Kreide, malFarbe(), malRadius(sk), druck, ziehZeit_); umriss_.clear(); zieh_ = 0; ton_.spiele(Klang::Auswahl, 0, .4f); }
    }
    lw_.tick(dt); int x0, y0, x1, y1; if (lw_.dirty(x0, y0, x1, y1)) r_.updateTexture(lwTex_, lw_.w(), lw_.h(), lw_.rgba().data(), x0, y0, x1, y1);
    if (zieh_ == 3 && umriss_.size() > 1) {
        std::vector<vec2> q; const size_t n = std::max<size_t>(1, umriss_.size() / 160); for (size_t i = 0; i < umriss_.size(); i += n) q.push_back(schirm(umriss_[i])); q.push_back(schirm(umriss_.back()));
        ui_.ausschnitt(r); if (q.size() > 2) { ui_.kurve(q, 6, DUNKEL, .8f); ui_.kurve(q, 3, HELL, 1); } ui_.linie(q.back(), q.front(), 2, MATT, .7f, 0); ui_.ausschnitt(vec4(0));
    }
    // Zeiger: so dick wie der Strich
    if (ueberLeinwand_) { const vec3 fc = malFarbe(), c = luma(fc) < .25f ? HELL : glm::mix(fc, vec3(1), .3f); const float rr = std::max(3.f, malRadius(sk) / sk); if (leer && lupe_ > 1) ui_.symbol("hand", m, 46, HELL); else { ui_.kreis(m, flaeche_ ? 5.f : rr, 2, c, .9f); if (flaeche_) ui_.symbol("flaeche", m + vec2(26, 26), 26, c); } }
}

void App::malWerkzeuge() {
    const vec2 m = ui_.maus(); struct Zeile { const char* sy; const char* n; int wz; };      // wz -1: Flaeche umranden
    static const Zeile T[] = { { "kreide", "Ölkreide", int(Werkzeug::Kreide) }, { "kohle", "Kohle", int(Werkzeug::Kohle) }, { "pinsel", "Pinsel", int(Werkzeug::Pinsel) }, { "feder", "Feder", int(Werkzeug::Feder) }, { "flaeche", "Fläche füllen", -1 }, { "marker", "Marker", int(Werkzeug::Marker) }, { "finger", "Finger", int(Werkzeug::Finger) }, { "radierer", "Radierer", int(Werkzeug::Radierer) } };
    for (int i = 0; i < 8; i++) {
        const Zeile& t = T[i]; const float y = 100 + 62.f * float(i); const bool da = t.wz < 0 || s_.werkzeug[t.wz], an = t.wz < 0 ? flaeche_ : !flaeche_ && int(wz_) == t.wz; const vec3 c = !da ? MATT * .45f : an ? GELB : HELL;
        ui_.symbol(t.sy, { 1622, y }, an ? 56.f : 44.f, c); ui_.text({ 1668, y + 9 }, t.n, 24, c); if (!da) ui_.text({ 1770, y + 8 }, "Automat", 18, MATT * .6f);
        if (da && !zieh_ && ((ui_.ueber({ 1580, y - 30, 310, 60 }) && ui_.geklickt()) || taste(GLFW_KEY_1 + i))) { if (t.wz < 0) { flaeche_ = true; if (int(wz_) > int(Werkzeug::Pinsel)) wz_ = Werkzeug::Kreide; } else { flaeche_ = false; wz_ = Werkzeug(t.wz); } ton_.spiele(Klang::Auswahl, .4f, .6f); }
    }
    // Breite: ein Keil von duenn nach dick. Druck: von zart nach fest.
    for (int i = 0; i < 18; i++) { const float u = float(i) / 17.f; ui_.linie({ 1590 + 250 * u, 616 - 17 * u }, { 1590 + 250 * u, 616 + 17 * u }, 11, std::abs(u - (radius_ - 2) / 38.f) < .035f ? GELB : MATT * .8f, .8f, 0); }
    ui_.text({ 1590, 657 }, "Breite: Mausrad", 19, MATT);
    for (int i = 0; i < 10; i++) { const float u = float(i) / 9.f, x = 1598 + 236 * u; const bool an = std::abs(u - (fest_ - .25f) / .75f) < .06f; ui_.linie({ x - 7, 706 }, { x + 7, 684 }, 13, an ? GELB : MATT, .22f + .75f * u, 0); }
    ui_.text({ 1590, 740 }, e_ && e_->stift ? "Zart bis fest, dazu dein Stift" : "Zart bis fest", 19, MATT);
    if (ui_.gedrueckt() && !zieh_ && ui_.ueber({ 1570, 590, 290, 50 })) radius_ = 2 + 38 * clamp01((m.x - 1590) / 250); if (ui_.gedrueckt() && !zieh_ && ui_.ueber({ 1570, 676, 290, 44 })) fest_ = .25f + .75f * clamp01((m.x - 1598) / 236);
    static const char* R[3] = { "Ruhige Hand: aus", "Ruhige Hand: etwas", "Ruhige Hand: viel" }; if (ui_.knopf({ 1590, 756, 290, 38 }, R[ruhig_], 23, HELL)) ruhig_ = (ruhig_ + 1) % 3;
    char z[32]; std::snprintf(z, sizeof z, "Lupe: %d %%", int(lupe_ * 100 + .5f)); if (ui_.knopf({ 1590, 798, 290, 38 }, z, 23, lupe_ > 1 ? GELB : HELL)) { const vec4 eins(0, 0, 1, 1); if (lupe_ > 3.1f) { lupe_ = 1; lupeMitte_ = vec2(.5f); } else lupeStellen(lupe_ < 1.9f ? 2.f : lupe_ < 2.9f ? 3.f : 4.f, vec2(.5f), eins); }
    if ((ui_.knopf({ 1590, 846, 145, 42 }, "Rückgängig", 23, lw_.kannZurueck() ? HELL : MATT * .6f) || taste(GLFW_KEY_Z) || taste(GLFW_KEY_Y) || taste(GLFW_KEY_BACKSPACE)) && !zieh_) lw_.zurueck();      // Z und Y: je nach Tastatur vertauscht
    if ((ui_.knopf({ 1752, 846, 135, 42 }, "Wieder hin", 23, lw_.kannWieder() ? HELL : MATT * .6f) || taste(GLFW_KEY_R)) && !zieh_) lw_.wieder();
}

void App::sAtelier(float dt) {
    if (portraet_ > 0) { portraetZeit_ -= dt; if (portraetZeit_ <= 0) { portraetEnde(); return; } const float t = portraetZeit_ / 75; vec3 c = t < .2f ? ROT : GELB; ui_.linie({ 1130, 640 }, { 1130 + 420 * t, 640 }, 16, c, .95f, 0); ui_.text({ 1130, 610 }, "Noch " + std::to_string(int(portraetZeit_) + 1) + " Sekunden", 32, c); ui_.papier({ 1130, 130, 420, 420 }, DUNKEL, 33, 9); ui_.bild(portrait_[portraet_], { 1140, 140, 400, 400 }, 2.f); ui_.absatz({ 1130, 700 }, "Viele Striche, mehrere Farben und wenig leeres Papier bringen mehr Geld.", 24, 420, MATT * 1.25f); }
    if (erinnert_ > 0) erinnerungTafel();
    const bool platz = portraet_ <= 0 && erinnert_ <= 0; if (vorlageArt_ == 3 && !platz) vorlageArt_ = 1; const bool vorlageNeben = vorlageTex_ && vorlageArt_ == 3;
    const vec4 r = einpassen(portraet_ > 0 || erinnert_ > 0 || vorlageNeben ? vec4(380, 90, 700, 850) : vec4(380, 70, 1160, 870), float(lw_.w()) / float(lw_.h())), v = malRechteck(r);
    ui_.ausschnitt(r); ui_.bild(lwTex_, v);
    if (malort_ >= 0) {      // nur dieses Feld kommt auf die Wand
        const vec4 f = malFeld(malort_, lw_.w(), lw_.h()); const float q = v.z / float(lw_.w()); const vec4 k(v.x + f.x * q, v.y + f.y * q, f.z * q, f.w * q); const vec3 zu(.05f, .045f, .07f);
        if (k.x > v.x + 2) { ui_.papier({ v.x - 6, v.y - 6, k.x - v.x + 4, v.w + 12 }, zu, 3, 0); ui_.papier({ k.x + k.z + 2, v.y - 6, v.x + v.z - k.x - k.z + 4, v.w + 12 }, zu, 4, 0); } if (k.y > v.y + 2) { ui_.papier({ v.x - 6, v.y - 6, v.z + 12, k.y - v.y + 4 }, zu, 5, 0); ui_.papier({ v.x - 6, k.y + k.w + 2, v.z + 12, v.y + v.w - k.y - k.w + 4 }, zu, 6, 0); }
        ui_.rahmen({ k.x - 4, k.y - 4, k.z + 8, k.w + 8 }, 5, GELB, .9f);
    }
    ui_.ausschnitt(vec4(0)); ui_.rahmen({ r.x - 5, r.y - 5, r.z + 10, r.w + 10 }, 4, lupe_ > 1 ? GELB : MATT, .7f);
    if (malort_ >= 0) { const vec4 f = malFeld(malort_, lw_.w(), lw_.h()); const float q = v.z / float(lw_.w()); vorlageZeigen({ v.x + f.x * q, v.y + f.y * q, f.z * q, f.w * q }, r); } else vorlageZeigen(v, r); if (vorlageKnoepfe(platz)) return;
    if (malort_ >= 0 && !(vorlageTex_ && vorlageArt_)) ui_.text({ 960, 48 }, malort_ >= MAL_EINZEL ? std::string(malorte()[size_t(malort_)].beide) : std::string(malorte()[size_t(malort_)].tat) + ". Wo du nichts malst, sieht man später den Untergrund.", 25, GELB, Links::Mitte);
    const auto& F = farbtoene(); const vec2 m = ui_.maus(); ueberLeinwand_ = ui_.ueber({ r.x - 40, r.y - 40, r.z + 80, r.w + 80 }); auto nimm = [&](int i) { farbe_ = i; if (!maltFarbe(int(wz_))) wz_ = Werkzeug::Kreide; ton_.spiele(Klang::Auswahl, -.4f, .6f); };
    // Kreidestuecke liegen links, das benutzte ist herausgezogen
    int hover = -1; for (size_t i = 0; i < F.size(); i++) { float x = 70 + 145.f * float(i % 2), y = 120 + 118.f * float(i / 2); bool da = s_.farben[i] != 0, an = int(i) == farbe_ && da; vec4 k(x - 14, y - 34, 134, 78); if (da) { float zug = an ? 26.f : 0.f; vec2 a(x + zug, y + 16), b(x + 92 + zug, y - 14); ui_.linie(a, b, an ? 40.f : 33.f, F[i].farbe * .72f, 1.f); ui_.linie(a + vec2(2, -7), b + vec2(0, -7), an ? 24.f : 19.f, F[i].farbe, 1.f); if (ui_.ueber(k) && !zieh_) { hover = int(i); if (ui_.geklickt()) nimm(int(i)); } } else ui_.linie({ x + 6, y + 14 }, { x + 84, y - 12 }, 3, MATT * .5f, .5f); }
    { const int nf = hover >= 0 ? hover : farbe_; vec3 nc = nf < int(F.size()) ? F[size_t(nf)].farbe : malFarbe(); int mh = -1; for (size_t i = 0; i < s_.misch.size(); i++) { vec2 q(92 + 66.f * float(i % 4), 834 + 60.f * float(i / 4)); bool an = farbe_ == int(F.size() + i); ui_.scheibe(q, an ? 29.f : 23.f, s_.misch[i].farbe); if (an) ui_.kreis(q, 31, 4, HELL); if (glm::length(m - q) < 28 && !zieh_) { mh = int(i); if (ui_.geklickt()) nimm(int(F.size() + i)); } }
        size_t mi = mh >= 0 ? size_t(mh) : size_t(std::max(0, nf - int(F.size()))); std::string nn = mh < 0 && nf < int(F.size()) ? F[size_t(nf)].name : mi < s_.misch.size() ? s_.misch[mi].name : ""; ui_.text({ 60, 948 }, nn, 25, glm::mix(nc, vec3(1), .35f)); if (s_.palette && !zieh_ && ui_.knopf({ 60, 968, 250, 52 }, "Mischen", 32, GELB)) { mischZurueck_ = Schirm::Atelier; klecks_.clear(); mischName_.clear(); wechsel(Schirm::Mischen); return; } }
    if (s_.var.get("schere") && portraet_ <= 0 && erinnert_ <= 0 && !zieh_ && ui_.knopf({ 60, 1022, 250, 48 }, "Kleben", 30, GELB)) { starteCollage(); return; }
    malWerkzeuge(); if (!geduckt_) malfeld(r, dt); if (sprueh_ && spruehWache(dt)) return;
    if (!zieh_ && ui_.knopf({ 1590, 898, 290, 42 }, wegwerfen_ ? "Wirklich weg damit?" : "Zerreißen", 25, wegwerfen_ ? ROT : MATT)) { if (wegwerfen_) { if (nachtWand_ < 0 && malort_ < 0 && !sprueh_ && portraet_ <= 0 && erinnert_ <= 0) s_.papier[int(lw_.papier())]--; ton_.spiele(Klang::Reissen); wechsel(Schirm::Welt); return; } wegwerfen_ = 1; }
    if (sprueh_ && !zieh_ && (ui_.knopf({ 1590, 954, 290, 64 }, "Fertig", 42, GELB) || taste(GLFW_KEY_ENTER))) { spruehEnde(false); return; }
    if (!zieh_ && (ui_.knopf({ 1590, 954, 290, 64 }, "Fertig", 42, GELB) || taste(GLFW_KEY_ENTER))) { if (portraet_ > 0) { portraetEnde(); return; } if (erinnert_ > 0) { erinnerungEnde(true); return; } lw_.strichEnde(); malt_ = false; if (lw_.log().empty()) { wechsel(Schirm::Welt); return; } std::vector<std::array<uint8_t, 192>> alt; for (auto& b : s_.werke) alt.push_back(b.g.signatur); gut_ = begutachte(lw_, alt); titel_ = s_.titelVorschlag(gut_); ton_.spiele(Klang::Bestaetigen); wechsel(Schirm::Gutachten); return; }
    // Draussen geht das Leben weiter
    float t = clamp01((s_.stunde - 7.f) / 18.f); ui_.linie({ 380, 1000 }, { 380 + 1160 * t, 1000 }, 5, s_.phase() < 2 ? GELB : hex(0x8E9BE0), .8f, 0); ui_.linie({ 380 + 1160 * t, 1000 }, { 1540, 1000 }, 2, MATT * .6f, .6f, 0); ui_.symbol(s_.phase() < 2 ? "sonne" : s_.phase() == 2 ? "daemmerung" : "mond", { 380 + 1160 * t, 1000 }, 34, HELL); ui_.text({ 362, 1010 }, uhrzeit(), 28, GELB, Links::Rechts);
    bool wartet = false; if (s_.auslage) for (int i = 1; i <= int(Wer::Juri); i++) if (s_.leute[i].modus == Person::Wartet) { wartet = true; ui_.text({ 960, 1052 }, std::string(s_.kennt(Wer(i)) ? profil(Wer(i)).name : "Jemand") + " steht vor deinen Bildern und wartet.", 24, Figuren::kreide(Wer(i)), Links::Mitte); break; }
    if (!wartet) ui_.text({ 960, 1052 }, flaeche_ ? wz_ == Werkzeug::Pinsel ? "Umrande eine Fläche mit gedrückter Maus. Beim Loslassen füllt sie der Pinsel." : wz_ == Werkzeug::Kohle ? "Umrande eine Fläche mit gedrückter Maus. Beim Loslassen füllt sie die Kohle." : "Umrande eine Fläche mit gedrückter Maus. Beim Loslassen füllt sie die Kreide." : lupe_ > 1 ? "Leertaste halten und ziehen: Blatt verschieben.   Strg und Mausrad: näher und weiter weg." : "Umschalt halten: gerade Linie.   Rechtsklick: Farbe aufnehmen.   Strg und Mausrad: Lupe.", 21, MATT, Links::Mitte);
    if (taste(GLFW_KEY_ESCAPE)) { if (zieh_ >= 2) { zieh_ = 0; umriss_.clear(); } else if (lw_.log().empty()) wechsel(Schirm::Welt); else wegwerfen_ = 1; }
}
