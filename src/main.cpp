// Restfarbe: Fenster, Eingabe und Hauptschleife. Alles andere steckt in den Modulen unter src/.
#include "core/Sprache.h"
#include "Absturz.h"
#include "ui/App.h"
#include "ui/Stift.h"
#include "gfx/Png.h"
#include <glad/glad.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <windows.h>
#include <GLFW/glfw3native.h>
#include <sstream>

static Eingabe g_e;
static void utf8(std::string& s, unsigned c) { if (c < 0x80) s += char(c); else if (c < 0x800) { s += char(0xC0 | (c >> 6)); s += char(0x80 | (c & 63)); } else if (c < 0x10000) { s += char(0xE0 | (c >> 12)); s += char(0x80 | ((c >> 6) & 63)); s += char(0x80 | (c & 63)); } }
static void fehlerBox(const std::string& t) { logLine(t); int n = MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, nullptr, 0); std::wstring w(size_t(n), 0); MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, w.data(), n); MessageBoxW(nullptr, w.c_str(), L"Restfarbe", MB_ICONERROR); }

// Testskript: spielt Befehle ohne sichtbares Fenster ab und speichert Bilder
static int skript(App& a, const std::string& datei, int W, int H) {
    std::istringstream in(readText(datei)); std::string z; const float dt = 1.f / 60.f; float s = float(W) / 1920.f; int fehler = 0;
    FILE* film = nullptr; std::string filmName; std::vector<float> filmTon; bool drehen = false;       // "film name" bis "filmende": Bild und Ton gehen an ffmpeg
    auto lauf = [&](float sek) { for (int n = std::max(1, int(sek / dt)); n > 0; n--) { a.bild(dt, g_e, W, H); g_e.naechstesBild(); if (film && drehen) { float t[1600]; a.ton().render(t, 800); { auto p = a.renderer().readFinal(); fwrite(p.data(), 1, p.size(), film); filmTon.insert(filmTon.end(), t, t + 1600); } } } };
    while (std::getline(in, z)) {
        if (!z.empty() && z.back() == '\r') z.pop_back(); if (z.empty() || z[0] == '#') continue; std::istringstream q(z); std::string b; q >> b; float x = 0, y = 0, x2 = 0, y2 = 0, t = 0; std::string n;
        auto key = [&](const std::string& k) { if (k == "ESC") return GLFW_KEY_ESCAPE; if (k == "TAB") return GLFW_KEY_TAB; if (k == "ENTER") return GLFW_KEY_ENTER; if (k == "SHIFT") return GLFW_KEY_LEFT_SHIFT; if (k == "LEER") return GLFW_KEY_SPACE; if (k == "STRG") return GLFW_KEY_LEFT_CONTROL; return int(k[0]); };
        if (b == "warte") { q >> t; lauf(t); } else if (b == "bild") { q >> n; lauf(dt); auto p = a.renderer().readFinal(); std::string d = std::string(RF_QUELLE) + "/vorschau/" + n; writePng(d, W, H, p.data()); int hell = 0; for (size_t i = 0; i < p.size(); i += 4 * 997) hell = std::max({ hell, int(p[i]), int(p[i + 1]), int(p[i + 2]) }); if (hell < 5) { logLine("SCHWARZ " + n); fehler++; } else logLine("bild " + n); }
        else if (b == "taste") { q >> n; g_e.neu[key(n)] = true; lauf(dt); lauf(.1f); } else if (b == "halte") { q >> n >> t; g_e.halt[key(n)] = true; lauf(t); g_e.halt[key(n)] = false; } else if (b == "maus") { q >> x >> y; g_e.maus = vec2(x, y) * s; lauf(dt); }
        else if (b == "rechts") { q >> x >> y; g_e.maus = vec2(x, y) * s; g_e.rechts = true; lauf(dt); } else if (b == "drueck") { q >> n >> t; g_e.halt[key(n)] = t != 0; } else if (b == "rad") { q >> t; g_e.rad = t; lauf(dt); }
        else if (b == "bogen") { q >> x >> y >> x2 >> y2 >> t; auto an = [&](float a0) { g_e.maus = vec2(x + x2 * std::cos(a0), y + y2 * std::sin(a0)) * s; }; an(0); g_e.links = g_e.klick = true; lauf(dt); int m = std::max(2, int(t / dt)); for (int i = 1; i <= m; i++) { an(6.4f * float(i) / float(m)); lauf(dt); } g_e.links = false; g_e.los = true; lauf(dt); }
        else if (b == "klick") { q >> x >> y; g_e.maus = vec2(x, y) * s; lauf(dt); g_e.links = g_e.klick = true; lauf(dt); g_e.links = false; g_e.los = true; lauf(.1f); } else if (b == "ziehe") { q >> x >> y >> x2 >> y2 >> t; g_e.maus = vec2(x, y) * s; g_e.links = g_e.klick = true; lauf(dt); int m = std::max(2, int(t / dt)); for (int i = 1; i <= m; i++) { g_e.maus = glm::mix(vec2(x, y), vec2(x2, y2), float(i) / float(m)) * s; lauf(dt); } g_e.links = false; g_e.los = true; lauf(dt); }
        else if (b == "text") { std::getline(q, n); g_e.text = n.size() > 1 ? n.substr(1) : ""; lauf(dt); } else if (b == "melde") logLine("schirm " + std::to_string(int(a.schirm())) + " cent " + std::to_string(a.spiel().cent) + " tag " + std::to_string(a.spiel().tag) + " stunde " + std::to_string(a.spiel().stunde) + " bilder " + std::to_string(a.spiel().eigeneBilder()) + " striche " + std::to_string(a.renderer().drawnStrokes) + " x " + std::to_string(a.spiel().ich.pos.x));
        else if (b == "film") { q >> filmName; filmTon.clear(); film = _popen((std::string(std::getenv("RESTFARBE_FFMPEG") ? std::getenv("RESTFARBE_FFMPEG") : "ffmpeg") + " -y -loglevel error -f rawvideo -pix_fmt rgba -s " + std::to_string(W) + "x" + std::to_string(H) + " -r 60 -i - -c:v libx264 -preset fast -crf 14 -pix_fmt yuv420p \"" + filmName + ".mp4\"").c_str(), "wb"); if (!film) { logLine("ffmpeg fehlt"); fehler++; } }
        else if (b == "dreh") { int an = 0; q >> an; drehen = an != 0; }
        else if (b == "filmende") { if (film) { if (_pclose(film)) fehler++; film = nullptr; if (FILE* w = fopen((filmName + ".f32").c_str(), "wb")) { fwrite(filmTon.data(), 4, filmTon.size(), w); fclose(w); } logLine("Film: " + std::to_string(filmTon.size() / 96000.0) + " s"); } }
        else if (b == "spiele") { int weg = 1, tage = 60; q >> weg >> tage; bool fertig = false; while (!fertig && a.spiel().tag <= tage) { int k = a.testspieler(weg); if (k < 0) fertig = true; if (k > 0) g_e.neu[k] = true; for (int i = 0; i < 2; i++) { a.bild(1.f / 15, g_e, W, H); g_e.naechstesBild(); } } logLine(fertig ? "DURCHGESPIELT an Tag " + std::to_string(a.spiel().tag) : "NICHT FERTIG, Kapitel " + std::to_string(a.spiel().kapitel())); if (!fertig) { for (auto& zi : a.spiel().ziele()) logLine("  " + zi.text + " " + std::to_string(zi.ist) + "/" + std::to_string(zi.soll)); fehler++; } }
        else if (b == "messen") { glFinish(); double t0 = glfwGetTime(); for (int i = 0; i < 120; i++) { a.bild(dt, g_e, W, H); glFinish(); } logLine("ms pro Bild: " + std::to_string((glfwGetTime() - t0) / 120 * 1000)); } else if (!a.befehl(z)) { logLine("unbekannt: " + z); fehler++; }
        if (GLenum g = glGetError()) { logLine("OpenGL-Fehler " + std::to_string(g) + " nach: " + z); fehler++; }
    }
    return fehler ? 1 : 0;
}

