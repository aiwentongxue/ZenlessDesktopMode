#pragma once

#include <algorithm>
#include <cmath>

namespace desktop {

inline float MapZoomValue(float current, double delta, bool precise, bool deviceInverted, float step) {
    if (!std::isfinite(current) || !std::isfinite(delta)) return current;
    // Discrete wheels report lines. Precision devices report scroll points.
    const double notches = delta / (precise ? 32.0 : 1.0);
    const auto change = static_cast<float>(std::clamp(deviceInverted ? -notches : notches, -3.0, 3.0));
    return std::clamp(current + change * step, 0.0F, 1.0F);
}

} // namespace desktop
