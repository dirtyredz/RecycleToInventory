// Recycle refunds to the deconstructing player.
//
// Server call chain (findings.md): Deconstruct / CancelBuild (this, Player) -> DropRecipeItems ->
// DropItem (this, Item, Xform, ThisActor, InstigatedBy) per refund item. All native-to-native on the
// game thread. Deconstruct and CancelBuild are detoured only to remember the player for the duration
// of the call; DropItem acts only while a player is remembered. That is also the authority gate:
// those two functions are the server-side handlers, so on a client (or for damage/other drops)
// nothing is remembered and DropItem stays vanilla.
//
// Mode 2 (hauling items: stems, planks...): TryPickupItem(player, item, false), the same native the
//   game uses for picking items up off the ground (hands for hauling items). Accepted -> the original
//   DropItem is skipped, so no ground actor exists. Refused (hands full) -> vanilla drop.
// Mode 1 (everything else): set ABuilding::bDropToInventory for this one call, so vanilla DropItem
//   offers the item to InstigatedBy's containers and spawns on the ground only if none accepts.
//   The bit is restored afterwards: it is a reflected property of the building (may be saved or
//   replicated), and leaving it on would change drops this mod does not own.
#include "Hooks.hpp"

#include <windows.h>

#include <cstdint>

#include "Log.hpp"
#include "MinHook.h"
#include "Scan.hpp"
#include "Signatures.hpp"

namespace rn {

namespace {

using DropItemFn = void(__fastcall*)(void* building, void* item, const void* xform, void* thisActor,
                                     void* instigatedBy);
using PlayerCallFn = uintptr_t(__fastcall*)(void* building, void* player);
using TryPickupItemFn = bool(__fastcall*)(void* character, void* item, bool flag);
using IsAHaulingItemFn = bool(__fastcall*)(void* item);

DropItemFn g_dropItemOrig = nullptr;
PlayerCallFn g_deconstructOrig = nullptr;
PlayerCallFn g_cancelBuildOrig = nullptr;
TryPickupItemFn g_tryPickupItem = nullptr;
IsAHaulingItemFn g_isAHaulingItem = nullptr;
const void* g_serverEndHoldImpl = nullptr;
const uint8_t* g_rdata = nullptr;
size_t g_rdataSize = 0;

thread_local void* t_player = nullptr;

bool IsSurvivalCharacter(void* obj) {
    if (!obj) return false;
    auto* vtable = *static_cast<const uint8_t* const*>(obj);
    if (vtable < g_rdata || vtable + kServerEndHoldVtableSlot + 8 > g_rdata + g_rdataSize) return false;
    return *reinterpret_cast<const void* const*>(vtable + kServerEndHoldVtableSlot) == g_serverEndHoldImpl;
}

// UObject::ClassPrivate (+0x10), and that class's FName ComparisonIndex (+0x18): enough to tell
// item types apart in the log without the FName pool.
uint32_t ClassNameIndex(void* obj) {
    auto* cls = *reinterpret_cast<uint8_t* const*>(static_cast<uint8_t*>(obj) + 0x10);
    return cls ? *reinterpret_cast<const uint32_t*>(cls + 0x18) : 0;
}

uintptr_t WithPlayer(PlayerCallFn orig, const char* what, void* building, void* player) {
    Log("%s: building %p player %p character=%d", what, building, player, IsSurvivalCharacter(player));
    void* prev = t_player;
    t_player = player;
    uintptr_t r = orig(building, player);
    t_player = prev;
    return r;
}

uintptr_t __fastcall DeconstructDetour(void* building, void* player) {
    return WithPlayer(g_deconstructOrig, "Deconstruct", building, player);
}

uintptr_t __fastcall CancelBuildDetour(void* building, void* player) {
    return WithPlayer(g_cancelBuildOrig, "CancelBuild", building, player);
}

void __fastcall DropItemDetour(void* building, void* item, const void* xform, void* thisActor,
                               void* instigatedBy) {
    void* player = t_player;
    if (!item || !player || !IsSurvivalCharacter(player)) {
        Log("DropItem: building %p item %p instigatedBy %p player %p -> vanilla (not a player recycle)",
            building, item, instigatedBy, player);
        g_dropItemOrig(building, item, xform, thisActor, instigatedBy);
        return;
    }

    auto* flags = static_cast<uint8_t*>(building) + kBuildingFlagsOffset;
    const bool hauling = g_isAHaulingItem(item);
    const uint32_t cls = ClassNameIndex(item);

    if (hauling) {
        if (g_tryPickupItem(player, item, false)) {
            Log("DropItem: item %p class#%u hauling -> mode2 TryPickupItem accepted (no ground drop)", item, cls);
            return;
        }
        Log("DropItem: item %p class#%u hauling -> mode2 TryPickupItem refused -> vanilla ground drop", item,
            cls);
        g_dropItemOrig(building, item, xform, thisActor, instigatedBy);
        return;
    }

    const bool wasSet = (*flags & kDropToInventoryBit) != 0;
    Log("DropItem: item %p class#%u instigatedBy %p flag was %d -> mode1 bDropToInventory", item, cls,
        instigatedBy, wasSet);
    if (!wasSet) *flags |= kDropToInventoryBit;
    g_dropItemOrig(building, item, xform, thisActor, instigatedBy);
    if (!wasSet) *flags &= static_cast<uint8_t>(~kDropToInventoryBit);
}

bool Hook(SigId id, void* detour, void** orig, const void* const* found) {
    MH_STATUS st = MH_CreateHook(const_cast<void*>(found[id]), detour, orig);
    Log("hook %s: %s", kSignatures[id].label, MH_StatusToString(st));
    return st == MH_OK;
}

}  // namespace

void InstallHooks() {
    const void* found[kSigCount] = {};
    bool all = true;
    for (int i = 0; i < kSigCount; ++i) {
        found[i] = ScanMainExeText(kSignatures[i].pattern, kSignatures[i].label);
        all = all && found[i];
    }
    if (!all || !ExeSection(".rdata", g_rdata, g_rdataSize)) {
        Log("InstallHooks: a signature or .rdata is missing (game updated?); no hooks installed");
        return;
    }
    g_tryPickupItem = reinterpret_cast<TryPickupItemFn>(const_cast<void*>(found[kTryPickupItem]));
    g_isAHaulingItem = reinterpret_cast<IsAHaulingItemFn>(const_cast<void*>(found[kIsAHaulingItem]));
    g_serverEndHoldImpl = found[kServerEndHoldImpl];

    bool ok = Hook(kDropItem, reinterpret_cast<void*>(&DropItemDetour),
                   reinterpret_cast<void**>(&g_dropItemOrig), found) &&
              Hook(kDeconstruct, reinterpret_cast<void*>(&DeconstructDetour),
                   reinterpret_cast<void**>(&g_deconstructOrig), found) &&
              Hook(kCancelBuild, reinterpret_cast<void*>(&CancelBuildDetour),
                   reinterpret_cast<void**>(&g_cancelBuildOrig), found);
    if (!ok) {
        Log("InstallHooks: hook creation failed; nothing enabled");
        return;
    }
    Log("InstallHooks: enable all: %s", MH_StatusToString(MH_EnableHook(MH_ALL_HOOKS)));
}

}  // namespace rn
