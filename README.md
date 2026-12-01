# RecycleNative

A standalone native DLL for Grounded (MinHook plus a signature scan, no UE4SS, no Lua). When a player
recycles (deconstructs) a building or furniture piece, or cancels a blueprint, the refund goes to that
player instead of the ground:

- **Hauling items (stems, planks and the like) go into the player's hands.** The DLL calls the game's
  own `ASurvivalPlayerCharacter::TryPickupItem`, the same function the game uses to pick an item up
  off the ground. If that accepts, the original drop is skipped, so no ground copy is made. If it
  refuses (hands full), the item drops as normal.
- **All other items go into the inventory.** The DLL sets the building's built-in
  `bDropToInventory` flag for that one drop. The vanilla `DropItem` then offers the item to the
  player's containers and spawns it on the ground only if none of them takes it. The flag is put
  back straight afterwards.

Only the server's deconstruct and cancel handlers turn this on. A host-only install therefore serves
plain clients, and on a client the DLL never acts. Every other drop (destroyed by damage, for
example) stays vanilla.

Status: **prototype, built but never loaded in the game.** The signatures are for Grounded build
18247588 (UE 4.27.2-196638). If any signature fails to match after a game update, the DLL installs
no hooks and logs why.

## Layout

- `src/DllMain.cpp`: logs the attach, then a worker thread waits 5 s, runs `MH_Initialize` and calls `InstallHooks`.
- `src/DwmapiProxy.cpp`: forwards every `dwmapi.dll` export (44 named + 74 ordinal-only) to `C:\Windows\System32\dwmapi.dll`. This is the loader. Generated from `dumpbin /exports`.
- `src/Hooks.{hpp,cpp}`: the recycle hooks (Deconstruct and CancelBuild remember the player; DropItem routes the refund).
- `src/Signatures.hpp`: the AOB table with the expected RVAs, and the ABuilding field offsets.
- `src/Pattern.{hpp,cpp}`: pattern parsing and matching (pure; shared with aobcheck).
- `src/Scan.{hpp,cpp}`: the in-process scan of the exe's `.text` and the section bounds.
- `src/Log.hpp`: appends to `Maine\Binaries\Win64\RecycleNative.log`.
- `tools/aobcheck.cpp`: offline check that every signature is unique in an exe file and sits at its expected RVA.

## Loader: why dwmapi.dll

The game exe imports `dwmapi.dll` statically, and UE4SS already proves that Windows loads
`Win64\dwmapi.dll` from the exe's folder at every launch. Nothing needs configuring (zero-touch).
It takes the same slot as UE4SS: UE4SS's own copy stays parked as `dwmapi.dll.off`, and the two
cannot both be enabled. `version.dll` was tried first. The exe imports it and it is not in
`KnownDLLs`, but in the live test the game loaded `System32\VERSION.dll` instead of ours, cause
unknown.

## Build

    powershell -File scripts\build.ps1             # -DryRun to preview; -CheckExe <exe> or '' to skip the check

The build runs at BelowNormal priority with 2 parallel jobs. It produces `out\RecycleNative.dll`,
`out\RecycleNative.pdb` and `out\aobcheck.exe`, then runs `aobcheck` against
`C:\Tools\ghidra-proj\Maine-Win64-Shipping.exe` (an offline copy of the game exe).

## Deploy (dry run unless -Apply; refuses while Grounded runs)

    powershell -File scripts\deploy.ps1                  # dry run of the install
    powershell -File scripts\deploy.ps1 -Apply           # install: Win64\dwmapi.dll + RecycleNative.pdb + RecycleNative.installed marker
    powershell -File scripts\deploy.ps1 -Remove -Apply   # uninstall (only if the marker matches dwmapi.dll)

The script never overwrites or deletes a `dwmapi.dll` it did not install, and never touches `dwmapi.dll.off`.

## First live test: what to check

Use the world copy (Oak Hill, 50 days), solo host, with the game closed for the deploy. Then read
`Maine\Binaries\Win64\RecycleNative.log`:

1. **The DLL loaded:** the first line is `DllMain attached: RecycleNative (dwmapi proxy)`, written at load time before the 5 s wait. After that come `MH_Initialize: MH_OK`, six `scan[...]: unique match`
   lines, three `hook ...: MH_OK` lines and `enable all: MH_OK`. If no log file exists at all, the
   proxy did not load. If the attached line is there but the rest is not, the DLL loaded and hook setup failed.
2. **Recycle an ordinary piece** (furniture or a non-plank build). The log should show
   `Deconstruct: ... character=1` followed by `DropItem: ... mode1 bDropToInventory` lines.
   In the game, the refund should appear in the inventory with **nothing on the ground**.
   - Refund on the ground instead: the vanilla flag route does not reach the player's inventory
     (`InstigatedBy+0xC8` is not the player's containers). Mode 1 then has to move to
     TryPickupItem as well.
   - `character=0`: the second argument of Deconstruct is not the player character. Nothing is
     redirected; everything drops as normal.
3. **Recycle a plank or stem construction with empty hands.** Look for
   `mode2 TryPickupItem accepted`: the items should be in the hands, with no copy on the ground.
   With hands already full of another type, the log should show `refused -> vanilla ground drop`
   and the items should land on the ground.
4. **Cancel a blueprint** that has materials in it. The log should show `CancelBuild:` and the same
   DropItem lines.
5. **Watch for duplicates.** No refund should arrive both in the inventory or hands and on the
   ground. Count one stack before and after.
6. Uninstall with `deploy.ps1 -Remove -Apply` once the game is closed again.

Multiplayer (a plain client recycling on a modded host) is not tested yet.
