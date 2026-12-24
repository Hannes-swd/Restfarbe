#include "gfx/Vorschau.h"
#include "gfx/Png.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

bool Vorschau::open(int w, int h, float scale) {
    if (!glfwInit()) return false;
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* win = glfwCreateWindow(64, 64, "Vorschau", nullptr, nullptr); if (!win) { logLine("Kein OpenGL-Fenster"); return false; }
    fenster = win; glfwMakeContextCurrent(win);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { logLine("glad laedt nicht"); return false; }
    std::string err; if (!r.init(err)) { logLine(err); return false; }
    r.resize(w, h, scale); return true;
}
void Vorschau::save(const std::string& path) { auto px = r.readFinal(); logLine((writePng(path, r.width(), r.height(), px.data()) ? "gespeichert: " : "FEHLER beim Speichern: ") + path); }
Vorschau::~Vorschau() { if (fenster) { glfwDestroyWindow((GLFWwindow*)fenster); glfwTerminate(); } }

FrameInfo spielKamera(vec3 z, float zoom, float asp, int bildH, float zeit) {
    FrameInfo f; float fov = glm::radians(28.f), dist = 15.5f / zoom;
    f.cam = vec3(z.x, z.y + 0.8f / zoom, z.z + dist);
    f.viewProj = glm::perspective(fov, asp, 0.5f, 220.f) * glm::lookAt(f.cam, z, vec3(0, 1, 0));
    f.time = zeit;
    // Das Papier wandert mit der Strasse mit, sonst sieht es aus wie eine schmutzige Scheibe
    float pxProM = float(bildH) / (2.f * dist * std::tan(fov * 0.5f));
    f.paperScroll = vec2(z.x * pxProM, z.y * pxProM);
    for (float& v : f.zoneFill) v = 1.f;
    return f;
}
