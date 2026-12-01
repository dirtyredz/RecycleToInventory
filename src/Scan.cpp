#include "Scan.hpp"

#include <windows.h>

#include <cstring>

#include "Log.hpp"
#include "Pattern.hpp"

namespace rn {

namespace {

const uint8_t* ExeBase() { return reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr)); }

}  // namespace

bool ExeSection(const char* name, const uint8_t*& begin, size_t& size) {
    const uint8_t* base = ExeBase();
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (strncmp(reinterpret_cast<const char*>(sec[i].Name), name, IMAGE_SIZEOF_SHORT_NAME) == 0) {
            begin = base + sec[i].VirtualAddress;
            size = sec[i].Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

const uint8_t* ScanMainExeText(const char* pattern, const char* label) {
    Pattern pat;
    if (!ParsePattern(pattern, pat)) {
        Log("scan[%s]: bad pattern", label);
        return nullptr;
    }
    const uint8_t* text = nullptr;
    size_t size = 0;
    if (!ExeSection(".text", text, size)) {
        Log("scan[%s]: .text not found", label);
        return nullptr;
    }
    auto hits = FindAll(text, size, pat, 2);
    if (hits.empty()) {
        Log("scan[%s]: no match", label);
        return nullptr;
    }
    if (hits.size() > 1) {
        Log("scan[%s]: AMBIGUOUS (first exe+0x%llX, second exe+0x%llX)", label,
            static_cast<unsigned long long>(text + hits[0] - ExeBase()),
            static_cast<unsigned long long>(text + hits[1] - ExeBase()));
        return nullptr;
    }
    const uint8_t* hit = text + hits[0];
    Log("scan[%s]: unique match at exe+0x%llX", label, static_cast<unsigned long long>(hit - ExeBase()));
    return hit;
}

}  // namespace rn
