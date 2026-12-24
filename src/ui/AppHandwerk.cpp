// Toepfern auf der Scheibe, Sachen von anderen bemalen, und alles davon in der Welt zeigen
#include "ui/App.h"
#include <GLFW/glfw3.h>

static const vec3 HELL(.94f, .90f, .82f), MATT(.60f, .56f, .60f), GELB = hex(0xF4C948), GRUEN = hex(0x9BD37A), DUNKEL(.065f, .055f, .085f);
static const vec4 FELD(500, 70, 920, 920);      // hier sieht man das Stueck
constexpr float WINKEL = 32.f;

// Die Kamera geht um das Stueck herum, das Licht geht mit: es sieht aus, als drehe sich das Stueck
FrameInfo App::drehKamera() const {
    FrameInfo i; const glm::quat z = glm::conjugate(hwRot_); auto d = [&](vec3 v) { return z * v; }; const float weit = hwAbstand_ * hwZoom_; const vec3 m = hwMitte_ + hwBlick_;
    i.cam = m + d({ 0, 0, 1 }) * weit; i.viewProj = glm::perspective(glm::radians(WINKEL), 1.f, hwAbstand_ * .05f, hwAbstand_ * 4.f) * glm::lookAt(i.cam, m, d({ 0, 1, 0 })); i.time = zeit_; i.jitter = .25f; i.fogDensity = 0; for (float& q : i.zoneFill) q = 1;
    i.ambTop = vec3(.66f, .64f, .70f); i.ambBottom = vec3(.46f, .43f, .50f); i.sunDir = d(glm::normalize(vec3(-.5f, .65f, .8f))); i.sunCol = vec3(.62f, .56f, .46f); return i;
}
static glm::quat gestellt(float dreh, float hoch) { return glm::angleAxis(glm::radians(hoch), vec3(1, 0, 0)) * glm::angleAxis(glm::radians(dreh), vec3(0, 1, 0)); }
void App::hwBildNeu() {      // muss vor dem Weltbild passieren
    Geo g; const bool malen = schirm_ == Schirm::Bemalen || hwWerkzeug_ == 3; if (!malen) {
        hwRot_ = gestellt(hwDreh_, hwHoch_); hwZoom_ = 1; hwBlick_ = vec3(0); topf_.geo(g); Rng r(5); for (int k = 0; k < 9; k++) { const float R = .07f + .066f * float(k); for (int j = 0; j < 22; j++) { const float w0 = float(j) / 22.f * 2 * PI, dw = PI / 21.f; auto q = [&](float w, float s) { return vec3(std::cos(w) * R * s, -.02f, std::sin(w) * R * s); }; const vec3 f = hex((j + k * 3) % 11 == 0 ? 0xE8C088 : k % 2 ? 0xA87850 : 0x946648) * r.range(.92f, 1.06f); g.strokes.push_back(makeStroke(q(w0 - dw, 1), q(w0, 1.02f), q(w0 + dw, 1), .078f, { 0, 1, 0 }, f, 1.f, r.f() * 90.f, Kind::Fill)); } }
    } else {
        g = hwRoh_.g; const int hell = hwZeig_ >= 0 ? hwZeig_ : hwArt_ == 1 && hwZieh_ != 2 ? hwTeil_ : -1;
        if (hell >= 0) { const float k = .30f + .14f * std::sin(zeit_ * 7.f); auto auf = [&](uint32_t& c) { const vec3 f = glm::mix(vec3(float(c & 255u), float((c >> 8) & 255u), float((c >> 16) & 255u)) / 255.f, vec3(1, .95f, .75f), k); c = (packRgba(f, 0) & 0xFFFFFFu) | (c & 0xFF000000u); }; for (size_t i = 0; i < g.strokes.size(); i++) if (hwRoh_.st[i] != Malgeo::ZU && (hwRoh_.st[i] & 63) == hell) auf(g.strokes[i].rgba); for (size_t i = 0; i < g.solids.size(); i++) if (hwRoh_.vt[i] != Malgeo::ZU && (hwRoh_.vt[i] & 63) == hell) auf(g.solids[i].rgba); }
        if (hwUeber_ >= 0 && hwArt_ != 1 && hwZieh_ != 2) for (int j = 0; j < 18; j++) { const vec3 n = hwN_, u = glm::normalize(glm::cross(std::abs(n.y) > .9f ? vec3(1, 0, 0) : vec3(0, 1, 0), n)), v = glm::cross(n, u); auto q = [&](float w) { return hwP_ + n * hwMass_ * .012f + (u * std::cos(w) + v * std::sin(w)) * hwPinsel(); }; const float w = float(j) / 18.f * 2 * PI; g.strokes.push_back(makeStroke(q(w), q(w + .17f), q(w + .35f), hwMass_ * .007f * hwZoom_, n, vec3(1), 1.f, float(j), Kind::Glow, 0, 0, 1)); }
    }
    FrameInfo f = drehKamera(); hwVp_ = f.viewProj; mat4 kopf(1); kopf[1][1] = -1; f.viewProj = kopf * f.viewProj; if (hwTex_) r_.dropTexture(hwTex_); hwTex_ = r_.renderToTexture(f, 1100, 1100, [&] { r_.drawDynamic(g.strokes, g.solids); }, true);
}
float App::hwPinsel() const { static const float G[] = { .022f, .048f, .095f }; return hwMass_ * G[std::clamp(hwGroesse_, 0, 2)] * std::sqrt(hwZoom_); }
bool App::hwTrifft(vec2 maus) {      // erst der Koerper (genau, mit einem Strahl), dann duenne Sachen wie Speichen, die nur aus Strichen bestehen
    hwUeber_ = hwTeil_ = -1; const vec2 m = (maus - vec2(FELD)) / vec2(FELD.z, FELD.w); if (m.x < 0 || m.y < 0 || m.x > 1 || m.y > 1) return false; const vec3 cam = drehKamera().cam; const vec2 q(m.x * 2 - 1, 1 - m.y * 2);
    const vec4 fern = glm::inverse(hwVp_) * vec4(q, 1, 1); const vec3 d = glm::normalize(vec3(fern) / fern.w - cam); const Geo& g = hwRoh_.g; float best = 1e9f;
    for (size_t i = 0; i + 2 < g.solids.size(); i += 3) { const vec3 a = g.solids[i].p, e1 = g.solids[i + 1].p - a, e2 = g.solids[i + 2].p - a, h = glm::cross(d, e2); const float det = glm::dot(e1, h); if (std::abs(det) < 1e-12f) continue; const vec3 s = cam - a; const float u = glm::dot(s, h) / det; if (u < 0 || u > 1) continue; const vec3 k = glm::cross(s, e1); const float v = glm::dot(d, k) / det; if (v < 0 || u + v > 1) continue; const float t = glm::dot(e2, k) / det; if (t > 0 && t < best) { best = t; hwUeber_ = int(i); hwTeil_ = hwRoh_.vt[i] == Malgeo::ZU ? -1 : hwRoh_.vt[i] & 63; hwP_ = cam + d * t; hwN_ = g.solids[i].n; if (glm::dot(hwN_, d) > 0) hwN_ = -hwN_; } }
    const bool koerper = hwUeber_ >= 0; float nah = 1e9f; auto bild = [&](vec3 p) { const vec4 c = hwVp_ * vec4(p, 1); return vec3(vec2(c) / std::max(.001f, c.w), c.w); };
    for (size_t i = 0; i < g.strokes.size(); i++) {
        const uint8_t t = hwRoh_.st[i]; if (t == Malgeo::ZU || (t & Malgeo::GLANZ)) continue; const bool duenn = hwNurS_[size_t(t & 63)] != 0; if (koerper && !duenn) continue; const Stroke& s = g.strokes[i]; const vec3 a = bild(s.a), c = bild(s.c); const vec2 ac = vec2(c) - vec2(a); const float w = clamp01(glm::dot(q - vec2(a), ac) / std::max(1e-9f, glm::dot(ac, ac))), ab = glm::length(vec2(a) + ac * w - q); if (ab > (duenn ? .012f : .016f) || ab > nah) continue;
        const vec3 p = glm::mix(s.a, s.c, w); if (glm::length(p - cam) > best + hwMass_ * .02f) continue; nah = ab; hwUeber_ = int(i); hwTeil_ = t & 63; hwP_ = p; hwN_ = glm::normalize(cam - p); }
    if (hwTeil_ < 0) hwUeber_ = -1; return hwUeber_ >= 0;
}
void App::hwStart(Malgeo&& m, bool mitte) {
    hwFrisch_ = m; hwRoh_ = std::move(m); hwSchritte_.clear(); hwNurS_.clear(); for (size_t i = 0; i < hwRoh_.namen.size(); i++) hwNurS_.push_back(hwRoh_.nurStriche(int(i))); hwUeber_ = hwTeil_ = hwAusTeil_ = hwZeig_ = -1; hwZieh_ = hwArt_ = 0; hwZoom_ = 1; hwBlick_ = vec3(0); hwLetzt_ = vec3(1e9f);
    vec3 lo(1e9f), hi(-1e9f); for (size_t i = 0; i < hwRoh_.g.strokes.size(); i++) if (hwRoh_.st[i] != Malgeo::ZU) { const vec3 p = (hwRoh_.g.strokes[i].a + hwRoh_.g.strokes[i].c) * .5f; lo = glm::min(lo, p); hi = glm::max(hi, p); }
    if (mitte) { hwMitte_ = (lo + hi) * .5f; hwMass_ = std::max({ hi.x - lo.x, hi.y - lo.y, hi.z - lo.z }); hwAbstand_ = glm::length(hi - lo) * .5f / std::sin(glm::radians(WINKEL * .5f)) * .94f; }
}
void App::hwNeu() { hwRoh_ = hwFrisch_; for (auto& t : hwListe()) tupfe(hwRoh_, t); }
void App::hwTupf(const Tupfer& t) { if (hwListe().size() < 2500 && tupfe(hwRoh_, t)) hwListe().push_back(t); }
void App::hwZurueck() { if (hwSchritte_.empty()) return; hwListe().resize(std::min(hwListe().size(), hwSchritte_.back())); hwSchritte_.pop_back(); hwNeu(); ton_.spiele(Klang::Wischen, 0, .5f); }
void App::hwFarben() {
    std::vector<std::pair<vec3, std::string>> f; const auto& T = farbtoene(); for (size_t i = 0; i < T.size(); i++) if (s_.farben[i]) f.push_back({ T[i].farbe, T[i].name }); for (auto& m : s_.misch) f.push_back({ m.farbe, m.name });
    if (hwFarbe_ >= int(f.size())) hwFarbe_ = 0; std::string n = f.empty() ? "" : f[size_t(hwFarbe_)].second;
    for (size_t i = 0; i < f.size(); i++) { const vec2 p(1502 + 62.f * float(i % 6), 170 + 62.f * float(i / 6)); const bool ue = glm::length(ui_.maus() - p) < 30; if (luma(f[i].first) < .16f) ui_.kreis(p, 28, 3, MATT, .7f); ui_.scheibe(p, ue ? 27.f : 23.f, f[i].first); if (int(i) == hwFarbe_) ui_.kreis(p, 32, 5, GELB); if (ue) { n = f[i].second; if (ui_.geklickt()) { hwFarbe_ = int(i); if (hwArt_ == 2) hwArt_ = 0; } } }
    if (!f.empty()) hwF_ = f[size_t(hwFarbe_)].first; ui_.text({ 1480, 128 }, n, 28, HELL); float y = 170 + 62.f * float((f.size() + 5) / 6) + 14; if (hwArt_ != 1) { ui_.text({ 1480, y + 9 }, "Größe", 26, HELL); for (int i = 0; i < 3; i++) { const vec2 p(1610 + 80.f * float(i), y); const bool ue = glm::length(ui_.maus() - p) < 36; ui_.scheibe(p, 9.f + 8.f * float(i), i == hwGroesse_ ? GELB : ue ? HELL : MATT); if (ue && ui_.geklickt()) hwGroesse_ = i; } } y += 66;
    // Alle Teile zum Anklicken: so findet man auch die kleinen
    ui_.text({ 1480, y }, "Ein Teil ganz anmalen", 26, HELL); y += 40; hwZeig_ = -1; const size_t reihen = (hwRoh_.namen.size() + 1) / 2; for (size_t i = 0; i < hwRoh_.namen.size(); i++) { const vec4 r(1476 + 192.f * float(i / std::max<size_t>(1, reihen)), y - 24 + 34.f * float(i % std::max<size_t>(1, reihen)), 186, 34); const bool ue = ui_.ueber(r); if (ue) hwZeig_ = int(i); if (ui_.knopf(r, hwRoh_.namen[i], 21, ue || int(i) == hwTeil_ ? GELB : MATT * 1.35f)) { hwSchritte_.push_back(hwListe().size()); hwTupf({ vec3(0), 0, hwArt_ == 2 ? vec3(-1) : hwF_, int(i) }); ton_.spiele(Klang::Wischen, 0, .9f); } }
}
void App::hwMalWerkzeug(float y, float z) {
    static const char* W[] = { "Pinsel", "Teil füllen", "Farbe abwischen" }; for (int i = 0; i < 3; i++, y += z) if (ui_.knopf({ 100, y - z * .68f, 340, z - 4 }, (hwArt_ == i ? "> " : "   ") + std::string(W[i]), 30, hwArt_ == i ? GELB : HELL)) hwArt_ = i;
    if (hwArt_ != 1 && ui_.knopf({ 100, y - z * .68f, 340, z - 4 }, hwNur_ ? "Nur ein Teil: an" : "Nur ein Teil: aus", 26, hwNur_ ? GRUEN : MATT * 1.3f)) hwNur_ = !hwNur_; y += z;
    if (ui_.knopf({ 100, y - z * .68f, 340, z - 4 }, "Zurück (Z)", 26, hwSchritte_.empty() ? MATT * .7f : HELL) || taste(GLFW_KEY_Z)) hwZurueck(); y += z;
    if (ui_.knopf({ 100, y - z * .68f, 340, z - 4 }, "Gerade hinstellen", 26, HELL)) { hwRot_ = gestellt(schirm_ == Schirm::Bemalen ? -18.f : 0.f, 14); hwZoom_ = 1; hwBlick_ = vec3(0); }
}
void App::hwMale(float dt) {      // links malt, daneben ziehen oder rechts ziehen dreht, das Rad holt naeher heran
    const vec2 m = ui_.maus(), weg = m - hwMausAlt_; const vec2 von = hwMausAlt_; hwMausAlt_ = m; const bool feld = ui_.ueber(FELD), rechts = e_ && e_->rechtsHalt; auto drehe = [&](float x, float y) { hwRot_ = glm::normalize(glm::angleAxis(glm::radians(y), vec3(1, 0, 0)) * glm::angleAxis(glm::radians(x), vec3(0, 1, 0)) * hwRot_); };
    if (e_) { auto h = [&](int k) { return e_->halt[k] ? 1.f : 0.f; }; const float x = h(GLFW_KEY_D) - h(GLFW_KEY_A) + h(GLFW_KEY_RIGHT) - h(GLFW_KEY_LEFT), y = h(GLFW_KEY_S) - h(GLFW_KEY_W) + h(GLFW_KEY_DOWN) - h(GLFW_KEY_UP); if (x || y) drehe(x * dt * 120, y * dt * 120); }
    const bool trifft = hwTrifft(m); if (feld && e_ && e_->rad != 0) { const float alt = hwZoom_; hwZoom_ = std::clamp(hwZoom_ * std::pow(.87f, e_->rad), .28f, 1.25f); if (hwZoom_ < alt && trifft) hwBlick_ = glm::mix(hwBlick_, hwP_ - hwMitte_, .30f); else if (hwZoom_ > alt) hwBlick_ *= std::max(0.f, 1.f - (hwZoom_ - alt) / std::max(.05f, 1.f - alt)); }
    if (feld && ui_.geklickt()) { hwZieh_ = trifft ? 1 : 2; if (trifft) { hwAusTeil_ = hwTeil_; hwSchritte_.push_back(hwListe().size()); hwLetzt_ = vec3(1e9f); if (hwArt_ == 1) { hwTupf({ vec3(0), 0, hwF_, hwTeil_ }); ton_.spiele(Klang::Wischen, 0, .9f); } } } else if (feld && rechts && !hwZieh_) hwZieh_ = 3;
    if ((hwZieh_ == 1 || hwZieh_ == 2) && !ui_.gedrueckt()) { if (hwZieh_ == 1 && !hwSchritte_.empty() && hwSchritte_.back() == hwListe().size()) hwSchritte_.pop_back(); hwZieh_ = 0; } if (hwZieh_ == 3 && !rechts) hwZieh_ = 0;
    if (hwZieh_ >= 2) { drehe(weg.x * .42f, weg.y * .42f); hwUeber_ = -1; return; }
    if (hwZieh_ == 1 && hwArt_ != 1) {      // schnelle Bewegungen fuellen: auch zwischen zwei Mausstellen malen
        const int n = std::clamp(int(glm::length(weg) / 9.f), 1, 24); const bool erst = hwLetzt_.x > 1e8f; for (int i = erst ? n : 1; i <= n; i++) if (hwTrifft(glm::mix(von, m, float(i) / float(n))) && (!hwNur_ || hwTeil_ == hwAusTeil_) && glm::length(hwP_ - hwLetzt_) > hwPinsel() * .30f) { hwLetzt_ = hwP_; hwTupf({ hwP_, hwPinsel(), hwArt_ == 2 ? vec3(-1) : hwF_, hwNur_ ? hwAusTeil_ : -1 }); }
    }
    if (feld && hwTeil_ >= 0 && hwZieh_ != 1) { const std::string& t = hwRoh_.namen[size_t(hwTeil_)]; const float b = ui_.textBreite(t, 24); ui_.papier({ m.x + 26, m.y - 52, b + 32, 42 }, DUNKEL, uint32_t(hwTeil_ + 3), 4); ui_.text({ m.x + 42, m.y - 22 }, t, 24, GELB); }
}

