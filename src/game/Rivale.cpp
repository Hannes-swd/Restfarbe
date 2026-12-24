// Mara malt fuenf Bilder am Tag und verkauft sie alle. Manchmal steht ihr Stand in Unterwerk und nimmt dir Kundschaft weg.
// mara: 0 unbekannt, 1 Konkurrenz, 2 ihr arbeitet zusammen, 3 Streit
#include "game/Spiel.h"
static constexpr float STAND_X = -11.5f;

bool Spiel::maraTag() const {
    const int ab = var.get("mara_ab"); if (!ab || tag < ab || kapitel() >= 10) return false; if (tag == ab) return true; return hashU(seed_ * 13u + uint32_t(tag) * 677u) % (var.get("mara") == 3 ? 2u : 3u) == 0;
}
bool Spiel::maraDa() const { return maraTag() && stunde >= 9.5f && stunde < 17.5f && regen < .55f; }
float Spiel::maraStandX() const { const Person& p = leute[int(Wer::Mara)]; return p.da && !p.raum && std::abs(p.pos.x - STAND_X - 1.8f) < 1.6f ? STAND_X : -999.f; }
void Spiel::maraStrasse(Person& p, float dt) {
    const float x = STAND_X + 1.8f; const bool seh = p.da && !p.raum && zuSehen(p, p.pos.x);
    if (p.raum || !p.da) { p.raum = 0; p.da = true; p.gang = -1; const bool dort = raum() == Raum::Strasse && std::abs(ich.pos.x - x) < 13.f; p.pos = { dort ? ich.pos.x + 14.f : x, 0, -.8f }; return; }
    if (std::abs(p.pos.x - x) > (p.tun == Tun::Gehen ? .1f : 1.2f)) { if (seh || (raum() == Raum::Strasse && std::abs(ich.pos.x - x) < 14.f)) geheZu(p, x, -.8f, profil(Wer::Mara).tempo, dt); else p.pos.x = x; } else { p.tun = std::abs(ich.pos.x - p.pos.x) < 2.4f && raum() == Raum::Strasse ? Tun::Stehen : Tun::Arbeiten; p.yaw = approach(p.yaw, 25, 5, dt); }
}
bool Spiel::zuMara(Person& p) {      // jemand wollte zu dir und geht dann doch zu ihr
    if (maraStandX() < -900 || var.get("mara") == 2 || raum() != Raum::Strasse || !rng_.chance(var.get("mara") == 3 ? .45f : .30f)) return false;
    static const char* S[] = { "", "Bei der Roten kostet eins vier Euro. Ich guck nur!", "Die da drüben hat Rabattschilder! Sorry!", "Ich geh mal eben zu der mit dem Schild.", "Ich prüfe den anderen Stand. Dienstlich.", "Fünf Bilder am Tag? Das muss ich sehen.", "Verzeihung. Sicherung zieht zu dem anderen Stand.", "Vier Euro? Ich nehme drei Stück. Für die Flure.", "Da drüben ist alles rot! Bis gleich!" };
    const int i = int(&p - leute); if (i < 1 || i > 8) return false; if (p.raum) { p.pos = { raumInfo(Raum(p.raum)).strasseX, 0, -1.1f }; p.raum = 0; } p.beiMara = 22; p.blase = S[i]; p.blaseZeit = 5; var.add("mara_weg", 1); return true;
}
bool Spiel::maraKunde(Person& p, float dt) {
    if (p.beiMara <= 0) return false; p.beiMara -= dt; if (maraStandX() < -900 || p.raum || !p.da) { p.beiMara = 0; return false; } const float x = STAND_X - .6f + .5f * float((&p - leute) % 4);
    if (std::abs(p.pos.x - x) > .15f) { geheZu(p, x, -.1f, profil(Wer(&p - leute)).tempo * 1.2f, dt); if (std::abs(p.pos.x - ich.pos.x) > 14.f) p.pos.x = x; if (std::abs(p.pos.x - x) > .15f) p.beiMara = std::max(p.beiMara, 5.f); } else { p.tun = Tun::Betrachten; p.yaw = approach(p.yaw, 165, 5, dt); }
    return true;
}
void Spiel::rivaleMorgen() {
    if (!var.get("mara_ab") && kapitel() >= 4 && wagen && tag >= 5) var.set("mara_ab", tag + 1);
    if (const int w = var.get("mara_wette"); w > 0 && w < tag) {      // gestern wurde gewettet
        const int du = std::max(0, var.get("verkauft") - var.get("mara_start")), sie = 1 + int(hashU(seed_ * 5u + uint32_t(w) * 91u) % 3u) + std::min(2, var.get("mara_weg")); var.set("mara_wette", -1); const std::string zahl = " Du: " + std::to_string(du) + ", Mara: " + std::to_string(sie) + ".";
        if (du > sie) { gib(2000); var.set("mara_sieg", 1); post.push_back("Wette gewonnen!" + zahl + " In deiner Mütze liegen 20 €."); } else if (du == sie) { var.set("mara_sieg", 0); post.push_back("Die Wette steht unentschieden." + zahl); } else { const int c = std::min(cent, 2000); if (c) kaufe(c); var.set("mara_sieg", -1); post.push_back("Wette verloren." + zahl + " Das kostet dich 20 €."); }
    }
    if (var.get("mara") == 2 && var.get("mara_tag") < tag) { const int c = 200 + 50 * int(hashU(seed_ + uint32_t(tag) * 53u) % 9u); gib(c); post.push_back("Mara hat gestern Drucke von dir mitverkauft: " + [&] { char b[24]; std::snprintf(b, 24, "%d,%02d €", c / 100, c % 100); return std::string(b); }() + "."); }
    var.set("mara_weg", 0); if (var.get("kh") == 6 && leihZahl(Wer::Ehmke)) { holeLeihbilder(Wer::Ehmke); post.push_back("Das Kaufhaus ist zu. Deine Leihbilder sind wieder da."); }
    if (var.get("kh") == 5) { gib(400); ruf = std::min(100.f, ruf + .2f); post.push_back("Im Kaufhaus Ehmke waren Leute, die nur schauen wollten. Dein Anteil: 4 €."); }
    int pj = 0; for (auto& p : projekte()) pj += var.get(std::string("pj_") + p.id) != 0; if (var.get("pj_werkstatt")) { gib(300); post.push_back("In der offenen Werkstatt haben Leute gemalt. Für dich: 3 €."); } (void)pj;
}

