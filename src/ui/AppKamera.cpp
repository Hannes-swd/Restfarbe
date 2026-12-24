// Kamera: Sucher, Foto bearbeiten, Album und das Foto als Vorlage beim Malen. Die Fotos sind echte PNG-Dateien im Ordner "fotos".
#include "ui/App.h"
#include "ui/Ordner.h"
#include "gfx/Png.h"
#include <GLFW/glfw3.h>
#include <filesystem>
namespace fs = std::filesystem;

static const vec3 HELL(.93f, .89f, .81f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), ROT = hex(0xF06A55), DUNKEL(.065f, .055f, .085f), SCHWARZ(.03f, .026f, .042f);
static const vec4 FELD(120, 90, 1130, 850);     // hier liegt das Foto beim Bearbeiten
static std::string fotoOrdner() { const std::string p = savePath("fotos"); std::error_code e; fs::create_directories(p, e); return p; }

unsigned App::fotoTextur(const FotoBild& b) { return b.leer() ? 0 : r_.makeTexture(b.w, b.h, b.px.data()); }

void App::fotosLaden() {
    for (Foto& f : fotos_) r_.dropTexture(f.tex); fotos_.clear(); std::error_code e; std::vector<std::string> n;
    for (fs::directory_iterator i(fotoOrdner(), e), ende; !e && i != ende; i.increment(e)) { std::string x = i->path().extension().string(); for (char& c : x) c = char(std::tolower(uint8_t(c))); if (x == ".png") try { n.push_back(i->path().string()); } catch (...) {} }      // Namen, die Windows nicht umwandeln kann, auslassen
    std::sort(n.begin(), n.end()); for (auto& p : n) fotos_.push_back({ p, 0, 1, 1, false }); fotoSeite_ = std::clamp(fotoSeite_, 0, std::max(0, (int(n.size()) - 1) / 8)); fotoWahl_ = -1;
}

static FotoBild ladeFoto(const std::string& pfad) { FotoBild b; if (!readPng(pfad, b.w, b.h, b.px)) return {}; return verkleinern(b, 1400); }

// ---- Sucher: die Welt haelt still, bis das Bild gemacht ist
void App::starteKamera() { kamZiel_ = vec3(s_.ich.pos.x, 0, 0); kamZoom_ = 0; kamFormat_ = 0; wechsel(Schirm::Kamera); }

vec4 App::sucher() const { static const float F[3] = { 4.f / 3, 3.f / 4, 1.f }; return einpassen({ 380, 70, 1160, 870 }, F[kamFormat_]); }

