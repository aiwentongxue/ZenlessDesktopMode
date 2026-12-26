#pragma once

#include "WheelControls.hpp"
#include <limits>

namespace desktop::wheel {

using ClassCheck = bool (*)(void *, const char *);

// Grid views round any nonzero input to at least one row. Keep fractions
// for this grid across slow events, independent of packet rate and pauses.
struct GridSteps {
    int instance{};
    double remainder{};

    double take(int id, double lines) {
        if (id != instance || lines * remainder < 0) remainder = 0;
        instance = id;
        double total = remainder + lines;
        // Ten 0.1-line packets can add up to just below one whole row.
        const double nearest = std::round(total);
        if (std::abs(total - nearest) < 1e-10) total = nearest;
        const double steps = std::trunc(total);
        remainder = total - steps;
        return steps;
    }
};

// Use the table's own update path. Content is a moving window of recycled
// rows. Its height and anchored position do not describe the full list.
struct TableWheel {
    Resolver resolve;
    static constexpr const char *Events = "UnityEngine.EventSystems";
    Method current = resolve(UI, Events, "EventSystem", "get_current", 0);
    Method module = resolve(UI, Events, "EventSystem", "get_currentInputModule", 0);
    Method acquire = resolve(UI, Events, "PointerInputModule", "GetPointerData", 3);
    Method remove = resolve(UI, Events, "PointerInputModule", "RemovePointerData", 1);
    Method setId = resolve(UI, Events, "PointerEventData", "set_pointerId", 1);
    Method position = resolve(UI, Events, "PointerEventData", "set_position", 1);
    Method wheelDelta = resolve(UI, Events, "PointerEventData", "set_scrollDelta", 1);
    Method press = resolve(UI, Events, "PointerEventData", "set_pressPosition", 1);
    Method pointerDelta = resolve(UI, Events, "PointerEventData", "set_delta", 1);
    Method button = resolve(UI, Events, "PointerEventData", "set_button", 1);
    Method dragging = resolve(UI, Events, "PointerEventData", "set_dragging", 1);
    Method scroll = resolve("Logic.dll", "", "MonoUITableScrollV2",
                            "UnityEngine.EventSystems.IScrollHandler.OnScroll", 1);
    Method prepare = resolve("Logic.dll", "", "MonoUITableScrollV2", "OnInitializePotentialDrag", 1);
    Method begin = resolve("Logic.dll", "", "MonoUITableScrollV2", "OnBeginDrag", 1);
    Method drag = resolve("Logic.dll", "", "MonoUITableScrollV2", "OnDrag", 1);
    Method end = resolve("Logic.dll", "", "MonoUITableScrollV2", "OnEndDrag", 1);

    // The detached pointer has no press raycast camera. Project both
    // positions using the same null camera the table will use for the drag.
    bool displacement(const Geometry &ui, void *view, Point point, double lines, float &dy) const {
        if (!view || !press || !pointerDelta || !button || !dragging || !prepare || !begin || !drag || !end)
            return false;
        constexpr float span = 32.f;
        constexpr double unitsPerLine = 88.;
        Point a{}, b{};
        if (!ui.local.call<bool>(view, point, static_cast<void *>(nullptr), &a) ||
            !ui.local.call<bool>(view, Point{point.x, point.y + span}, static_cast<void *>(nullptr), &b)) return false;
        const double scale = (b.y - a.y) / span;
        if (!std::isfinite(scale) || std::abs(scale) < 1e-6) return false;
        const double pixels = -lines * unitsPerLine / scale;
        if (!std::isfinite(pixels) || std::abs(pixels) > ui.height.call<int>() * 4.) return false;
        dy = static_cast<float>(pixels);
        return std::isfinite(point.y + dy);
    }

