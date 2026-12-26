#pragma once

#include <algorithm>
#include <cmath>

namespace desktop {

// Fraction of the city map slider per physical notch or 32 precise points.
inline constexpr float CityMapZoomStep = 0.075f;

inline float MapZoomValue(float current, double delta, bool precise, bool deviceInverted, float step) {
    if (!std::isfinite(current) || !std::isfinite(delta) || !std::isfinite(step) || step <= 0)
        return current;
    // One packet can contain multiple detents. Clamp only at the actual
    // ends of the slider, so splitting an event cannot change its distance.
    const double notches = (deviceInverted ? -delta : delta) / (precise ? 32.0 : 1.0);
    return static_cast<float>(std::clamp(current + notches * step, 0., 1.));
}

} // namespace desktop
