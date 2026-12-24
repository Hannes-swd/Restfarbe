#pragma once
#include "art/Foto.h"
// Schnipsel aus Fotos und Papier: ausschneiden, drehen, uebereinanderlegen
struct Schnipsel { FotoBild b; FotoBild roh; vec2 m{ 0 }; float gross = 1, dreh = 0; int filter = 0; bool spiegel = false; };     // m = Mitte auf dem Blatt in Pixeln, dreh in Bogenmass
FotoBild ausschneiden(const FotoBild& b, const std::vector<vec2>& rand);        // rand in 0..1 vom Bild; leer = zu klein
constexpr int MATERIALIEN = 6;
const char* materialName(int i);
const FotoBild& material(int i);
void schnipselFilter(Schnipsel& s, int filter);
void legeAuf(FotoBild& blatt, const Schnipsel& s, bool schatten = true);        // malt den Schnipsel in ein durchsichtiges Bild
bool trifft(const Schnipsel& s, vec2 p);
void ecken(const Schnipsel& s, vec2 e[4]);
