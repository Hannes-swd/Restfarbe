// Die Leute leben auch, wenn niemand hinschaut: Streit, Versoehnung, Verliebtsein. Und Gespraeche, die daraus entstehen.
#include "game/Spiel.h"

static std::string id(Wer w) { return profil(w).id; }
const std::vector<Paar>& paare() {      // bz_<nr>: 1 es ist etwas los, 2 gut ausgegangen, 3 schlecht ausgegangen. bz_h_<nr>: hast du geholfen (+) oder gestoert (-)
    static const std::vector<Paar> P = {
        { Wer::Wuttke, Wer::Kiki, false, "Streit", "wieder gut", "reden nicht mehr" }, { Wer::Adomeit, Wer::Brzoska, false, "Streit", "sitzen zusammen", "reden nicht mehr" },
        { Wer::Wuttke, Wer::Sandmann, true, "schauen sich an", "ein Paar", "vorbei" }, { Wer::Tomek, Wer::Juri, true, "Juri schaut zu", "Meister und Lehrling", "verkracht" }, { Wer::Vogt, Wer::Quint, true, "schauen sich an", "ein Paar", "vorbei" } };
    return P;
}
int Spiel::paarStand(int i) const { return var.get("bz_" + std::to_string(i)); }
void Spiel::lebenMorgen() {
    const auto& P = paare(); int laeuft = -1; for (int i = 0; i < int(P.size()); i++) if (paarStand(i) == 1) laeuft = i;
    if (laeuft >= 0) {
        const std::string n = std::to_string(laeuft); const uint32_t h = hashU(seed_ * 19u + uint32_t(laeuft) * 71u + uint32_t(var.get("runde"))); if (tag - var.get("bz_tag_" + n) < 4 + int(h % 2u)) return;
        const int hilf = var.get("bz_h_" + n); var.set("bz_" + n, hilf > 0 ? 2 : hilf < 0 ? 3 : (h >> 4) % 5u < 3u ? 2 : 3); var.set("bz_tag_" + n, tag); return;
    }
    if (tag < 5 || tag - var.get("bz_letzt") < 2) return;
    const int ab = int(hashU(seed_ * 5u + 3u) % 5u); for (int k = 0; k < 5; k++) {      // jeder Durchgang beginnt mit jemand anderem
        const int i = (ab + k * 2) % 5; const Paar& p = P[size_t(i)]; if (paarStand(i) || !kennt(p.a) || !kennt(p.b) || gegangen(p.a) || gegangen(p.b)) continue; if (i == 2 && tag < 9) continue; if (i == 3 && !var.get("juri_rad") && tag < 10) continue;
        const std::string n = std::to_string(i); var.set("bz_" + n, 1); var.set("bz_tag_" + n, tag); var.set("bz_letzt", tag); return;
    }
}
// Wer sich streitet oder mag, steht woanders als sonst. Fuegt ein Zeitfenster in den Tag ein
static void einschub(std::vector<Station>& p, float von, Station s) {
    std::vector<Station> n; float a = 0; bool drin = false; for (auto& q : p) { if (a < von) { Station k = q; k.bis = std::min(q.bis, von); if (k.bis > a) n.push_back(k); } if (!drin && q.bis > von) { n.push_back(s); drin = true; } if (q.bis > s.bis) n.push_back(q); a = q.bis; } p = n;
}
void lebenPlan(Wer w, const Variablen& v, std::vector<Station>& p) {
    using T = Tun; auto s = [&](int i) { return v.get("bz_" + std::to_string(i)); };
    if (w == Wer::Kiki) { if (s(0) == 1 || s(0) == 3) einschub(p, 17.0f, { 20.6f, -30.8f, -1.1f, T::Sitzen, 30, false, 0 }); if (s(0) == 2) einschub(p, 14.0f, { 15.4f, 71.f, -1.5f, T::Sitzen, 40, false, 0 }); }
    if (w == Wer::Wuttke) { if (s(0) == 2) einschub(p, 14.0f, { 15.4f, 72.3f, -1.5f, T::Sitzen, -40, false, 0 }); if (s(2) == 1) einschub(p, 9.8f, { 11.0f, 60.8f, -.9f, T::Betrachten, 70, false, 0 }); if (s(2) == 2) einschub(p, 11.2f, { 12.6f, 21.0f, -1.2f, T::Sitzen, -40, false, 0 }); }
    if (w == Wer::Sandmann && s(2) == 2 && p.size() > 1) einschub(p, 11.2f, { 12.6f, 19.6f, -1.2f, T::Sitzen, 40, false, 0 });
    if (w == Wer::Adomeit) { if (s(1) == 1) einschub(p, 18.4f, { 20.6f, -21.8f, -.6f, T::Betrachten, -60, false, 0 }); if (s(1) == 2) einschub(p, 16.0f, { 17.0f, 22.7f, -1.2f, T::Sitzen, -40, false, 0 }); }
    if (w == Wer::Brzoska && p.size() > 1 && s(1) == 2) einschub(p, 15.9f, { 17.0f, 21.2f, -1.2f, T::Sitzen, 40, false, 0 });
    if (w == Wer::Tomek && p.size() > 1 && (s(3) == 1 || s(3) == 2)) einschub(p, 14.2f, { 15.8f, 43.0f, -1.3f, T::Arbeiten, 30, false, 0 });
    if (w == Wer::Juri && (s(3) == 1 || s(3) == 2)) einschub(p, 14.2f, { 15.8f, s(3) == 1 ? 39.8f : 44.6f, -1.0f, s(3) == 1 ? T::Betrachten : T::Arbeiten, s(3) == 1 ? 60.f : -40.f, false, 0 });
}
void Spiel::lebenGruss(int i) {      // ein Satz im Vorbeigehen, aus dem man es merkt
    Person& p = leute[i]; const Wer w = Wer(i); if (!p.da || p.inSzene || p.modus != Person::Plan || !p.blase.empty() || ich.versteckt || p.raum != int(raum()) || std::abs(p.pos.x - ich.pos.x) > 3.f || !kennt(w)) return;
    struct S { int paar; int stand; Wer wer; const char* t; }; static const S T[] = {
        { 0, 1, Wer::Kiki, "Ich trag die Lampe nicht mehr. Soll er doch gegen die Laterne laufen." }, { 0, 1, Wer::Wuttke, "Meine Nichte? Die hat heute frei. Glaube ich." }, { 0, 2, Wer::Kiki, "Er hat Entschuldigung gesagt! Mit Quittung!" }, { 0, 3, Wer::Kiki, "Dennis wer?" }, { 0, 3, Wer::Wuttke, "Die Lampe ist schwer, wenn man sie selber trägt." },
        { 1, 1, Wer::Adomeit, "Das Fenster ist zu. Es ist sonst nie zu." }, { 1, 1, Wer::Brzoska, "Wenn da unten jemand mit Hund steht: Ich bin nicht zu Hause." }, { 1, 2, Wer::Brzoska, "Der Heinz und ich gucken jetzt zusammen auf das Tor. Das reicht uns." }, { 1, 3, Wer::Adomeit, "Ich gehe jetzt außen herum. Nicht am Fenster vorbei." },
        { 2, 1, Wer::Wuttke, "Diese Frau misst alles nach. Alles! Haben Sie das gesehen?" }, { 2, 1, Wer::Sandmann, "Wissen Sie, wie dieser Herr mit den Quittungen heißt? Aus Interesse." }, { 2, 2, Wer::Sandmann, "Er schreibt mir Quittungen für jeden Kaffee. Ich hebe sie auf." }, { 2, 3, Wer::Wuttke, "Zahlen sind auch nicht alles." },
        { 3, 1, Wer::Juri, "Ich gucke nur. Ich sag gar nichts. Ich gucke dem Riesen nur zu." }, { 3, 1, Wer::Tomek, "Da steht ein Kind. Seit gestern. Was macht man da?" }, { 3, 2, Wer::Juri, "Ich darf jetzt den kleinen Hammer!" }, { 3, 2, Wer::Tomek, "Der Kleine sortiert Schrauben. Besser als ich." }, { 3, 3, Wer::Juri, "Er hat Nein gesagt. Dann eben nicht." },
        { 4, 1, Wer::Vogt, "Um 14 Uhr 12 fährt hier eine Bahn. Nur so. Falls Sie zufällig auch schauen." }, { 4, 1, Wer::Quint, "Wer macht eigentlich das Fenster da? Ich bremse da immer ein bisschen." }, { 4, 2, Wer::Quint, "Er hat meine Bahn ins Schaufenster gestellt. Aus Pappe! Mit mir drin!" }, { 4, 3, Wer::Vogt, "Ich dekoriere jetzt die andere Seite." } };
    for (int k = 0; k < int(std::size(T)); k++) if (const S& q = T[k]; q.wer == w && paarStand(q.paar) == q.stand) { const std::string n = "bz_satz_" + std::to_string(k); if (var.get(n) && tag - var.get(n) < 6) continue; var.set(n, tag); p.blase = q.t; p.blaseZeit = 6.5f; return; }
}