int main(int argc, char** argv) {
    SetUnhandledExceptionFilter(absturz);
    std::string test; int W = 1920, H = 1080; for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--skript" && i + 1 < argc) test = argv[++i]; if (a == "--groesse" && i + 2 < argc) { W = std::atoi(argv[++i]); H = std::atoi(argv[++i]); } }
    spracheSetzen(spracheVomSystem());
    if (!glfwInit()) { fehlerBox(tr("Fenster konnte nicht gestartet werden.")); return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_FALSE);
    GLFWwindow* f = glfwCreateWindow(test.empty() ? 1600 : 64, test.empty() ? 900 : 64, "Restfarbe", nullptr, nullptr); if (!f) { fehlerBox(tr("Deine Grafikkarte braucht OpenGL 4.3.")); glfwTerminate(); return 1; }
    glfwMakeContextCurrent(f); glfwSwapInterval(test.empty() ? 1 : 0); if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { fehlerBox(tr("OpenGL konnte nicht geladen werden.")); return 1; }
    glClearColor(.05f, .045f, .065f, 1); glClear(GL_COLOR_BUFFER_BIT); glfwSwapBuffers(f);
    int code = 0;
    {
        App app; std::string err; double t0 = glfwGetTime(); if (!app.init(W, H, test.empty(), err)) { fehlerBox(tr("Start fehlgeschlagen:") + "\n" + tr(err)); glfwTerminate(); return 1; } logLine("Start in " + std::to_string(glfwGetTime() - t0) + " s");
        if (!test.empty()) { code = skript(app, test, W, H); } else {
            glfwSetCursorPosCallback(f, [](GLFWwindow* w, double x, double y) { int a, b, c, d; glfwGetWindowSize(w, &a, &b); glfwGetFramebufferSize(w, &c, &d); g_e.maus = { float(x * c / std::max(1, a)), float(y * d / std::max(1, b)) }; });
            glfwSetMouseButtonCallback(f, [](GLFWwindow*, int k, int a, int) { if (k == GLFW_MOUSE_BUTTON_RIGHT) { if (a == GLFW_PRESS) g_e.rechts = true; g_e.rechtsHalt = a == GLFW_PRESS; return; } if (k == GLFW_MOUSE_BUTTON_MIDDLE) { g_e.mitte = a == GLFW_PRESS; return; } if (k != GLFW_MOUSE_BUTTON_LEFT) return; if (a == GLFW_PRESS) g_e.links = g_e.klick = true; else { g_e.links = false; g_e.los = true; } });
            glfwSetScrollCallback(f, [](GLFWwindow*, double, double y) { g_e.rad += float(y); });
            glfwSetKeyCallback(f, [](GLFWwindow*, int k, int, int a, int) { if (k < 0 || k >= 512) return; if (a == GLFW_PRESS) g_e.halt[k] = g_e.neu[k] = true; else if (a == GLFW_RELEASE) g_e.halt[k] = false; else if (k == GLFW_KEY_BACKSPACE) g_e.neu[k] = true; });
            glfwSetCharCallback(f, [](GLFWwindow*, unsigned c) { utf8(g_e.text, c); });
            glfwSetWindowFocusCallback(f, [](GLFWwindow*, int an) { if (!an) { for (bool& b : g_e.halt) b = false; g_e.links = g_e.mitte = g_e.rechtsHalt = false; } });
            stiftAnmelden(glfwGetWin32Window(f));
            auto voll = [&](bool v) { GLFWmonitor* m = glfwGetPrimaryMonitor(); const GLFWvidmode* mo = glfwGetVideoMode(m); int mx, my; glfwGetMonitorPos(m, &mx, &my); if (v) { glfwSetWindowAttrib(f, GLFW_DECORATED, GLFW_FALSE); glfwSetWindowMonitor(f, nullptr, mx, my, mo->width, mo->height, GLFW_DONT_CARE); } else { glfwSetWindowAttrib(f, GLFW_DECORATED, GLFW_TRUE); glfwSetWindowMonitor(f, nullptr, mx + mo->width / 10, my + mo->height / 10, mo->width * 8 / 10, mo->height * 8 / 10, GLFW_DONT_CARE); } };
            voll(app.optionen().vollbild); glfwShowWindow(f); glfwFocusWindow(f); double alt = glfwGetTime(); bool versteckt = false;
            while (!glfwWindowShouldClose(f) && !app.ende()) {
                glfwPollEvents(); double jetzt = glfwGetTime(); float dt = float(std::min(.1, jetzt - alt)); alt = jetzt; int w, h; glfwGetFramebufferSize(f, &w, &h); if (w < 16 || h < 16) { glfwWaitEventsTimeout(.1); continue; }
                if (g_e.neu[GLFW_KEY_F11]) voll(glfwGetWindowAttrib(f, GLFW_DECORATED) != 0); g_e.stift = stiftAktiv(g_e.druck); if (!g_e.stift) g_e.druck = 1;
                app.bild(dt, g_e, w, h); app.renderer().present(); glfwSwapBuffers(f); g_e.naechstesBild(); if (app.vollbildGewechselt()) voll(app.optionen().vollbild);
                if (app.mausVerstecken() != versteckt) { versteckt = !versteckt; glfwSetInputMode(f, GLFW_CURSOR, versteckt ? GLFW_CURSOR_HIDDEN : GLFW_CURSOR_NORMAL); }
            }
            app.sichern();
        }
    }
    glfwDestroyWindow(f); glfwTerminate(); return code;
}
