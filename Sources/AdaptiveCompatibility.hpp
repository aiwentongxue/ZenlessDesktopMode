#pragma once

#include "ClientProfile.hpp"
#include "CompatibilitySignatures.hpp"
#include "GameUISignatures.hpp"
#include "InputProfile.hpp"

namespace zzz {

inline void ResolveClient(const MachOImage &image, ClientProfile &client) {
    using namespace compatibility;
    const auto text = image.text();
    client.stringNew = FindUnique(text, StringNew).value_or(0);
    if (client.stringNew) client.stringNewCall = text.at(client.stringNew + 16).value_or(0);
}

inline std::optional<uint32_t> ExtendedPageReference(desktop::compat::Text text, uint32_t start,
                                                     uint32_t indexOffset = 8) {
    using namespace desktop::compat;
    const auto base = PageReference(text, start, start + 4);
    const auto second = text.at(start + 4), third = text.at(start + indexOffset),
               fourth = text.at(start + indexOffset + 4);
    if (!base || !second || !third || !fourth ||
        (*second & 0xff000000) != 0x91000000 ||
        ((*second & 31) != ((*third >> 5) & 31))) return std::nullopt;
    uint32_t offset;
    if ((*third & 0xff000000) == 0x91000000 &&
        (*fourth & 0xffc00000) == 0xf9400000 && (*third & 31) == ((*fourth >> 5) & 31)) {
        offset = ((*third >> 10) & 4095) << ((*third & 0x00400000) ? 12 : 0);
        offset += ((*fourth >> 10) & 4095) * 8;
    } else {
        return std::nullopt;
    }
    if (offset > UINT32_MAX - *base) return std::nullopt;
    return *base + offset;
}

inline std::optional<uint32_t> ByteFlagReference(desktop::compat::Text text, uint32_t start) {
    using namespace desktop::compat;
    const auto base = PageReference(text, start, start + 4);
    const auto add = text.at(start + 4), index = text.at(start + 8), load = text.at(start + 12);
    if (!base || !add || !index || !load ||
        (*add & 0xff000000) != 0x91000000 ||
        (*index & 0xff800000) != 0x52800000 ||
        ((*load & 0xffe0fc00) != 0x38606800 && (*load & 0xffe0fc00) != 0xf8606800) ||
        (*add & 31) != ((*load >> 5) & 31) || (*index & 31) != ((*load >> 16) & 31)) return std::nullopt;
    const uint64_t offset = uint64_t{(*index >> 5) & 0xffff} << (((*index >> 21) & 3) * 16);
    if (offset > UINT32_MAX - *base) return std::nullopt;
    return *base + static_cast<uint32_t>(offset);
}

inline std::optional<uint32_t> DelegateReference(desktop::compat::Text text, uint32_t start) {
    using namespace desktop::compat;
    const auto base = PageReference(text, start, start + 4);
    const auto add = text.at(start + 4), load = text.at(start + 8);
    if (!base || !add || !load || (*add & 0xff000000) != 0x91000000 ||
        (*load & 0xffc00000) != 0xf9400000 || (*add & 31) != ((*load >> 5) & 31)) return std::nullopt;
    const auto offset = ((*load >> 10) & 4095) * 8;
    if (offset > UINT32_MAX - *base) return std::nullopt;
    return *base + offset;
}

inline uint16_t FieldOffset(desktop::compat::Text text, uint32_t location, uint32_t opcode, unsigned scale) {
    const auto instruction = text.at(location).value_or(0);
    if ((instruction & 0xffc003ff) != opcode) return 0;
    return static_cast<uint16_t>(((instruction >> 10) & 4095) * scale);
}

inline bool ContainsGlobal(const MachOImage &image, uint32_t address) {
    return image.contains("__DATA", "__common", address, sizeof(uintptr_t));
}

inline std::optional<uint32_t> CallTarget(desktop::compat::Text text, uint32_t address) {
    if ((text.at(address).value_or(0) & 0xfc000000) != 0x94000000) return std::nullopt;
    return desktop::compat::BranchTarget(text, address);
}

inline void ResolveUIRegistry(const MachOImage &image, InputProfile &input) {
    const auto text = image.text();
    const auto layout = input.applyDesktopLayout;
    const auto manager = ExtendedPageReference(text, layout + 0xb8);
    const auto refresh = CallTarget(text, layout + 0xe4);
    if (!manager || !ContainsGlobal(image, *manager) || !refresh || !input.ui.singletonStorage ||
        !image.matchesCode(layout + 0xc8, std::array{0xf9400500u, 0xf9403008u, 0xf9400908u}) ||
        FieldOffset(text, layout + 0xd8, 0xf9400108, 8) != input.ui.singletonStorage ||
        !image.matchesCode(layout + 0xdc, std::array{0xf9400100u})) return;
    const auto registry = CallTarget(text, *refresh + 0x64);
    const auto lists = FieldOffset(text, *refresh + 0x58, 0xf9400260, 8);
    if (!registry || !lists || !image.matchesCode(*registry, std::array{0xd10283ffu, 0xa90567fau})) return;
    const auto pages = FieldOffset(text, *registry + 0x7c, 0xf9400280, 8);
    const auto popups = FieldOffset(text, *registry + 0x100, 0xf9400280, 8);
    if (!pages || !popups || pages == popups) return;

    input.uiManager = *manager;
    input.ui.controllerLists = lists;
    input.ui.pages = pages;
    input.ui.popups = popups;
}

inline constexpr std::array SetSelectionEntry{
    0xa9bd57f6u, 0xa9014ff4u, 0xa9027bfdu, 0x910083fdu, 0xaa0203f3u,
};

inline void ResolveLayoutSelection(const MachOImage &image, InputProfile &input) {
    using namespace compatibility;
    using namespace desktop::compat;
    if (!input.findSetting) return;
    const auto text = image.text();
    const auto callback = FindUnique(text, SettingsListCallback);
    if (!callback) return;
    const auto setSelection = CallTarget(text, *callback + 0x34);
    const auto events = ExtendedPageReference(text, *callback + 0x38);
    const auto binding = ExtendedPageReference(text, *callback + 0x38, 0x30);
    const auto notify = CallTarget(text, *callback + 0x74);
    const auto event = text.at(*callback + 0x70).value_or(0);
    if (!events || !binding || !setSelection || !notify ||
        events != ExtendedPageReference(text, input.applyDesktopLayout + 0xb8, 0xe0) ||
        !ContainsGlobal(image, *events) || !ContainsGlobal(image, *binding) ||
        !image.matchesCode(*callback + 0x48, std::array{0xf9400500u, 0xf9403008u, 0xf9400908u}) ||
        FieldOffset(text, *callback + 0x58, 0xf9400108, 8) != input.ui.singletonStorage ||
        !image.matchesCode(*callback + 0x5c, std::array{0xf9400100u}) ||
        !image.matchesCode(*setSelection, SetSelectionEntry) ||
        (text.at(*notify).value_or(0) & 0xfc000000) != 0x14000000 || !BranchTarget(text, *notify) ||
        (event & 0xffe0001f) != 0x52800001) return;

    input.settingsEvents = *events;
    input.settingChangedBinding = *binding;
    input.setSettingSelection = *setSelection;
    input.notifySettingChanged = *notify;
    input.notifySettingBranch = *text.at(*notify);
    input.ui.settingChangedEvent = (event >> 5) & 0xffff;
}

inline void ResolveShortcutWheel(const MachOImage &image, InputProfile &input) {
    using namespace compatibility;
    using namespace desktop::compat;
    if (!input.uiManager) return;
    const auto text = image.text();
    const auto hud = FindUnique(text, HudWheelInput);
    const auto close = FindUnique(text, HudWheelClose);
    const auto move = FindUnique(text, WheelMove);
    const auto direction = FindUnique(text, WheelDirectionInput);
    const auto activate = FindUnique(text, ActivateWheelButton);
    if (!hud || !close || !move || !direction || !activate) return;
    const auto open = FieldOffset(text, *hud + 0x48, 0x39400268, 1);
    const auto wheel = FieldOffset(text, *hud + 0x58, 0xf9400274, 8);
    if (!open || !wheel ||
        open != FieldOffset(text, *close + 0x9c, 0x39400268, 1) ||
        open != FieldOffset(text, *close + 0xe0, 0x3900027f, 1) ||
        wheel != FieldOffset(text, *hud + 0x7c, 0xf9400260, 8) ||
        wheel != FieldOffset(text, *close + 0xe4, 0xf9400260, 8)) return;

    const auto toIndex = CallTarget(text, *move + 0x308);
    const auto count = CallTarget(text, *move + 0x318);
    const auto button = CallTarget(text, *move + 0x32c);
    const auto usable = CallTarget(text, *move + 0x334);
    const auto set = CallTarget(text, *move + 0x364);
    const auto draw = CallTarget(text, *direction + 0x298);
    if (!toIndex || !count || !button || !usable || !set || !draw ||
        toIndex != CallTarget(text, *direction + 0x270) || set != CallTarget(text, *direction + 0x284) ||
        count != CallTarget(text, *move + 0x390) || button != CallTarget(text, *move + 0x3a4) ||
        usable != CallTarget(text, *move + 0x3ac) ||
        !image.matchesCode(*count + 0x38, std::array{0xb9401900u}) ||
        !image.matchesCode(*usable, std::array{0xd100c3ffu, 0xa9014ff4u, 0xa9027bfdu, 0x910083fdu})) return;

    const auto view = FieldOffset(text, *button + 0x40, 0xf9400288, 8);
    const auto buttons = FieldOffset(text, *button + 0x48, 0xf9400114, 8);
    const auto action = FieldOffset(text, *activate + 0xa0, 0xf9400260, 8);
    const auto target = FieldOffset(text, *usable + 0x44, 0xf9400260, 8);
    if (!view || !buttons || !action || !target ||
        view != FieldOffset(text, *count + 0x28, 0xf9400268, 8) ||
        buttons != FieldOffset(text, *count + 0x30, 0xf9400108, 8) ||
        (text.at(*activate + 0xa4).value_or(0) & 0xff00001f) != 0xb4000000 ||
        (text.at(*usable + 0x48).value_or(0) & 0xff00001f) != 0xb4000000) return;

    input.directionToWheelIndex = *toIndex;
    input.setWheelSelection = *set;
    input.drawWheelDirection = *draw;
    input.wheelButtonAt = *button;
    input.activateWheelButton = *activate;
    input.ui.wheelOpen = open;
    input.ui.wheel = wheel;
    input.ui.wheelView = view;
    input.ui.wheelButtons = buttons;
    input.ui.buttonAction = action;
    input.ui.buttonTarget = target;
    input.ui.buttonUsable = *usable;
}

inline std::optional<InputProfile> ResolveInput(const MachOImage &image) {
    using namespace compatibility;
    using namespace desktop::compat;
    const auto text = image.text();
    const auto layout = FindUnique(text, ApplyDesktopLayout);
    const auto keyboardA = FindUnique(text, KeyboardA);
    const auto keyboardB = FindUnique(text, KeyboardB);
    const auto nativeKey = FindUnique(text, NativeKeyEvent);
    const auto discovery = FindUnique(text, NotifyDevice);
    const auto resolver = FindUnique(text, FindManagedMethod);
    const auto count = FindUnique(text, ParameterCount);
    const auto cursor = FindUnique(text, CursorWrapper);
    const auto screen = FindUnique(text, ScreenWrapper);
    if (!layout || !keyboardA || !keyboardB || !nativeKey || !discovery || !resolver || !count ||
        !cursor || !screen) return std::nullopt;

    const auto getter = BranchTarget(text, *layout + 0xf8);
    const auto keyLookup = BranchTarget(text, *nativeKey + 0x30);
    const auto countImpl = BranchTarget(text, *count);
    if (!getter || getter != BranchTarget(text, *layout + 0x138) || !keyLookup || !countImpl ||
        !image.matchesCode(*countImpl, std::array{0x3940c800u, 0xd65f03c0u}) ||
        !image.matchesCode(*keyboardB + 0x44, std::array{0x37000c80u}) ||
        !BranchTarget(text, *keyboardB - 4)) return std::nullopt;

    // Independently verify the class reference in the getter and setter.
    const auto layoutClass = ExtendedPageReference(text, *layout + 0x4c);
    if (!layoutClass || layoutClass != ExtendedPageReference(text, *getter + 0x38)) return std::nullopt;

    InputProfile input{};
    input.getActiveLayout = *getter;
    input.applyDesktopLayout = *layout;
    input.layoutClass = *layoutClass;
    input.ui.singletonStorage = FieldOffset(text, *layout + 0xd8, 0xf9400108, 8);
    input.gameServices = PageReference(text, *discovery + 0x40, *discovery + 0x44).value_or(0);
    input.layoutInitialized = ByteFlagReference(text, *layout + 0x64).value_or(0);
    input.nativeKeyboardSlot = PageReference(text, *nativeKey + 0x14, *nativeKey + 0x18).value_or(0);
    input.cursorTable = DelegateReference(text, *cursor).value_or(0);
    input.screenSizeTable = DelegateReference(text, *screen).value_or(0);
    input.inputTimeSlot = ByteFlagReference(text, *discovery + 0x130).value_or(0);
    input.allocateDeviceSlot = ByteFlagReference(text, *discovery + 0x158).value_or(0);
    input.queueEventSlot = ByteFlagReference(text, *discovery + 0x16c).value_or(0);
    if (!input.inputTimeSlot || input.allocateDeviceSlot != input.inputTimeSlot + 16 ||
        input.queueEventSlot != input.inputTimeSlot + 24) return std::nullopt;
    constexpr std::array DiscoveryServiceLayout{0x9140a109u, 0xf94ab120u};
    if (!image.matchesCode(*discovery + 0x4c, DiscoveryServiceLayout)) return std::nullopt;

    const auto caption = FindUnique(text, RefreshCaption);
    if (caption && input.ui.singletonStorage &&
        image.matchesCode(*caption + 0x50, std::array{0xf9403008u, 0xf9400908u}) &&
        FieldOffset(text, *caption + 0x5c, 0xf9400108, 8) == input.ui.singletonStorage &&
        image.matchesCode(*caption + 0x60, std::array{0xf9400100u})) {
        input.settingsService = ExtendedPageReference(text, *caption + 0x3c).value_or(0);
        input.findSetting = BranchTarget(text, *caption + 0x6c).value_or(0);
    }
    input.notifyDevice = *discovery;
    input.findManagedMethod = *resolver;
    input.methodParameterCount = *count;
    input.methodParameterBranch = text.at(*count).value_or(0);
    input.nativeKeyEvent = *nativeKey;
    input.nativeKeyLookup = *keyLookup + 0x38;
    input.presetAvailabilityCall = text.at(*keyboardB - 4).value_or(0);
    input.keyboardPresets = {{
        {*keyboardA, 0x54000181, 0x1400000c},
        {*keyboardB, 0x37000d20, 0x35000ea0},
        {*keyboardB + 0x44, 0x37000c80, 0x37000b00},
    }};
    ResolveUIRegistry(image, input);
    ResolveLayoutSelection(image, input);
    ResolveShortcutWheel(image, input);
    return input;
}

} // namespace zzz
