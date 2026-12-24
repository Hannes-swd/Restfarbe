#include "gfx/Vorschau.h"
#include "gfx/Sdf.h"
int main() {
    Vorschau v; if (!v.open()) return 1;
    Geo g; Sdf s; s.ball({ 0,1.2f,0 }, { .7f,.8f,.7f }, 0).cone({ 0,1.2f,.6f }, { 0,1.1f,1.0f }, .16f, .22f, 1, .08f).box({ 0,.3f,0 }, { .9f,.3f,.6f }, .08f, 2, .05f);
    ScatterStyle st; st.density = 700; st.len = .16f; st.width = .035f;
    buildSdf(s, { Pigment(0xE8A070, 0xC85C48), Pigment(0xD8443A, 0xF08050), Pigment(0x4060A8, 0x6A4A90) }, .05f, st, 0, 0, 1, g);
    GpuGeo m = v.r.upload(g); logLine("Striche: " + std::to_string(g.strokes.size()) + " Dreiecke: " + std::to_string(g.solids.size() / 3));
    FrameInfo f = spielKamera({ 0,1,0 }, 3.f, 16.f / 9, 900, 1.f);
    f.ambTop = vec3(.20f, .20f, .34f); f.ambBottom = vec3(.10f, .08f, .14f); f.lights.push_back({ { 2,2.5f,2 }, 7, { 1.5f,1.0f,.55f } });
    v.r.begin(f); v.r.drawStatic(m); v.r.end(1); v.save(std::string(RF_QUELLE) + "/vorschau/gfx.png");
}