// ---------------------------------------------------------------- Toepfern
void App::starteToepfern() { topf_ = Topf(); hwWerkzeug_ = 0; hwScheibe_ = true; hwDreh_ = 0; hwHoch_ = 24; hwMitte_ = { 0, .40f, 0 }; hwAbstand_ = 3.0f; hwMass_ = 1.f; hwZeit_ = 0; hwUeber_ = -1; hwLetzt_ = vec3(1e9f); wechsel(Schirm::Toepfern); }
void App::sToepfern(float dt) {
    ui_.papier({ 60, 70, 410, 890 }, DUNKEL, 61, 11); ui_.papier({ 1450, 70, 420, 890 }, DUNKEL, 62, 11); const bool farbe = hwWerkzeug_ == 3; if (farbe) ui_.papier({ 480, 60, 960, 940 }, vec3(.30f, .285f, .345f), 65, 14); if (hwTex_) ui_.bild(hwTex_, FELD); hwZeit_ += dt; if (hwScheibe_ && !farbe) hwDreh_ = std::fmod(hwDreh_ + dt * 300.f, 360.f);
    static const char* W[] = { "1  Formen", "2  Aushöhlen", "3  Glätten", "4  Bemalen" }; static const char* H[] = { "Zieh am Rand vom Ton. Nach innen wird er hoch, nach außen breit.", "Halt die Maus gedrückt. Das Loch wird tiefer.", "Halt die Maus auf den Ton. Beulen verschwinden.", "" };
    ui_.text({ 100, 140 }, "Töpfern", 48, GELB); float y = 220; for (int i = 0; i < 4; i++, y += 62) if (ui_.knopf({ 100, y - 38, 340, 54 }, W[i], 34, hwWerkzeug_ == i ? GELB : HELL) || taste(GLFW_KEY_1 + i)) { hwWerkzeug_ = i; if (i == 3) { hwScheibe_ = false; hwStart(topf_.roh(), false); hwNeu(); hwRot_ = gestellt(0, 20); } else hwScheibe_ = true; }
    y += 6; y += farbe ? 0.f : ui_.absatz({ 100, y }, H[hwWerkzeug_], 24, 330, MATT * 1.3f) + 26; if (farbe) hwMalWerkzeug(490, 45); if (!farbe) { if (ui_.knopf({ 100, y - 34, 340, 50 }, hwScheibe_ ? "Scheibe anhalten" : "Scheibe starten", 28, HELL) || taste(GLFW_KEY_SPACE)) hwScheibe_ = !hwScheibe_; y += 48; ui_.absatz({ 100, y }, hwScheibe_ ? "Steht sie still, drückst du nur eine Stelle ein." : "Jetzt drückst du nur eine Stelle ein.", 21, 330, MATT); }
    if (ui_.knopf({ 100, 772, 340, 50 }, "Neuer Klumpen", 28, HELL)) { topf_ = Topf(); hwWerkzeug_ = 0; hwScheibe_ = true; return; } if (ui_.knopf({ 100, 832, 340, 54 }, "Fertig, ab in den Ofen", 30, GRUEN)) { toepfernFertig(); return; } if (ui_.knopf({ 100, 892, 340, 50 }, "Aufhören", 28, MATT) || taste(GLFW_KEY_ESCAPE)) { wechsel(Schirm::Welt); return; }
    // Fuer wen und wie soll es werden?
    const int o = s_.tonOffen(); if (!farbe) { float z = 140; if (o >= 0) { const TopfWunsch& t = topfWuensche()[size_t(o)]; ui_.text({ 1490, z }, "Für " + std::string(profil(t.wer).name), 30, Figuren::kreide(t.wer)); z += 50; z += ui_.absatz({ 1490, z }, t.was, 27, 350, HELL) + 14; z += ui_.absatz({ 1490, z }, std::string("Form: ") + t.form + ".", 25, 350, MATT * 1.3f) + 26; const bool ja = topfPasst(t, topf_); ui_.symbol(ja ? "haken" : "kreuz", { 1515, z + 4 }, 40, ja ? GRUEN : MATT); ui_.text({ 1550, z + 12 }, ja ? "Die Form passt!" : "Passt noch nicht.", 27, ja ? GRUEN : MATT * 1.2f); z += 70; } else z += ui_.absatz({ 1490, z }, "Niemand hat etwas bestellt. Mach, was du willst. Den Topf kannst du verkaufen.", 26, 350, HELL) + 30;
        char b[96]; std::snprintf(b, 96, "%d cm hoch", int(topf_.hoch * 30)); ui_.text({ 1490, z }, b, 25, MATT * 1.2f); std::snprintf(b, 96, "%d cm breit", int(topf_.breit() * 30)); ui_.text({ 1490, z + 40 }, b, 25, MATT * 1.2f); std::snprintf(b, 96, "Loch: %d %%", int(topf_.loch * 100)); ui_.text({ 1490, z + 80 }, b, 25, MATT * 1.2f); ui_.text({ 1490, z + 120 }, topf_.krumm() < .012f ? "schön glatt" : topf_.krumm() < .035f ? "etwas krumm" : "sehr krumm", 25, MATT * 1.2f); }
    else { hwFarben(); hwMale(dt); return; }
    hwUeber_ = -1; if (!ui_.gedrueckt() || !ui_.ueber(FELD)) return; const vec2 m = (ui_.maus() - vec2(FELD)) / vec2(FELD.z, FELD.w); const float s = std::tan(glm::radians(WINKEL * .5f)) * hwAbstand_; const float px = (m.x * 2 - 1) * s, py = hwMitte_.y + (1 - m.y * 2) * s / std::cos(glm::radians(hwHoch_)); const float yy = py / std::max(.1f, topf_.hoch);
    if (hwWerkzeug_ == 0 && yy > -.12f && yy < 1.15f && std::abs(px) > .04f) {
        const float R = topf_.radius(clamp01(yy)); if (std::abs(std::abs(px) - R) < .42f || std::abs(px) < R) { const float a = glm::radians(-hwDreh_); const vec3 re(std::cos(a), 0, -std::sin(a)); const vec3 d = px > 0 ? re : -re; float w = std::atan2(d.z, d.x); if (w < 0) w += 2 * PI; topf_.druck(clamp01(yy), std::abs(px), hwScheibe_ ? -1.f : w, clamp01(dt * 3.2f)); if (hwScheibe_) topf_.glatt(dt * .5f); }
    } else if (hwWerkzeug_ == 1) topf_.bohre(dt); else if (hwWerkzeug_ == 2) topf_.glatt(dt * 9.f);
}
void App::toepfernFertig() {
    const int o = s_.tonOffen(); if (hwZeit_ < 4.f) { hinweis("Das ist noch ein Klumpen. Forme ihn erst."); return; } if (hwWerkzeug_ == 3 && !hwRoh_.g.strokes.empty()) { std::vector<Tupfer> f; const float da = hwRoh_.anteil(&f); s_.topfFertig(topf_, hwZeit_, da, f); } else { Malgeo m = topf_.roh(); for (auto& t : topf_.farbe) tupfe(m, t); std::vector<Tupfer> f; const float da = m.anteil(&f); s_.topfFertig(topf_, hwZeit_, da, f); } hwRoh_ = hwFrisch_ = {}; ton_.spiele(Klang::Freude); wechsel(Schirm::Welt);
    hinweis(o >= 0 ? std::string("Gebrannt. Bring das Stück zu ") + profil(topfWuensche()[size_t(o)].wer).name + "." : "Gebrannt. Das Stück steht auf dem Brett in der Werkstatt. In der Stadt zahlen sie am meisten dafür.", GELB); ereignisse();
}

