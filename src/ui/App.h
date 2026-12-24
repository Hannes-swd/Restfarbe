#pragma once
#include "audio/Ton.h"
#include "art/Collage.h"
#include "art/Foto.h"
#include "game/Spiel.h"
#include "gfx/Ui.h"
#include "gfx/Vorschau.h"
#include "people/Figur.h"
#include "world/Gegenstand.h"
#include "world/Raum.h"
#include "world/Viertel.h"
#include <deque>
#include <map>

struct Eingabe {
    vec2 maus{ 0 }; bool links = false, rechtsHalt = false, klick = false, los = false, rechts = false, mitte = false; float rad = 0;
    bool halt[512]{}, neu[512]{}; std::string text; float druck = 1.f; bool stift = false;
    void naechstesBild() { klick = los = rechts = false; rad = 0; text.clear(); for (bool& b : neu) b = false; }
};
struct Optionen { float gesamt = .8f, musik = .7f, geraeusch = .8f; float stimme = 1.f, umwelt = 1.f, schritte = 1.f; bool zittern = true; bool vollbild = true; float schaerfe = 1.f; int sprache = 0; void laden(); void speichern() const; };

enum class Schirm { Titel, Welt, Gespraech, PapierWahl, Atelier, Gutachten, BildWahl, Handel, Automat, Kleidung, Wagen, Buch, Pause, Optionen, Nacht, Mischen, Handgriff, Moment, Einrichten, Kapitel, Brett, Auktion, Ende, Toepfern, Bemalen, Kamera, Foto, Album, Deko, Plan, Collage, Schau, Projekte };

