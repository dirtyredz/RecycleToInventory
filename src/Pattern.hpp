#pragma once
// IDA-style byte patterns ("48 85 D2 0F 84 ?? ?? ?? ??"): parse and match over a buffer.
// Pure functions, shared by the DLL's in-process scan and tools/aobcheck.
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rn {

struct Pattern {
    std::vector<uint8_t> bytes;
    std::vector<bool> wild;
};

bool ParsePattern(const char* text, Pattern& out);

// Offsets of every match in [data, data+size), stopping after `limit` matches.
std::vector<size_t> FindAll(const uint8_t* data, size_t size, const Pattern& pat, size_t limit = 4);

}  // namespace rn