void App::sKamera(float dt) {
    const vec4 r = sucher(); const vec2 m = ui_.maus(); auto halt = [&](int a, int b) { return float(e_->halt[a] || e_->halt[b]); };
    ui_.flaeche({ -600, -600, r.x + 600, 2300 }, SCHWARZ); ui_.flaeche({ r.x + r.z, -600, 2600 - r.x - r.z, 2300 }, SCHWARZ); ui_.flaeche({ r.x, -600, r.z, r.y + 600 }, SCHWARZ); ui_.flaeche({ r.x, r.y + r.w, r.z, 1700 - r.y - r.w }, SCHWARZ);
    for (int i = 0; i < 4; i++) { const vec2 e(i % 2 ? r.x + r.z : r.x, i / 2 ? r.y + r.w : r.y), d(i % 2 ? -1.f : 1.f, i / 2 ? -1.f : 1.f); ui_.linie(e, e + vec2(d.x * 70, 0), 7, HELL, 1, 0); ui_.linie(e, e + vec2(0, d.y * 70), 7, HELL, 1, 0); }
    const float tempo = 5.5f / kamZoom_; kamZiel_.x += (halt(GLFW_KEY_D, GLFW_KEY_RIGHT) - halt(GLFW_KEY_A, GLFW_KEY_LEFT)) * tempo * dt; kamZiel_.y += (halt(GLFW_KEY_W, GLFW_KEY_UP) - halt(GLFW_KEY_S, GLFW_KEY_DOWN)) * tempo * dt;
    if (ui_.geklickt() && ui_.ueber(r)) kamZieht_ = true; if (!ui_.gedrueckt()) kamZieht_ = false; if (kamZieht_) { const float mpp = 7.73f / kamZoom_ / 1080.f; kamZiel_.x -= (m.x - kamAlt_.x) * mpp; kamZiel_.y += (m.y - kamAlt_.y) * mpp; } kamAlt_ = m;
    if (ui_.rad() != 0) kamZoom_ *= ui_.rad() > 0 ? 1.14f : 1 / 1.14f;
    ui_.text({ 50, 130 }, "Kamera", 46, GELB); ui_.absatz({ 50, 190 }, "Zieh das Bild mit der Maus oder nimm W A S D. Mit dem Mausrad gehst du näher ran.", 22, 290, MATT * 1.3f);
    static const char* N[3] = { "Format: quer", "Format: hoch", "Format: quadratisch" }; if (ui_.knopf({ 50, 420, 310, 50 }, N[kamFormat_], 28, HELL) || taste(GLFW_KEY_F)) kamFormat_ = (kamFormat_ + 1) % 3;
    if (ui_.knopf({ 50, 490, 310, 50 }, kamIch_ ? "Du: mit im Bild" : "Du: nicht im Bild", 28, HELL) || taste(GLFW_KEY_T)) kamIch_ = !kamIch_;
    if (ui_.knopf({ 50, 560, 310, 50 }, "Fotos ansehen", 28, HELL)) { albumZurueck_ = Schirm::Welt; fotosLaden(); wechsel(Schirm::Album); return; }
    if ((ui_.knopf({ 1590, 480, 300, 80 }, "Auslösen", 48, GELB) || taste(GLFW_KEY_SPACE) || taste(GLFW_KEY_ENTER)) && schirmZeit_ > .25f) fotoNehmen_ = true;
    ui_.text({ 1590, 590 }, "oder Leertaste", 22, MATT); if (zurueckKnopf("Kamera weg") || taste(GLFW_KEY_K)) wechsel(Schirm::Welt);
}

void App::fotoAufnehmen() {      // direkt nach dem Weltbild, bevor die Oberflaeche darueber kommt
    fotoNehmen_ = false; const auto px = r_.readFinal(); FotoBild g; g.w = w_; g.h = h_; g.px = px; const float s = std::min(float(w_) / 1920.f, float(h_) / 1080.f); const vec2 o = vec2(float(w_) - 1920 * s, float(h_) - 1080 * s) * .5f; const vec4 r = sucher();
    fotoRoh_ = verkleinern(zuschneiden(g, { (o.x + r.x * s) / float(w_), (o.y + r.y * s) / float(h_), r.z * s / float(w_), r.w * s / float(h_) }), 1400); fotoFilter_ = 0; schnitt_ = { 0, 0, 1, 1 }; fotoNeu_ = true; fotoAusAlbum_ = false; ton_.spiele(Klang::Kamera); ton_.spiele(Klang::Kamera);
    // Wer fotografiert wird, sagt vielleicht etwas dazu
    static const std::map<Wer, const char*> SAGT = { { Wer::Brzoska, "Ein Foto? Ich habe noch die Schürze an!" }, { Wer::Nilay, "Hab ich geblinzelt? Ich blinzel immer." }, { Wer::Tomek, "Ich sehe auf Fotos aus wie mein Bruder." }, { Wer::Wuttke, "Das zeigst du aber keinem." }, { Wer::Kiki, "Noch eins! Ich mach jetzt ein Monster!" }, { Wer::Adomeit, "Der Hund ist der Hübschere von uns." }, { Wer::Sandmann, "Meine linke Seite ist die bessere." }, { Wer::Juri, "War mein Arm noch drauf? Ich hab gewinkt." }, { Wer::Vogt, "Und Annegret? Annegret muss mit drauf!" }, { Wer::Quint, "Schnell, ich habe vier Minuten Pause." }, { Wer::Pohl, "Oh. Ich bin sonst immer hinter dem Kopierer." } };
    int wer = 0; float best = 330; for (int i = 1; i < WER_ANZAHL; i++) { const Person& p = s_.leute[i]; if (!p.da || p.raum != int(s_.raum()) || !SAGT.count(Wer(i))) continue; const vec2 k = aufSchirm(p.pos + vec3(0, 1.3f + p.hoch, 0)); if (k.x < r.x || k.x > r.x + r.z || k.y < r.y || k.y > r.y + r.w) continue; const float d = glm::length(k - vec2(r.x + r.z * .5f, r.y + r.w * .5f)); if (d < best) { best = d; wer = i; } }
    if (wer && s_.kennt(Wer(wer)) && s_.var.get("foto_tag_" + std::to_string(wer)) != s_.tag) { s_.var.set("foto_tag_" + std::to_string(wer), s_.tag); s_.leute[wer].blase = SAGT.at(Wer(wer)); s_.leute[wer].blaseZeit = 5; }
    wechsel(Schirm::Foto);
}

