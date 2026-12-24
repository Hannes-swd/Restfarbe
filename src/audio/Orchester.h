#pragma once
#include "Dsp.h"
// Die Instrumente. Musik und Klaenge (Faden, Freude ...) haben je ein eigenes Orchester.
namespace tn {
enum Inst : int { DOSE, HARMONIUM, SAITE, METALL, BASS, BESEN, FLOETE, KLAVIER, GLOCKE, INST_N };   // ab 1 wie freund[0..7]
enum MetallArt : int { ROHR, BLECH, TROMMEL, KLINKE };
enum BesenArt : int { WISCH, TUPF };

class Orchester {
public:
    explicit Orchester(uint32_t seed);
    void note(int inst, int midi, float laut, float sekunden, int art = 0, float biege = 0);   // biege: Halbtoene bis zum Ende
    void block(const Rampe* staerke, Bus& b);      // staerke[INST_N]
private:
    struct Stimme { bool an = false; int n = 0, ende = 0, midi = 0; float rest = 0, letzte = 0; };   // rest: verschluckt den Sprung beim Neubelegen
    struct SDose : Stimme { Modi<8> m; Svf f; float ne = 0; };
    struct SHarm : Stimme { float f = 0, biege = 0, p1 = 0, p2 = 0, p3 = 0, h = 0, h2 = 0, laut = 0; };
    struct SSaite : Stimme { Saite<1024> a, b; };
    struct SMetall : Stimme { Modi<8> m; Svf f; float ne = 0, nd = 0, laut = 0; };
    struct SBass : Stimme { Saite<2048> s; float ne = 0; Tief t; };
    struct SBesen : Stimme { Svf f; int art = 0; float laut = 0, h = 0; };
    struct SFloete : Stimme { float f = 0, von = 0, p = 0, h = 0, laut = 0, chiff = 0, pv = 0; Svf luft; };
    struct SKlavier : Stimme { Modi<16> m; float ne = 0; Tief t; };
    struct SGlocke : Stimme { Modi<8> m; float ne = 0; };
    template <class V, size_t N> V& nimm(std::array<V, N>& v, int midi);
    std::array<SDose, 8> dose; std::array<SHarm, 8> harm; std::array<SSaite, 8> saite; std::array<SMetall, 6> metall; std::array<SBass, 3> bass;
    std::array<SBesen, 4> besen; std::array<SFloete, 3> floete; std::array<SKlavier, 10> klavier; std::array<SGlocke, 8> glocke;
    Rauschen rn; Svf harmF, harmL, korpus1, korpus2, bassF, floeteF, borsten; Hoch harmH, saiteH; Tief faser, dosenluft;
    float balg = 0, trem = 0; Rauschen balgR{ 5 }; float balgZiel = 0;
};
}  // namespace tn
