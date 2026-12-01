#include "Scan.hpp"

#include <windows.h>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "Log.hpp"

namespace rn {

namespace {

struct Pattern {
    std::vector<uint8_t> bytes;
    std::vector<bool> wild;
};

bool Parse(const char* s, Pattern& out) {
    std::string tok;
    for (const char* p = s;; ++p) {
        if (*p == ' ' || *p == '\0') {
            if (!tok.empty()) {
                if (tok == "?" || tok == "??") {
                    out.bytes.push_back(0);
                    out.wild.push_back(true);
                } else {
                    char* end = nullptr;
                    unsigned long v = strtoul(tok.c_str(), &end, 16);
                    if (*end != '\0' || v > 0xFF) return false;
                    out.bytes.push_back(static_cast<uint8_t>(v));
                    out.wild.push_back(false);
                }
                tok.clear();
            }
            if (*p == '\0') break;
        } else {
            tok += *p;
        }
    }
    return !out.bytes.empty();
}

const uint8_t* ExeBase() { return reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr)); }

bool FindText(const uint8_t*& begin, size_t& size) {
    const uint8_t* base = ExeBase();
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (memcmp(sec[i].Name, ".text", 6) == 0) {
            begin = base + sec[i].VirtualAddress;
            size = sec[i].Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

}  // namespace

const uint8_t* ScanMainExeText(const char* pattern, const char* label) {
    Pattern pat;
    if (!Parse(pattern, pat)) {
        Log("scan[%s]: bad pattern", label);
        return nullptr;
    }
    const uint8_t* text = nullptr;
    size_t size = 0;
    if (!FindText(text, size)) {
        Log("scan[%s]: .text not found", label);
        return nullptr;
    }
    const size_t n = pat.bytes.size();
    const uint8_t* hit = nullptr;
    int count = 0;
    for (size_t i = 0; i + n <= size; ++i) {
        size_t j = 0;
        while (j < n && (pat.wild[j] || text[i + j] == pat.bytes[j])) ++j;
        if (j == n) {
            if (++count == 1) hit = text + i;
            else if (count <= 4) Log("scan[%s]: extra match at %p", label, text + i);
        }
    }
    if (count == 0) {
        Log("scan[%s]: no match", label);
        return nullptr;
    }
    if (count > 1) {
        Log("scan[%s]: AMBIGUOUS (%d matches, first %p)", label, count, hit);
        return nullptr;
    }
    Log("scan[%s]: unique match at %p (exe+0x%llX)", label, hit,
        static_cast<unsigned long long>(hit - ExeBase()));
    return hit;
}

}  // namespace rn