// ---- Bearbeiten: Filter und Zuschneiden
void App::sFoto() {
    if (fotoRoh_.leer()) { wechsel(Schirm::Welt); return; }
    if (fotoNeu_) { fotoNeu_ = false; r_.dropTexture(fotoTex_); fotoTex_ = fotoTextur(filtern(fotoRoh_, Filter(fotoFilter_))); }
    if (!schattenTex_) { const uint8_t p[4] = { 8, 7, 11, 255 }; schattenTex_ = r_.makeTexture(1, 1, p, false); }
    const vec4 r = einpassen(FELD, float(fotoRoh_.w) / float(fotoRoh_.h)); ui_.bild(fotoTex_, r); const vec2 m = ui_.maus(), u = glm::clamp((m - vec2(r.x, r.y)) / vec2(r.z, r.w), vec2(0), vec2(1));
    const bool ganz = schnitt_.z > .995f && schnitt_.w > .995f; vec4 k(r.x + schnitt_.x * r.z, r.y + schnitt_.y * r.w, schnitt_.z * r.z, schnitt_.w * r.w);
    // Ziehen: an einer Ecke aendern, innen verschieben, sonst neu aufziehen
    if (ui_.geklickt() && ui_.ueber({ r.x - 14, r.y - 14, r.z + 28, r.w + 28 })) {
        schnittArt_ = 1; schnittAnker_ = u; for (int i = 0; i < 4; i++) { const vec2 e(i % 2 ? k.x + k.z : k.x, i / 2 ? k.y + k.w : k.y); if (glm::length(e - m) < 30) schnittAnker_ = vec2(i % 2 ? schnitt_.x : schnitt_.x + schnitt_.z, i / 2 ? schnitt_.y : schnitt_.y + schnitt_.w), schnittArt_ = 2; }
        if (schnittArt_ == 1 && !ganz && ui_.ueber(k)) { schnittArt_ = 3; schnittAnker_ = u - vec2(schnitt_.x, schnitt_.y); }
    }
    if (schnittArt_ && ui_.gedrueckt()) {
        if (schnittArt_ == 3) { schnitt_.x = std::clamp(u.x - schnittAnker_.x, 0.f, 1 - schnitt_.z); schnitt_.y = std::clamp(u.y - schnittAnker_.y, 0.f, 1 - schnitt_.w); }
        else if (schnittArt_ == 2 || glm::length((u - schnittAnker_) * vec2(r.z, r.w)) > 14) { const vec2 a = glm::min(u, schnittAnker_), b = glm::max(u, schnittAnker_); schnitt_ = { a, glm::max(b - a, vec2(.06f)) }; schnitt_.x = std::min(schnitt_.x, 1 - schnitt_.z); schnitt_.y = std::min(schnitt_.y, 1 - schnitt_.w); schnittArt_ = 2; }
    } else schnittArt_ = 0;
    k = { r.x + schnitt_.x * r.z, r.y + schnitt_.y * r.w, schnitt_.z * r.z, schnitt_.w * r.w };
    if (schnitt_.z < .995f || schnitt_.w < .995f) { const float D = .72f; ui_.bild(schattenTex_, { r.x, r.y, r.z, k.y - r.y }, D); ui_.bild(schattenTex_, { r.x, k.y + k.w, r.z, r.y + r.w - k.y - k.w }, D); ui_.bild(schattenTex_, { r.x, k.y, k.x - r.x, k.w }, D); ui_.bild(schattenTex_, { k.x + k.z, k.y, r.x + r.z - k.x - k.z, k.w }, D); }
    ui_.rahmen(k, 4, GELB, .9f); for (int i = 0; i < 4; i++) ui_.scheibe({ i % 2 ? k.x + k.z : k.x, i / 2 ? k.y + k.w : k.y }, 9, GELB);
    ui_.text({ 1330, 130 }, "Filter", 40, GELB); for (int i = 0; i < int(Filter::ANZAHL); i++) if (ui_.knopf({ 1330, 162 + 52.f * float(i), 420, 46 }, filterName(Filter(i)), 30, i == fotoFilter_ ? GELB : HELL) || taste(GLFW_KEY_1 + i)) { fotoFilter_ = i; fotoNeu_ = true; }
    ui_.text({ 1330, 580 }, "Zuschneiden", 40, GELB); ui_.absatz({ 1330, 624 }, "Zieh auf dem Foto einen Rahmen auf. An den Ecken machst du ihn größer oder kleiner.", 22, 480, MATT * 1.3f); if (!ganz && ui_.knopf({ 1330, 724, 420, 46 }, "Wieder ganzes Bild", 28, HELL)) schnitt_ = { 0, 0, 1, 1 };
    if (ui_.knopf({ 1330, 812, 480, 70 }, fotoAusAlbum_ ? "Als neues Foto behalten" : "Behalten", 42, GELB) || taste(GLFW_KEY_ENTER)) { fotoSpeichern(); return; }
    if (!fotoAusAlbum_ && ui_.knopf({ 1330, 896, 480, 50 }, "Noch mal knipsen", 28, HELL)) { wechsel(Schirm::Kamera); return; }
    if (zurueckKnopf(fotoAusAlbum_ ? "Nicht ändern" : "Wegwerfen")) wechsel(fotoAusAlbum_ ? Schirm::Album : Schirm::Welt);
}

