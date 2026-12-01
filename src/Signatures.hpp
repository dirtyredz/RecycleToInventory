#pragma once
// Native functions this mod uses, located by AOB in Maine-Win64-Shipping.exe .text.
// RVAs are for Grounded build 18247588 (UE 4.27.2-196638); they are only checked by
// tools/aobcheck, the DLL trusts the scan. Source: Grounded/.tmp/cpp-re/findings.md.

namespace rn {

struct Signature {
    const char* label;
    const char* pattern;
    unsigned expectedRva;
};

enum SigId {
    kDropItem,           // ABuilding::DropItem(this, UItem*, const FTransform&, ThisActor, InstigatedBy)
    kDeconstruct,        // server deconstruct of a built piece (this, Player character)
    kCancelBuild,        // ABuilding::CancelBuild (this, Player character)
    kTryPickupItem,      // ASurvivalPlayerCharacter::TryPickupItem(this, UItem*, bool) -> bool
    kIsAHaulingItem,     // UItem::IsAHaulingItem(this) -> bool
    kServerEndHoldImpl,  // ASurvivalPlayerCharacter::ServerEndHoldInteractBuilding_Implementation
    kSigCount
};

inline constexpr Signature kSignatures[kSigCount] = {
    {"ABuilding::DropItem",
     "48 85 D2 0F 84 ?? ?? ?? ?? 4C 8B DC 4D 89 4B 20 4D 89 43 18 49 89 4B 08", 0x17424D0},
    {"ABuilding::Deconstruct",
     "4C 8B DC 55 49 8D AB C8 FE FF FF 48 81 EC 30 02 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 F0",
     0x1752BE0},
    {"ABuilding::CancelBuild",
     "48 89 5C 24 08 57 48 83 EC 20 80 B9 00 01 00 00 03 48 8B FA 48 8B D9 75 53 80 B9 19", 0x173FBB0},
    {"ASurvivalPlayerCharacter::TryPickupItem",
     "48 89 5C 24 08 57 48 83 EC 40 48 8B DA 48 8B F9 E8 ?? ?? ?? ?? 84 C0 74", 0x1840560},
    {"UItem::IsAHaulingItem",
     "40 53 48 83 EC 30 F6 81 24 02 00 00 02 48 8B D9 75 16 0F 10 81 38 01 00 00 48 8D 54 24 20 0F 29 "
     "44 24 20 E8 ?? ?? ?? ?? 48 8B 83 60 01 00 00 48 85 C0 74 1A",
     0x19C1830},
    {"ASurvivalPlayerCharacter::ServerEndHoldInteractBuilding_Implementation",
     "48 83 EC 48 41 0F 10 00 0F B6 44 24", 0x182EE50},
};

// ASurvivalPlayerCharacter vtable slot holding ServerEndHoldInteractBuilding_Implementation.
// Exactly one .rdata qword points at that function (vtable 0x4BDE578 + 0x1158), so an object
// whose vtable has it in this slot is a survival player character.
inline constexpr unsigned kServerEndHoldVtableSlot = 0x1158;

// ABuilding field offsets (findings.md).
inline constexpr unsigned kBuildingFlagsOffset = 0x624;
inline constexpr unsigned char kDropToInventoryBit = 0x40;

}  // namespace rn
