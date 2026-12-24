#include "ui/Stift.h"
#include <windows.h>
static WNDPROC g_alt = nullptr; static bool g_an = false; static float g_druck = 1.f;

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_POINTERDOWN || m == WM_POINTERUPDATE || m == WM_POINTERUP) {
        UINT32 id = LOWORD(w); POINTER_INPUT_TYPE t = PT_POINTER;
        if (GetPointerType(id, &t) && t == PT_PEN) {
            POINTER_PEN_INFO p{};
            if (GetPointerPenInfo(id, &p)) { g_an = (p.pointerInfo.pointerFlags & POINTER_FLAG_INCONTACT) != 0; if (g_an && (p.penMask & PEN_MASK_PRESSURE)) g_druck = float(p.pressure) / 1024.f; }
        }
    }
    return CallWindowProcW(g_alt, h, m, w, l);    // weiterreichen, Windows macht daraus normale Mausbewegungen
}
void stiftAnmelden(void* hwnd) { if (!g_alt) g_alt = (WNDPROC)SetWindowLongPtrW((HWND)hwnd, GWLP_WNDPROC, (LONG_PTR)proc); }
bool stiftAktiv(float& d) { d = g_druck; return g_an; }
