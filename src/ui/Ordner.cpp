#include "ui/Ordner.h"
#include <windows.h>
#include <shellapi.h>
void ordnerOeffnen(const std::string& p) { ShellExecuteA(nullptr, "open", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
