#include "Kratzen.h"

namespace tn {
// mitte/hub: Klanghoehe in Ruhe und Zuwachs mit dem Tempo; korn: Anteil einzelner Papierfasern; dichte: Fasern je Sekunde;
// koernung: wie stark das Rauschen flattert; tief: Reiben des Handballens; oben: Hoehengrenze
const Kratzen::Satz Kratzen::SATZ[6] = {
    //  mitte  hub  guete  korn  dichte koern  tief  oben  laut
    {  820, 1150, 0.75f, 0.55f, 1100, 0.65f, 0.35f, 4600, 1.00f },     // Oelkreide: wachsig, warm
    { 1500, 1700, 0.70f, 1.00f, 1900, 0.80f, 0.20f, 6200, 0.80f },     // Kohle: trocken, koernig
    {  520,  620, 0.60f, 0.10f,  600, 0.35f, 0.25f, 2900, 0.85f },     // Pinsel: weich, streichend
    {  300,  430, 0.70f, 0.06f,  350, 0.45f, 0.80f, 1900, 1.15f },     // Finger: dumpfes Reiben
    {  460,  780, 1.10f, 0.22f,  700, 0.75f, 1.00f, 2700, 1.10f },     // Radierer: gummig, der Tisch rubbelt mit
    { 2300, 1500, 1.60f, 0.90f, 2600, 0.60f, 0.12f, 7000, 0.62f },     // Feder: Stahlspitze, duenn und spitz
};
Kratzen::Kratzen() {
    tisch.set(0, 168, 0.06f, 0.5f); tisch.set(1, 287, 0.05f, 0.4f); tisch.set(2, 455, 0.035f, 0.25f); tisch.set(3, 742, 0.02f, 0.15f);
    wumm.set(210.f, 0.9f); langsam.set(7.f); breite.set(3100.f, 0.6f);
}
void Kratzen::block(float tempo, int werkzeug, float druck, Bus& b) {
    tempo = clamp01(tempo); druck = clamp01(druck); const float* z = &SATZ[std::clamp(werkzeug, 0, 5)].mitte;
    for (int i = 0; i < 9; ++i) w[i] = erst ? z[i] : w[i] + (z[i] - w[i]) * BDT / 0.05f; erst = false;
    v.weiter(tempo, tempo > v.b ? 0.022f : 0.050f); dr.weiter(druck, 0.05f);
    const float t = v.b, d = dr.b;
    pegel.weiter(t < 0.004f ? 0.f : std::pow(t, 0.65f) * (0.30f + 0.70f * d) * w[8] * (1.f - 0.30f * muede), 0.012f);
    if (tempo > 0.05f && !lief) { tisch.schlag(0.028f * (0.3f + 0.7f * druck) * (werkzeug == 2 || werkzeug == 3 ? 0.35f : 1.f)); lief = true; }      // Aufsetzen
    if (t < 0.01f) lief = false;
    muede += ((t > 0.05f ? 1.f : 0.f) - muede) * BDT / (t > 0.05f ? 40.f : 12.f);       // nach langem Malen etwas leiser
    if (pegel.still() && tisch.kraft() < 1e-10f) return;
    zeit += BDT * (0.4f + t); if (zeit > 1024.f) zeit -= 1024.f;
    mitte.weiter((w[0] + w[1] * std::pow(t, 0.8f)) * (0.86f + 0.28f * noise1(zeit * 1.7f, 3)) * (1.06f - 0.16f * d), 0.02f);
    leib.set(std::max(mitte.b, 60.f), w[2]); korn.set(std::max(mitte.b * 1.7f, 80.f), 1.3f); rau.set(35.f + 190.f * t); oben[0].set(w[7]); oben[1].set(w[7] * 1.2f);
    const float dichte = w[4] * (0.15f + t) * DT;
    for (int i = 0; i < BLOCK; ++i) {
        float x = rn.tick(), r = rau.tick(rn.tick()) * (9.f - 4.5f * t), flattern = 1.f - w[5] * 0.6f + w[5] * std::min(r * r, 2.4f) * 0.75f;
        if (zf.f() < 0.0004f) wz = zf.tick(); welle = langsam.tick(wz);                   // Hand drueckt nie ganz gleich
        float im = zf.f() < dichte ? zf.tick() * (0.35f + zf.f()) : 0.f, p = pegel.bei(i) * (1.f + 0.35f * welle);
        float k = korn.bp(im) * w[3] * 1.35f, y = leib.bp(x) * 0.34f * flattern + k + wumm.bp(x) * w[6] * 0.17f * flattern;
        y = oben[1].tick(oben[0].tick(y)) * p * 0.52f + tisch.tick(x * p * w[6] * 0.0032f);
        float s = breite.bp(rn.tick()) * p * w[3] * 0.012f;                              // Hauch Breite
        b.l[i] += y * 0.72f + s; b.r[i] += y * 0.70f - s; b.h[i] += y * 0.05f;
    }
}
}  // namespace tn