class App {
public:
    bool init(int w, int h, bool ton, std::string& fehler);
    void bild(float dt, const Eingabe& e, int w, int h);    // ein Bild rechnen und zeichnen (noch nicht ins Fenster)
    Renderer& renderer() { return r_; }
    Ton& ton() { return ton_; }
    // Nur fuer Werbebilder und Trailer (Testskripte): Oberflaeche aus, feste Kamera, Zeit der Leute angehalten, Schriftzug
    struct Film { bool ui = true, still = false; int kam = 0; vec3 a{ 0 }, b{ 0 }; float za = 1, zb = 1, t = 0, d = 0; int titel = 0; vec2 tp{ .5f }; float tg = .1f; std::string unten; std::vector<std::pair<std::string, vec4>> texte; float grund = -1, maske = 0, maskeS = 0, maskeN = 9; bool weiss = false; } film_; void filmTitel();
    bool ende() const { return ende_; }
    bool vollbildGewechselt() { bool b = vollbildNeu_; vollbildNeu_ = false; return b; }
    const Optionen& optionen() const { return opt_; }
    bool mausVerstecken() const { return schirm_ == Schirm::Atelier && ueberLeinwand_; }
    void sichern();
    // fuer Testskripte
    int testspieler(int weg);
    bool befehl(const std::string& zeile);
    Spiel& spiel() { return s_; }
    Schirm schirm() const { return schirm_; }
private:
    // Ablauf (App.cpp)
    void wechsel(Schirm s); void starteGespraech(const std::string& person, const std::string& knoten, int mit = 0, bool zeit = true); void gespraechWeiter(); void aktion(const std::string& a); void fertigAktion(int erg);
    void tat(const Moeglich& m); void ereignisse(); void tonBild(float dt); void sprachwahl(int s); void hinweis(const std::string& t, vec3 farbe = vec3(.92f, .88f, .8f));
    // Welt (AppWelt.cpp)
    void zeichneWelt(float dt, int w, int h); void portraets(); unsigned werkTextur(int id); void blasen(); vec2 aufSchirm(vec3 p) const;
    // Bildschirme (AppSchirme.cpp)
    void sTitel(); void sHud(float dt); void sGespraech(float dt); void sPapier(); void sAtelier(float dt); void sGutachten(float dt); void sBildWahl(); void sHandel(); void sAutomat(); void sKleidung(); void sWagen(); void sBuch(float dt); void sPause(); void sOptionen(); void sNacht(float dt);
    bool zurueckKnopf(const char* t = "Zurück"); void bildRahmen(unsigned tex, vec4 r, float seiten, bool aktiv); vec4 einpassen(vec4 r, float seiten) const;
    // Neues (AppNeu.cpp)
    void sBrett(); void sAuktion(float dt); std::string jobZeile() const; void starteMalPortraet(int w); void portraetEnde(); void handgriffEnde(int erg);
    Auktion auktion_; std::string aukText_; int portraet_ = 0, erinnert_ = 0, geliehen_ = -1, zeitMit_ = 0; bool bleibNoch(int w); int bleib_ = 0; float bleibZeit_ = 0; void starteErinnerung(int w); void erinnerungEnde(bool fertig); void erinnerungTafel(); void andenken(std::vector<Stroke>& dyn); float portraetZeit_ = 0; bool hgJob_ = false;
    void sMischen(); void sHandgriff(float dt); void sMoment(float dt); void sEinrichten(); void sKapitel(float dt); void sEnde(); void endeZeigen(int nr); int endenGesehen() const; int endeNr_ = 0, endeSeite_ = 0; void zeigeZiele(); void starteHandgriff(const std::string& art, const std::string& text); struct HandMaus { vec2 pos{ 960, 540 }; bool unten = false, klick = false; }; void spielStart(const std::string& art, Rng& q); bool spielBild(float dt, const char*& wie); HandMaus spielBot(); float kisteX() const; HandMaus hgBotAlt_; vec2 hgFall_{ 0 }; bool hgBot_ = false, hgZufall_ = false;
    void moment(const std::string& ding, const std::string& titel, const std::string& text, int art = 0, vec3 farbe = vec3(1), bool dialog = false); void momentWelt(std::vector<Stroke>& dyn); vec3 malFarbe() const; void rahmenGross(const Rahmen& r, float f, unsigned t); void naechstes(); void wandFertig(); void testNachtWand(); void aktionTestWagen(); void leinwandTextur();
    // Handwerk (AppHandwerk.cpp)
    FrameInfo drehKamera() const; void hwBildNeu(); float hwPinsel() const; bool hwTrifft(vec2 maus); void hwFarben(); void hwMalWerkzeug(float y, float zeile); void hwMale(float dt); void hwNeu(); void hwTupf(const Tupfer& t); void hwZurueck(); void hwStart(Malgeo&& m, bool mitte); std::vector<Tupfer>& hwListe() { return schirm_ == Schirm::Toepfern ? topf_.farbe : hwTupfer_; }
    glm::quat hwRot_{ 1, 0, 0, 0 }; float hwZoom_ = 1; vec3 hwBlick_{ 0 }; int hwTeil_ = -1, hwAusTeil_ = -1, hwZieh_ = 0, hwArt_ = 0, hwZeig_ = -1; bool hwNur_ = true; std::vector<size_t> hwSchritte_; std::vector<char> hwNurS_; vec2 hwMausAlt_{ 0 }; void starteToepfern(); void sToepfern(float dt); void toepfernFertig(); void starteBemalen(const std::string& ding); void sBemalen(float dt); void bemalenFertig(); void sachenNeu();
    void topfZeichnen(const Topf& t, const mat4& m); unsigned topfBild(const Topf& t); Blick weltBlick(Raum bild) const; void lebenWelt(Raum bild, std::vector<Stroke>& s); void lagenKleidung(Wer w, FigurZustand& z, Raum bild) const; void lagenStriche(Wer w, const FigurZustand& z, Raum bild, std::vector<Stroke>& s, std::vector<Light>* l);
    std::array<float, WER_ANZAHL> schrittWer_{}; std::array<vec3, WER_ANZAHL> ortWer_{}; std::array<bool, 7> tierFort_{}; float tierTon_ = 2, kraeheTon_ = 6, donner_ = 9, bahn_ = 12, matsch_ = 0; vec2 mausTon_{ 0 }; void geraeuscheUmDich(float dt, Raum hier); Blick blickJetzt_; bool blickDa_ = false; Raum blickRaum_ = Raum::Strasse; std::vector<Stroke> blickLeer_; void handwerkWelt(Raum bild, std::vector<Stroke>& dyn); void insStadt(); void topfDemo(int art); void maleDemo(); std::string gPerson_;
    Topf topf_; int hwWerkzeug_ = 0, hwFarbe_ = 3, hwGroesse_ = 1, hwUeber_ = -1, zeigTopf_ = 0; bool hwScheibe_ = true; float hwDreh_ = 0, hwHoch_ = 20, hwAbstand_ = 3, hwMass_ = 1, hwZeit_ = 0; vec3 hwMitte_{ 0 }, hwP_{ 0 }, hwN_{ 0, 0, 1 }, hwLetzt_{ 1e9f }, hwF_{ 1 }; mat4 hwVp_{ 1 }; unsigned hwTex_ = 0; Malgeo hwRoh_, hwFrisch_; std::string hwDing_; std::vector<Tupfer> hwTupfer_; std::map<int, GpuGeo> topfGeo_;
    void sPlan();      // AppPlan.cpp
    float buchZeig_ = 0; void tagebuchSeite(const Tagseite& t, vec4 r, float gr, float al); void seiteTagebuch();
    // Ausstellung (AppSchau.cpp)
    Schau schau_; int schauThema_ = 0, zeigWerk_ = 0; std::vector<int> schauWahl_, schauGast_; bool schauLaeuft_ = false; void starteSchau(); void sSchau(float dt); void schauAbend(float dt);
    // Graffiti (AppGraffiti.cpp)
    bool sprueh_ = false, geduckt_ = false, lampeSeite_ = false; float spruehX_ = 0, lampe_ = -1, lampeRuhe_ = 0; int lampeZahl_ = 0; void starteSpruehen(); void spruehEnde(bool erwischt); bool spruehWache(float dt);
    // Collage (AppCollage.cpp)
    struct ColTeil { Schnipsel s; unsigned tex = 0; }; std::vector<ColTeil> col_; FotoBild colQuelle_; unsigned colQTex_ = 0, matTex_[MATERIALIEN]{}; int colArt_ = 0, colWahl_ = -1, colZieh_ = 0; float colZeit_ = 0; vec2 colGriff_{ 0 }; std::vector<vec2> colRand_; std::vector<unsigned> colMuell_;
    void starteCollage(); void sCollage(float dt); void colSchneide(const FotoBild& b); void colDazu(FotoBild b, float gross); void colKleben();
    // Tueren (AppTueren.cpp)
    void sProjekte(); int hgStufe_ = 0;
    void starteGang(Raum zu); void gangWechsel(Raum zu); void gangIch(float dt); void tuerenWelt(Raum bild, std::vector<Stroke>& dyn); float gangT_ = -1; Raum gangZu_ = Raum::Strasse, gangAus_ = Raum::Strasse; bool colDrin_ = false; bool gangDa_ = false, gangRaus_ = false, bot_ = false; vec3 gangVon_{ 0 }, gangBis_{ 0 }; int gangTag_ = 0; float tuerWar_[int(Raum::ANZAHL)]{};
    // Atelier schmuecken (AppDeko.cpp)
    void starteDeko(); void sDeko(float dt); void dekoWelt(std::vector<Stroke>& dyn); int dekoTreffer(vec3 a, vec3 d); const Topf* topfVon(int id) const; unsigned dekoFoto(const std::string& n, float* seiten = nullptr); float dekoSeiten(const Deko& d); std::map<std::string, std::pair<unsigned, float>> dekoFotos_; std::map<int, unsigned> topfMini_;
    int dekoHalt_ = -1, dekoWahl_ = -1, dekoUeber_ = -1, dekoReiter_ = 0, dekoSeite_ = 0; float dekoX_ = 0; bool dekoZeig_ = true, dekoNeu_ = false; vec2 dekoGriff_{ 0 }, dekoStartM_{ 0 };
    // Kamera (AppKamera.cpp)
    void starteKamera(); vec4 sucher() const; void sKamera(float dt); void fotoAufnehmen(); void sFoto(); void fotoSpeichern(); void sAlbum(); void fotosLaden(); unsigned fotoTextur(const FotoBild& b); void vorlageWaehlen(const std::string& pfad); void vorlageZeigen(vec4 blatt, vec4 sicht); bool vorlageKnoepfe(bool platz);
    struct Foto { std::string pfad; unsigned tex; int w, h; bool kaputt; }; std::vector<Foto> fotos_; int fotoSeite_ = 0, fotoWahl_ = -1, fotoFilter_ = 0, kamFormat_ = 0, schnittArt_ = 0; Schirm albumZurueck_ = Schirm::Welt;
    vec3 kamZiel_{ 0 }; float kamZoom_ = 0; vec2 kamAlt_{ 0 }, schnittAnker_{ 0 }; vec4 schnitt_{ 0, 0, 1, 1 }; bool kamZieht_ = false, kamIch_ = false, fotoNehmen_ = false, fotoNeu_ = false, fotoAusAlbum_ = false; FotoBild fotoRoh_, vorlage_; unsigned fotoTex_ = 0, schattenTex_ = 0, vorlageTex_ = 0, vorlageLinien_ = 0; int vorlageArt_ = 0, vorlagePapier_ = -1; float vorlageStark_ = .42f; bool vorlageAn_ = true;     // vorlageArt_: 1 auf dem Blatt, 2 nur Umrisse, 3 daneben
    void seiteFaeden(); void seiteMappe(); void seiteZettel();
    bool taste(int k) const { return e_ && k >= 0 && k < 512 && e_->neu[k]; }
    std::string euro(int cent) const; std::string uhrzeit() const;

