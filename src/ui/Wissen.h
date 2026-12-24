#pragma once
#include "game/Spiel.h"
// Was man ueber jemanden herausgefunden hat (Skizzenbuch)
struct Beziehung { int a, b; std::string wort; vec3 farbe; bool kaputt; };
std::vector<std::string> wissen(const Spiel& s, Wer w);
std::vector<Beziehung> beziehungen(const Spiel& s);
const char* zuFinden(Wer w);
const char* vertrauenWort(int v);
const char* zugWort(int zug);              // so steht es auf dem Bildschirm: "detailreich", "grün" ...
