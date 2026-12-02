#pragma once

#include "MachOImage.hpp"

namespace zzz {

struct GameUIFields {
    uint16_t singletonStorage = 0x78;
    uint16_t controllerLists = 0x40;
    uint16_t pages = 0x10;
    uint16_t popups = 0x20;
    uint16_t wheelOpen = 0x578;
    uint16_t wheel = 0x4f0;
    uint16_t wheelView = 0x330;
    uint16_t wheelButtons = 0x40;
    uint16_t buttonAction = 0x40;
    uint16_t buttonTarget = 0;
    uint32_t buttonUsable = 0;
    uint16_t settingChangedEvent = 824;
};

struct InputProfile {
    uint32_t getActiveLayout;
    uint32_t applyDesktopLayout;
    uint32_t layoutClass;
    uint32_t gameServices;
    uint32_t layoutInitialized;
    uint32_t settingsService;
    uint32_t settingsEvents;
    uint32_t settingChangedBinding;
    uint32_t findSetting;
    uint32_t setSettingSelection;
    uint32_t notifySettingChanged;
    uint32_t uiManager;
    uint32_t gameObjectActive;
    uint32_t directionToWheelIndex;
    uint32_t setWheelSelection;
    uint32_t drawWheelDirection;
    uint32_t wheelButtonAt;
    uint32_t activateWheelButton;
    uint32_t cursorTable;
    uint32_t inputTimeSlot;
    uint32_t allocateDeviceSlot;
    uint32_t queueEventSlot;
    uint32_t screenSizeTable;
    uint32_t notifyDevice;
    uint32_t findManagedMethod;
    uint32_t methodParameterCount;
    uint32_t keyCommandEntry;
    uint32_t nativeKeyEvent;
    uint32_t nativeKeyLookup;
    uint32_t nativeKeyboardSlot;
    uint32_t methodParameterBranch;
    uint32_t notifySettingBranch;
    uint32_t presetAvailabilityCall;
    std::array<uint32_t, 4> gameObjectActiveCode;
    std::array<InstructionChange, 3> keyboardPresets;
    GameUIFields ui;
};

inline constexpr InputProfile MainlandInput331{
    .getActiveLayout = 0x0bcc5ac0,
    .applyDesktopLayout = 0x0bcc90a4,
    .layoutClass = 0x1b4c9660,
    .gameServices = 0x1b479c78,
    .layoutInitialized = 0x1b483eea,
    .settingsService = 0x1b616190,
    .settingsEvents = 0x1b615948,
    .settingChangedBinding = 0x1b6372e8,
    .findSetting = 0x0bb987d0,
    .setSettingSelection = 0x0cdd0e60,
    .notifySettingChanged = 0x07c50c98,
    .uiManager = 0x1b615800,
    .gameObjectActive = 0x12e53ec0,
    .directionToWheelIndex = 0x0feda90c,
    .setWheelSelection = 0x0fed95f8,
    .drawWheelDirection = 0x0fed93b0,
    .wheelButtonAt = 0x0e733d90,
    .activateWheelButton = 0x0cea994c,
    .cursorTable = 0x1b4708c8,
    .inputTimeSlot = 0x1b479438,
    .allocateDeviceSlot = 0x1b479448,
    .queueEventSlot = 0x1b479450,
    .screenSizeTable = 0x1b46fee8,
    .notifyDevice = 0x12efeb38,
    .findManagedMethod = 0x140aff14,
    .methodParameterCount = 0x1304ba34,
    .keyCommandEntry = 0x00006de8,
    .nativeKeyEvent = 0x14767754,
    .nativeKeyLookup = 0x1477161c,
    .nativeKeyboardSlot = 0x1b98c9d8,
    .methodParameterBranch = 0x14013a69,
    .notifySettingBranch = 0x16798c7a,
    .presetAvailabilityCall = 0x94509473,
    .gameObjectActiveCode = {0x900430e8, 0x91278108, 0xf95cdd01, 0xd61f0020},
    .keyboardPresets = {{
        {0x0cbf7498, 0x54000181, 0x1400000c},
        {0x0a8a68e4, 0x37000d20, 0x35000ea0},
        {0x0a8a6928, 0x37000c80, 0x37000b00},
    }},
};

inline constexpr InputProfile InternationalInput331{
    .getActiveLayout = 0x0bcc4f78,
    .applyDesktopLayout = 0x0bcc717c,
    .layoutClass = 0x1b674278,
    .gameServices = 0x1b6248b8,
    .layoutInitialized = 0x1b62eb2a,
    .settingsService = 0x1b7c0dd0,
    .settingsEvents = 0x1b7c0538,
    .settingChangedBinding = 0x1b7e1f28,
    .findSetting = 0x0bb99fbc,
    .setSettingSelection = 0x0cdd0950,
    .notifySettingChanged = 0x07c50ca0,
    .uiManager = 0x1b7c0440,
    .gameObjectActive = 0x12e5911c,
    .directionToWheelIndex = 0x0fee0190,
    .setWheelSelection = 0x0fedee7c,
    .drawWheelDirection = 0x0fedec34,
    .wheelButtonAt = 0x0e733770,
    .activateWheelButton = 0x0cea7078,
    .cursorTable = 0x1b61b508,
    .inputTimeSlot = 0x1b624078,
    .allocateDeviceSlot = 0x1b624088,
    .queueEventSlot = 0x1b624090,
    .screenSizeTable = 0x1b61ab28,
    .notifyDevice = 0x12f03d94,
    .findManagedMethod = 0x140b4f14,
    .methodParameterCount = 0x13050c90,
    .keyCommandEntry = 0x00006de8,
    .nativeKeyEvent = 0x1476c754,
    .nativeKeyLookup = 0x1477661c,
    .nativeKeyboardSlot = 0x1bb37618,
    .methodParameterBranch = 0x14013a09,
    .notifySettingBranch = 0x16798c17,
    .presetAvailabilityCall = 0x94508f9a,
    .gameObjectActiveCode = {0xb0043e08, 0x91188108, 0xf95cdd01, 0xd61f0020},
    .keyboardPresets = {{
        {0x0cbf5e40, 0x54000181, 0x1400000c},
        {0x0a8a6334, 0x37000d20, 0x35000ea0},
        {0x0a8a6378, 0x37000c80, 0x37000b00},
    }},
};

} // namespace zzz