void App::fotoSpeichern() {
    const FotoBild b = zuschneiden(filtern(fotoRoh_, Filter(fotoFilter_)), schnitt_); std::string pfad, name; const std::string o = fotoOrdner(); std::error_code e;
    int hoch = 0; for (fs::directory_iterator i(o, e), ende; !e && i != ende; i.increment(e)) { int n = 0; if (std::swscanf(i->path().filename().wstring().c_str(), L"foto_%d", &n) == 1) hoch = std::max(hoch, n); }
    char t[32]; std::snprintf(t, sizeof t, "foto_%03d.png", hoch + 1); name = t; pfad = o + "/" + name;
    if (!writePng(pfad, b.w, b.h, b.px.data())) { hinweis("Das Foto ließ sich nicht speichern.", ROT); return; }
    ton_.spiele(Klang::Bestaetigen); s_.var.set("fotos", s_.var.get("fotos") + 1); if (s_.var.get("fotos") == 1) hinweis("Beim Malen: oben rechts auf „Foto als Vorlage“."); hinweis("Gespeichert: " + name, GELB);
    if (fotoAusAlbum_) { fotosLaden(); fotoSeite_ = std::max(0, (int(fotos_.size()) - 1) / 8); wechsel(Schirm::Album); } else wechsel(Schirm::Welt);
}

