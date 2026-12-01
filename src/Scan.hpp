#pragma once
#include <cstddef>
#include <cstdint>

namespace rn {

// Scans the main exe's .text section for an IDA-style pattern, e.g.
// "48 89 5C 24 ?? 57 48 83 EC 20". Returns the address of the unique match,
// or nullptr (and logs) when there is no match or more than one.
const uint8_t* ScanMainExeText(const char* pattern, const char* label);

// Bounds of a section (".text", ".rdata") of the loaded main exe.
bool ExeSection(const char* name, const uint8_t*& begin, size_t& size);

}  // namespace rn
