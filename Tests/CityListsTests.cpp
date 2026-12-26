#include "CityLists.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace desktop::wheel;
using desktop::WheelInput;
using Meta = const void *;

namespace {
struct Node {
    Rect bounds{};
    Node *parent{}, *body{};
    bool active{true}, group{}, horizontal{}, table{};
    float value{.5f};
};
Node canvas, root, page, modal, map, panel, table, body, slider, newSlider, module, event;
Node top, topRoot, popup, popupTable, popupBody;
struct Array {
    char header[24]{};
    size_t count{1};
    Node *entries[2]{&table};
} rows, popupRows;
bool clone{}, collision{}, registered{}, validModule{true}, validBody{true};
unsigned sends{}, removes{}, drags{}, phase{};
bool grid{}, noProjection{};
Point initial{}, dragDistance{};
float traveled{};
int tableId = 3;
Point lastPosition{}, lastDelta{};
Node &node(void *p) { assert(p); return *static_cast<Node *>(p); }
void *text(const char *s) { return const_cast<char *>(s); }
std::string_view string(void *s) { return static_cast<char *>(s); }
bool is(void *o, const char *kind) {
    if (!o) return false;
    std::string_view name(kind);
    if (o == &module) return validModule && name == "StandaloneInputModule";
    if (o == &event) return name == "PointerEventData";
    if (name == "MonoUITableScrollV2") return node(o).table;
    return name == "RectTransform" && (o != &body || validBody);
}
template<class Fn> Method method(Fn f) { return {reinterpret_cast<uintptr_t>(f), &canvas}; }

Method resolve(const char *, const char *, const char *type, const char *name, int) {
    const std::string_view key(name);
    if (key == "Find" && std::string_view(type) == "GameObject")
        return method(+[](void *path, Meta) -> void * {
            if (string(path) == "/UIRootProxy/UICanvasTop") return &top;
            assert(string(path) == "/UIRootProxy/UICanvas");
            return &canvas;
        });
    if (key == "Find") return method(+[](void *at, void *s, Meta) -> void * {
        const auto path = string(s);
        if (at == &top && path == "UIRoot") return &topRoot;
        if (at == &canvas && path == "UIRoot") return &root;
        if (at == &page && path == (clone ? "AdaptRoot/UrbanMapPage(Clone)-Wrapper/SafeArea/UrbanMapPage(Clone)"
                                          : "AdaptRoot/UrbanMapPage-Wrapper/SafeArea/UrbanMapPage")) return &map;
        if (at == &map && path == "InfoPanel/Right02") return &panel;
        if (at == &map && path == "Bottom/Right/Scale/Slider") return clone ? &newSlider : &slider;
        if (path == "Content") return node(at).body;
        return nullptr;
    });
    if (key == "GetComponentByName") return method(+[](void *p, void *s, Meta) -> void * {
        const auto kind = string(s);
        if (kind == "GridLayoutGroup") return grid && p == &body ? p : nullptr;
        if (kind == "CanvasGroup") return node(p).group ? p : nullptr;
        if (kind == "HorizontalLayoutGroup") return node(p).horizontal ? p : nullptr;
        if (kind == "MonoUITableScrollV2") return node(p).table ? p : nullptr;
        return kind == "Canvas" || kind == "Slider" ? p : nullptr;
    });
    if (key == "GetComponentsInternal")
        return method(+[](void *p, void *kind, bool typed, bool recursive, bool inactive, bool parents,
                          void *result, Meta) -> void * {
            assert(kind == (p == &popup ? &top : &canvas));
            assert(!typed && recursive && !inactive && !parents && !result);
            if (p == &popup) return &popupRows;
            return p == &modal ? nullptr : &rows;
        });
    if (key == "get_childCount") return method(+[](void *p, Meta) { return p == &root ? 2 : 1; });
    if (key == "GetChild") return method(+[](void *at, int i, Meta) -> void * {
        if (at == &topRoot) return &popup;
        assert(at == &root);
        return i ? &modal : &page;
    });
    if (key == "get_parent") return method(+[](void *p, Meta) -> void * { return node(p).parent; });
    if (key == "get_rect") return method(+[](void *p, Meta) { return node(p).bounds; });
    if (key == "get_width" || key == "get_height") return method(+[](Meta) { return 1000; });
    if (key == "ScreenPointToLocalPointInRectangle")
        return method(+[](void *, Point p, void *cam, Point *local, Meta) {
            if (!cam && noProjection) return false;
            assert(!cam || cam == &canvas || cam == &top);
            *local = cam ? p : Point{p.x * 2, p.y * 2};
            return true;
        });
    if (key == "get_isActiveAndEnabled" || key == "get_activeInHierarchy" || key == "IsInteractable")
        return method(+[](void *p, Meta) { return node(p).active; });
    if (key == "get_blocksRaycasts") return method(+[](void *p, Meta) { return !node(p).group; });
    if (key == "get_alpha") return method(+[](void *, Meta) { return 1.f; });
    if (key == "get_ignoreParentGroups") return method(+[](void *, Meta) { return false; });
    if (key == "GetInstanceID") return method(+[](void *p, Meta) {
        return p == &slider ? 1 : p == &newSlider ? 2 : tableId;
    });
    if (key == "get_normalizedValue") return method(+[](void *p, Meta) { return node(p).value; });
    if (key == "set_normalizedValue") return method(+[](void *p, float f, Meta) { node(p).value = f; });
    if (key == "get_current") return method(+[](Meta) -> void * { return &canvas; });
    if (key == "get_currentInputModule") return method(+[](void *, Meta) -> void * { return &module; });
    if (key == "GetPointerData") return method(+[](void *p, int id, void **out, bool create, Meta) {
        assert(p == &module && id < -3 && create && !registered);
        *out = &event;
        registered = !collision;
        return registered;
    });
    if (key == "RemovePointerData") return method(+[](void *p, void *e, Meta) {
        assert(registered && p == &module && e == &event);
        registered = false; ++removes;
    });
    if (key == "set_pointerId") return method(+[](void *e, int id, Meta) {
        assert(e == &event && !registered && id == -1);
    });
    if (key == "set_position") return method(+[](void *e, Point p, Meta) {
        assert(e == &event && !registered); lastPosition = p;
    });
    if (key == "set_scrollDelta") return method(+[](void *e, Point p, Meta) {
        assert(e == &event && !registered); lastDelta = p;
    });
    if (key == "set_delta") return method(+[](void *e, Point p, Meta) {
        assert(e == &event && !registered && phase == 3); dragDistance = p;
    });
    if (key == "set_button") return method(+[](void *e, int button, Meta) {
        assert(e == &event && !registered && button == 0 && !phase);
    });
    if (key == "set_pressPosition") return method(+[](void *e, Point p, Meta) {
        assert(e == &event && !registered && p.x == lastPosition.x && p.y == lastPosition.y); initial = p;
    });
    if (key == "set_dragging") return method(+[](void *e, bool value, Meta) {
        assert(e == &event && !registered && value && phase == 2); phase = 3;
    });
    if (key == "OnInitializePotentialDrag") return method(+[](void *p, void *e, Meta) {
        assert(e == &event && !registered && p == &table && !phase); phase = 1;
    });
    if (key == "OnBeginDrag") return method(+[](void *p, void *e, Meta) {
        assert(e == &event && !registered && p == &table && phase == 1); phase = 2;
    });
    if (key == "OnDrag") return method(+[](void *p, void *e, Meta) {
        assert(e == &event && !registered && p == &table && phase == 3);
        assert(lastDelta.x == 0 && lastDelta.y == 0 && lastPosition.x == initial.x);
        assert(std::abs(lastPosition.y - initial.y - dragDistance.y) < .0001);
        traveled += dragDistance.y * 2.f;
        phase = 4;
    });
    if (key == "OnEndDrag") return method(+[](void *p, void *e, Meta) {
        assert(e == &event && !registered && p == &table && phase == 4);
        phase = 0; ++sends; ++drags;
    });
    if (key == "UnityEngine.EventSystems.IScrollHandler.OnScroll")
        return method(+[](void *p, void *e, Meta) {
            assert(e == &event && p == &table && !registered); ++sends;
        });
    if (key == "GetType" || key == "get_gameObject" || key == "get_transform" || key == "get_worldCamera")
        return method(+[](void *p, Meta) { return p; });
    return {};
}
} // namespace