    bool send(const Geometry &ui, ClassCheck is, void *view, void *table, Point point,
              double lines, bool nativeScroll) const {
        if (!current || !module || !acquire || !remove || !setId || !position || !wheelDelta ||
            !std::isfinite(lines) || std::abs(lines) > std::numeric_limits<float>::max() ||
            !is(table, "MonoUITableScrollV2")) return false;
        if (!lines) return true;
        float dy{};
        if (nativeScroll ? !scroll : !displacement(ui, view, point, lines, dy)) return false;
        void *system = current.call();
        void *source = system ? module.call(system) : nullptr;
        if (!is(source, "StandaloneInputModule")) return false;

        // Allocate a fresh event, remove it from the module's pointer table
        // and never touch a real button, click, drag or OS cursor.
        constexpr int temporaryId = -4080;
        void *event = nullptr;
        if (!acquire.call<bool>(source, temporaryId, &event, true) || !event) return false;
        remove.call<void>(source, event);
        if (!is(event, "PointerEventData")) return false;
        setId.call<void>(event, -1);
        position.call<void>(event, point);
        if (nativeScroll) {
            // Grids snap to full rows. Retain native snapping and loading.
            wheelDelta.call<void>(event, Point{0, static_cast<float>(lines)});
            scroll.call<void>(table, event);
            return true;
        }

        // Complete the gesture in the same update. This gives the table
        // its exact displacement without sampling a fling velocity or
        // scheduling another batch after the wheel has stopped.
        button.call<void>(event, 0);
        press.call<void>(event, point);
        wheelDelta.call<void>(event, Point{});
        prepare.call<void>(table, event);
        begin.call<void>(table, event);
        dragging.call<void>(event, true);
        position.call<void>(event, Point{point.x, point.y + dy});
        pointerDelta.call<void>(event, Point{0, dy});
        drag.call<void>(table, event);
        end.call<void>(table, event);
        return true;
    }
};

struct CityLists {
    Resolver resolve;
    ClassCheck is;
    GridSteps &rows;
    TableWheel wheel{resolve};
    Method runtimeType = resolve("mscorlib.dll", "System", "Object", "GetType", 0);
    Method collect = resolve(Core, Engine, "GameObject", "GetComponentsInternal", 6);
    Method objectTransform = resolve(Core, Engine, "GameObject", "get_transform", 0);
    Method child = resolve(Core, Engine, "Transform", "Find", 1);
    Method parent = resolve(Core, Engine, "Transform", "get_parent", 0);
    Method count = resolve(Core, Engine, "Transform", "get_childCount", 0);
    Method getChild = resolve(Core, Engine, "Transform", "GetChild", 1);
    Method active = resolve(Core, Engine, "GameObject", "get_activeInHierarchy", 0);
    Method blocks = resolve(Module, Engine, "CanvasGroup", "get_blocksRaycasts", 0);
    Method alpha = resolve(Module, Engine, "CanvasGroup", "get_alpha", 0);
    Method ignores = resolve(Module, Engine, "CanvasGroup", "get_ignoreParentGroups", 0);

    bool ready() const {
        return is && runtimeType && collect && objectTransform && child && parent && count &&
               getChild && active && blocks && alpha;
    }

    bool visible(const Geometry &ui, void *view, void *root) const {
        for (int depth = 0; view && depth < 64; ++depth) {
            void *group = ui.on(ui.owner.call(view), "CanvasGroup");
            if (group && ui.enabled.call<bool>(group)) {
                if (!blocks.call<bool>(group) || !(alpha.call<float>(group) > 0.001f)) return false;
                if (ignores && ignores.call<bool>(group)) return true;
            }
            if (view == root) return true;
            view = parent.call(view);
        }
        return false;
    }

    // Re-resolve the front page and its controls for every event. The city
    // map and its wrappers acquire a "(Clone)" suffix after a teleport.
    void *mapPage(const Geometry &ui, void *page) const {
        for (auto path : {"AdaptRoot/UrbanMapPage-Wrapper/SafeArea/UrbanMapPage",
                          "AdaptRoot/UrbanMapPage(Clone)-Wrapper/SafeArea/UrbanMapPage(Clone)"}) {
            void *map = child.call(page, ui.string(path));
            if (map && active.call<bool>(ui.owner.call(map))) return map;
        }
        return nullptr;
    }

    enum class Scope { page, region, popup };