// ---------------------------------------------------------------- Etwas bemalen, das jemandem gehoert
void App::starteBemalen(const std::string& ding) {
    hwDing_ = ding; hwTupfer_.clear(); hwGroesse_ = 1; schirm_ = Schirm::Bemalen; hwStart(ding_.rohbau(dingIndex(ding)), true); if (auto it = s_.sachen.find(ding); it != s_.sachen.end()) { hwTupfer_ = it->second; hwNeu(); }      // man malt da weiter, wo man war
    hwRot_ = gestellt(-18, 14); wechsel(Schirm::Bemalen);
}
void App::sBemalen(float dt) {
    const int di = dingIndex(hwDing_); ui_.papier({ 480, 60, 960, 940 }, vec3(.30f, .285f, .345f), 65, 14); ui_.papier({ 60, 70, 410, 890 }, DUNKEL, 63, 11); ui_.papier({ 1450, 70, 420, 890 }, DUNKEL, 64, 11); if (hwTex_) ui_.bild(hwTex_, FELD); ui_.text({ 100, 136 }, "Bemalen", 46, GELB); float y = 184; y += ui_.absatz({ 100, y }, std::string(di >= 0 ? dinge()[size_t(di)].name : "") + (partner_ > 0 ? std::string(". Für ") + profil(Wer(partner_)).name + "." : ""), 27, 330, partner_ > 0 ? Figuren::kreide(Wer(partner_)) : HELL) + 26;
    hwMalWerkzeug(y, 50); if (hwArt_ < 3) for (int i = 0; i < 3; i++) if (taste(GLFW_KEY_1 + i)) hwArt_ = i; ui_.absatz({ 100, 590 }, "Drehen: neben der Sache ziehen, oder rechte Maustaste. Näher ran: Mausrad.", 23, 330, MATT * 1.3f);
    if (ui_.knopf({ 100, 772, 340, 50 }, "Alles abwischen", 28, HELL) && !hwTupfer_.empty()) { hwTupfer_.clear(); hwSchritte_.clear(); hwNeu(); } if (ui_.knopf({ 100, 832, 340, 54 }, "Fertig", 34, GRUEN)) { bemalenFertig(); return; } if (ui_.knopf({ 100, 892, 340, 50 }, "Später", 28, MATT) || taste(GLFW_KEY_ESCAPE)) { s_.var.set("nochmal", 1); hwRoh_ = hwFrisch_ = {}; fertigAktion(0); return; }
    hwFarben(); hwMale(dt);
}
void App::bemalenFertig() {
    std::vector<Tupfer> f; const float da = hwRoh_.anteil(&f); if (da < .04f) { hinweis("Da ist noch fast keine Farbe drauf."); return; } s_.bemalt(hwDing_, hwTupfer_, da, f); ding_.bemale(r_, dingIndex(hwDing_), hwTupfer_); ton_.spiele(Klang::Farbe); hwRoh_ = hwFrisch_ = {}; fertigAktion(s_.var.get("sache_" + hwDing_) >= 2 ? 2 : 1);
}
void App::sachenNeu() { for (auto& d : dinge()) { auto it = s_.sachen.find(d.id); ding_.bemale(r_, dingIndex(d.id), it == s_.sachen.end() ? std::vector<Tupfer>{} : it->second); } for (auto& [i, g] : topfGeo_) r_.release(g); topfGeo_.clear(); }      // nach dem Laden

