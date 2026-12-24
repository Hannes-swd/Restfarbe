#pragma once
#include "gfx/Renderer.h"
// Alle Figuren sind von Hand entworfen. Niemand wird zufaellig erzeugt.
enum class Wer : int { Ich = 0, Brzoska, Nilay, Tomek, Wuttke, Kiki, Adomeit, Sandmann, Juri, Hund, Vogt, Quint, Pohl, Mara, Ehmke, Zaehler, Kaefig, Mantel, ANZAHL };
constexpr int WER_ANZAHL = int(Wer::ANZAHL);
inline bool ausDerStadt(Wer w) { return w >= Wer::Vogt && w < Wer::ANZAHL; }      // wohnt hinter der Bruecke
enum class Tun : int { Stehen, Gehen, Rennen, Sitzen, Betteln, Reden, Zeichnen, Verstecken, Betrachten, Winken, Arbeiten };
enum class Miene : int { Neutral, Froh, Traurig, Wuetend, Muede, Staunen, Verlegen, Skeptisch };

struct FigurZustand {
    vec3 pos{ 0 };             // Fuesse
    float yaw = 0;             // Grad: 0 schaut zur Kamera (+z), 90 schaut nach rechts (+x), -90 nach links
    Tun tun = Tun::Stehen;
    Miene miene = Miene::Neutral;
    float schritt = 0;         // gelaufene Strecke in Metern, treibt den Gang an (Fuesse rutschen nicht)
    float sprechen = 0;        // 0..1, Mund
    float zeit = 0;
    int kleidung = 0;          // nur Ich: 0 alter Mantel, 1 Arbeitsjacke, 2 gelber Regenmantel, 3 Samtjacke mit Schal, 4 Ringelpulli, 5 Latzhose
    int hut = 0;               // nur Ich: 0 nichts, 1 Muetze, 2 Hut mit Krempe, 3 Kopftuch, 4 Schiebermuetze
    int kleidFarbe = 0, hutFarbe = 0;      // 0 wie gefunden, 1..7 gefaerbt
    bool lampe = false; bool schirm = false, baender = false, blume = false; int schal = 0; vec3 blumeF{ 1.f, .85f, .35f };        // Taschenlampe in der Hand (Wuttke, Kiki, Adomeit)
    float hoch = 0;            // z.B. am Fenster stehen
};

vec3 stoffFarbe(int f);                      // 1..7
vec3 stoffUrton(bool hut, int nr);
constexpr int KLEID_ZAHL = 6, HUT_ZAHL = 5, STOFFFARBEN = 8;

class Figuren {
public:
    bool init(Renderer& r);
    // Koerper wird direkt gezeichnet, Gesicht und Kleinkram kommen in dyn (danach drawDynamic aufrufen)
    void draw(Renderer& r, Wer w, const FigurZustand& z, std::vector<Stroke>& dyn);
    vec3 kopf(Wer w, const FigurZustand& z) const;       // Mitte des Kopfes in der Welt
    vec3 hand(Wer w, const FigurZustand& z) const;       // rechte Hand (Lampe, Bild)
    float groesse(Wer w) const;
    static vec3 kreide(Wer w);                            // die Farbe, in der diese Person spricht
    static int zone(Wer w);                               // Zone fuer FrameInfo::zoneFill
private:
    struct Modell; std::vector<Modell> m_;
public:
    Figuren(); ~Figuren();
};
