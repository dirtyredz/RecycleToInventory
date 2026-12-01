# RecycleNative

Standalone native DLL (no UE4SS SDK) for Grounded: MinHook + signature scan, to hook the game's recycle
function so recycled building parts go to the player's inventory/hands. This is the scaffold: it loads,
logs, initialises MinHook ~5 s after attach, and has an empty hook placeholder. No hooks yet.

## Layout

- `src/DllMain.cpp` - attach log, worker thread (5 s warm-up, `MH_Initialize`, `InstallHooks`), `luaopen_recyclenative` stub.
- `src/Scan.{hpp,cpp}` - AOB scan over the main exe's `.text` (`"48 89 5C 24 ?? 57"`), returns a unique match or logs ambiguity.
- `src/Hooks.{hpp,cpp}` - placeholder where hooks get installed.
- `src/Log.hpp` - appends to `<exe dir>\RecycleNative.log` (`Maine\Binaries\Win64\`), timestamped, flushed per line.
- `dist/RecycleNativeLoader/` - UE4SS Lua stub mod; `Scripts/main.lua` calls `package.loadlib` on the DLL and prints the result (to learn whether UE4SS Lua allows loadlib).
- `scripts/build.ps1`, `scripts/deploy.ps1`.

## Toolchain

VS 2022 Build Tools 17.14 (MSVC 14.44, C++ workload) + CMake (Kitware, winget). MinHook v1.3.4 via CMake
FetchContent (needs git + network on first configure). Rust is not needed. Install with
`scripts\ue4ss\install-cpp-toolchain.ps1` in the Grounded root.

## Build

    powershell -File scripts\build.ps1            # -DryRun to preview

Produces `out\RecycleNative.dll` and `out\RecycleNative.pdb` (x64 Release, static CRT `/MT`, PDB kept).
Check exports: `dumpbin /exports out\RecycleNative.dll` shows `luaopen_recyclenative`.

## Deploy (do not run while Grounded is running)

    powershell -File scripts\deploy.ps1 -DryRun
    powershell -File scripts\deploy.ps1 [-GameDir "D:\...\Grounded"]
    powershell -File scripts\deploy.ps1 -Remove

Copies the DLL, PDB and loader into `Win64\ue4ss\Mods\RecycleNativeLoader\` with SHA256 verification and
refuses if `Maine-Win64-Shipping` is running. Expected UE4SS log line:
`[RecycleNativeLoader] loadlib(...) -> function: ...` (or the loadlib error text).

## Not done

A `version.dll` proxy loader (no UE4SS Lua dependency) is out of scope; it would be the fallback if UE4SS Lua blocks `package.loadlib`.