// ---------------------------------------------------------------- Gespraeche, zu denen jemand von sich aus etwas hat (data/dialoge/leben.txt)
const std::vector<Extra>& extras() {
    static const std::vector<Extra> E = {
        // eigener Stil
        { Wer::Kiki, "kiki_kopie>0", "kiki_kopie", "Will dir etwas zeigen" }, { Wer::Kiki, "kiki_stil>0 & tag>=x_kiki_kopie+5", "kiki_stil_danach", "Hat weitergemalt" },
        { Wer::Nilay, "stil_da==1 & ruf>=15 & v.nilay>=12", "nilay_stil", "Hat dein Bild erkannt" }, { Wer::Sandmann, "stil_da==1 & ruf>=30", "sandmann_stil", "Will über deinen Stil reden" },
        // Leben ohne dich
        { Wer::Kiki, "bz_0==1", "l0_kiki", "Sitzt hier allein. Fragen, was los ist" }, { Wer::Wuttke, "bz_0==1", "l0_wuttke", "Nach Kiki fragen" }, { Wer::Kiki, "bz_0==2", "l0_gut", "Nach Dennis fragen" }, { Wer::Wuttke, "bz_0==3", "l0_kalt", "Trägt die Lampe selbst. Warum?" },
        { Wer::Adomeit, "bz_1==1", "l1_adomeit", "Schaut traurig zum Fenster. Fragen" }, { Wer::Brzoska, "bz_1==1", "l1_brzoska", "Nach Herrn Adomeit fragen" }, { Wer::Brzoska, "bz_1==2", "l1_gut", "Nach der Bank fragen" }, { Wer::Adomeit, "bz_1==3", "l1_kalt", "Warum gehen Sie außen herum?" },
        { Wer::Wuttke, "bz_2==1", "l2_wuttke", "Starrt Frau Sandmann an. Fragen" }, { Wer::Sandmann, "bz_2==1", "l2_sandmann", "Nach Herrn Wuttke fragen" }, { Wer::Sandmann, "bz_2==2", "l2_gut", "Zwei Kaffee? Fragen" }, { Wer::Wuttke, "bz_2==3", "l2_kalt", "Fragen, wie es ihm geht" },
        { Wer::Juri, "bz_3==1", "l3_juri", "Steht vor dem Schrottplatz. Fragen" }, { Wer::Tomek, "bz_3==1", "l3_tomek", "Über das Kind am Zaun reden" }, { Wer::Tomek, "bz_3==2", "l3_gut", "Nach seinem Lehrling fragen" }, { Wer::Juri, "bz_3==3", "l3_kalt", "Fragen, was passiert ist" },
        { Wer::Vogt, "bz_4==1", "l4_vogt", "Schaut der Bahn nach. Fragen" }, { Wer::Quint, "bz_4==1", "l4_quint", "Über das Schaufenster reden" }, { Wer::Quint, "bz_4==2", "l4_gut", "Nach Herrn Vogt fragen" }, { Wer::Vogt, "bz_4==3", "l4_kalt", "Fragen, wie es ihm geht" },
        // Ton
        { Wer::Tomek, "v.tomek>=10 & kapitel>=2", "scheibe_neu", "Hat etwas gebaut" },
        { Wer::Adomeit, "scheibe==1 & v.adomeit>=12 & ton_offen==0", "ton_adomeit", "Braucht einen Napf" }, { Wer::Juri, "scheibe==1 & v.juri>=12 & ton_offen==0", "ton_juri", "Braucht eine Dose" }, { Wer::Brzoska, "scheibe==1 & v.brzoska>=14 & ton_offen==0", "ton_brzoska", "Wünscht sich eine Vase" }, { Wer::Nilay, "scheibe==1 & v.nilay>=14 & ton_offen==0", "ton_nilay", "Braucht eine Schale" },
        { Wer::Adomeit, "ton_adomeit==2", "tonda_adomeit", "Den Napf geben" }, { Wer::Juri, "ton_juri==2", "tonda_juri", "Die Dose geben" }, { Wer::Brzoska, "ton_brzoska==2", "tonda_brzoska", "Die Vase geben" }, { Wer::Nilay, "ton_nilay==2", "tonda_nilay", "Die Schale geben" },
        // Sachen bemalen
        { Wer::Tomek, "tomek_rad==1 & juri_rad!=1", "sache_rad_tomek", "Das Fahrrad braucht Farbe" }, { Wer::Juri, "juri_rad==1 & sache_fahrrad==0", "sache_rad_juri", "Will sein Fahrrad bunt haben" },
        { Wer::Brzoska, "v.brzoska>=22 & kapitel>=3", "sache_suppe", "Will ihren Topf verschönern" }, { Wer::Adomeit, "v.adomeit>=22 & kapitel>=4", "sache_kanne", "Will seine Kanne wiederfinden" }, { Wer::Nilay, "v.nilay>=22 & kapitel>=4", "sache_kopfhoerer", "Hat graue Kopfhörer" },
        // Faelschungen in der Innenstadt
        { Wer::Mara, "mara==1 & mara_da & !mara_wette", "mara_wettet", "Wer verkauft heute mehr?" }, { Wer::Mara, "mara==1 & x_mara_wettet>0 & mara_wette<=0 & tag>=x_mara_wettet+2", "mara_ehrlich", "Sie malt nicht. Fragen, was los ist" }, { Wer::Mara, "mara==2 & tag>=x_mara_ehrlich+3", "mara_langsam", "Sie hat ein einziges Bild dabei" }, { Wer::Mara, "mara==3 & tag>=x_mara_ehrlich+4", "mara_frieden", "Den Streit beenden" },
        { Wer::Ehmke, "kf_bereit==1", "kh_los", "Alles ist bereit für die Nacht der Fenster" }, { Wer::Ehmke, "!kh & v.ehmke>=5", "kh_anfang", "Warum muss hier alles raus?" }, { Wer::Vogt, "kh==1", "kh_vogt", "Eine Idee für das Kaufhaus" }, { Wer::Pohl, "kh==2 & !kf_pohl", "kh_pohl_frage", "Um Einladungen bitten" }, { Wer::Quint, "kh==2 & !kf_quint", "kh_quint_frage", "Um eine Durchsage bitten" }, { Wer::Mara, "kh==2 & !kf_mara", "kh_mara_frage", "Um ein großes Schild bitten" }, { Wer::Ehmke, "kh==5 & tag>=kf_tag+2", "kh_danach_gut", "Fragen, wie es läuft" }, { Wer::Ehmke, "kh==6 & tag>=kf_tag+1", "kh_danach_zu", "Zu ihr auf die Bank setzen" },
        { Wer::Nilay, "pj_lampen>0 & tag>pj_lampen", "pj_nilay", "Wie ist der Heimweg jetzt?" }, { Wer::Juri, "pj_wippe>0 & tag>pj_wippe", "pj_juri", "Schon gewippt?" }, { Wer::Adomeit, "pj_uhr>0 & tag>pj_uhr", "pj_adomeit", "Die Uhr geht wieder" }, { Wer::Kiki, "pj_werkstatt>0 & tag>pj_werkstatt", "pj_kiki", "Wer malt in der Werkstatt?" },
        { Wer::Pohl, "faelschung>0", "pohl_faelschung", "Diese Bilder sind doch von mir?" }, { Wer::Pohl, "faelscher==1 & tag>=x_pohl_faelschung+4", "pohl_eigen", "Hat ein eigenes Bild gemalt" }, { Wer::Pohl, "faelscher==2 & tag>=x_pohl_faelschung+5", "pohl_partner", "Will mit dir abrechnen" }, { Wer::Nilay, "faelscher==2 & tag>=x_pohl_faelschung+3", "nilay_faelschung", "Hat in der Stadt etwas gesehen" }, { Wer::Quint, "faelscher==3 & tag>=x_pohl_faelschung+2", "quint_faelschung", "Erzählt von Pohl" },
        // Zum Merken: ab und zu hat jemand Lust auf eine Frage (laune_ wechselt jeden Morgen)
        { Wer::Juri, "laune_juri==1 & v.juri>=6 & fr_n_juri<3", "fr_juri", "Etwas über dich fragen" }, { Wer::Juri, "fw_juri==1 & tag>=fwt_juri+3", "qz_juri", "Hat eine Frage an dich" }, { Wer::Juri, "kw_juri==1 & tag>=kwt_juri+4", "qk_juri", "Will wissen, ob du zuhörst" }, { Wer::Juri, "geb_juri>0 & gr_juri==0 & tag>geb_juri", "tag_vorbei_juri", "Wirkt enttäuscht. Fragen" },
        { Wer::Brzoska, "laune_brzoska==1 & v.brzoska>=6 & fr_n_brzoska<3", "fr_brzoska", "Etwas über sie fragen" }, { Wer::Brzoska, "fw_brzoska==1 & tag>=fwt_brzoska+3", "qz_brzoska", "Hat eine Frage an dich" }, { Wer::Brzoska, "kw_brzoska==1 & tag>=kwt_brzoska+4", "qk_brzoska", "Will wissen, ob du zuhörst" }, { Wer::Brzoska, "geb_brzoska>0 & gr_brzoska==0 & tag>geb_brzoska", "tag_vorbei_brzoska", "Wirkt enttäuscht. Fragen" },
        { Wer::Nilay, "laune_nilay==1 & v.nilay>=6 & fr_n_nilay<3", "fr_nilay", "Etwas über sie fragen" }, { Wer::Nilay, "fw_nilay==1 & tag>=fwt_nilay+3", "qz_nilay", "Hat eine Frage an dich" }, { Wer::Nilay, "kw_nilay==1 & tag>=kwt_nilay+4", "qk_nilay", "Will wissen, ob du zuhörst" }, { Wer::Nilay, "geb_nilay>0 & gr_nilay==0 & tag>geb_nilay", "tag_vorbei_nilay", "Wirkt enttäuscht. Fragen" },
        { Wer::Tomek, "laune_tomek==1 & v.tomek>=6 & fr_n_tomek<3", "fr_tomek", "Etwas über ihn fragen" }, { Wer::Tomek, "fw_tomek==1 & tag>=fwt_tomek+3", "qz_tomek", "Hat eine Frage an dich" }, { Wer::Tomek, "kw_tomek==1 & tag>=kwt_tomek+4", "qk_tomek", "Will wissen, ob du zuhörst" }, { Wer::Tomek, "geb_tomek>0 & gr_tomek==0 & tag>geb_tomek", "tag_vorbei_tomek", "Wirkt enttäuscht. Fragen" },
        { Wer::Wuttke, "laune_wuttke==1 & v.wuttke>=6 & fr_n_wuttke<3", "fr_wuttke", "Etwas über ihn fragen" }, { Wer::Wuttke, "fw_wuttke==1 & tag>=fwt_wuttke+3", "qz_wuttke", "Hat eine Frage an dich" }, { Wer::Wuttke, "kw_wuttke==1 & tag>=kwt_wuttke+4", "qk_wuttke", "Will wissen, ob du zuhörst" }, { Wer::Wuttke, "geb_wuttke>0 & gr_wuttke==0 & tag>geb_wuttke", "tag_vorbei_wuttke", "Wirkt enttäuscht. Fragen" },
        { Wer::Kiki, "laune_kiki==1 & v.kiki>=6 & fr_n_kiki<3", "fr_kiki", "Etwas über sie fragen" }, { Wer::Kiki, "fw_kiki==1 & tag>=fwt_kiki+3", "qz_kiki", "Hat eine Frage an dich" }, { Wer::Kiki, "kw_kiki==1 & tag>=kwt_kiki+4", "qk_kiki", "Will wissen, ob du zuhörst" }, { Wer::Kiki, "geb_kiki>0 & gr_kiki==0 & tag>geb_kiki", "tag_vorbei_kiki", "Wirkt enttäuscht. Fragen" },
        { Wer::Adomeit, "laune_adomeit==1 & v.adomeit>=6 & fr_n_adomeit<3", "fr_adomeit", "Etwas über ihn fragen" }, { Wer::Adomeit, "fw_adomeit==1 & tag>=fwt_adomeit+3", "qz_adomeit", "Hat eine Frage an dich" }, { Wer::Adomeit, "kw_adomeit==1 & tag>=kwt_adomeit+4", "qk_adomeit", "Will wissen, ob du zuhörst" }, { Wer::Adomeit, "geb_adomeit>0 & gr_adomeit==0 & tag>geb_adomeit", "tag_vorbei_adomeit", "Wirkt enttäuscht. Fragen" },
        { Wer::Sandmann, "laune_sandmann==1 & v.sandmann>=6 & fr_n_sandmann<3", "fr_sandmann", "Etwas über sie fragen" }, { Wer::Sandmann, "fw_sandmann==1 & tag>=fwt_sandmann+3", "qz_sandmann", "Hat eine Frage an dich" }, { Wer::Sandmann, "kw_sandmann==1 & tag>=kwt_sandmann+4", "qk_sandmann", "Will wissen, ob du zuhörst" }, { Wer::Sandmann, "geb_sandmann>0 & gr_sandmann==0 & tag>geb_sandmann", "tag_vorbei_sandmann", "Wirkt enttäuscht. Fragen" },
        { Wer::Wuttke, "laune_wuttke==2 & v.wuttke>=5", "lo_wuttke", "Hat eine geheime Losung" }, { Wer::Wuttke, "x_lo_wuttke>0 & tag>=x_lo_wuttke+2", "lo2_wuttke", "Will die Losung hören" }, { Wer::Brzoska, "laune_brzoska==2 & v.brzoska>=5", "ein_brzoska", "Du sollst dir etwas merken" }, { Wer::Brzoska, "x_ein_brzoska>0 & tag>=x_ein_brzoska+2", "ein2_brzoska", "Weiß nicht mehr, was sie braucht" },
        { Wer::Tomek, "laune_tomek==2 & v.tomek>=5", "ver_tomek", "Du sollst dir etwas merken" }, { Wer::Tomek, "x_ver_tomek>0 & tag>=x_ver_tomek+2", "ver2_tomek", "Steht vor dem Tor. Fragen" },
    };
    return E;
}
int Spiel::extraFuer(Wer w) const { const int e = extraRoh(w); return e >= 0 && (std::string(extras()[size_t(e)].knoten).rfind("tonda_", 0) == 0 || std::string(extras()[size_t(e)].knoten).rfind("kh_", 0) == 0 || lust(w) == Lust::Bitte) ? e : -1; }      // Bestelltes abgeben geht immer
int Spiel::extraRoh(Wer w) const {
    const Person& p = leute[int(w)]; const std::string n = id(w); if (!kennt(w) || p.inSzene || p.hoch > 0 || p.modus != Person::Plan || var.get("x_tag_" + n) == tag || vertrauen(w) < -20 || gegangen(w)) return -1;
    for (int runde = 0; runde < 2; runde++) { int k = 0; for (auto& e : extras()) { if ((runde || std::string(e.knoten).rfind("kh_", 0) == 0) && e.wer == w && !var.get(std::string("x_") + e.knoten) && bedingung(e.wenn, var) && !(w == Wer::Tomek && !e.wenn[0])) return k; k++; } } return -1;
}
void Spiel::extraFertig(const std::string& knoten) { for (auto& e : extras()) if (knoten == e.knoten) { merkNach(e.wer); if (knoten.rfind("tonda_", 0)) erlebt(e.wer); break; } if (var.get("nochmal")) { var.set("nochmal", 0); for (auto& e : extras()) if (knoten == e.knoten) var.set("x_tag_" + id(e.wer), knoten.rfind("tonda_", 0) == 0 ? 0 : tag); setzeVars(); return; } for (auto& e : extras()) if (knoten == e.knoten) { var.set("x_" + knoten, tag); var.set("x_tag_" + id(e.wer), tag); } setzeVars(); }