int main() {
    for (int packets : {3, 10, 40, 100}) {
        for (double direction : {-1., 1.}) {
            GridSteps split;
            for (int i = 0; i < packets - 1; ++i)
                assert(split.take(11, direction / packets) == 0);
            assert(split.take(11, direction / packets) == direction);
            assert(split.remainder == 0);
        }
    }
    // Recycling a row changes its anchor, but can never truncate a gesture.
    for (double interval : {.001, .04, .12, .67}) {
        for (double hz : {30., 60., 120., 144.}) {
            WheelMotion animation;
            float total = 0;
            int inputs = 0;
            auto apply = [&](const WheelInput &e, WheelMotion &state) {
                total += state.scrollBy(7, static_cast<float>(e.delta));
                return true;
            };
            for (double clock = 0; clock < 15; clock += 1 / hz) {
                while (inputs < 20 && clock >= inputs * interval) {
                    animation.receive({.85, .38, 900, -1}, clock, apply);
                    ++inputs;
                }
                animation.frame(clock, apply);
            }
            assert(std::abs(total + 20.f) < .0001 && !animation.active());
        }
    }
    GridSteps steps;
    assert(steps.take(8, .025) == 0);
    assert(steps.take(8, .95) == 0);
    assert(steps.take(8, .025) == 1);
    assert(steps.take(8, 2.45) == 2);
    assert(steps.take(8, -1) == -1);
    assert(steps.take(8, -.5) == 0);
    assert(steps.take(9, -.5) == 0); // Different table
    assert(steps.take(9, -.5) == -1);
    assert(steps.take(9, 6) == 6);
    assert(steps.take(9, .0125) == 0);
    Geometry ui{resolve, text};
    MapSlider scale{resolve};
    GridSteps tables;
    CityLists menus{resolve, is, tables};
    modal.active = popup.active = false;
    panel.bounds = {700, 100, 300, 800}; panel.parent = &page;
    table.bounds = {700, 100, 300, 600}; table.parent = &panel; table.body = &body; table.table = true;
    body.bounds = {0, 0, 300, 1500};
    WheelInput input{.8, .4, 500, -1, false, false, false};
    WheelMotion motion;
    double now{};
    auto routeInput = [&](const WheelInput &e, WheelMotion &m) { return menus.route(ui, scale, e, m); };
    auto route = [&]() {
        now += 1;
        const bool ok = motion.receive(input, now, routeInput);
        const double finish = motion.scrollingList() ? WheelMotion::listDuration : WheelMotion::duration;
        motion.frame(now + finish + .01, routeInput);
        return ok;
    };
    popupTable.bounds = {700, 200, 200, 300};
    popupTable.parent = &popup; popupTable.table = true; popupTable.body = &popupBody;
    popupBody.bounds = popupTable.bounds;
    popupRows.entries[0] = &popupTable; popup.active = true;
    assert(route() && sends == 0 && removes == 0 && slider.value == .5f);
    input.x = .35;
    assert(route() && slider.value == .5f && sends == 0);
    popupRows.count = 0; // The same top canvas can hold an empty transition.
    input.x = .8;
    assert(route() && sends == 1 && removes == 1 && drags == 1 && traveled == 88);
    assert(initial.x == 800 && initial.y == 400 && slider.value == .5f);
    input.precise = true; input.delta = 10; input.deviceInverted = true;
    assert(route() && sends == 2 && drags == 2 && traveled == 66);
    input.y = .82; input.delta = 2000;
    assert(route() && sends == 3 && drags == 3 && traveled == 66 - 4400 && slider.value == .5f);
    input.delta = std::numeric_limits<double>::max();
    assert(route() && sends == 3 && removes == 3);
    input.delta = 2000;
    collision = true;
    assert(route() && sends == 3 && removes == 3);
    collision = false; validModule = false;
    assert(route() && sends == 3 && removes == 3);
    validModule = true; validBody = false;
    assert(route() && sends == 3);
    validBody = true; body.bounds.height = 500;
    assert(route() && sends == 3 && slider.value == .5f);
    body.bounds.height = 1500; input = {.4, .4, 500, 1};
    assert(route() && slider.value == .575f && sends == 3);
    clone = true; input.delta = -1;
    assert(route() && slider.value == .575f && newSlider.value == .425f);
    modal.active = true;
    assert(!route() && newSlider.value == .425f && sends == 3);
    modal.active = false; input.x = .9;
    assert(route() && sends == 4 && newSlider.value == .425f);
    // The feed is a horizontal arrangement of columns, with vertical overflow.
    map.active = false; body.horizontal = true;
    assert(route() && sends == 5 && removes == 5);
    body.bounds.width = 900;
    assert(!route() && sends == 5);
    body.horizontal = false; panel.group = true;
    assert(!route() && sends == 5);
    panel.group = false; table.table = false;
    assert(!route() && sends == 5);
    assert(!registered);
    map.active = true;
    table.table = true;
    input = {.4, .4, 500, 1};
    clone = false;
    slider.value = .5f;
    motion.receive(input, 40, routeInput);
    assert(motion.active() && slider.value == .5f);
    motion.frame(40.045, routeInput);
    assert(slider.value > .5f && slider.value < .575f);
    clone = true;
    const auto priorZoom = newSlider.value;
    motion.frame(40.08, routeInput);
    assert(!motion.active() && newSlider.value == priorZoom);
    motion.receive(input, 42, routeInput);
    popup.active = true;
    popupRows.count = 1;
    motion.frame(42.08, routeInput);
    assert(!motion.active() && newSlider.value == priorZoom && sends == 5);
    popup.active = false;
    motion.receive(input, 43, routeInput);
    map.active = false;
    motion.frame(43.04, routeInput);
    assert(!motion.active() && newSlider.value == priorZoom && sends == 5);
    // Crossing the loaded height does not mean we reached the end.
    // The active subset can grow, shrink or repeat the same anchor.
    map.active = true;
    input = {.9, .4, 500, -1};
    now = 60;
    traveled = 0;
    for (int i = 0; i < 28; ++i) {
        body.bounds.height = table.bounds.height + (i % 2 ? 554.f : 792.f);
        now += .05;
        assert(motion.receive(input, now, routeInput));
        motion.frame(now + .04, routeInput);
    }
    motion.frame(now + WheelMotion::listDuration + .01, routeInput);
    assert(std::abs(traveled - 28 * 88) < .002 && !motion.active());
    input.delta = 28;
    assert(route() && std::abs(traveled) < .002);
    input.delta = -1;
    motion.receive(input, ++now, routeInput);
    const auto before = sends;
    tableId++;
    motion.frame(now + .04, routeInput);
    assert(!motion.active() && sends == before);
    motion.receive(input, ++now, routeInput);
    map.active = false;
    motion.frame(now + .04, routeInput);
    assert(!motion.active() && sends == before);
    // Ordinary lists and regions ease in and out without delayed native
    // scrolling. A second input must not reset a moving list to zero speed.
    for (bool region : {false, true}) {
        map.active = region;
        for (int hz : {30, 60, 120, 144}) {
            traveled = 0;
            input.delta = -1;
            now += 1.;
            assert(motion.receive(input, now, routeInput) && motion.active() && !traveled);
            float first = 0, peak = 0, last = 0;
            int frames = 0;
            for (int i = 1; i <= hz; ++i) {
                const float past = traveled;
                motion.frame(now + double(i) / hz, routeInput);
                assert(traveled >= past && traveled <= 88.002f);
                if (traveled != past) {
                    if (!frames) first = traveled;
                    last = traveled - past;
                    peak = std::max(peak, last);
                    ++frames;
                }
            }
            assert(peak > first && peak > last && frames >= hz / 6);
            assert(std::abs(traveled - 88) < .002 && !motion.active());
            const unsigned settled = sends;
            motion.frame(now + 1.25, routeInput);
            assert(sends == settled);
        }
    }
    map.active = false;
    traveled = 0;
    now += 2.;
    for (int i = 0; i < 8; ++i) {
        now += .009;
        const float prev = traveled;
        assert(motion.receive(input, now, routeInput) && motion.active());
        motion.frame(now + .006, routeInput);
        assert(traveled > prev && traveled < 88 * (i + 1) && !phase && !registered);
    }
    motion.frame(now + .18, routeInput);
    assert(std::abs(traveled - 704) < .002 && !motion.active());
    const auto settled = sends;
    motion.frame(now + .5, routeInput);
    assert(sends == settled);
    input.delta = 8;
    assert(route() && std::abs(traveled) < .002);
    input.delta = -1;
    motion.receive(input, ++now, routeInput);
    motion.frame(now + .05, routeInput);
    const auto turning = traveled;
    input.delta = 1;
    motion.receive(input, now + .055, routeInput);
    motion.frame(now + .07, routeInput);
    assert(traveled < turning);
    motion.frame(now + .24, routeInput);
    assert(std::abs(traveled) < .002 && !motion.active());
    // Same instance ID on a new layer, during a page transition or after
    // a pause, must not carry a pending gesture into the new view.
    motion.receive(input, ++now, routeInput);
    map.active = true;
    motion.frame(now + .04, routeInput);
    assert(!motion.active() && std::abs(traveled) < .002);
    map.active = false;
    motion.receive(input, ++now, routeInput);
    tableId++;
    motion.frame(now + .04, routeInput);
    assert(!motion.active() && std::abs(traveled) < .002);
    motion.receive(input, ++now, routeInput);
    motion.frame(now + .50, routeInput);
    assert(!motion.active() && std::abs(traveled) < .002);
    motion.receive(input, ++now, routeInput);
    grid = true;
    motion.frame(now + .05, routeInput);
    assert(!motion.active() && !tables.instance && std::abs(traveled) < .002);
    const auto gridStart = sends;
    const auto priorDrags = drags;
    grid = true;
    input = {.9, .4, 500, -10, true};
    for (int i = 0; i < 4; ++i) assert(route());
    assert(drags == priorDrags && lastDelta.y == -1 && sends == gridStart + 1);
    assert(route());
    grid = false;
    assert(route());
    grid = true;
    for (int i = 0; i < 3; ++i) assert(route());
    assert(drags == priorDrags + 1 && sends == gridStart + 2);
    grid = false;
    noProjection = true;
    assert(route() && lastDelta.y == -.25f && sends == gridStart + 3);
    assert(drags == priorDrags + 1 && !registered && !phase && sends == removes);
    assert(newSlider.value == priorZoom && !motion.active());
    puts("City lists: smooth menu travel, steady stops, recycling, grid loading, focus, map and teleport checks passed");
}
