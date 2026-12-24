#include "ui/Wissen.h"
const char* zugWort(int z) { static const char* W[ZUG_ANZAHL] = { "dunkel", "hell", "bunt", "ruhig", "wild", "warm", "kalt", "detailreich", "leer", "flächig", "rot", "orange", "gelb", "grün", "blau", "violett", "symmetrisch", "kontrastreich" }; return z >= 0 && z < ZUG_ANZAHL ? W[z] : ""; }
const char* vertrauenWort(int v) { return v < -60 ? "Will dich nicht mehr sehen." : v < -10 ? "Ist sauer auf dich." : v < 8 ? "Ihr kennt euch kaum." : v < 25 ? "Grüßt dich." : v < 45 ? "Erzählt dir was." : v < 60 ? "Vertraut dir." : v < 85 ? "Ihr seid befreundet." : "Würde für dich lügen."; }
const char* zuFinden(Wer w) {
    switch (w) {
    case Wer::Brzoska: return "morgens und abends an ihrem Fenster im Mietshaus, nachmittags beim Werktor."; case Wer::Nilay: return "früh und ab dem Abend vor der Wäscherei. Mittags schläft sie."; case Wer::Tomek: return "auf dem Schrottplatz. Mittags sitzt er am Werktor, abends läuft er bis zum Bahnbogen.";
    case Wer::Wuttke: return "tagsüber vor Halle 9 am Kanal. Abends geht er die Straße ab."; case Wer::Kiki: return "mittags auf dem Geländer am Kanal, abends mit der Lampe unterwegs."; case Wer::Adomeit: return "am Pförtnerhaus beim Werktor, meistens mit Hund.";
    case Wer::Sandmann: return "tagsüber, aber nicht jeden Tag. Sie kommt von der Brücke."; case Wer::Juri: return "ab mittags auf der Straße, abends allein auf der Treppe vom Mietshaus."; default: return ""; }
}
std::vector<std::string> wissen(const Spiel& s, Wer w) {
    struct W { Wer wer; const char* wenn; const char* t; };
    static const W T[] = {
        { Wer::Brzoska, "brief_gelesen==1", "Sie weiß, was in dem Brief steht." }, { Wer::Brzoska, "brief_gelesen==2", "Du hast ihr über den Brief nicht die Wahrheit gesagt." }, { Wer::Brzoska, "haus_gerettet", "Das Haus bleibt stehen." }, { Wer::Brzoska, "adomeit_liebe", "Adomeit hat sie nie gefragt." },
        { Wer::Nilay, "nilay_geheimnis & !paar", "Sie mag Tomek. Sie kriegt es nicht über die Lippen." }, { Wer::Nilay, "paar==1", "Sie und Tomek. Endlich." }, { Wer::Nilay, "paar==2", "Das mit Tomek ist kaputt." },
        { Wer::Tomek, "tomek_schulden==1", "Schuldet Wuttke Geld." }, { Wer::Tomek, "tomek_schulden>=2", "Ist seine Schulden los." }, { Wer::Tomek, "wagen", "Hat dir seinen Wagen verkauft." },
        { Wer::Wuttke, "standgebuehr", "Für heute ist bezahlt, mit Quittung." }, { Wer::Kiki, "kiki_ertappt & !kiki_verraten", "Sie sprüht. Wuttke weiß es nicht." }, { Wer::Kiki, "kiki_verraten", "Du hast sie verpfiffen." },
        { Wer::Adomeit, "adomeit_liebe", "War früher in Helga Brzoska verliebt. Eigentlich immer noch." }, { Wer::Sandmann, "sandmann_plan", "Will das Mietshaus räumen lassen." }, { Wer::Juri, "juri_suppe", "Isst abends bei Frau Brzoska mit." },
    };
    std::vector<std::string> o; for (auto& x : T) if (x.wer == w && bedingung(x.wenn, s.var)) o.push_back(x.t);
    if (s.vertrauen(w) >= 20) { const Profil& p = profil(w); std::string gern, un; for (int r = 0; r < 2; r++) { int b = -1; for (int i = 0; i < ZUG_ANZAHL; i++) if (p.geschmack[size_t(i)] > .3f && gern.find(zugWort(i)) == std::string::npos && (b < 0 || p.geschmack[size_t(i)] > p.geschmack[size_t(b)])) b = i; if (b >= 0) gern += (gern.empty() ? "" : " und ") + std::string(zugWort(b)); } int m = 0; for (int i = 0; i < ZUG_ANZAHL; i++) if (p.geschmack[size_t(i)] < p.geschmack[size_t(m)]) m = i; if (!gern.empty()) o.push_back("Mag Bilder, wenn sie " + gern + " sind." + (p.geschmack[size_t(m)] < -.25f ? std::string(" Aber nicht ") + zugWort(m) + "." : "")); }
    for (int i = int(s.werke.size()) - 1, n = 0; i >= 0 && n < 2; i--) if (s.werke[size_t(i)].an == int(w)) { o.push_back("Hat „" + s.werke[size_t(i)].titel + "“ von dir."); n++; }
    return o;
}
std::vector<Beziehung> beziehungen(const Spiel& s) {
    std::vector<Beziehung> b; auto g = [&](const char* k) { return s.var.get(k); };
    if (g("nilay_geheimnis") || g("paar")) b.push_back({ int(Wer::Nilay), int(Wer::Tomek), g("paar") == 1 ? "ein Paar" : g("paar") == 2 ? "vorbei" : "verknallt", hex(0xE58AA0), g("paar") == 2 });
    if (g("tomek_schulden")) b.push_back({ int(Wer::Tomek), int(Wer::Wuttke), g("tomek_schulden") >= 2 ? "quitt" : "Schulden", hex(0xF4C948), g("tomek_schulden") >= 2 });
    if (s.kennt(Wer::Wuttke) && s.kennt(Wer::Kiki)) b.push_back({ int(Wer::Wuttke), int(Wer::Kiki), "Onkel und Nichte", hex(0x7FB65A), false });
    if (g("sandmann_plan") || g("brief_gelesen")) b.push_back({ int(Wer::Sandmann), int(Wer::Brzoska), g("haus_gerettet") ? "Haus gerettet" : "Kündigung", hex(0xF06A55), g("haus_gerettet") != 0 });
    if (g("adomeit_liebe")) b.push_back({ int(Wer::Adomeit), int(Wer::Brzoska), "heimlich", hex(0xA97FD6), false }); if (g("juri_suppe")) b.push_back({ int(Wer::Juri), int(Wer::Brzoska), "Suppe", hex(0xF08A3C), false });
    return b;
}
