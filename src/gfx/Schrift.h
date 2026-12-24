#pragma once
#include "gfx/Stroke.h"
// Eigene Handschrift: jeder Buchstabe ist aus Strichen gezeichnet (keine Font-Datei).
namespace schrift {
    // Breite in Einheiten der Schriftgroesse (size = Hoehe eines Grossbuchstabens)
    float breite(const std::string& utf8, float size);
    // 2D: pos = linker Rand auf der Grundlinie, y nach unten
    void strichZeile(const std::string& utf8, vec2 pos, float size, vec3 farbe, float dicke, float druck, std::vector<Stroke>& out);
    // 3D: Schild oder Wandschrift. rechts/oben = Achsen der Flaeche (normiert)
    void wand(const std::string& utf8, vec3 pos, vec3 rechts, vec3 oben, float size, vec3 farbe, float dicke, float druck, Kind kind, int zone, std::vector<Stroke>& out);
}
