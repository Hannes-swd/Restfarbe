#pragma once
#include "core/Basis.h"
// Fotos: Bilddaten, Filter, Zuschneiden und die Umrisse zum Nachzeichnen
struct FotoBild { int w = 0, h = 0; std::vector<uint8_t> px; bool leer() const { return w < 2 || h < 2 || px.size() != size_t(w) * size_t(h) * 4; } };
enum class Filter : int { Ohne = 0, Schwarzweiss, Umrisse, WenigFarben, Warm, Kalt, Kraeftig, ANZAHL };
const char* filterName(Filter f);
FotoBild filtern(const FotoBild& b, Filter f);
FotoBild zuschneiden(const FotoBild& b, vec4 r);                 // r = x, y, Breite, Hoehe, alles 0..1
FotoBild verkleinern(const FotoBild& b, int hoechstens);        // laengste Seite
std::vector<float> umrisse(const FotoBild& b);                  // je Pixel 0..1, wie stark dort eine Kante ist
FotoBild linienBild(const FotoBild& b, vec3 farbe);             // nur die Umrisse, der Rest ist durchsichtig
