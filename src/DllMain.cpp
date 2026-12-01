#include <windows.h>

#include "Hooks.hpp"
#include "Log.hpp"
#include "MinHook.h"

namespace {

constexpr DWORD kEngineWarmupMs = 5000;

DWORD WINAPI Worker(LPVOID) {
    ::Sleep(kEngineWarmupMs);  // let the engine come up
    MH_STATUS st = MH_Initialize();
    rn::Log("MH_Initialize: %s", MH_StatusToString(st));
    if (st == MH_OK) rn::InstallHooks();
    return 0;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE mod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(mod);
        rn::Log("DllMain attached: RecycleNative (dwmapi proxy), dll base %p, exe base %p; hooks in 5 s", static_cast<void*>(mod),
                static_cast<void*>(GetModuleHandleW(nullptr)));
        HANDLE h = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
    }
    return TRUE;
}
