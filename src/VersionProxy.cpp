// Loader: the DLL is installed as Maine\Binaries\Win64\version.dll. The game exe imports
// VERSION.dll statically and version.dll is not a KnownDLL, so Windows loads this file from the
// exe's folder at startup (no injector, no UE4SS). Every real export is forwarded to the system
// copy by absolute path, so callers of the version API get the genuine functions.
#define RN_FWD(name) __pragma(comment(linker, "/export:" #name "=C:\\Windows\\System32\\version." #name))

RN_FWD(GetFileVersionInfoA)
RN_FWD(GetFileVersionInfoByHandle)
RN_FWD(GetFileVersionInfoExA)
RN_FWD(GetFileVersionInfoExW)
RN_FWD(GetFileVersionInfoSizeA)
RN_FWD(GetFileVersionInfoSizeExA)
RN_FWD(GetFileVersionInfoSizeExW)
RN_FWD(GetFileVersionInfoSizeW)
RN_FWD(GetFileVersionInfoW)
RN_FWD(VerFindFileA)
RN_FWD(VerFindFileW)
RN_FWD(VerInstallFileA)
RN_FWD(VerInstallFileW)
RN_FWD(VerLanguageNameA)
RN_FWD(VerLanguageNameW)
RN_FWD(VerQueryValueA)
RN_FWD(VerQueryValueW)
