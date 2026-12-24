#pragma once
// Schreibt bei einem Absturz auf, wo es passiert ist
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#pragma comment(lib, "dbghelp.lib")
inline LONG WINAPI absturz(EXCEPTION_POINTERS* e) {
    std::fprintf(stderr, "Absturz %08lX\n", e->ExceptionRecord->ExceptionCode); HANDLE p = GetCurrentProcess(); SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME); SymInitialize(p, nullptr, TRUE);
    CONTEXT c = *e->ContextRecord; STACKFRAME64 f{}; f.AddrPC.Offset = c.Rip; f.AddrFrame.Offset = c.Rbp; f.AddrStack.Offset = c.Rsp; f.AddrPC.Mode = f.AddrFrame.Mode = f.AddrStack.Mode = AddrModeFlat;
    for (int i = 0; i < 24 && StackWalk64(IMAGE_FILE_MACHINE_AMD64, p, GetCurrentThread(), &f, &c, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr); i++) {
        alignas(SYMBOL_INFO) char b[sizeof(SYMBOL_INFO) + 256]; auto* s = reinterpret_cast<SYMBOL_INFO*>(b); s->SizeOfStruct = sizeof(SYMBOL_INFO); s->MaxNameLen = 255; DWORD64 d = 0; IMAGEHLP_LINE64 l{ sizeof(l) }; DWORD q = 0; bool n = SymFromAddr(p, f.AddrPC.Offset, &d, s), z = SymGetLineFromAddr64(p, f.AddrPC.Offset, &q, &l);
        std::fprintf(stderr, "  %s  %s:%lu\n", n ? s->Name : "?", z ? l.FileName : "", z ? l.LineNumber : 0);
    }
    std::fflush(stderr); return EXCEPTION_EXECUTE_HANDLER;
}