    Renderer r_; Ui ui_; Figuren fig_; Viertel welt_; Ton ton_; Spiel s_; Optionen opt_;
    const Eingabe* e_ = nullptr; Schirm schirm_ = Schirm::Titel, vorher_ = Schirm::Welt; bool ende_ = false, vollbildNeu_ = false;
    float zeit_ = 0, schirmZeit_ = 0, dunkel_ = 0; vec3 kam_{ -50, 2.1f, 0 }; float zoom_ = 1; mat4 vp_{ 1 }; int w_ = 0, h_ = 0; bool stand_ = false; int bestaetigen_ = 0;
    // Gespraech
    Gespraech g_; int partner_ = -1; float gezeigt_ = 0, silbe_ = 0; float sprechen_ = 0; std::string zuletzt_; bool imGespraech_ = false; Schirm nachGespraech_ = Schirm::Welt; float seite_ = 1; int wahl_ = 0;
    // Malen
    Leinwand lw_; unsigned lwTex_ = 0; int lwW_ = 0, lwH_ = 0; Werkzeug wz_ = Werkzeug::Kreide; int farbe_ = 0; float radius_ = 12; bool ueberLeinwand_ = false, malt_ = false; std::string titel_; int neuesWerk_ = -1;
    bool flaeche_ = false; int zieh_ = 0, ruhig_ = 1; float fest_ = .78f, lupe_ = 1, ziehZeit_ = 0, mausTempo_ = 0; vec2 lupeMitte_{ .5f }, ziehVon_{ 0 }, spitzeM_{ 0 }, schiebe_{ 0 }; std::vector<vec2> umriss_;      // zieh_: 1 Strich, 2 gerade Linie, 3 Flaeche umranden
    void malfeld(vec4 r, float dt); void malWerkzeuge(); void lupeStellen(float neu, vec2 um, vec4 r); vec4 malRechteck(vec4 r) const; bool strgHalt() const; float malRadius(float sk) const; Gutachten gut_; int wegwerfen_ = 0;
    // Bildwahl
    enum class Zweck { Zeigen, Schenken, Liefern, Auslegen, Haengen, Leihen, Brett, Versteigern, Drucken } zweck_{}; std::vector<int> gewaehlt_; int scroll_ = 0; Handel handel_; Reaktion reaktion_; int lieferWer_ = 0; std::string handelText_; int handelEnde_ = -1;
    // Sonstiges
    int buchSeite_ = 0, buchWahl_ = -1; std::map<int, unsigned> tex_; unsigned portrait_[WER_ANZAHL]{}; int probeKleid_ = -1, probeHut_ = -1, probeKF_ = 0, probeHF_ = 0, kWahl_ = -1; float probeDreh_ = 20;
    struct Notiz { std::string t; float zeit; vec3 farbe; }; std::vector<Notiz> notizen_;
    Raeume raeume_; Gegenstaende ding_; int zeigDing_ = -1; unsigned zeigBild_ = 0; std::string thema_; float blick_ = -9999; std::deque<std::pair<std::string, std::string>> kette_; int kapitelNeu_ = 0; float zielZeit_ = 9, bildDt_ = 0; std::string zielText_; std::string startKnoten_, redner_; bool ohneNotiz_ = false;
    struct Augenblick { int ding = -1; std::string titel, text; int art = 0; vec3 farbe{ 1 }; bool dialog = false; int alt = 0; Schirm danach = Schirm::Welt; }; Augenblick mo_;     // art: 0 bekommen, 1 aus dem Automaten, 2 Wagen, 3 Atelier
    std::string hgArt_, hgText_; float hgZeit_ = 0, hgA_ = 0, hgAlt_ = 0; int hgN_ = 0, hgZug_ = -1; std::vector<vec4> hgP_; bool hgTreffer_ = false;
    std::vector<int> klecks_; std::string mischName_; Schirm mischZurueck_ = Schirm::Atelier; int nachtWand_ = -1, malort_ = -1; void malortFertig(); int preis_ = 0; std::string preisText_; int preisFeld_ = -1; struct Fliegt { vec2 von; float t; }; std::vector<Fliegt> muenzen_; float geldZeig_ = 0; int geldDiff_ = 0; float schrittAlt_ = 0; std::string nachtText_;
    float farbZone_[16]{}; float titelFreund_[8]{}; void merkeFreunde(); bool schlafOffen_ = false; Gespraech nacht_; float tagZeig_ = -1;
    void antworten(const std::vector<std::string>& w, const std::vector<char>& an, float y0, int& treffer, const std::vector<std::string>& hinweise = {});   // Antwortzeilen unten im Bild
    void rede(const std::string& wer, const std::string& text, float gezeigt, float druck);
};
void malDemo(Leinwand& l, int art);     // malt ueber die echte Schnittstelle ein Testbild