// ---- Album: alle PNG-Dateien im Ordner, auch selbst hineingelegte
void App::sAlbum() {
    const bool kleben = albumZurueck_ == Schirm::Collage, waehlen = kleben || albumZurueck_ == Schirm::Atelier; ui_.text({ 120, 100 }, kleben ? "Aus welchem Foto schneidest du?" : waehlen ? "Welches Foto willst du nachzeichnen?" : "Deine Fotos", 46, GELB);
    if (fotos_.empty()) ui_.absatz({ 120, 230 }, "Noch keine Fotos. Drück draußen K und mach eins.", 30, 1100, HELL);
    int weg = -1; for (int i = 0; i < 8; i++) {
        const int n = fotoSeite_ * 8 + i; if (n >= int(fotos_.size())) break; Foto& f = fotos_[size_t(n)]; const vec4 feld(120 + 430.f * float(i % 4), 160 + 385.f * float(i / 4), 390, 310);
        if (!f.tex && !f.kaputt) { const FotoBild b = verkleinern(ladeFoto(f.pfad), 480); if (b.leer()) f.kaputt = true; else { f.w = b.w; f.h = b.h; f.tex = fotoTextur(b); } }
        const bool ue = ui_.ueber(feld), an = n == fotoWahl_; if (f.kaputt) { ui_.papier(feld, DUNKEL, uint32_t(n + 5), 6); ui_.text({ feld.x + 195, feld.y + 160 }, "nicht lesbar", 24, MATT, Links::Mitte); } else bildRahmen(f.tex, feld, float(f.w) / float(f.h), an || ue);
        ui_.text({ feld.x + 195, feld.y + 342 }, fs::path(f.pfad).filename().string(), 20, an ? GELB : MATT, Links::Mitte);
        if (ue && ui_.geklickt() && schirmZeit_ > .15f) { if (waehlen) { if (!f.kaputt) { if (kleben) { colSchneide(ladeFoto(f.pfad)); wechsel(Schirm::Collage); return; } vorlageWaehlen(f.pfad); wechsel(Schirm::Atelier); return; } } else { fotoWahl_ = n; wegwerfen_ = 0; ton_.spiele(Klang::Auswahl); } }
    }
    const int seiten = std::max(1, (int(fotos_.size()) + 7) / 8); if (seiten > 1) { ui_.text({ 1700, 92 }, std::to_string(fotoSeite_ + 1) + " von " + std::to_string(seiten), 26, MATT, Links::Mitte); if (fotoSeite_ > 0 && ui_.knopf({ 1530, 60, 110, 50 }, "Davor", 28, HELL)) { fotoSeite_--; fotoWahl_ = -1; } if (fotoSeite_ + 1 < seiten && ui_.knopf({ 1770, 60, 110, 50 }, "Weiter", 28, HELL)) { fotoSeite_++; fotoWahl_ = -1; } }
    if (!waehlen && fotoWahl_ >= 0 && fotoWahl_ < int(fotos_.size())) {
        Foto& f = fotos_[size_t(fotoWahl_)]; if (!f.kaputt && ui_.knopf({ 480, 990, 260, 56 }, "Bearbeiten", 30, GELB)) { fotoRoh_ = ladeFoto(f.pfad); fotoFilter_ = 0; schnitt_ = { 0, 0, 1, 1 }; fotoNeu_ = fotoAusAlbum_ = true; wechsel(Schirm::Foto); return; }
        if (ui_.knopf({ 780, 990, 380, 56 }, wegwerfen_ ? "Wirklich löschen?" : "Löschen", 30, wegwerfen_ ? ROT : HELL)) { if (wegwerfen_) weg = fotoWahl_; else wegwerfen_ = 1; }
    }
    if (weg >= 0) { std::error_code e; if (!fs::remove(fotos_[size_t(weg)].pfad, e)) hinweis("Das Foto ließ sich nicht löschen.", ROT); wegwerfen_ = 0; fotosLaden(); }
    if (ui_.knopf({ 1480, 990, 380, 56 }, "Ordner öffnen", 28, MATT * 1.2f)) ordnerOeffnen(fotoOrdner());
    if (zurueckKnopf()) wechsel(albumZurueck_);
}

