#pragma once

namespace rn {

// Installs all hooks. Called once from the worker thread, after MinHook init.
void InstallHooks();

}  // namespace rn
