#import <Foundation/Foundation.h>
#import <objc/runtime.h>

#include "AdaptiveCompatibility.hpp"
#include "ClientProfile.hpp"
#include "GameInput.hpp"
#include "DesktopPolicy.hpp"
#include "InputProfile.hpp"
#include "MachOImage.hpp"
#include "TextInputFocus.hpp"
#include "MapWheel.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <mach/mach_vm.h>

namespace zzz {
namespace {

constexpr int LayoutSetting = 41;
constexpr int KeyboardMouseLayout = 2;
constexpr int ControllerLayout = 4;
constexpr uintptr_t NativeKeyMap = 0x80;
constexpr uintptr_t DeviceDiscoveryCallback = 0x281b0;
constexpr uintptr_t CurrentKeyboard = 0x2b2f0;
constexpr uintptr_t CurrentMouse = 0x2b4f0;

const InputProfile *inputProfile;
std::optional<InputProfile> adaptiveInput;
uintptr_t slideAddress;
const mach_header_64 *engineHeader;
using Time = double (*)();
using Queue = void (*)(const void *);
Time inputTime;
Queue queueEvent;
using KeyEvent = void (*)(int, int);
using KeyCommands = id (*)(id, SEL);
using MakeString = void *(*)(const char *);
KeyEvent keyEvent;
KeyCommands originalKeyCommands;
MakeString makeString;
bool keyboardRouteActive;
uint16_t mouseId;
bool devicesChecked;
bool layoutSettingSupported;
int syncedLayoutSetting;
bool loadingSupported;
bool shortcutWheelSupported;
unsigned classNameOffset;

id GameKeyCommands(id view, SEL selector) {
    return keyboardRouteActive && !desktop::TextInputFocused() ? @[] : originalKeyCommands(view, selector);
}

uintptr_t ReadPointer(uintptr_t at) {
    return *reinterpret_cast<const uintptr_t *>(at);
}

bool IsHeapPointer(uintptr_t address) {
    return address > UINT32_MAX && address % alignof(uintptr_t) == 0;
}

uintptr_t Services() {
    return ReadPointer(slideAddress + inputProfile->gameServices);
}

uintptr_t GameSingleton(uint32_t slot) {
    if (!slot) return 0;
    auto instance = ReadPointer(slideAddress + slot);
    for (auto offset : {0x8u, 0x60u, 0x10u, unsigned(inputProfile->ui.singletonStorage), 0u}) {
        if (!IsHeapPointer(instance)) return 0;
        instance = ReadPointer(instance + offset);
    }
    return IsHeapPointer(instance) ? instance : 0;
}

bool ClassNameAt(uintptr_t klass, unsigned offset, std::string_view expected) {
    const auto name = ReadPointer(klass + offset);
    std::array<char, 64> buffer{};
    if (name <= UINT32_MAX || expected.size() >= buffer.size()) return false;
    mach_vm_size_t copied{};
    const auto size = expected.size() + 1;
    return mach_vm_read_overwrite(mach_task_self(), name, size, reinterpret_cast<uintptr_t>(buffer.data()), &copied)
        == KERN_SUCCESS && copied == size && buffer[expected.size()] == '\0' &&
        std::string_view(buffer.data(), expected.size()) == expected;
}

void FindClassNameField() {
    using FindClass = uintptr_t (*)(const char *, const char *, const char *);
    const MachOImage image(*engineHeader, slideAddress);
    const auto address = desktop::compat::BranchTarget(image.text(), inputProfile->findManagedMethod + 0x34);
    if (!address) return;
    const auto find = reinterpret_cast<FindClass>(image.address(*address));
    constexpr auto core = "UnityEngine.CoreModule.dll";
    const auto object = find(core, "UnityEngine", "GameObject");
    const auto transform = find(core, "UnityEngine", "Transform");
    if (!object || !transform || object == transform) return;
    unsigned match = 0;
    for (unsigned offset = 8; offset < 0x78; offset += sizeof(uintptr_t)) {
        if (!ClassNameAt(object, offset, "GameObject") || !ClassNameAt(transform, offset, "Transform")) continue;
        if (match) return;
        match = offset;
    }
    classNameOffset = match;
}

bool HasClass(uintptr_t object, const char *expected) {
    if (!IsHeapPointer(object) || !classNameOffset) return false;
    const auto klass = ReadPointer(object);
    const auto *name = IsHeapPointer(klass) ? reinterpret_cast<const char *>(ReadPointer(klass + classNameOffset)) : nullptr;
    return name && std::strcmp(name, expected) == 0;
}

struct ManagedList {
    uintptr_t entries;
    int count;

