#pragma once
#include "core/Basis.h"
// Freiwillig: einmal pro Bild vor Figuren::draw aufrufen (FrameInfo::cam). Dann sitzen die
// Umrisslinien auch am Bildrand genau. Ohne Aufruf wird eine Kamera von vorn angenommen.
void figurenKamera(vec3 cam);
