// aobcheck <Maine-Win64-Shipping.exe>
// Scans the exe file's .text with the DLL's own pattern code and signature table, and checks every
// signature matches exactly once at its expected RVA. Exit 0 = all OK, 1 = mismatch, 2 = bad input.
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

#include "Pattern.hpp"
#include "Signatures.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: aobcheck <exe>\n");
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (file.size() < 0x400) {
        fprintf(stderr, "cannot read %s\n", argv[1]);
        return 2;
    }
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(file.data() + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    const IMAGE_SECTION_HEADER* text = nullptr;
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (strncmp(reinterpret_cast<const char*>(sec[i].Name), ".text", IMAGE_SIZEOF_SHORT_NAME) == 0) text = &sec[i];
    if (!text) {
        fprintf(stderr, "no .text\n");
        return 2;
    }
    const uint8_t* data = file.data() + text->PointerToRawData;
    const size_t size = (text->SizeOfRawData < text->Misc.VirtualSize) ? text->SizeOfRawData : text->Misc.VirtualSize;

    int bad = 0;
    for (const auto& s : rn::kSignatures) {
        rn::Pattern pat;
        if (!rn::ParsePattern(s.pattern, pat)) {
            printf("FAIL %-72s bad pattern\n", s.label);
            ++bad;
            continue;
        }
        auto hits = rn::FindAll(data, size, pat, 4);
        if (hits.size() != 1) {
            printf("FAIL %-72s %zu matches\n", s.label, hits.size());
            ++bad;
            continue;
        }
        unsigned rva = static_cast<unsigned>(text->VirtualAddress + hits[0]);
        bool ok = rva == s.expectedRva;
        printf("%s %-72s unique at RVA 0x%X (expected 0x%X, %zu bytes)\n", ok ? "OK  " : "FAIL", s.label, rva,
               s.expectedRva, pat.bytes.size());
        bad += ok ? 0 : 1;
    }
    printf(bad ? "FAILED: %d signature(s)\n" : "OK: all %zu signatures unique at expected RVAs\n",
           bad ? static_cast<size_t>(bad) : std::size(rn::kSignatures));
    return bad ? 1 : 0;
}
