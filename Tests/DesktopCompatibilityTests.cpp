#include "AdaptiveCompatibility.hpp"

#include <array>
#include <cassert>

using namespace desktop::compat;

int main() {
    constexpr std::array Pattern{
        Instruction{0xa9be4ff4, UINT32_MAX},
        Instruction{0x94000000, 0xfc000000},
        Instruction{0xd65f03c0, UINT32_MAX},
    };
    const Signature signature{1, 0, Pattern};
    constexpr std::array one{0xd503201fu, 0xa9be4ff4u, 0x94000002u, 0xd65f03c0u, 0xd65f03c0u};
    constexpr std::array two{
        0xa9be4ff4u, 0x94000001u, 0xd65f03c0u, 0xa9be4ff4u, 0x94000002u, 0xd65f03c0u,
    };
    constexpr std::array changed{0xa9be4ff4u, 0x14000002u, 0xd65f03c0u};
    assert(FindUnique({0x2000, one}, signature) == 0x2008);
    assert(FindUnique({0x8000, one}, signature) == 0x8008);
    assert(!FindUnique({0x2000, two}, signature));
    assert(!FindUnique({0x2000, changed}, signature));
    assert(!FindUnique({0x2000, one}, {1, 1, Pattern}));
    assert(!MatchesAt({0x2000, one}, signature, 0x2009));
    assert(!MatchesAt({0x2000, one}, signature, 0x2014));
    assert(BranchTarget({0x2000, one}, 0x2008) == 0x2010);
    constexpr std::array backwards{0xd503201fu, 0x97ffffffu, 0x94001000u};
    assert(BranchTarget({0x3000, backwards}, 0x3004) == 0x3000);
    assert(!BranchTarget({0x3000, backwards}, 0x3008));
    assert(!BranchTarget({0x3000, backwards}, 0x3000));

    constexpr std::array references{0xb0000008u, 0x91012108u, 0xf9404900u, 0x91012109u};
    assert(PageReference({0x5000, references}, 0x5000, 0x5004) == 0x6048);
    assert(PageReference({0x5000, references}, 0x5000, 0x5008) == 0x6090);
    assert(!PageReference({0x5000, references}, 0x5000, 0x5010));

    // The UI event binding can reuse an ADRP base later in the callback.
    constexpr std::array binding{
        0xb0000008u, 0x91012108u, 0xd503201fu, 0xd503201fu, 0x91400909u, 0xf9400920u,
    };
    assert(zzz::ExtendedPageReference({0x6000, binding}, 0x6000, 16) == 0x9058);
    assert(!zzz::ExtendedPageReference({0x6000, binding}, 0x6000));
    auto wrongBase = binding;
    wrongBase[5] = 0xf9400940u;
    assert(!zzz::ExtendedPageReference({0x6000, wrongBase}, 0x6000, 16));
}
