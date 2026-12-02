#pragma once

#include "MachOImage.hpp"

#include <string_view>

namespace zzz {

enum class ClientRegion { mainland, international };

struct ClientProfile {
    ClientRegion region;
    std::string_view bundleID;
    std::string_view version;
    std::string_view build;
    ImageUUID unityUUID;
    uint32_t stringNew;
    uint32_t stringNewCall;
    bool adaptive;
};

inline constexpr ClientProfile Mainland331{
    ClientRegion::mainland, "com.miHoYo.Nap", "3.3.1", "4",
    {0xc1, 0x97, 0x5e, 0x80, 0x31, 0xbe, 0x34, 0x6f, 0x91, 0x63, 0x4e, 0xae, 0x22, 0xfc, 0xaf, 0xce},
    0x130a6e08, 0x952b4034, false,
};

inline constexpr ClientProfile International331{
    ClientRegion::international, "com.HoYoverse.Nap", "3.3.1", "4",
    {0x9b, 0x44, 0x66, 0xdb, 0x00, 0x6e, 0x37, 0x76, 0xbf, 0x0a, 0x3d, 0x14, 0x4d, 0x66, 0xee, 0x57},
    0x130abee4, 0x95306a91, false,
};

inline const ClientProfile *FindClient(std::string_view bundleID, std::string_view version, std::string_view build) {
    for (const auto *client : std::array{&Mainland331, &International331}) {
        if (bundleID == client->bundleID && version == client->version && build == client->build) return client;
    }
    return nullptr;
}

inline bool MatchesStringNew(const MachOImage &image, const ClientProfile &client) {
    return image.matchesCode(client.stringNew, std::array{
        0xa9be4ff4u, 0xa9017bfdu, 0x910043fdu, 0xaa0003f3u, client.stringNewCall,
    });
}

} // namespace zzz
