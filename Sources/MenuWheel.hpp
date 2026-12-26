#pragma once

#include <cmath>

namespace desktop {

// Coordinates are relative to the game's Metal view, with Unity's lower-left origin.
struct WheelInput {
    double x{}, y{}, heightPoints{};
    double delta{};
    bool precise{}, deviceInverted{}, momentum{};

    bool valid() const {
        return x >= 0 && x <= 1 && y >= 0 && y <= 1 &&
               std::isfinite(heightPoints) && heightPoints > 0 && std::isfinite(delta) && delta != 0;
    }
};

} // namespace desktop
