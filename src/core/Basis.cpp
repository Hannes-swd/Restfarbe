#include "core/Basis.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <windows.h>

namespace fs = std::filesystem;

static fs::path exeDir() {
    wchar_t buf[1024]; DWORD n = GetModuleFileNameW(nullptr, buf, 1024);
    return fs::path(std::wstring(buf, n)).parent_path();
}

std::string dataPath(const std::string& rel) {
    static const fs::path root = [] {
        fs::path e = exeDir();
        return fs::exists(e / "shaders") && fs::exists(e / "data") ? e : fs::path(RF_QUELLE);
    }();
    return (root / rel).string();
}

std::string savePath(const std::string& rel) {
    static const fs::path root = [] {
        fs::path p;
        if (const char* o = std::getenv("RESTFARBE_SPEICHER")) p = o;   // Tests benutzen einen eigenen Ordner
        else if (const char* h = std::getenv("USERPROFILE")) p = fs::path(h) / "Restfarbe";
        else p = exeDir() / "speicher";
        std::error_code ec; fs::create_directories(p, ec);
        return p;
    }();
    return (root / rel).string();
}

std::string readText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    std::stringstream ss; ss << f.rdbuf();
    std::string s = ss.str();
    if (s.size() >= 3 && uint8_t(s[0]) == 0xEF && uint8_t(s[1]) == 0xBB && uint8_t(s[2]) == 0xBF) s.erase(0, 3);
    return s;
}

void logLine(const std::string& s) {
    std::fprintf(stdout, "%s\n", s.c_str()); std::fflush(stdout);
}
