-- Loader stub: checks whether UE4SS Lua allows package.loadlib on RecycleNative.dll.
-- Path is relative to the process cwd (Maine\Binaries\Win64).
local dll = ".\\ue4ss\\Mods\\RecycleNativeLoader\\RecycleNative.dll"

local f, err, where = package.loadlib(dll, "luaopen_recyclenative")
print(string.format("[RecycleNativeLoader] loadlib(%s) -> %s | err=%s | where=%s",
    dll, tostring(f), tostring(err), tostring(where)))
if f then
    local ok, res = pcall(f)
    print(string.format("[RecycleNativeLoader] call -> ok=%s res=%s", tostring(ok), tostring(res)))
end