// ---------------------------------------------------------------- Grosse Sachen fuers Viertel: hier hat das Geld spaeter seinen Sinn
const std::vector<Projekt>& projekte() {
    static const std::vector<Projekt> P = {
        { "lampen", "Vier Lampen, die keiner klaut", "Die Straße hat dunkle Ecken. Nilay geht nachts mit dem Schlüssel in der Faust nach Hause. Vier Laternen in vier Kreidefarben.", "Nachts ist die Straße heller.", 18000, 4, -14.6f, Wer::Nilay },
        { "wippe", "Eine Wippe für Juri", "Juri wippt auf einem Brett über einem Eimer. Tomek hat zwei Federn aus einem Lastwagen. Fehlen noch Holz, Farbe und jemand, der zahlt.", "Juri hat einen Platz für zwei.", 26000, 5, 55.2f, Wer::Juri },
        { "uhr", "Die Werksuhr geht wieder", "Seit der letzten Schicht steht sie auf zehn vor sechs. Herr Adomeit schaut trotzdem jeden Tag hin.", "Eine große Uhr zeigt die echte Zeit.", 38000, 6, 7.4f, Wer::Adomeit },
        { "werkstatt", "Halle Rot: offene Werkstatt", "Tische, Licht und Papier für alle, die sich keins leisten können. Mit Schild über dem Tor.", "Jeden Morgen 3 € und mehr Leute, die dich kennen.", 65000, 8, 21.2f, Wer::Kiki },
    };
    return P;
}
bool Spiel::projektBauen(int i) {
    const Projekt& p = projekte()[size_t(i)]; const std::string k = std::string("pj_") + p.id; if (var.get(k) || kapitel() < p.ab || !kaufe(p.preis)) return false; var.set(k, tag); var.add("pj_zahl", 1); erlebnis("projekt", 0, p.name); ruf = std::min(100.f, ruf + 5.f);
    for (int w = 1; w <= int(Wer::Juri); w++) if (kennt(Wer(w)) && !gegangen(Wer(w))) vertrauenPlus(Wer(w), Wer(w) == p.wer ? 14 : 4); setzeVars(); return true;
}
