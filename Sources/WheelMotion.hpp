#pragma once

#include "MenuWheel.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace desktop::wheel {

inline double Now() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Only numeric state survives a frame. Reacquire the visible control before
// every write so a dialog or a newly created map cannot inherit old motion.
class WheelMotion {
public:
    enum class Kind { list, zoom };
    static constexpr double duration = .120; // Map zoom
    static constexpr double listDuration = .175;
    bool active() const { return active_; }
    bool rendering() const { return rendering_; }
    bool scrollingList() const { return active_ && kind_ == Kind::list; }
    void cancel() { active_ = false; }

    template<typename Route>
    bool receive(const WheelInput &event, double now, Route route) {
        if (event.momentum) return true;
        if (!event.valid() || !std::isfinite(now)) return false;
        if (active_ && (now < lastTime_ || now > end_ + .06)) cancel();
        input_ = event;
        now_ = now;
        matched_ = false;
        const bool handled = route(input_, *this);
        if (!matched_) cancel();
        return handled;
    }

    template<typename Route>
    void frame(double now, Route route) {
        if (!active_) return;
        if (!std::isfinite(now) || now < lastTime_ || now > end_ + .06) {
            cancel();
            return;
        }
        if (now == lastTime_) return;
        now_ = now;
        matched_ = false;
        rendering_ = true;
        route(input_, *this);
        rendering_ = false;
        if (!matched_) cancel();
    }

    // Store relative travel only. Recycled rows can move the content anchor
    // in either direction, even when every wheel event has the same sign.
    double scrollBy(int instance, double lines, int scope = 0) {
        const bool same = scrollingList() && id_ == instance && scope_ == scope;
        if (!rendering_) {
            if (!instance) return lines;
            if (!same) {
                remaining_ = velocity_ = 0.;
                lastTime_ = now_;
            }
            remaining_ += lines;
            if (velocity_ * remaining_ <= 0.) velocity_ = 0.;
            id_ = instance;
            scope_ = scope;
            kind_ = Kind::list;
            matched_ = true;
            end_ = now_ + listDuration;
            active_ = remaining_ != 0.;
            return 0.;
        }
        if (!same) return 0.;
        matched_ = true;
        if (now_ >= end_) {
            cancel();
            return remaining_;
        }

        // Cubic Hermite from the last rendered frame to the destination,
        // at rest there. A new notch adds distance while retaining velocity.
        // Limit the slope so a short reversal cannot overshoot the target.
        const double span = end_ - lastTime_;
        const double u = (now_ - lastTime_) / span;
        const double v = 1. - u;
        const double slope = std::copysign(
            std::min(std::abs(velocity_) * span, 3. * std::abs(remaining_)), remaining_);
        const double step = remaining_ * u * u * (3. - 2. * u) + slope * u * v * v;
        velocity_ = v * (6. * u * remaining_ + (1. - 3. * u) * slope) / span;
        remaining_ -= step;
        lastTime_ = now_;
        return step;
    }

    // Add new input to the destination, never to the intermediate position.
    // Repeated input can extend the finish time, but does not reset the clock
    // of the previous rendered frame, even at high mouse report rates.
    template<typename Target>
    float position(Kind kind, int instance, float current, Target target) {
        if (!std::isfinite(current)) return current;
        // Sliders track a fraction of their range.
        constexpr float tolerance = .002f;
        const bool same = active_ && kind == kind_ && instance == id_ &&
                          std::abs(current - shown_) < tolerance;
        if (rendering_) {
            if (!same) return current;
            matched_ = true;
            if (now_ >= end_) {
                cancel();
                return goal_;
            }
            const double left = (end_ - now_) / (end_ - lastTime_);
            lastTime_ = now_;
            shown_ = static_cast<float>(goal_ + (shown_ - goal_) * left * left);
            return shown_;
        }
        const float next = target(same ? goal_ : current);
        if (!std::isfinite(next)) return current;
        if (!instance) return next;
        if (!same) {
            shown_ = current;
            lastTime_ = now_;
        }
        kind_ = kind;
        id_ = instance;
        goal_ = next;
        end_ = now_ + duration;
        matched_ = true;
        active_ = goal_ != shown_;
        return current;
    }

private:
    WheelInput input_{};
    Kind kind_{};
    int id_{}, scope_{};
    double remaining_{}, velocity_{};
    float goal_{}, shown_{};
    double now_{}, lastTime_{}, end_{};
    bool active_{}, rendering_{}, matched_{};
};

} // namespace desktop::wheel
