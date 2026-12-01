#include "Pattern.hpp"

#include <cstdlib>
#include <string>

namespace rn {

bool ParsePattern(const char* text, Pattern& out) {
    std::string tok;
    for (const char* p = text;; ++p) {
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

std::vector<size_t> FindAll(const uint8_t* data, size_t size, const Pattern& pat, size_t limit) {
    std::vector<size_t> hits;
    const size_t n = pat.bytes.size();
    for (size_t i = 0; i + n <= size; ++i) {
        size_t j = 0;
        while (j < n && (pat.wild[j] || data[i + j] == pat.bytes[j])) ++j;
        if (j == n) {
            hits.push_back(i);
            if (hits.size() >= limit) break;
        }
    }
    return hits;
}

}  // namespace rn
