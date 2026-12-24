// Das Tagebuch: abends stehen ein paar Saetze ueber den Tag da. Gesammelt wird tagsueber in heute_.
#include "game/Spiel.h"

void Spiel::erlebnis(const char* was, int zahl, const std::string& text) {
    if (erlebt_.size() > 40) return; for (auto& e : erlebt_) if (e.was == was && e.zahl == zahl && e.text == text) return; erlebt_.push_back({ was, zahl, text });
}
static std::string euro(int c) { char b[24]; std::snprintf(b, sizeof b, c % 100 ? "%d,%02d €" : "%d €", c / 100, c % 100); return b; }
static std::string namen(const std::vector<int>& w) { std::string s; for (size_t i = 0; i < w.size(); i++) s += (i ? i + 1 == w.size() ? " und " : ", " : "") + std::string(profil(Wer(w[i])).name); return s; }

void Spiel::schreibeTagebuch() {
    Rng r(seed_ * 41u + uint32_t(tag) * 1931u); std::vector<std::pair<int, std::string>> z; auto sag = [&](int wichtig, std::vector<std::string> v) { z.push_back({ wichtig, v[size_t(r.i(int(v.size())))] }); };
    int bild = 0, geld = 0, zahl = 0; std::vector<int> geredet, gekauft; std::string titel;
    for (auto& e : erlebt_) {
        const std::string n = e.zahl > 0 && e.zahl < WER_ANZAHL ? profil(Wer(e.zahl)).name : "";
        if (e.was == "rede" && std::find(geredet.begin(), geredet.end(), e.zahl) == geredet.end()) geredet.push_back(e.zahl);
        else if (e.was == "verkauf") { if (const Werk* b = werk(e.zahl)) { geld += b->preisCent; zahl++; titel = b->titel; if (!bild) bild = b->id; if (std::find(gekauft.begin(), gekauft.end(), b->an) == gekauft.end() && b->an > 0) gekauft.push_back(b->an); } }
        else if (e.was == "bild") { bild = e.zahl; }
        else if (e.was == "zeit") sag(9, { "Ich habe lange mit " + n + " dagesessen. Keiner wollte etwas vom anderen. Das war gut.", n + " hat mir etwas erzählt, das ich nicht vergessen will.", "Eine Stunde mit " + n + ". Am Ende war es kälter, aber ich bin trotzdem geblieben." });
        else if (e.was == "spruehen") { bild = e.zahl; sag(8, { "Ich habe an eine Wand gesprüht. Meine Finger riechen immer noch danach.", "Nachts an der Wand. Ich habe jedes Geräusch gehört, sogar meine eigene Jacke.", "Morgen laufen alle an meinem Bild vorbei, und ich tue so, als wüsste ich nichts." }); }
        else if (e.was == "erwischt") sag(8, { "Wuttke hat mich an der Wand erwischt. Seine Lampe ist heller als die Sonne.", "Heute war ich zu langsam beim Ducken." });
        else if (e.was == "wand") { bild = e.zahl; sag(8, { "Ich habe etwas bemalt, das jemandem gehört. Morgen steht es immer noch da.", "Farbe auf etwas Echtem ist anders als auf Papier. Man kann sie nicht einpacken." }); }
        else if (e.was == "collage") { bild = e.zahl; sag(6, { "An meinen Händen klebt noch Kleber. An der Tür jetzt auch.", "Ich habe Fotos zerschnitten. Aus den Resten ist etwas geworden." }); }
        else if (e.was == "kapitel") sag(10, { "Heute hat etwas Neues angefangen. Ich habe es aufgeschrieben: „" + e.text + "“." });
        else if (e.was == "besuch") sag(8, { n + " war bei mir im Atelier. Ich habe vorher noch schnell die Tassen versteckt.", n + " stand vor meiner Wand und hat alles angeschaut. Ich wusste nicht, wohin mit den Händen." });
        else if (e.was == "ausstellung") sag(11, { "Meine eigene Ausstellung. „" + e.text + "“ stand an der Tür, mit meinem Namen darunter.", "Heute hingen meine Bilder, und Leute sind nur deshalb gekommen. Thema: „" + e.text + "“." });
        else if (e.was == "lehren") sag(8, { "Ich habe " + n + " etwas beigebracht. Dabei habe ich gemerkt, dass ich es selbst kann.", n + " hat neben mir gemalt. Ab und zu haben wir gleich lange geschwiegen." });
        else if (e.was == "rivale") sag(7, { "Mara hängt jetzt auch Bilder auf. Ich habe so getan, als würde ich nicht hinschauen.", "Ich habe Maras Bilder gesehen. Sie sind gut. Das ärgert mich, und dann male ich besser." });
        else if (e.was == "projekt") sag(10, { "Ich habe für das Viertel bezahlt: " + e.text + ". Mein Beutel ist leicht, ich auch.", e.text + ". Das bleibt, auch wenn meine Bilder längst weg sind." });
        else if (e.was == "stadt") sag(5, { "Ich war in der Innenstadt. Dort schaut keiner nach oben.", "Über die Brücke und zurück. Drüben riecht es nach Kaffee und nach Eile." });
    }
    if (zahl) { const std::string wer = gekauft.empty() ? "jemand" : namen(gekauft); if (zahl == 1) sag(6, { wer + " hat „" + titel + "“ mitgenommen, für " + euro(geld) + ". Der Platz an der Wand sieht jetzt leer aus.", "„" + titel + "“ ist verkauft. " + euro(geld) + ". Ich hoffe, es hängt nicht im Flur." }); else sag(6, { std::to_string(zahl) + " Bilder verkauft, zusammen " + euro(geld) + ". " + wer + (gekauft.size() > 1 ? " haben gekauft." : " hat gekauft."), euro(geld) + " an einem Tag. Ich habe es zweimal gezählt." }); }
    if (!geredet.empty()) { if (geredet.size() > 3) geredet.resize(3); sag(geredet.size() > 1 ? 4 : 3, { "Geredet mit " + namen(geredet) + ".", "Ich habe " + namen(geredet) + " getroffen und mehr zugehört als geredet." }); }
    if (hunger >= 2) sag(7, { "Ich habe wieder nichts Richtiges gegessen. Nachts hört man das." }); if (tagesArt() == 2) sag(2, { "Es hat geregnet. Auf nassem Papier sieht alles traurig aus." });
    if (winter()) sag(2, { "Der Schnee macht die Straße leise." });
    if (z.empty()) sag(1, { "Heute ist nichts passiert. Ich schreibe es trotzdem auf.", "Ein leerer Tag. Auf einem leeren Blatt fange ich sonst auch an.", "Ich bin die Straße einmal hoch und einmal runter gelaufen. Mehr war nicht." });
    std::stable_sort(z.begin(), z.end(), [](auto& a, auto& b) { return a.first > b.first; }); std::string t; for (size_t i = 0; i < std::min<size_t>(3, z.size()); i++) t += (i ? " " : "") + z[i].second;
    if (!werk(bild)) bild = 0; tagebuch.push_back({ tag, bild, t }); if (tagebuch.size() > 80) tagebuch.erase(tagebuch.begin()); erlebt_.clear();
}
