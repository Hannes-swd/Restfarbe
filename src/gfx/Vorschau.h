#pragma once
#include "gfx/Renderer.h"
// Unsichtbares Fenster zum Testen: zeichnen, als PNG speichern, anschauen.
struct Vorschau {
    Renderer r;
    bool open(int w = 1600, int h = 900, float scale = 1.f);
    void save(const std::string& path);
    ~Vorschau();
    void* fenster = nullptr;
};
// Die Spielkamera: seitlich, leicht erhoeht. zoom 1 = normal, 2.4 = Gespraech
FrameInfo spielKamera(vec3 ziel, float zoom, float seitenverhaeltnis, int bildHoehe, float zeit);
