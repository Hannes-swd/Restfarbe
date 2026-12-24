#include "game/Spiel.h"
#include <cstdlib>

static std::array<float, ZUG_ANZAHL> mag(std::initializer_list<std::pair<Zug, float>> l) {
    std::array<float, ZUG_ANZAHL> a{}; for (auto& [z, w] : l) a[size_t(z)] = w; return a;
}

const Profil& profil(Wer w) {
    static const std::vector<Profil> P = {
        { Wer::Ich, "ich", "Du", "", {}, 0, 1.f, 1.9f, 0.f, -1 },
        { Wer::Brzoska, "brzoska", "Helga Brzoska", "31 Jahre Halle Rot, wohnt am Fenster.",
          mag({ {Z_rot, .9f}, {Z_warm, .6f}, {Z_orange, .3f}, {Z_ruhig, .35f}, {Z_flaechig, .3f}, {Z_kontrast, .3f}, {Z_wild, -.4f}, {Z_kalt, -.35f}, {Z_leer, -.3f} }), 320, .85f, .75f, 1.0f, -1, 1, 205.5f, Tun::Arbeiten },
        { Wer::Nilay, "nilay", "Nilay Aksoy", "Nachtschicht in der Wäscherei.",
          mag({ {Z_blau, .7f}, {Z_wild, .55f}, {Z_bunt, .5f}, {Z_kontrast, .3f}, {Z_violett, .2f}, {Z_leer, -.4f}, {Z_symmetrie, -.3f} }), 1500, .75f, 1.55f, 1.2f, 1, 2, 246.f, Tun::Arbeiten },
        { Wer::Tomek, "tomek", "Tomek Zieliński", "Schrott, Türklinken, wenig Worte.",
          mag({ {Z_gelb, .6f}, {Z_leer, .45f}, {Z_ruhig, .55f}, {Z_orange, .3f}, {Z_flaechig, .35f}, {Z_bunt, -.35f}, {Z_wild, -.3f} }), 1400, .9f, 1.15f, 1.0f, 2, 3, 286.f, Tun::Arbeiten },
        { Wer::Wuttke, "wuttke", "Dennis Wuttke", "Chef der Nachtschicht. Schreibt Quittungen.",
          mag({ {Z_symmetrie, .7f}, {Z_detail, .55f}, {Z_dunkel, .4f}, {Z_kontrast, .35f}, {Z_wild, -.7f}, {Z_leer, -.3f}, {Z_bunt, -.2f} }), 2200, .55f, 1.25f, 1.3f, 4, 7, 446.f, Tun::Stehen },
        { Wer::Kiki, "kiki", "Kiki", "Wuttkes Nichte, trägt die Lampe.",
          mag({ {Z_wild, .8f}, {Z_bunt, .5f}, {Z_gruen, .55f}, {Z_kontrast, .4f}, {Z_ruhig, -.45f}, {Z_symmetrie, -.45f} }), 800, .6f, 1.7f, 1.4f, 4, 7, 450.f, Tun::Zeichnen },
        { Wer::Adomeit, "adomeit", "Heinz Adomeit", "Bewacht ein leeres Werk, mit Hund.",
          mag({ {Z_detail, .7f}, {Z_violett, .6f}, {Z_ruhig, .4f}, {Z_symmetrie, .3f}, {Z_dunkel, .2f}, {Z_wild, -.5f}, {Z_leer, -.35f} }), 1100, .8f, 1.0f, 1.0f, 3, 4, 324.6f, Tun::Stehen },
        { Wer::Sandmann, "sandmann", "Dr. Valerie Sandmann", "Kauft Hallen, Häuser und Bilder.",
          mag({ {Z_leer, .55f}, {Z_kontrast, .6f}, {Z_flaechig, .45f}, {Z_hell, .3f}, {Z_detail, .25f}, {Z_bunt, -.35f}, {Z_warm, -.1f} }), 14000, .5f, 1.45f, 3.0f, 5 },
        { Wer::Juri, "juri", "Juri", "Neun Jahre alt und ehrlich.",
          mag({ {Z_bunt, .85f}, {Z_detail, .4f}, {Z_gelb, .3f}, {Z_gruen, .3f}, {Z_wild, .3f}, {Z_leer, -.6f}, {Z_dunkel, -.4f} }), 70, .9f, 1.6f, 1.1f, 6, 1, 207.6f, Tun::Stehen },
        { Wer::Hund, "hund", "Sicherung", "Adomeits Hund.", {}, 0, 1.f, 1.2f, 0.f, -1 },
        { Wer::Vogt, "vogt", "Benedikt Vogt", "Räumt nachts die Schaufenster vom Kaufhaus um.",
          mag({ {Z_hell, .7f}, {Z_leer, .5f}, {Z_symmetrie, .45f}, {Z_ruhig, .35f}, {Z_wild, -.5f}, {Z_dunkel, -.45f} }), 5200, .8f, 1.2f, 2.0f, -1, 10, 566.f, Tun::Stehen },
        { Wer::Quint, "quint", "Marlies Quint", "Fährt die Linie 4 und hat zwölf Minuten Pause.",
          mag({ {Z_orange, .65f}, {Z_wild, .5f}, {Z_bunt, .45f}, {Z_warm, .3f}, {Z_leer, -.4f}, {Z_kalt, -.35f} }), 3000, .85f, 1.5f, 1.5f, -1, 10, 577.f, Tun::Stehen },
        { Wer::Pohl, "pohl", "Emil Pohl", "Der Kopierladen am Platz. Redet leise.",
          mag({ {Z_detail, .8f}, {Z_kontrast, .5f}, {Z_dunkel, .35f}, {Z_flaechig, -.35f}, {Z_leer, -.4f} }), 2400, .75f, 1.0f, 1.2f, -1, 10, 588.f, Tun::Arbeiten },
        { Wer::Mara, "mara", "Mara Dietz", "Malt fünf Bilder am Tag und verkauft sie alle.",
          mag({ {Z_flaechig, .7f}, {Z_rot, .5f}, {Z_kontrast, .5f}, {Z_detail, -.35f}, {Z_ruhig, -.2f} }), 1500, .7f, 1.7f, 1.4f, -1, 10, 594.f, Tun::Zeichnen },
        { Wer::Ehmke, "ehmke", "Gisela Ehmke", "Ihr gehört das Kaufhaus. Sie fährt selbst den Aufzug.",
          mag({ {Z_warm, .6f}, {Z_gelb, .5f}, {Z_symmetrie, .4f}, {Z_detail, .3f}, {Z_wild, -.35f}, {Z_kalt, -.3f} }), 2600, .85f, .95f, 1.8f, -1, 11, 651.f, Tun::Stehen },
        { Wer::Zaehler, "zaehler", "Der Laternenzähler", "Zählt jede Nacht alle Laternen.", {}, 0, 1.f, .8f, 0.f, -1 },
        { Wer::Kaefig, "kaefig", "Die Frau mit dem Käfig", "Trägt ein Licht im Vogelkäfig.", {}, 0, 1.f, .6f, 0.f, -1 },
        { Wer::Mantel, "mantel", "Der sehr große Mann", "Sagt, er sei ein ganz normaler Mann.", {}, 0, 1.f, .7f, 0.f, -1 },
    };
    return P[size_t(w)];
}