    uintptr_t at(int index) const {
        return ReadPointer(entries + 0x20 + index * sizeof(uintptr_t));
    }
};

std::optional<ManagedList> ReadList(uintptr_t list, int limit) {
    if (!HasClass(list, "List`1")) return std::nullopt;
    const auto entries = ReadPointer(list + 0x10);
    const auto count = *reinterpret_cast<const int *>(list + 0x18);
    if (!IsHeapPointer(entries) || count < 0 || count > limit ||
        ReadPointer(entries + 0x18) < static_cast<unsigned>(count)) return std::nullopt;
    return ManagedList{entries, count};
}

uintptr_t GameSettings() {
    const auto settings = GameSingleton(inputProfile->settingsService);
    return settings && (adaptiveInput || HasClass(settings, "NGFOHFNPGHJ")) &&
        ReadPointer(settings + 0x18) ? settings : 0;
}

uintptr_t FindGameSetting(int id) {
    if (!inputProfile->findSetting) return 0;
    const auto settings = GameSettings();
    if (!settings) return 0;
    using Find = uintptr_t (*)(uintptr_t, int, const void *);
    return reinterpret_cast<Find>(slideAddress + inputProfile->findSetting)(settings, id, nullptr);
}

enum class ControllerList { pages, popups };

uintptr_t FindUIController(const char *name, ControllerList kind = ControllerList::pages) {
    const auto manager = GameSingleton(inputProfile->uiManager);
    if (!manager || (!adaptiveInput && !HasClass(manager, "PNEJKKMEAOJ"))) return 0;
    const auto &ui = inputProfile->ui;
    const auto lists = ReadPointer(manager + ui.controllerLists);
    if (!IsHeapPointer(lists) || (!adaptiveInput && !HasClass(lists, "IALNODFDBEG"))) return 0;
    const auto offset = kind == ControllerList::pages ? ui.pages : ui.popups;
    const auto list = ReadList(ReadPointer(lists + offset), 256);
    if (!list) return 0;
    for (int i = 0; i < list->count; ++i) {
        const auto controller = list->at(i);
        if (HasClass(controller, name)) return controller;
    }
    return 0;
}

const uintptr_t *ManagedMethod(const char *, const char *, const char *, const char *, unsigned);

bool IsActiveGameObject(uintptr_t object) {
    if (!HasClass(object, "GameObject") || !ReadPointer(object + 0x10)) return false;
    if (!adaptiveInput) return reinterpret_cast<bool (*)(uintptr_t)>(
        slideAddress + inputProfile->gameObjectActive)(object);
    static const auto *active = ManagedMethod("UnityEngine.CoreModule.dll", "UnityEngine", "GameObject",
                                              "get_activeInHierarchy", 0);
    return active && reinterpret_cast<bool (*)(uintptr_t, const void *)>(active[0])(object, active);
}

bool LoadingUIVisible() {
    if (!loadingSupported) return false;
    for (const auto *name : {"UILoadingPopWindowController", "UITransitionPanelPopWindowController"}) {
        const auto controller = FindUIController(name, ControllerList::popups);
        if (controller && IsActiveGameObject(ReadPointer(controller + 0x240))) return true;
    }
    return false;
}

uintptr_t OpenShortcutWheel() {
    if (!shortcutWheelSupported) return 0;
    const auto hud = FindUIController("UIMainCityPageController");
    const auto &ui = inputProfile->ui;
    if (!hud || *reinterpret_cast<const uint8_t *>(hud + ui.wheelOpen) != 1) return 0;
    const auto wheel = ReadPointer(hud + ui.wheel);
    return HasClass(wheel, "UIMainCityRoulettWidgetControllerV2") ? wheel : 0;
}

bool SyncLayoutSetting(int layout) {
    const auto events = GameSingleton(inputProfile->settingsEvents);
    const auto binding = ReadPointer(slideAddress + inputProfile->settingChangedBinding);
    if (!binding || !events || (!adaptiveInput && !HasClass(events, "APCKGCCCMJJ"))) return false;

    const auto unit = FindGameSetting(LayoutSetting);
    if (!IsHeapPointer(unit) || (!adaptiveInput && !HasClass(unit, "HMPLLIBCJAC"))) return false;
    const auto entry = ReadPointer(unit + 0x10);
    if (!HasClass(entry, "LayoutPlatformSettingEntry")) return false;
    const auto options = ReadList(ReadPointer(entry + 0x30), 16);
    if (!options) return false;

    for (int index = 0; index < options->count; ++index) {
        const auto option = options->at(index);
        if (!HasClass(option, "LayoutPlatformSettingContext") ||
            *reinterpret_cast<const int *>(option + 0x24) != layout) continue;
        // The input page keeps a selection separate from the game's active layout.
        using Set = void (*)(uintptr_t, int, bool, const void *);
        reinterpret_cast<Set>(slideAddress + inputProfile->setSettingSelection)(unit, index, false, nullptr);
        using Notify = void (*)(uintptr_t, int, int, uintptr_t);
        reinterpret_cast<Notify>(slideAddress + inputProfile->notifySettingChanged)(
            events, inputProfile->ui.settingChangedEvent, LayoutSetting, binding);
        return true;
    }
    return false;
}

bool CanCall(uintptr_t address) {
    const MachOImage image(*engineHeader, slideAddress);
    return address && image.contains("__TEXT", "__text", image.offset(address), sizeof(uint32_t));
}

const uintptr_t *ManagedMethod(const char *module, const char *space, const char *type, const char *name,
                              unsigned arguments) {
    using Find = const uintptr_t *(*)(const char *, const char *, const char *, const char *);
    using Count = unsigned (*)(const void *);
    const auto find = reinterpret_cast<Find>(slideAddress + inputProfile->findManagedMethod);
    const auto count = reinterpret_cast<Count>(slideAddress + inputProfile->methodParameterCount);
    const auto *method = find(module, space, type, name);
    return method && CanCall(method[0]) && count(method) == arguments ? method : nullptr;
}

const uintptr_t *InputMethod(const char *type, const char *name, unsigned arguments) {
    return ManagedMethod("Unity.InputSystem.dll", "UnityEngine.InputSystem", type, name, arguments);
}

void TryDesktopDevices() {
    if (devicesChecked) return;
    const auto services = Services();
    if (!services || !ReadPointer(services + (adaptiveInput ? 0x29560 : DeviceDiscoveryCallback))) return;
    const auto time = ReadPointer(slideAddress + inputProfile->inputTimeSlot);
    const auto allocate = ReadPointer(slideAddress + inputProfile->allocateDeviceSlot);
    const auto queue = ReadPointer(slideAddress + inputProfile->queueEventSlot);
    if (!CanCall(time) || !CanCall(allocate) || !CanCall(queue)) return;

    devicesChecked = true;
    inputTime = reinterpret_cast<Time>(time);
    queueEvent = reinterpret_cast<Queue>(queue);
    const auto *getId = InputMethod("InputDevice", "get_deviceId", 0);
    const auto allocateDevice = reinterpret_cast<int (*)()>(allocate);
    const auto notify = reinterpret_cast<void (*)(int, void *, const void *)>(slideAddress + inputProfile->notifyDevice);
    const auto *getMouse = adaptiveInput ? InputMethod("Mouse", "get_current", 0) : nullptr;
    const auto currentMouse = [&] {
        if (!adaptiveInput) return ReadPointer(services + CurrentMouse);
        return getMouse ? reinterpret_cast<uintptr_t (*)(const void *)>(getMouse[0])(getMouse) : 0;
    };
    const auto add = [&](const char *description) -> uint16_t {
        if (!getId || (adaptiveInput && !getMouse)) return 0;
        const auto previous = currentMouse();
        const int id = allocateDevice();
        if (id <= 0 || id > UINT16_MAX) return 0;
        void *json = makeString(description);
        if (!json) return 0;
        notify(id, json, nullptr);
        const auto device = currentMouse();
        using GetId = int (*)(uintptr_t, const void *);
        const auto readId = reinterpret_cast<GetId>(getId[0]);
        return device && device != previous && readId(device, getId) == id ? static_cast<uint16_t>(id) : 0;
    };

    if (!currentMouse()) {
        mouseId = add(R"({"interface":"ZenlessDesktopMode","type":"Mouse","product":"Mouse"})");
    }
    NSLog(@"[ZenlessDesktopMode] input devices keyboard=%s mouse=%s",
          keyEvent ? "native edges" : "unavailable",
          mouseId ? "bridged" : currentMouse() ? "native" : "unavailable");
}

bool LayoutReady() {
    if (!slideAddress || !ReadPointer(slideAddress + inputProfile->layoutClass)) return false;
    if (adaptiveInput) return *reinterpret_cast<const uint8_t *>(slideAddress + inputProfile->layoutInitialized) == 1;
    const auto services = Services();
    const auto ui = services ? ReadPointer(services + 0x300a0) : 0;
    return ui && ReadPointer(ui + 0x88) && ReadPointer(ui + 0x90);
}

void ReadCursor(InputState &state) {
    const auto *table = reinterpret_cast<const uintptr_t *>(slideAddress + inputProfile->cursorTable);
    if (!CanCall(table[0]) || !CanCall(table[2])) return;
    state.cursorKnown = true;
    state.cursorLocked = reinterpret_cast<int (*)()>(table[2])() == 1;
    state.cursorVisible = !state.cursorLocked && reinterpret_cast<bool (*)()>(table[0])();
}

} // namespace

bool StartGameInput(const mach_header_64 &header, intptr_t slide, const ClientProfile &client) {
    const MachOImage image(header, slide);
    if (!client.adaptive && !image.hasUUID(client.unityUUID)) {
        NSLog(@"[ZenlessDesktopMode] unsupported UnityFramework UUID");
        return false;
    }
    auto resolved = client.adaptive ? ResolveInput(image) : std::nullopt;
    if (client.adaptive && !resolved) {
        NSLog(@"[ZenlessDesktopMode] adaptive input signatures did not match");
        return false;
    }
    const auto &input = resolved ? *resolved :
        client.region == ClientRegion::mainland ? MainlandInput331 : InternationalInput331;
    constexpr std::array DiscoveryEntry{0xa9be4ff4u, 0xa9017bfdu, 0x910043fdu, 0xaa0103f3u};
    constexpr std::array KeyboardEntry{0xa9be4ff4u, 0xa9017bfdu, 0x910043fdu, 0xaa0103f4u};
    const std::array keyboardLookup{0x8b35ca88u, resolved ? 0xb9408908u : 0xb9408108u, 0x11001d09u};
    constexpr std::array FindMethodEntry{0xd10343ffu, 0xa90a57f6u, 0xa90b4ff4u, 0xa90c7bfdu};
    constexpr std::array GetterEntry{0xa9be4ff4u, 0xa9017bfdu, 0x910043fdu};
    constexpr std::array SetterEntry{0xa9bc5ff8u, 0xa90157f6u, 0xa9024ff4u, 0xa9037bfdu, 0x9100c3fdu};
    constexpr std::array FindSettingEntry{0xd100c3ffu, 0xa9014ff4u, 0xa9027bfdu, 0x910083fdu, 0xaa0103f3u};
    constexpr std::array BindingCheck{0x7100227fu, 0x54000181u, 0x14000018u};
    const SEL commands = sel_registerName("keyCommands");
    Method keyCommands = class_getInstanceMethod(NSClassFromString(@"UnityView"), commands);
    // Expose the native desktop presets while retaining the iOS platform.
    const auto commandsEntry = keyCommands ? image.offset(reinterpret_cast<uintptr_t>(method_getImplementation(keyCommands))) : 0;
    const bool commandsMatch = resolved ? commandsEntry <= UINT32_MAX &&
        image.matchesCode(static_cast<uint32_t>(commandsEntry), SetterEntry) : commandsEntry == input.keyCommandEntry;
    if (!keyCommands || !commandsMatch ||
        !image.matchesCode(input.nativeKeyEvent, KeyboardEntry) ||
        !image.matchesCode(input.nativeKeyLookup, keyboardLookup) ||
        !image.matchesCode(input.getActiveLayout, GetterEntry) ||
        !image.matchesCode(input.applyDesktopLayout, SetterEntry) ||
        !image.matchesCode(input.keyboardPresets[1].offset - 4,
                           std::array{input.presetAvailabilityCall, 0x37000d20u, 0xb9402660u}) ||
        !image.matchesCode(input.keyboardPresets[0].offset - 4, BindingCheck) ||
        !MatchesStringNew(image, client) ||
        !image.matchesCode(input.notifyDevice, DiscoveryEntry) ||
        !image.matchesCode(input.findManagedMethod, FindMethodEntry) ||
        !image.matchesCode(input.methodParameterCount, std::array{input.methodParameterBranch}) ||
        ((!resolved || input.findSetting) && (!image.matchesCode(input.findSetting, FindSettingEntry) ||
            !image.contains("__DATA", "__common", input.settingsService, sizeof(uintptr_t)))) ||
        !image.contains("__DATA", "__common", input.inputTimeSlot, 4 * sizeof(uintptr_t)) ||
        !image.contains("__DATA", "__common", input.screenSizeTable, 2 * sizeof(uintptr_t)) ||
        !image.contains("__DATA", "__common", input.layoutClass, sizeof(uintptr_t)) ||
        !image.contains("__DATA", "__common", input.gameServices, sizeof(uintptr_t)) ||
        !image.contains("__DATA", "__common", input.nativeKeyboardSlot, sizeof(uintptr_t)) ||
        !image.contains("__DATA", "__common", input.layoutInitialized, 1) ||
        !image.contains("__DATA", "__common", input.cursorTable, 4 * sizeof(uintptr_t)) ||
        !image.changeCode(input.keyboardPresets)) {
        NSLog(@"[ZenlessDesktopMode] input compatibility checks failed");
        return false;
    }
    adaptiveInput = resolved;
    inputProfile = adaptiveInput ? &*adaptiveInput : &input;
    slideAddress = image.address(0);
    engineHeader = &header;
    classNameOffset = resolved ? 0 : 0x58;
    makeString = reinterpret_cast<MakeString>(image.address(client.stringNew));
    layoutSettingSupported = input.findSetting && image.matchesCode(input.setSettingSelection, SetSelectionEntry) &&
        image.contains("__DATA", "__common", input.settingsEvents, sizeof(uintptr_t)) &&
        image.contains("__DATA", "__common", input.settingChangedBinding, sizeof(uintptr_t)) &&
        image.matchesCode(input.notifySettingChanged, std::array{input.notifySettingBranch});
    constexpr std::array DirectionToIndexEntry{0xd10283ffu, 0x6d033befu, 0x6d0433edu};
    constexpr std::array SetWheelSelectionEntry{0xa9bd57f6u, 0xa9014ff4u, 0xa9027bfdu, 0x910083fdu};
    constexpr std::array DrawWheelDirectionEntry{0xd10143ffu, 0x6d0223e9u, 0xa9034ff4u};
    constexpr std::array WheelButtonAtEntry{0xa9be4ff4u, 0xa9017bfdu, 0x910043fdu, 0xaa0103f3u};
    constexpr std::array ActivateWheelButtonEntry{0x6dbb23e9u, 0xa9015ff8u, 0xa90257f6u, 0xa9034ff4u};
    const bool uiSupported = image.contains("__DATA", "__common", input.uiManager, sizeof(uintptr_t)) &&
        (resolved || image.matchesCode(input.gameObjectActive, input.gameObjectActiveCode));
    loadingSupported = uiSupported && !resolved;
    shortcutWheelSupported = uiSupported && image.matchesCode(input.directionToWheelIndex, DirectionToIndexEntry) &&
        image.matchesCode(input.setWheelSelection, SetWheelSelectionEntry) &&
        image.matchesCode(input.drawWheelDirection, DrawWheelDirectionEntry) &&
        image.matchesCode(input.wheelButtonAt, WheelButtonAtEntry) &&
        image.matchesCode(input.activateWheelButton, ActivateWheelButtonEntry);
    keyEvent = reinterpret_cast<KeyEvent>(image.address(input.nativeKeyEvent));
    originalKeyCommands = reinterpret_cast<KeyCommands>(method_getImplementation(keyCommands));
    method_setImplementation(keyCommands, reinterpret_cast<IMP>(GameKeyCommands));
    NSLog(@"[ZenlessDesktopMode] native desktop layouts enabled for %s %s (%s), layout setting=%d, shortcut wheel=%d",
          client.bundleID.data(), client.version.data(), client.build.data(), layoutSettingSupported, shortcutWheelSupported);
    return true;
}

InputState ReadGameInput() {
    if (!slideAddress) return {};
    TryDesktopDevices();
    if (!LayoutReady()) return {};
    if (adaptiveInput) {
        static const bool classNameChecked = [] { FindClassNameField(); return true; }();
        (void)classNameChecked;
    }
    using Get = int (*)(const void *);
    const int current = reinterpret_cast<Get>(slideAddress + inputProfile->getActiveLayout)(nullptr);
    InputState state;
    switch (current) {
    case 1: state.layout = Layout::touch; break;
    case KeyboardMouseLayout: state.layout = Layout::keyboardMouse; break;
    case 3:
    case ControllerLayout: state.layout = Layout::controller; break;
    default: break;
    }
    const int displayLayout = state.layout == Layout::keyboardMouse ? KeyboardMouseLayout
        : state.layout == Layout::controller ? ControllerLayout : 0;
    if (layoutSettingSupported && displayLayout != syncedLayoutSetting &&
        (!displayLayout || SyncLayoutSetting(displayLayout))) {
        syncedLayoutSetting = displayLayout;
    }
    state.keyboardBridged = keyEvent != nullptr;
    state.mouseBridged = mouseId != 0;
    state.loading = state.layout == Layout::keyboardMouse && LoadingUIVisible();
    ReadCursor(state);
    return state;
}

// Read the title page's own progress control. The scene-transition pop-up does
// not remain visible while the startup configuration bar is on screen.
static bool CheckStartupControllerReady() {
    if (!NSThread.isMainThread || !LayoutReady()) return false;
    if (!loadingSupported && !adaptiveInput) return true;

    static StartupControllerReadiness readiness;
    using Title = StartupControllerReadiness::Title;
    if (!adaptiveInput && !FindUIController("UILoginPageController")) {
        if (readiness.update(Title::absent)) return true;
        return FindUIController("UIMainCityPageController") && readiness.update(Title::ready);
    }
    static const char *const core = "UnityEngine.CoreModule.dll";
    static const auto *find = ManagedMethod(core, "UnityEngine", "GameObject", "Find", 1);
    static const auto *transform = ManagedMethod(core, "UnityEngine", "GameObject", "get_transform", 0);
    static const auto *findChild = ManagedMethod(core, "UnityEngine", "Transform", "Find", 1);
    static const auto *getGameObject = ManagedMethod(core, "UnityEngine", "Component", "get_gameObject", 0);
    if (!find || !transform || !findChild || !getGameObject) return !adaptiveInput;

    using Get = void *(*)(void *, const void *);
    using FindChild = void *(*)(void *, void *, const void *);
    auto *path = makeString("/UIRootProxy/UICanvas/UIRoot/UILogin-Wrapper/AdaptRoot/"
                            "UILogin-Wrapper/SafeArea/UILogin");
    void *title = path ? reinterpret_cast<Get>(find[0])(path, find) : nullptr;
    if (!title && adaptiveInput) return readiness.update(Title::absent);
    void *parent = title ? reinterpret_cast<Get>(transform[0])(title, transform) : nullptr;
    auto visible = [&](const char *relativePath) {
        auto name = parent ? makeString(relativePath) : nullptr;
        void *node = name ? reinterpret_cast<FindChild>(findChild[0])(parent, name, findChild) : nullptr;
        void *object = node ? reinterpret_cast<Get>(getGameObject[0])(node, getGameObject) : nullptr;
        return IsActiveGameObject(reinterpret_cast<uintptr_t>(object));
    };
    if (visible("ResourceLoadWidget/Progress")) return readiness.update(Title::loading);
    if (visible("ResourceLoadWidget/EnterGameMaskBtn")) return readiness.update(Title::ready);
    return readiness.update(Title::opening);
}

bool StartupControllerReady() {
    if (!adaptiveInput) return CheckStartupControllerReady();
    static NSTimeInterval nextCheck;
    static bool ready;
    const auto now = NSProcessInfo.processInfo.systemUptime;
    if (now >= nextCheck) {
        nextCheck = now + 0.2;
        ready = CheckStartupControllerReady();
    }
    return ready;
}

bool SelectGameLayout(Layout layout) {
    if (!LayoutReady() || *reinterpret_cast<const uint8_t *>(slideAddress + inputProfile->layoutInitialized) != 1) return false;
    if (layout != Layout::keyboardMouse && layout != Layout::controller) return false;
    // Set the value used by the settings selector and clear the temporary layout override.
    using Select = void (*)(int, bool, int, const void *);
    reinterpret_cast<Select>(slideAddress + inputProfile->applyDesktopLayout)(
        layout == Layout::keyboardMouse ? KeyboardMouseLayout : ControllerLayout, true, 0, nullptr);
    return ReadGameInput().layout == layout;
}

template<class Payload>
void QueueState(uint16_t id, uint32_t format, const Payload &state) {
    if (!id || !queueEvent) return;
    const StateEvent<Payload> event{
        {FourCC('S', 'T', 'A', 'T'), sizeof(StateHeader) + sizeof(Payload), id, inputTime(), 0, format},
        state,
    };
    queueEvent(&event);
}

void SetKeyboardRouteActive(bool active) {
    keyboardRouteActive = active;
}

void SendGameKey(unsigned key, bool pressed) {
    if (!keyEvent) return;
    if (const unsigned index = FunctionKeyInputIndex(key)) {
        // The iOS keyboard's table leaves these desktop bindings empty.
        const auto keyboard = ReadPointer(slideAddress + inputProfile->nativeKeyboardSlot);
        auto *mapping = keyboard ? reinterpret_cast<uint32_t *>(keyboard + (adaptiveInput ? 0x88 : NativeKeyMap)) : nullptr;
        if (mapping && mapping[key] == 0 && mapping['a'] == 15 && mapping['w'] == 37 && mapping[304] == 51) {
            mapping[key] = index;
        }
    }
    keyEvent(static_cast<int>(key), pressed ? 1 : 0);
}

void QueueMouse(const MouseState &state) {
    QueueState(mouseId, FourCC('M', 'O', 'U', 'S'), state);
}

bool ShortcutWheelOpen() {
    return OpenShortcutWheel() != 0;
}

int SelectShortcutWheelDirection(const std::array<float, 2> &direction) {
    const auto wheel = OpenShortcutWheel();
    if (!wheel) return -1;
    struct Vector2 { float x; float y; };
    const Vector2 vector{direction[0], direction[1]};
    const bool moved = vector.x != 0 || vector.y != 0;
    // Use the game's angular bounds. The host already applies the mouse dead zone.
    using GetIndex = int (*)(uintptr_t, Vector2, bool, const void *);
    const int index = moved ? reinterpret_cast<GetIndex>(slideAddress + inputProfile->directionToWheelIndex)(
        wheel, vector, true, nullptr) : -1;
    using SetIndex = void (*)(uintptr_t, int, bool, const void *);
    reinterpret_cast<SetIndex>(slideAddress + inputProfile->setWheelSelection)(wheel, index, false, nullptr);
    using Draw = void (*)(uintptr_t, Vector2, bool, const void *);
    reinterpret_cast<Draw>(slideAddress + inputProfile->drawWheelDirection)(wheel, vector, index >= 0, nullptr);
    return index;
}

bool ConfirmShortcutWheel(int selection) {
    const auto wheel = OpenShortcutWheel();
    if (!wheel || selection < 0) return false;
    const auto &ui = inputProfile->ui;
    const auto view = ReadPointer(wheel + ui.wheelView);
    if (!IsHeapPointer(view)) return false;
    const auto buttons = ReadList(ReadPointer(view + ui.wheelButtons), 64);
    if (!buttons || selection >= buttons->count || !IsHeapPointer(buttons->at(selection))) return false;
    using GetButton = uintptr_t (*)(uintptr_t, int, const void *);
    const auto button = reinterpret_cast<GetButton>(slideAddress + inputProfile->wheelButtonAt)(wheel, selection, nullptr);
    if (!IsHeapPointer(button) || !HasClass(ReadPointer(button + ui.buttonAction), "UnityAction")) return false;
    if (adaptiveInput) {
        // Keep the native selection rules for locked or disabled wheel slots.
        using IsUsable = bool (*)(uintptr_t, const void *);
        const auto usable = reinterpret_cast<IsUsable>(slideAddress + ui.buttonUsable);
        if (!IsHeapPointer(ReadPointer(button + ui.buttonTarget)) || !usable(button, nullptr)) return false;
    } else if (!HasClass(button, "LGINJIKKBJA") || !IsActiveGameObject(ReadPointer(button + 0x18))) {
        return false;
    }
    // Invoke the original button, including the action configured for this slot in game.
    reinterpret_cast<void (*)(uintptr_t, const void *)>(slideAddress + inputProfile->activateWheelButton)(button, nullptr);
    return true;
}

bool ZoomOpenMap(double delta, bool precise, bool deviceInverted) {
    if ((!loadingSupported && !adaptiveInput) || !std::isfinite(delta) || delta == 0 ||
        (!adaptiveInput && !FindUIController("UIUrbanMapPageController"))) return false;

    constexpr const char *core = "UnityEngine.CoreModule.dll";
    constexpr const char *ui = "UnityEngine.UI.dll";
    static const auto *find = ManagedMethod(core, "UnityEngine", "GameObject", "Find", 1);
    if (!find) return false;
    using Find = void *(*)(void *, const void *);
    void *object = reinterpret_cast<Find>(find[0])(
        makeString("/UIRootProxy/UICanvas/UIRoot/UrbanMapPage-Wrapper/AdaptRoot/UrbanMapPage-Wrapper/"
                   "SafeArea/UrbanMapPage/Bottom/Right/Scale/Slider"), find);
    if (!object) return false;

    static const auto *component = ManagedMethod(core, "UnityEngine", "GameObject", "GetComponentByName", 1);
    static const auto *active = ManagedMethod(core, "UnityEngine", "Behaviour", "get_isActiveAndEnabled", 0);
    static const auto *interactable = ManagedMethod(ui, "UnityEngine.UI", "Selectable", "IsInteractable", 0);
    static const auto *getValue = ManagedMethod(ui, "UnityEngine.UI", "Slider", "get_normalizedValue", 0);
    static const auto *setValue = ManagedMethod(ui, "UnityEngine.UI", "Slider", "set_normalizedValue", 1);
    if (!component || !active || !interactable || !getValue || !setValue) return false;
    using Component = void *(*)(void *, void *, const void *);
    using Check = bool (*)(void *, const void *);
    using Get = float (*)(void *, const void *);
    using Set = void (*)(void *, float, const void *);
    void *slider = reinterpret_cast<Component>(component[0])(object, makeString("Slider"), component);
    if (!slider || !reinterpret_cast<Check>(active[0])(slider, active) ||
        !reinterpret_cast<Check>(interactable[0])(slider, interactable)) return false;
    const float value = reinterpret_cast<Get>(getValue[0])(slider, getValue);
    if (!std::isfinite(value)) return false;
    const float zoom = desktop::MapZoomValue(value, delta, precise, deviceInverted, 0.05F);
    if (zoom != value) reinterpret_cast<Set>(setValue[0])(slider, zoom, setValue);
    return true;
}

std::array<int, 2> InputScreenSize() {
    const auto *table = reinterpret_cast<const uintptr_t *>(slideAddress + inputProfile->screenSizeTable);
    if (!CanCall(table[0]) || !CanCall(table[1])) return {};
    return {reinterpret_cast<int (*)()>(table[0])(), reinterpret_cast<int (*)()>(table[1])()};
}

std::array<int, 2> ReadMovementKeys() {
    using ReadControl = uintptr_t (*)(uintptr_t, const void *);
    using Pressed = bool (*)(uintptr_t, const void *);
    using LegacyPressed = bool (*)(int, const void *);
    if (!slideAddress || !keyEvent) return {-1, -1};
    static const auto *wKey = InputMethod("Keyboard", "get_wKey", 0);
    static const auto *aKey = InputMethod("Keyboard", "get_aKey", 0);
    static const auto *isPressed = ManagedMethod("Unity.InputSystem.dll", "UnityEngine.InputSystem.Controls",
                                                 "ButtonControl", "get_isPressed", 0);
    static const auto *legacy = ManagedMethod("UnityEngine.InputLegacyModule.dll", "UnityEngine", "Input",
                                              "GetKeyInt", 1);
    const auto services = Services();
    const auto keyboard = services ? ReadPointer(services + CurrentKeyboard) : 0;
    std::array<int, 2> result{-1, -1};
    if (keyboard && wKey && aKey && isPressed) {
        const auto w = reinterpret_cast<ReadControl>(wKey[0])(keyboard, wKey);
        const auto a = reinterpret_cast<ReadControl>(aKey[0])(keyboard, aKey);
        const auto read = reinterpret_cast<Pressed>(isPressed[0]);
        if (w && a) result[0] = read(w, isPressed) | (read(a, isPressed) << 1);
    }
    static bool canReadLegacy = legacy != nullptr;
    if (canReadLegacy) {
        try {
            const auto read = reinterpret_cast<LegacyPressed>(legacy[0]);
            result[1] = read('w', legacy) | (read('a', legacy) << 1);
        } catch (...) {
            canReadLegacy = false;
        }
    }
    return result;
}

} // namespace zzz