// ---------------------------------------------------------------- In der Welt
void App::topfZeichnen(const Topf& t, const mat4& m) { auto it = topfGeo_.find(t.id); if (it == topfGeo_.end()) { Geo g; t.geo(g); it = topfGeo_.emplace(t.id, r_.upload(g)).first; } r_.drawModel(it->second, &m, 1); }
unsigned App::topfBild(const Topf& t) {
    FrameInfo f; f.cam = { 0, 1.35f, 2.9f }; mat4 k(1); k[1][1] = -1; f.viewProj = k * glm::perspective(glm::radians(24.f), 1.f, .3f, 20.f) * glm::lookAt(f.cam, vec3(0, t.hoch * .45f, 0), vec3(0, 1, 0)); f.time = zeit_; f.jitter = .3f; f.fogDensity = 0; for (float& z : f.zoneFill) z = 1; f.ambTop = vec3(.64f); f.ambBottom = vec3(.38f, .34f, .42f); f.sunDir = glm::normalize(vec3(-.5f, .65f, .7f)); f.sunCol = vec3(.64f, .56f, .45f);
    if (hwTex_) r_.dropTexture(hwTex_); const mat4 m = glm::rotate(mat4(1), .5f * std::sin(zeit_ * .8f), vec3(0, 1, 0)); hwTex_ = r_.renderToTexture(f, 512, 512, [&] { topfZeichnen(t, m); }, true); return hwTex_;
}
void App::handwerkWelt(Raum bild, std::vector<Stroke>& dyn) {
    auto platz = [](vec3 p, float s, float dreh = 0) { return glm::scale(glm::rotate(glm::translate(mat4(1), p), glm::radians(dreh), vec3(0, 1, 0)), vec3(s)); }; auto ding = [&](const char* id, vec3 p, float g, float d = 0) { ding_.draw(r_, dingIndex(id), platz(p, g, d), dyn); };
    int brett = 0; for (auto& t : s_.toepfe) if (t.status == 2) { for (auto& w : topfWuensche()) if (int(w.wer) == t.fuer && w.raum == bild) topfZeichnen(t, platz(w.m, w.gross)); } else if (t.status == 0 && !s_.steht(t) && bild == Raum::Werkstatt && brett < 5) topfZeichnen(t, platz({ 285.30f + .40f * float(brett++), .64f, -2.57f }, .28f));
    if (bild == Raum::Werkstatt && !s_.var.get("juri_rad")) ding("fahrrad", { 288.05f, .30f, -2.2f }, .95f); if (bild == Raum::Strasse && s_.var.get("juri_rad") && std::abs(kam_.x + 29.f) < 20) ding("fahrrad", { -28.6f, 0, -2.35f }, .95f);
    auto hat = [&](const char* k) { return s_.sachen.count(k) != 0; }; if (bild == Raum::Kueche && hat("suppe")) ding("suppe", { 206.1f, .97f, -1.75f }, 1.1f); if (bild == Raum::Pforte && hat("kanne")) ding("kanne", { 324.2f, .97f, -2.0f }, 1.1f); if (bild == Raum::Waschraum && hat("kopfhoerer")) ding("kopfhoerer", { 243.6f, 1.14f, -2.2f }, 1.3f);
    // Kinder malen nach, was sie gut finden. Andere auch
    const Werk* best = nullptr; for (auto& b : s_.werke) if (!b.g.kopie && b.status != WerkStatus::Wand && (!best || b.g.wert > best->g.wert)) best = &b; if (!best) return; const float sv = std::clamp(best->seiten(), .5f, 2.f);
    auto nach = [&](vec3 m, float b, float schief) { const float h = b / sv, c = std::cos(schief), s = std::sin(schief); auto e = [&](float x, float y) { return m + vec3(x * c - y * s, x * s + y * c, 0); }; Rahmen r{}; r.normale = { 0, 0, 1 }; r.ecke[0] = e(b * .5f, h * .5f); r.ecke[1] = e(-b * .5f, h * .5f); r.ecke[2] = e(-b * .5f, -h * .5f); r.ecke[3] = e(b * .5f, -h * .5f); if (unsigned t = werkTextur(best->id)) r_.drawPicture(t, r.ecke, r.normale); };      // spiegelverkehrt: abgemalt von der falschen Seite
    if (bild == Raum::Strasse && s_.var.get("kiki_kopie") && std::abs(kam_.x - 72) < 18) { nach({ 72.6f, 1.55f, -2.92f }, .62f, .10f); for (float x : { -.20f, .22f }) dyn.push_back(makeStroke({ 72.6f + x, 1.84f, -2.88f }, { 72.6f + x + .03f, 1.85f, -2.88f }, { 72.6f + x + .07f, 1.83f, -2.88f }, .05f, { 0, 0, 1 }, hex(0xE8D8A0), .9f, x * 9, Kind::Line)); }
    if (bild == Raum::Stadt && s_.var.get("faelschung") && s_.var.get("faelscher") != 1) for (int i = 0; i < 3; i++) nach({ 587.55f + .62f * float(i), 2.10f - .10f * float(i % 2), -3.18f }, .50f, .03f * float(i - 1));
}

