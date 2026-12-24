#pragma once
#include "Dsp.h"
#include "Ton.h"
// Geraeusche der Orte, weich nach Naehe gemischt
namespace tn {
class Umwelt {
public:
    Umwelt();
    void block(const Umgebung& u, Bus& b);
private:
    struct Tropfen { float p = 0, f = 0, df = 0, h = 0, d = 0; Pan o{ 0, 0 }; };       // Blase im Wasser: kurzer Ton, der steigt
    struct Knack { float h = 0, d = 0; Svf f; Pan o{ 0, 0 }; };
    struct Trommel { float p = 0, motor = 0, lauf = 0, richt = 1, t = 0, dumpf = 0, schlag = 0, tp = 0, knopf = 0; Svf nass, bauch; Tief wumm, brumm; };
    struct Vogel { int art = 0, rest = 0; float t = 1, dauer = 1, luecke = 3, f0 = 0, f1 = 0, p = 0, tr = 0, tiefe = 0, rate = 0, laut = 0, h = 0; Pan o{ 0, 0 }; };
    template <size_t N> void tropf(std::array<Tropfen, N>& t, float f, float steig, float t60, float laut, float ort);
    template <size_t N> void tropfenBlock(std::array<Tropfen, N>& t, Bus& b, float hall);
    void stadt(const Umgebung& u, Bus& b); void regen(Bus& b); void feuer(Bus& b); void waesche(Bus& b); void kanal(Bus& b); void schrott(Bus& b); void bogen(Bus& b); void voegel(const Umgebung& u, Bus& b);
    void wind(Bus& b); void nachttiere(Bus& b); void menge(Bus& b); void uhr(Bus& b); void radio(Bus& b); void naeh(Bus& b);

    Rauschen rn{ 901 }, zf{ 902 };               // rn: Klang, zf: Zufall der Ereignisse
    float zeit = 0;
    Rampe sStadt, sRegen, sFeuer, sWaesche, sKanal, sSchrott, sBogen, sVogel;
    // Stadt
    Tief st1[2], st2[2]; Svf stB[2], auto_; float autoT = 0, autoD = 1, autoP = 0, autoL = 0;
    // Regen
    Rosa rRosa[2]; Hoch rH[2]; Tief rT[2]; Svf rP[2]; std::array<Tropfen, 14> rTr; Rampe rBoe; float rinne = 1;
    // Feuer
    Tief fT[2]; Svf fB[2], fZ; Rampe fFl, fGlut; float glutZ = 0.5f; std::array<Knack, 10> kn; Rosa fR;
    // Waescherei
    Trommel tr[3]; Tief wL[2], wR[2]; Modi<4> knopf;
    // Kanal
    Svf kB[5]; Rampe kF[5], kA[5], kSchwapp; Tief kT; Rosa kR; std::array<Tropfen, 8> kTr; float kGl = 1;
    // Schrott
    Svf sW[2], sP; Rampe boe, flatter; float boeZ = 0.3f, boeT = 0; Modi<8> kl[4], blech; Pan klO[4]{}; float klT = 2, qT = 6, qN = 0, qP = 0; Modi<8> quietsch;
    // Bogen
    Tief bT; Svf bM[4]; std::array<Tropfen, 3> bTr; float bTropf = 3;
    // Haus: was draussen ist, klingt drinnen dumpf
    Bus aussen; Rampe sInnen; Tief iL[2], iR[2];
    // Wind (Winter, schlechte Laune), Grillen und Kauz, Stimmengewirr
    Rampe sWind, sNachtT, sMenge, wBoe; Svf wB[4]; float wZ = 0.4f, wT = 0; float grP = 0, grT = 0, grN = 0, kauzT = 9, kauzP = 0, kauzH = 0, kauzO = 0, kauzF = 1; Svf mB[6]; Rampe mA[6];
    // Wanduhr, Radio, Naehmaschine
    Rampe sUhr, sRadio, sNaeh; Modi<4> uhrM, naehM; float uhrT = 0, raT = 0, raP = 0, raH = 0, raF = 0; int raN = 0; bool uhrHin = false; Svf raB, raR; float naT = 2, naP = 0, naL = 0; Svf naB;
    // Voegel
    Vogel vo[3]; Tief vT[2];
};
}  // namespace tn
