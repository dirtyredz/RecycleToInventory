#pragma once
// Tiny header-only logger: appends timestamped lines to
// <exe dir>\RecycleNative.log, flushing every line.
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>

namespace rn {

inline std::string LogPath() {
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string p(exe);
    p.resize(p.find_last_of("\\/") + 1);
    return p + "RecycleNative.log";
}

inline void Log(const char* fmt, ...) {
    static CRITICAL_SECTION cs = [] {
        CRITICAL_SECTION c;
        InitializeCriticalSection(&c);
        return c;
    }();
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    SYSTEMTIME t;
    GetLocalTime(&t);
    EnterCriticalSection(&cs);
    FILE* f = nullptr;
    if (fopen_s(&f, LogPath().c_str(), "a") == 0 && f) {
        fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d.%03d [%lu] %s\n", t.wYear, t.wMonth, t.wDay,
                t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, GetCurrentThreadId(), msg);
        fflush(f);
        fclose(f);
    }
    LeaveCriticalSection(&cs);
}

}  // namespace rn