// ---- Vorlage beim Malen: liegt nur im Sichtfeld, nie auf dem Bild
void App::vorlageWaehlen(const std::string& pfad) { vorlage_ = ladeFoto(pfad); r_.dropTexture(vorlageTex_); r_.dropTexture(vorlageLinien_); vorlageTex_ = fotoTextur(vorlage_); vorlagePapier_ = -1; if (vorlageArt_ == 0) vorlageArt_ = 1; vorlageAn_ = true; }

void App::vorlageZeigen(vec4 blatt, vec4 sicht) {
    if (!vorlageTex_ || !vorlageArt_ || !vorlageAn_) return; const float seiten = float(vorlage_.w) / float(vorlage_.h);
    if (vorlageArt_ == 3) { const vec4 k = einpassen({ 1110, 110, 440, 760 }, seiten); ui_.bild(vorlageTex_, k); ui_.rahmen({ k.x - 4, k.y - 4, k.z + 8, k.w + 8 }, 3, MATT, .7f); return; }
    if (vorlageArt_ == 2 && vorlagePapier_ != int(lw_.papier())) { vorlagePapier_ = int(lw_.papier()); r_.dropTexture(vorlageLinien_); vorlageLinien_ = fotoTextur(linienBild(vorlage_, luma(papierInfo(lw_.papier()).farbe) < .3f ? vec3(.95f, .92f, .80f) : vec3(.10f, .12f, .42f))); }
    ui_.ausschnitt(sicht); ui_.bild(vorlageArt_ == 2 ? vorlageLinien_ : vorlageTex_, einpassen(blatt, seiten), vorlageArt_ == 2 ? std::min(1.f, vorlageStark_ * 1.6f) : vorlageStark_); ui_.ausschnitt(vec4(0));
}

bool App::vorlageKnoepfe(bool platz) {      // true: Bildschirm gewechselt
    if (!s_.var.get("kamera") || zieh_) return false;
    if (!vorlageTex_ || !vorlageArt_) { if (ui_.knopf({ 1590, 16, 300, 44 }, "Foto als Vorlage", 25, HELL)) { if (vorlageTex_) { vorlageArt_ = 1; vorlageAn_ = true; } else { albumZurueck_ = Schirm::Atelier; fotosLaden(); wechsel(Schirm::Album); return true; } } return false; }
    static const char* A[4] = { "", "Foto: auf dem Blatt", "Foto: nur Umrisse", "Foto: daneben" }; if (ui_.knopf({ 1590, 16, 300, 44 }, A[vorlageArt_], 25, GELB)) { vorlageArt_ = vorlageArt_ % 3 + 1; if (vorlageArt_ == 3 && !platz) vorlageArt_ = 1; vorlageAn_ = true; }
    if (vorlageArt_ < 3) { for (int i = 0; i < 10; i++) { const float u = float(i) / 9.f, x = 392 + 220 * u; ui_.linie({ x - 6, 50 }, { x + 6, 30 }, 12, std::abs(u - (vorlageStark_ - .1f) / .8f) < .06f ? GELB : MATT, .22f + .75f * u, 0); } if (ui_.gedrueckt() && ui_.ueber({ 376, 14, 256, 50 })) vorlageStark_ = .1f + .8f * clamp01((ui_.maus().x - 392) / 220); }
    if (ui_.knopf({ 660, 18, 250, 42 }, vorlageAn_ ? "Kurz weg (V)" : "Wieder da (V)", 23, HELL) || taste(GLFW_KEY_V)) vorlageAn_ = !vorlageAn_;
    if (ui_.knopf({ 930, 18, 220, 42 }, "Anderes Foto", 23, HELL)) { albumZurueck_ = Schirm::Atelier; fotosLaden(); wechsel(Schirm::Album); return true; }
    if (ui_.knopf({ 1180, 18, 240, 42 }, "Ohne Foto", 23, MATT * 1.2f)) vorlageArt_ = 0; return false;
}
