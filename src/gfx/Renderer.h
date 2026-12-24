#pragma once
#include "gfx/Stroke.h"
#include <functional>

struct Light { vec3 pos{ 0 }; float radius = 6; vec3 col{ 1 }; vec3 dir{ 0, -1, 0 }; float cosCone = -2.f; };

// Wie die Welt gerade wirkt: satt = Farbe, hell, ton = Farbstich, rand = dunkle Ecken, licht = wie viel Farbe Lampen behalten
struct Blick { float satt = 1, hell = 1, rand = 0, licht = 1; vec3 ton{ 1 }; };
struct FrameInfo {
    mat4 viewProj{ 1 }; vec3 cam{ 0 }; float time = 0, jitter = 1.f;
    vec2 paperScroll{ 0 };
    vec3 ambTop{ 0.3f }, ambBottom{ 0.2f }, sunDir{ 0, 1, 0 }, sunCol{ 0 }, fogCol{ 0.1f };
    float fogDensity = 0.012f;
    vec3 paper{ 0.09f, 0.08f, 0.11f };
    float zoneFill[16]{};
    std::vector<Light> lights;
};

struct GpuGeo { unsigned vaoStroke = 0, vboStroke = 0, vaoSolid = 0, vboSolid = 0; int strokes = 0, solids = 0; float minX = -1e9f, maxX = 1e9f; };

// Reihenfolge der 2D-Oberflaeche: Papierflaechen, Bilder und Striche uebereinander
struct UiCmd { enum T { Solid, Strokes, Picture } type; int first = 0, count = 0; unsigned tex = 0; vec4 rect{ 0 }; float alpha = 1.f; vec4 clip{ -1 }; bool frei = false; vec2 ecke[4]{}; };
struct UiList {
    std::vector<SolidVertex> solids; std::vector<Stroke> strokes; std::vector<UiCmd> cmds;
    void clear() { solids.clear(); strokes.clear(); cmds.clear(); }
};

class Renderer {
public:
    bool init(std::string& err);
    bool selbstprobe();                              // zeichnet das leere Papier und sieht nach, ob wirklich etwas ankommt
    void resize(int w, int h, float scale);
    int width() const { return w_; }
    int height() const { return h_; }

    GpuGeo upload(const Geo& g);
    void release(GpuGeo& g);
    unsigned makeTexture(int w, int h, const uint8_t* rgba, bool mip = true);
    void updateTexture(unsigned tex, int w, int h, const uint8_t* rgba, int x0, int y0, int x1, int y1, bool mip = false);
    void dropTexture(unsigned& tex);

    void begin(const FrameInfo& f);
    void drawStatic(const GpuGeo& g);
    void drawModel(const GpuGeo& g, const mat4* bones, int n);
    void drawDynamic(const std::vector<Stroke>& s, const std::vector<SolidVertex>& v);
    void drawPicture(unsigned tex, const vec3 corner[4], vec3 normal);   // lo, ro, ru, lu
    void end(float dim, const Blick& b = {});
    void drawUi(const UiList& ui, float time, float jitter);
    void present();                                  // ins Fenster
    std::vector<uint8_t> readFinal();                // RGBA, oben zuerst
    unsigned renderToTexture(const FrameInfo& f, int w, int h, const std::function<void()>& draw, bool freigestellt = false);   // freigestellt: sauberer durchsichtiger Grund, nur der Rand ist weich

    int drawnStrokes = 0;
private:
    void setFrame(const FrameInfo& f, int w, int h, bool ui);
    void setBones(const mat4* b, int n);
    unsigned link(const std::string& vs, const std::string& fs, std::string& err);
    void attribStroke(); void attribSolid();
    void buildGrain();
    unsigned freistellen(unsigned fbo, unsigned quelle, int w, int h);
    int w_ = 0, h_ = 0, rw_ = 0, rh_ = 0; float scale_ = 1;
    unsigned pStroke_ = 0, pSolid_ = 0, pPaper_ = 0, pPost_ = 0, pPic_ = 0, pFrei_ = 0;
    unsigned uboFrame_ = 0, uboBones_ = 0, grain_ = 0;
    unsigned fboMs_ = 0, rbCol_ = 0, rbDepth_ = 0, fboRes_ = 0, texRes_ = 0, fboFin_ = 0, texFin_ = 0;
    unsigned emptyVao_ = 0, dynVaoS_ = 0, dynVboS_ = 0, dynVaoV_ = 0, dynVboV_ = 0, picVao_ = 0, picVbo_ = 0;
};
