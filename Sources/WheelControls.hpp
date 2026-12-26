#pragma once

#include "MapWheel.hpp"
#include "WheelMotion.hpp"
#include <cstdint>
#include <cstring>

namespace desktop::wheel {

// Both games validate method entry points in their own runtime loaders. Keep
// method metadata only. Never cache a scene object between scroll events.
struct Method {
    uintptr_t code{};
    const void *metadata{};

    explicit operator bool() const { return code && metadata; }
    template<class Result = void *, class... Args>
    Result call(Args... args) const {
        using Function = Result (*)(Args..., const void *);
        return reinterpret_cast<Function>(code)(args..., metadata);
    }
};

using Resolver = Method (*)(const char *, const char *, const char *, const char *, int);
using String = void *(*)(const char *);
constexpr const char *Core = "UnityEngine.CoreModule.dll";
constexpr const char *Module = "UnityEngine.UIModule.dll";
constexpr const char *UI = "UnityEngine.UI.dll";
constexpr const char *Engine = "UnityEngine";
constexpr const char *Controls = "UnityEngine.UI";
struct Point { float x, y; };
struct Rect { float x, y, width, height; };

// GetComponentsInternal returns a managed array. Iterate only the initialized
// reference slots of the array from this call, in draw hierarchy order.
struct Components {
    void *items{};
    size_t count{};
    explicit Components(void *array, size_t limit = 512) {
        if (!array) return;
        std::memcpy(&count, static_cast<const char *>(array) + 24, sizeof(count));
        if (count > limit) { count = 0; return; }
        items = array;
    }
    void *at(size_t i) const {
        if (i >= count) return nullptr;
        void *v{};
        std::memcpy(&v, static_cast<const char *>(items) + 32 + sizeof(void *) * i, sizeof(v));
        return v;
    }
};

struct Geometry {
    Resolver resolve;
    String string;
    Method identity = resolve(Core, Engine, "Object", "GetInstanceID", 0);
    int id(void *object) const { return identity && object ? identity.call<int>(object) : 0; }
    Method find = resolve(Core, Engine, "GameObject", "Find", 1);
    Method component = resolve(Core, Engine, "GameObject", "GetComponentByName", 1);
    Method enabled = resolve(Core, Engine, "Behaviour", "get_isActiveAndEnabled", 0);
    Method transform = resolve(Core, Engine, "Component", "get_transform", 0);
    Method owner = resolve(Core, Engine, "Component", "get_gameObject", 0);
    Method rect = resolve(Core, Engine, "RectTransform", "get_rect", 0);
    Method local = resolve(Module, Engine, "RectTransformUtility", "ScreenPointToLocalPointInRectangle", 4);
    Method camera = resolve(Module, Engine, "Canvas", "get_worldCamera", 0);
    Method width = resolve(Core, Engine, "Screen", "get_width", 0);
    Method height = resolve(Core, Engine, "Screen", "get_height", 0);

    bool ready() const {
        return string && find && component && enabled && transform && owner && rect && local &&
               camera && width && height;
    }

    void *object(const char *path) const { return find.call(string(path)); }
    void *on(void *object, const char *type) const {
        return object ? component.call(object, string(type)) : nullptr;
    }
    Point pixels(const WheelInput &input) const {
        return {static_cast<float>(width.call<int>() * input.x), static_cast<float>(height.call<int>() * input.y)};
    }

    // Project both the hit and a one-point displacement through the current
    // canvas. This accounts for window scaling, render scale and letterboxing.
    bool hit(void *view, void *cam, Point screen, const WheelInput &input, Rect &bounds, double &units) const {
        if (!view) return false;
        bounds = rect.call<Rect>(view);
        Point at{}, next{};
        if (!(bounds.width > 0 && bounds.height > 0) ||
            !local.call<bool>(view, screen, cam, &at) ||
            !(at.x >= bounds.x && at.x <= bounds.x + bounds.width &&
              at.y >= bounds.y && at.y <= bounds.y + bounds.height)) return false;
        screen.y += static_cast<float>(height.call<int>() / input.heightPoints);
        if (!local.call<bool>(view, screen, cam, &next)) return false;
        units = std::abs(next.y - at.y);
        return std::isfinite(units) && units > 0;
    }
};

struct MapSlider {
    Resolver resolve;
    Method interactable = resolve(UI, Controls, "Selectable", "IsInteractable", 0);
    Method read = resolve(UI, Controls, "Slider", "get_normalizedValue", 0);
    Method write = resolve(UI, Controls, "Slider", "set_normalizedValue", 1);

    bool zoom(const Geometry &ui, void *object, const WheelInput &input, float step,
              WheelMotion &motion) const {
        if (!object || !interactable || !read || !write) return false;
        void *slider = ui.on(object, "Slider");
        if (!slider || !ui.enabled.call<bool>(slider) || !interactable.call<bool>(slider)) return false;
        if (input.momentum) return true;
        const float current = read.call<float>(slider);
        if (!std::isfinite(current)) return false;
        const float target = motion.position(WheelMotion::Kind::zoom, ui.id(slider), current, [&](float base) {
            return MapZoomValue(base, input.delta, input.precise, input.deviceInverted, step);
        });
        if (target != current) write.call<void>(slider, target);
        return true;
    }
};

} // namespace desktop::wheel
