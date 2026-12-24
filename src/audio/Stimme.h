#pragma once
#include "Dsp.h"
// Gemurmelte Stimmen: Stimmlippen (Rosenberg-Puls) durch vier Formanten. Eine Silbe je Aufruf.
namespace tn {
class Stimmen {
public:
    Stimmen();
    void silbe(int wer, float betonung);
    void block(Bus& b);
    float redet() const { return redetZeit; }      // 0..1, damit die Musik Platz macht
private:
    struct Laut { float f[3]; };
    struct Sprecher {
        int wer = -1, zahl = 0, art = 0; bool an = false;
        float t = 0, dauer = 0, kons = 0, seit = 9;          // seit: Pause seit der letzten Silbe
        float f0 = 0, von = 0, bis = 0, p = 0, h = 0, laut = 0, lautG = 0, kipp = 1, zit = 0, wackel = 0, wackelZ = 0, puls = 1, jit = 1; bool wechsel = false;
        Laut ort{}, v1{}, v2{}; float F[4]{ 500, 1500, 2500, 3500 };
        float y1[4]{}, y2[4]{}, A[4]{}, B[4]{}, C[4]{};
        float hohl[1024]{}; int hw = 0, letzterVokal = -1;
        Tief tp, tp2, neigung; Hoch gleich; Svf zisch, hauchF;
    };
    void neueSilbe(Sprecher& s, float betonung);
    void formanten(Sprecher& s, const struct Person& p);
    std::array<Sprecher, 3> sp; Rauschen rn{ 4711 }, zf{ 815 }; float redetZeit = 0, haltZeit = 0;
};
}  // namespace tn
