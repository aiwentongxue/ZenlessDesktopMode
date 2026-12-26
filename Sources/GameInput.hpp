#pragma once

#include <mach-o/loader.h>
#include <cstdint>
#include "UnityEvents.hpp"
#include "MenuWheel.hpp"

namespace zzz {

struct ClientProfile;

enum class Layout { unknown, touch, keyboardMouse, controller };

struct InputState {
    Layout layout = Layout::unknown;
    bool cursorKnown = false;
    bool cursorVisible = true;
    bool cursorLocked = false;
    bool keyboardBridged = false;
    bool mouseBridged = false;
    bool loading = false;
};

bool StartGameInput(const mach_header_64 &image, intptr_t slide, const ClientProfile &client);
InputState ReadGameInput();
bool StartupControllerReady();
bool SelectGameLayout(Layout layout);
void SetKeyboardRouteActive(bool active);
void SendGameKey(unsigned key, bool pressed);
void QueueMouse(const MouseState &state);
bool ShortcutWheelOpen();
bool RouteWheel(const desktop::WheelInput &input);
bool UpdateWheel(bool allowed);
int SelectShortcutWheelDirection(const std::array<float, 2> &direction);
bool ConfirmShortcutWheel(int selection);
std::array<int, 2> InputScreenSize();
std::array<int, 2> ReadMovementKeys();

} // namespace zzz