    bool lists(const Geometry &ui, void *root, void *cam, void *rectType,
               const WheelInput &input, Scope scope, WheelMotion &motion, const GridSteps &previous) const {
        const bool regionPanel = scope == Scope::region;
        const auto point = ui.pixels(input);
        const auto array = collect.call(ui.owner.call(root), rectType, false, true, false, false, (void *)nullptr);
        const Components views(array, 32000);
        void *name = ui.string("Content");
        void *candidate = nullptr;
        void *candidateView = nullptr;
        auto deliver = [&](void *table, void *view, bool grid) {
            if (grid && motion.rendering()) return;
            const int id = ui.id(table);
            double lines = input.delta / (input.precise ? 40.0 : 1.0);
            if (std::abs(lines) > std::numeric_limits<float>::max()) return;
            bool nativeScroll = grid;
            if (grid) {
                rows = previous;
                lines = rows.take(id, lines);
            } else {
                // An unsupported projection gets just one native scroll.
                // Never replay a whole wheel event for each animation frame.
                float dy{};
                nativeScroll = !motion.rendering() && !wheel.displacement(ui, view, point, 1., dy);
                if (!nativeScroll) lines = motion.scrollBy(id, lines, static_cast<int>(scope));
            }
            if (lines && !wheel.send(ui, is, view, table, point, lines, nativeScroll)) {
                rows = {};
                motion.cancel();
            }
        };
        bool covered = false;
        for (size_t i = views.count; i > 0; --i) {
            void *view = views.at(i - 1);
            if (!view || !count.call<int>(view)) continue;
            void *body = child.call(view, name);
            if (!body) continue;
            Rect bounds{};
            double units{};
            bool inside = ui.hit(view, cam, point, input, bounds, units);
            if (!inside && scope == Scope::page) continue;
            void *table = ui.on(ui.owner.call(view), "MonoUITableScrollV2");
            if (!table || !ui.enabled.call<bool>(table) || !visible(ui, view, root)) continue;
            void *items = ui.owner.call(body);
            if (!items || !active.call<bool>(items) || !is(body, "RectTransform")) continue;
            const Rect size = ui.rect.call<Rect>(body);
            // A horizontal layout can arrange several vertical feed columns.
            // Exclude actual sideways strips, not the columns of a tall feed.
            if (size.width > bounds.width + 0.5f && ui.on(items, "HorizontalLayoutGroup")) continue;
            if (inside || scope == Scope::popup) covered = true;
            if (!(bounds.height > 0 && size.height > bounds.height + 0.5f)) continue;
            if (inside) {
                const bool grid = !regionPanel && ui.on(items, "GridLayoutGroup");
                deliver(table, view, grid);
                return true;
            }
            // The region heading and the arrows are part of the same panel.
            // Only use that panel's table when it is the single scroll target.
            if (!candidate) {
                candidate = table;
                candidateView = view;
            } else covered = true;
        }
        if (regionPanel && candidate && !covered) deliver(candidate, candidateView, false);
        return regionPanel || covered;
    }

    struct Layer {
        void *page{};
        void *camera{};
        void *type{};
    };

    Layer front(const Geometry &ui, const char *path) const {
        void *canvas = ui.object(path);
        void *host = ui.on(canvas, "Canvas");
        if (!host) return {};
        void *rect = objectTransform.call(canvas);
        if (!is(rect, "RectTransform")) return {};
        void *root = child.call(rect, ui.string("UIRoot"));
        if (!root) return {};
        const int n = count.call<int>(root);
        if (n <= 0 || n > 512) return {};
        for (int i = n - 1; i >= 0; --i) {
            void *page = getChild.call(root, i);
            if (page && active.call<bool>(ui.owner.call(page)) && visible(ui, page, page))
                return {page, ui.camera.call(host), runtimeType.call(rect)};
        }
        return {};
    }

    bool route(const Geometry &ui, const MapSlider &slider,
               const WheelInput &input, WheelMotion &motion) const {
        if (!input.valid() || input.momentum || !ui.ready() || !ready()) return false;
        // Keep fractions only across consecutive events on the same grid.
        const auto previous = rows;
        rows = {};
        return dispatch(ui, slider, input, motion, previous);
    }

    bool dispatch(const Geometry &ui, const MapSlider &slider, const WheelInput &input,
                  WheelMotion &motion, const GridSteps &previous) const {
        // Drop-downs live on the top canvas. A short list blocks the page
        // underneath. The empty transition wrapper left on maps must not.
        // Reacquire the visible table every frame. Only its original
        // instance and layer can receive the remaining displacement.
        const bool visitPage = !motion.rendering() || motion.scrollingList();
        const auto popup = front(ui, "/UIRootProxy/UICanvasTop");
        if (popup.page && popup.type &&
            lists(ui, popup.page, popup.camera, popup.type, input, Scope::popup, motion, previous)) return true;
        const auto [page, cam, type] = front(ui, "/UIRootProxy/UICanvas");
        if (!page || !type) return false;
        void *map = mapPage(ui, page);
        if (!map) return visitPage && lists(ui, page, cam, type, input, Scope::page, motion, previous);
        void *panel = child.call(map, ui.string("InfoPanel/Right02"));
        Rect bounds{};
        double units{};
        if (panel && is(panel, "RectTransform") && active.call<bool>(ui.owner.call(panel)) &&
            ui.hit(panel, cam, ui.pixels(input), input, bounds, units) && visible(ui, panel, page))
            return lists(ui, panel, cam, type, input, Scope::region, motion, previous);
        if (visitPage && lists(ui, page, cam, type, input, Scope::page, motion, previous)) return true;
        void *control = child.call(map, ui.string("Bottom/Right/Scale/Slider"));
        return control && slider.zoom(ui, ui.owner.call(control), input, CityMapZoomStep, motion);
    }
};

} // namespace desktop::wheel
