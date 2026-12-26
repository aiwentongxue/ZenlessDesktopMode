#pragma once

#import <CoreGraphics/CGEvent.h>
#import <Foundation/Foundation.h>
#import <objc/message.h>
#import <objc/runtime.h>
#include <cmath>

namespace desktop::wheel {

// AppKit supplies the user's scroll direction, including natural scrolling.
// Read the magnitude as a double. The integer accessor returns zero for some
// physical detents. Older systems and synthetic events may omit the raw field.
inline double LinearDelta(double reported, double raw, bool precise) {
    if (!std::isfinite(reported) || reported == 0) return 0;
    if (std::isfinite(raw) && raw != 0)
        return std::copysign(std::abs(raw), reported);
    if (precise) return reported;
    // An integral line event may contain multiple notches. A fractional
    // AppKit line from a conventional wheel is one speed-adjusted detent.
    return std::trunc(reported) == reported ? reported : std::copysign(1., reported);
}

struct MacWheel {
    double x{}, y{};
    bool precise{}, inverted{}, momentum{};

    explicit MacWheel(id event) {
        if (!event) return;
        precise = read<BOOL>(event, "hasPreciseScrollingDeltas");
        inverted = read<BOOL>(event, "isDirectionInvertedFromDevice");
        momentum = read<NSUInteger>(event, "momentumPhase") != 0;
        if (momentum) return;
        const auto cg = read<CGEventRef>(event, "CGEvent");
        const auto axis = [&](const char *selector, CGEventField field) {
            return LinearDelta(read<CGFloat>(event, selector),
                               cg ? CGEventGetDoubleValueField(cg, field) : 0., precise);
        };
        x = axis("scrollingDeltaX", kCGScrollWheelEventRawDeltaAxis2);
        y = axis("scrollingDeltaY", kCGScrollWheelEventRawDeltaAxis1);
    }

private:
    template<class Result>
    static Result read(id event, const char *name) {
        return reinterpret_cast<Result (*)(id, SEL)>(objc_msgSend)(event, sel_registerName(name));
    }
};

} // namespace desktop::wheel