// ---------------------------------------------------------------- Fuer Testskripte
void App::topfDemo(int art) {      // 0 Napf, 1 Dose, 2 Vase, 3 Schale, 4 wild; ueber dieselben Griffe wie mit der Maus
    for (int n = 0; n < 260; n++) for (int i = 0; i <= 8; i++) { const float y = float(i) / 8.f; const float z = art == 0 ? .52f + .10f * y : art == 1 ? .27f : art == 2 ? (y < .5f ? .36f : .17f + .10f * std::abs(y - .8f)) : art == 3 ? .30f + .26f * y : .28f + .14f * std::sin(y * 12.f); topf_.druck(y, z, -1, .05f); }
    if (art == 4) topf_.druck(.5f, .12f, 1.2f, .8f); topf_.glatt(.4f); for (int i = 0; i < 100; i++) topf_.bohre(.016f); Rng r(uint32_t(art) + 3); static const uint32_t F[] = { 0x3E78D0, 0xF4C948, 0xF0ECE0, 0xE0563E }; for (int k = 0; k < 3; k++) for (int i = 0; i < 26; i++) { const float w = float(i) / 26.f * 2 * PI; topf_.farbe.push_back({ topf_.punkt(.22f + .26f * float(k) + .05f * std::sin(w * 5.f), w), .055f, hex(F[(k + art) % 4]) }); }
}
void App::maleDemo() {      // erst Teile fuellen, dann Kringel mit dem Pinsel, genau wie mit der Maus
    static const uint32_t F[] = { 0x2FA8B0, 0xF08A3C, 0xF4D048, 0xC84A8A, 0xF0ECE0 }; Rng r(8); if (hwRoh_.g.strokes.empty()) return; for (size_t i = 0; i < hwRoh_.namen.size(); i++) if (i % 4 != 3) hwTupf({ vec3(0), 0, hex(F[i % 5]), int(i) });
    std::vector<Stroke> s = hwRoh_.g.strokes; std::vector<uint8_t> t = hwRoh_.st; for (int i = 0; i < 40; i++) { const size_t k = size_t(r.i(int(s.size()))); if (t[k] != Malgeo::ZU) hwTupf({ s[k].b, hwMass_ * .035f, hex(F[(size_t(t[k] & 63) + 2) % 5]), t[k] & 63 }); }
}
