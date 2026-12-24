#pragma once
#include "gfx/Renderer.h"
#include "world/Topf.h"
#include <memory>
// Dinge zum Zeigen, Schenken, Tragen und Kaufen. Eigene 3D-Modelle, im Ursprung, etwa in echter Groesse (Meter), Vorderseite +z.
struct DingInfo { const char* id; const char* name; float groesse; };       // groesse: laengste Seite in Metern
const std::vector<DingInfo>& dinge();
int dingIndex(const std::string& id);                                        // -1 wenn unbekannt
class Gegenstaende {
public:
    bool init(Renderer& r);
    void draw(Renderer& r, int ding, const mat4& platz, std::vector<Stroke>& dyn, vec3 farbe = vec3(1));   // in der Welt (zwischen begin und end); farbe nur fuer kreide, spraydose, mischkreide
    unsigned bild(Renderer& r, int ding, float dreh, float zeit, vec3 farbe = vec3(1));                    // 512x512 mit durchsichtigem Grund, dreh in Grad; Textur gehoert Gegenstaende, wird beim naechsten Aufruf neu benutzt
    Malgeo rohbau(int ding) const; void bemale(Renderer& r, int ding, const std::vector<Tupfer>& t);          // unbemalt zum Draufmalen; danach sieht das Ding ueberall so aus
private:
    std::shared_ptr<struct DingDaten> d_;
};
