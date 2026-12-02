#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace desktop::compat {

struct Instruction {
    uint32_t value;
    uint32_t mask;
};

struct Signature {
    // Number of words from the start of the signature to its output address.
    unsigned output;
    unsigned anchor;
    std::span<const Instruction> words;
};

struct Text {
    uint32_t address;
    std::span<const uint32_t> words;

    std::optional<uint32_t> at(uint32_t location) const {
        if (location < address || (location - address) % 4) return std::nullopt;
        const size_t index = (location - address) / 4;
        return index < words.size() ? std::optional(words[index]) : std::nullopt;
    }
};

inline bool MatchesAt(Text text, Signature signature, uint32_t address) {
    if (address < text.address || (address - text.address) % 4 ||
        signature.output >= signature.words.size()) return false;
    const size_t index = (address - text.address) / 4;
    if (index < signature.output) return false;
    const size_t first = index - signature.output;
    if (first > text.words.size() || signature.words.size() > text.words.size() - first) return false;
    for (size_t i = 0; i < signature.words.size(); ++i) {
        if ((text.words[first + i] & signature.words[i].mask) != signature.words[i].value) return false;
    }
    return true;
}

// A signature must describe a single location before the caller can use it.
// Relocatable immediates may be masked, but the caller validates their decoded
// targets separately against the expected sections and cross-references.
inline std::optional<uint32_t> FindUnique(Text text, Signature signature) {
    const auto words = signature.words;
    if (words.empty() || words.size() > text.words.size() || signature.output >= words.size() ||
        signature.anchor >= words.size() || words[signature.anchor].mask != UINT32_MAX) return std::nullopt;
    const auto anchor = words[signature.anchor].value;
    std::optional<uint32_t> match;
    for (size_t i = signature.anchor, end = text.words.size() - words.size() + signature.anchor; i <= end; ++i) {
        if (text.words[i] != anchor) continue;
        const size_t start = i - signature.anchor;
        const uint64_t result = uint64_t{text.address} + 4 * (start + signature.output);
        if (result > UINT32_MAX) break;
        const auto location = static_cast<uint32_t>(result);
        if (!MatchesAt(text, signature, location)) continue;
        if (match) return std::nullopt;
        match = location;
    }
    return match;
}

constexpr int64_t SignedImmediate(uint32_t value, unsigned bits) {
    const int64_t sign = int64_t{1} << (bits - 1);
    return (value ^ sign) - sign;
}

inline std::optional<uint32_t> BranchTarget(Text text, uint32_t address) {
    const auto instruction = text.at(address);
    if (!instruction || (*instruction & 0x7c000000) != 0x14000000) return std::nullopt;
    const int64_t result = int64_t{address} + 4 * SignedImmediate(*instruction & 0x03ffffff, 26);
    if (result < 0 || result > UINT32_MAX || !text.at(static_cast<uint32_t>(result))) return std::nullopt;
    return static_cast<uint32_t>(result);
}

inline std::optional<uint32_t> PageAddress(Text text, uint32_t address) {
    const auto instruction = text.at(address);
    if (!instruction || (*instruction & 0x9f000000) != 0x90000000) return std::nullopt;
    const auto immediate = ((*instruction >> 5) & 0x7ffff) * 4 + ((*instruction >> 29) & 3);
    const int64_t page = (address & ~uint32_t{4095}) + 4096 * SignedImmediate(immediate, 21);
    if (page < 0 || page > UINT32_MAX) return std::nullopt;
    return static_cast<uint32_t>(page);
}

// Resolve an ADRP followed by an ADD or a scaled integer load/store that uses
// its register. The caller supplies the site through a verified fingerprint.
inline std::optional<uint32_t> PageReference(Text text, uint32_t pageAt, uint32_t useAt) {
    const auto first = text.at(pageAt), second = text.at(useAt), page = PageAddress(text, pageAt);
    if (!first || !second || !page || (*first & 31) != ((*second >> 5) & 31)) return std::nullopt;
    uint32_t offset = (*second >> 10) & 4095;
    if ((*second & 0xff000000) == 0x91000000) {
        offset <<= (*second & 0x00400000) ? 12 : 0;
    } else if ((*second & 0x3b000000) == 0x39000000 && !(*second & 0x04000000)) {
        offset <<= *second >> 30;
    } else {
        return std::nullopt;
    }
    if (offset > UINT32_MAX - *page) return std::nullopt;
    return *page + offset;
}

} // namespace desktop::compat
