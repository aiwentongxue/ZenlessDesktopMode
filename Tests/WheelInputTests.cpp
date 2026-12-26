#include "WheelControls.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using desktop::WheelInput;
using namespace desktop::wheel;

static bool Close(float value, float expected) { return std::abs(value - expected) < 1e-5f; }

int main() {
    WheelInput input{.85, .51, 900, 1, false, false, false};
    assert(input.valid());
    assert(Close(desktop::MapZoomValue(.5f, 1, false, false, desktop::CityMapZoomStep), .575f));
    assert(Close(desktop::MapZoomValue(.5f, 32, true, true, desktop::CityMapZoomStep), .425f));
    assert(Close(desktop::MapZoomValue(.1f, 8, false, false, desktop::CityMapZoomStep), .7f));
    assert(Close(desktop::MapZoomValue(.1f, 256, true, false, desktop::CityMapZoomStep), .7f));
    assert(desktop::MapZoomValue(.9f, 8, false, false, desktop::CityMapZoomStep) == 1.f);
    assert(desktop::MapZoomValue(.1f, -8, false, false, desktop::CityMapZoomStep) == 0.f);
    for (bool precise : {false, true}) {
        const double unit = precise ? 32. : 1.;
        for (double d : {-4., -1., -.25, .125, 1., 3.}) {
            const auto old = desktop::MapZoomValue(.5f, unit*d, precise, false, .05f);
            const auto next = desktop::MapZoomValue(.5f, unit*d, precise, false, desktop::CityMapZoomStep);
            assert(Close(next - .5f, (old - .5f) * 1.5f));
            assert(Close(desktop::MapZoomValue(next, unit*d, precise, true, desktop::CityMapZoomStep), .5f));
        }
    }
    for (double invalid : {0.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
        auto bad = input;
        bad.heightPoints = invalid;
        assert(!bad.valid());
        bad = input;
        bad.delta = invalid;
        assert(!bad.valid());
        assert(desktop::MapZoomValue(.25, bad.delta, false, false, desktop::CityMapZoomStep) == .25f);
    }
    input.x = 1.01; assert(!input.valid());
    input.x = .2; input.y = -.01; assert(!input.valid());
    input.y = std::numeric_limits<double>::quiet_NaN(); assert(!input.valid());
    struct Array { char header[24]{}; size_t count{1}; void *item{}; } array{};
    array.item = &input;
    assert(Components(&array).at(0) == &input && !Components(&array).at(1));
    assert(Components(nullptr).count == 0);
    array.count = 513;
    assert(Components(&array).count == 0 && !Components(&array).at(0));
    puts("Wheel: map distances, bounds, units, invalid input and array guards passed");
}