Wer werVonId(const std::string& id) {
    for (int i = 0; i < WER_ANZAHL; i++) if (id == profil(Wer(i)).id) return Wer(i);
    return Wer::ANZAHL;
}

// Fester Tagesablauf. Wer einen Ort kennt, weiss, wann man wen trifft.
static std::vector<Station> grundplan(Wer w, int tag, const Variablen& v);
std::vector<Station> tagesplan(Wer w, int tag, const Variablen& v) { auto p = grundplan(w, tag, v); lebenPlan(w, v, p); return p; }
static std::vector<Station> grundplan(Wer w, int tag, const Variablen& v) {
    using T = Tun;
    switch (w) {
    case Wer::Brzoska:
        if (v.get("brzoska_ausgezogen")) return { { 25, -27, -3, T::Stehen, 0, true, 0 } };
        return { { 9.0f, -24, -3.53f, T::Stehen, 0, false, 1.32f }, { 10.8f, -27.5f, -1.5f, T::Arbeiten, 20, false, 0 }, { 14.0f, -24, -3.53f, T::Stehen, 0, false, 1.32f },
                 { 14.8f, 14.5f, -1.2f, T::Stehen, 20, false, 0 }, { 15.8f, -40.5f, -.9f, T::Betrachten, -40, false, 0 }, { 18.2f, -27, -3, T::Stehen, 0, true, 0 }, { 20.8f, -24, -3.53f, T::Stehen, 0, false, 1.32f }, { 25, -27, -3, T::Stehen, 0, true, 0 } };
    case Wer::Nilay:
        return { { 9.8f, -4.2f, -1.4f, T::Arbeiten, 30, false, 0 }, { 14.6f, -5, -3, T::Stehen, 0, true, 0 }, { 16.2f, tag % 2 ? 36.5f : 18.5f, -1.0f, T::Stehen, tag % 2 ? 70.f : -30.f, false, 0 },
                 { 17.4f, -42.5f, -.6f, T::Stehen, -30, false, 0 }, { 21.5f, -3.4f, -1.5f, T::Arbeiten, 20, false, 0 }, { 25, -5, -3, T::Stehen, 0, true, 0 } };
    case Wer::Tomek:
        if (v.get("tomek_weg")) return { { 25, 41, -3, T::Stehen, 0, true, 0 } };
        return { { 12.0f, 41.5f, -1.3f, T::Arbeiten, 40, false, 0 }, { 13.2f, 18.8f, -1.2f, T::Sitzen, 10, false, 0 }, { 17.5f, 43, -1.4f, T::Arbeiten, -30, false, 0 },
                 { 18.6f, -41, -.4f, T::Betrachten, -40, false, 0 }, { 19.4f, -9, -1.0f, T::Stehen, 30, false, 0 }, { 20.4f, 40.2f, -1.2f, T::Stehen, 20, false, 0 }, { 25, 41, -3, T::Stehen, 0, true, 0 } };
    case Wer::Wuttke:
        return { { 17.0f, 66, -1.4f, T::Arbeiten, 10, false, 0 }, { 19.0f, -46, .2f, T::Stehen, -80, false, 0 }, { 20.8f, 70, .2f, T::Stehen, 80, false, 0 }, { 22.7f, -46, .2f, T::Stehen, -80, false, 0 }, { 25, 67, -3, T::Stehen, 0, true, 0 } };
    case Wer::Kiki:
        return { { 11.0f, 67, -3, T::Stehen, 0, true, 0 }, { 15.0f, 71, -1.5f, T::Sitzen, 15, false, 0 }, { 16.8f, 20.5f, -.9f, T::Stehen, -20, false, 0 }, { 19.0f, -41, -.8f, T::Stehen, -80, false, 0 }, { 20.8f, 65, -.8f, T::Stehen, 80, false, 0 },
                 { 22.7f, v.get("kiki_ertappt") ? 75.f : -41.f, v.get("kiki_ertappt") ? -1.6f : -.8f, v.get("kiki_ertappt") ? T::Zeichnen : T::Stehen, v.get("kiki_ertappt") ? 180.f : -80.f, false, 0 }, { 23.6f, 75, -1.1f, T::Zeichnen, 180, false, 0 }, { 25, 67, -3, T::Stehen, 0, true, 0 } };
    case Wer::Adomeit:
        return { { 8.5f, 23, -1.4f, T::Stehen, 0, false, 0 }, { 10.0f, 31, -1.0f, T::Stehen, 40, false, 0 }, { 12.5f, 22, -1.3f, T::Sitzen, 0, false, 0 }, { 14.0f, -20, -.9f, T::Stehen, -30, false, 0 },
                 { 17.0f, 23, -1.4f, T::Stehen, 0, false, 0 }, { 18.5f, 8, -.9f, T::Stehen, -40, false, 0 }, { 20.8f, 24, -1.1f, T::Stehen, 10, false, 0 }, { 25, 23, -3, T::Stehen, 0, true, 0 } };
    case Wer::Sandmann:
        if (tag < 2 || (tag % 2 == 1 && tag < 6)) return { { 25, 95, -1, T::Stehen, 0, true, 0 } };
        return { { 9.8f, 95, -1, T::Stehen, 0, true, 0 }, { 11.0f, 63, -.9f, T::Betrachten, 160, false, 0 }, { 12.6f, 19.5f, -.7f, T::Betrachten, 170, false, 0 }, { 14.0f, -30, -.6f, T::Betrachten, 170, false, 0 },
                 { 15.2f, -42.8f, -.5f, T::Stehen, -30, false, 0 }, { 17.0f, 84, -.8f, T::Stehen, 60, false, 0 }, { 25, 95, -1, T::Stehen, 0, true, 0 } };
    case Wer::Juri:
        return { { 7.8f, 85, -.8f, T::Gehen, 80, false, 0 }, { 13.0f, 95, -1, T::Stehen, 0, true, 0 }, { 14.2f, 37.5f, -.8f, T::Betrachten, 60, false, 0 }, { 15.8f, -42, -.4f, T::Stehen, -40, false, 0 },
                 { 17.0f, 9.5f, -.7f, T::Stehen, 20, false, 0 }, { 19.6f, -29.2f, -1.1f, T::Sitzen, 15, false, 0 }, { 25, -27, -3, T::Stehen, 0, true, 0 } };
    default: return { { 25, 0, 0, T::Stehen, 0, true, 0 } };
    }
}

