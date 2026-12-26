#import <AppKit/AppKit.h>
#include "MacWheel.hpp"
#include "WheelControls.hpp"

#include <array>
#include <cassert>
#include <cstdio>
#include <limits>

using namespace desktop::wheel;
using desktop::WheelInput;

// Only construct in-memory events. No event tap, delivery or UI is needed.
static MacWheel packet(double raw, double reported, bool momentum = false) {
    auto cg = CGEventCreateScrollWheelEvent(nullptr, kCGScrollEventUnitLine, 1, -1);
    CGEventSetDoubleValueField(cg, kCGScrollWheelEventFixedPtDeltaAxis1, reported);
    CGEventSetDoubleValueField(cg, kCGScrollWheelEventRawDeltaAxis1, raw);
    if (momentum) CGEventSetIntegerValueField(cg, kCGScrollWheelEventMomentumPhase, 2);
    NSEvent *event = [NSEvent eventWithCGEvent:cg];
    assert(event && !event.hasPreciseScrollingDeltas);
    MacWheel wheel(event);
    CFRelease(cg);
    return wheel;
}

static float travel(double interval, double frameRate, std::array<double, 3> input) {
    WheelMotion motion;
    float value = .5f;
    auto route = [&](const WheelInput &event, WheelMotion &state) {
        auto before = value;
        value = state.position(WheelMotion::Kind::zoom, 17, value, [&](float base) {
            return desktop::MapZoomValue(base, event.delta, event.precise, event.deviceInverted, .09f);
        });
        assert(value <= before && value > .2299f);
        return true;
    };
    double now = 0;
    for (size_t i = 0; i < input.size(); ++i) {
        const double at = i * interval;
        while (now < at) {
            motion.frame(now, route);
            now += 1. / frameRate;
        }
        const auto wheel = packet(1., input[i]);
        assert(wheel.y == -1 && wheel.x == 0);
        assert(motion.receive({.4, .6, 900, wheel.y}, at, route));
    }
    const auto initial = value;
    const double last = (input.size() - 1) * interval;
    while (now < last + WheelMotion::duration / 2) {
        motion.frame(now, route);
        now += 1. / frameRate;
    }
    assert(value < initial && value > .230001f);
    while (now < last + .2) {
        motion.frame(now, route);
        now += 1. / frameRate;
    }
    assert(!motion.active());
    return value;
}

int main() {
    @autoreleasepool {
        assert(packet(3, -.1).y == -3 && packet(-1, 5).y == 1);
        assert(packet(.25, -.1).y == -.25);
        assert(packet(1, -.1, true).momentum && packet(1, -.1, true).y == 0);
        assert(LinearDelta(-.341751, 0, false) == -1);
        assert(LinearDelta(-3, 0, false) == -3);
        assert(LinearDelta(-2.5, 0, true) == -2.5);
        assert(LinearDelta(-3.5, .5, true) == -.5);
        assert(LinearDelta(0, 1, false) == 0);
        assert(LinearDelta(std::numeric_limits<double>::infinity(), 1, true) == 0);
        // Same three hardware detents observed with slow and fast spins.
        for (double hz : {30., 60., 120., 144.}) {
            const float slow = travel(.45, hz, {-.100006, -.100006, -.100006});
            const float fast = travel(.09, hz, {-.100006, -.341751, -.100006});
            const float burst = travel(.001, hz, {-.1, -4., -12.});
            assert(std::abs(slow - .23f) < 1.e-6f && slow == fast && slow == burst);
        }
        WheelMotion motion;
        float value = .45f;
        int target = 7;
        auto route = [&](const WheelInput &event, WheelMotion &state) {
            value = state.position(WheelMotion::Kind::zoom, target, value, [&](float base) {
                return desktop::MapZoomValue(base, event.delta, false, false, .05f);
            });
            return true;
        };
        WheelInput input{.5, .5, 800, 3};
        assert(motion.receive(input, 1, route) && value == .45f);
        motion.frame(1.03, route);
        assert(value > .45f && value < .6f);
        const auto part = value;
        input.delta = -3;
        motion.receive(input, 1.03, route);
        motion.frame(1.06, route);
        assert(value < part && value > .45f);
        motion.frame(1.16, route);
        assert(std::abs(value - .45f) < 1.e-6f);
        motion.receive(input, 2, route);
        input.momentum = true;
        motion.receive(input, 2.01, route);
        motion.frame(2.14, route);
        assert(std::abs(value - .3f) < 1.e-6f);
        input.momentum = false;
        const auto prior = value;
        motion.receive(input, 3, route);
        target++;
        motion.frame(3.04, route);
        assert(!motion.active() && value == prior);
        motion.receive(input, 4, route);
        motion.cancel();
        motion.frame(4.09, route);
        assert(!motion.active() && value == prior);
        motion.receive(input, 5, route);
        value = .9f; // A direct drag supersedes the wheel animation.
        motion.frame(5.02, route);
        assert(!motion.active() && value == .9f);
        motion.receive(input, 6, route);
        motion.frame(9, route);
        assert(!motion.active() && value == .9f);
        puts("Wheel: raw detents, momentum, equal endpoints at 30-144 Hz, reversal and cancellation passed");
    }
}
