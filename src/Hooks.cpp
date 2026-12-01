#include "Hooks.hpp"

#include "Log.hpp"
#include "Scan.hpp"

namespace rn {

void InstallHooks() {
    // Placeholder: hooks arrive with the RE findings. Scan.hpp finds the
    // target, then MH_CreateHook + MH_EnableHook installs it.
    Log("InstallHooks: no hooks defined yet");
}

}  // namespace rn