float gefallen(const Profil& p, const Gutachten& g) {
    float s = 0;
    for (size_t i = 0; i < ZUG_ANZAHL; i++) {
        float w = p.geschmack[i]; if (w == 0) continue;
        s += w > 0 ? w * (g.zug[i] - 0.28f) * 1.5f : w * std::max(0.f, g.zug[i] - 0.35f) * 1.4f;
    }
    s += (g.koennen - 45.f) / (g.koennen < 45.f ? 260.f : 160.f);
    if (g.faul || g.leer) s -= 0.8f;
    if (g.gekritzel) s -= p.geschmack[Z_wild] > .5f ? 0.15f : 0.45f;
    return std::clamp(s, -1.f, 1.f);
}

std::vector<Wunsch> leseWuensche(const std::string& roh, std::string* beschreibung) {
    std::vector<Wunsch> out; size_t bar = roh.find('|');
    if (beschreibung) { *beschreibung = bar == std::string::npos ? "" : roh.substr(bar + 1); while (!beschreibung->empty() && beschreibung->front() == ' ') beschreibung->erase(0, 1); }
    std::string t = roh.substr(0, bar); size_t i = 0;
    while (i < t.size()) {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t')) i++;
        size_t e = t.find_first_of(" \t", i); if (e == std::string::npos) e = t.size();
        std::string w = t.substr(i, e - i); i = e;
        size_t op = w.find_first_of("<>"); if (op == std::string::npos) continue;
        Wunsch x; x.zug = zugIndex(w.substr(0, op)); x.nicht = w[op] == '<';
        size_t num = op + 1; if (num < w.size() && w[num] == '=') num++;
        x.min = float(std::atof(w.c_str() + num)); if (x.zug >= 0) out.push_back(x);
    }
    return out;
}
