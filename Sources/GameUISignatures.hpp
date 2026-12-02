#pragma once

#include "DesktopSignatures.hpp"
#include <array>

namespace zzz::compatibility {

using desktop::compat::Instruction;
using desktop::compat::Signature;

inline constexpr std::array HudWheelInputWords{
    Instruction{0x6dbd23e9, 0xffffffff}, Instruction{0xa9014ff4, 0xffffffff}, Instruction{0xa9027bfd, 0xffffffff},
    Instruction{0x910083fd, 0xffffffff}, Instruction{0x4ea01c08, 0xffffffff}, Instruction{0xaa0103f4, 0xffffffff},
    Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0x91411909, 0xffffffff}, Instruction{0x39400128, 0xffc003ff}, Instruction{0x36000348, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0x91407109, 0xffffffff},
    Instruction{0x39400128, 0xffc003ff},
};
inline constexpr Signature HudWheelInput{0, 1, HudWheelInputWords};

inline constexpr std::array HudWheelCloseWords{
    Instruction{0xa9bc5ff8, 0xffffffff}, Instruction{0xa90157f6, 0xffffffff}, Instruction{0xa9024ff4, 0xffffffff},
    Instruction{0xa9037bfd, 0xffffffff}, Instruction{0x9100c3fd, 0xffffffff}, Instruction{0xaa0303f6, 0xffffffff},
    Instruction{0xaa0203f4, 0xffffffff}, Instruction{0xaa0103f5, 0xffffffff}, Instruction{0xaa0003f3, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0x91411909, 0xffffffff},
    Instruction{0x39400128, 0xffc003ff}, Instruction{0x36000e08, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff},
};
inline constexpr Signature HudWheelClose{0, 1, HudWheelCloseWords};

inline constexpr std::array WheelMoveWords{
    Instruction{0xd10283ff, 0xffffffff}, Instruction{0x6d0333ed, 0xffffffff}, Instruction{0x6d042beb, 0xffffffff},
    Instruction{0x6d0523e9, 0xffffffff}, Instruction{0xa9065ff8, 0xffffffff}, Instruction{0xa90757f6, 0xffffffff},
    Instruction{0xa9084ff4, 0xffffffff}, Instruction{0xa9097bfd, 0xffffffff}, Instruction{0x910243fd, 0xffffffff},
    Instruction{0x4ea11c29, 0xffffffff}, Instruction{0x4ea01c08, 0xffffffff}, Instruction{0xaa0003f3, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0x91415909, 0xffffffff},
    Instruction{0x39400128, 0xffc003ff},
};
inline constexpr Signature WheelMove{0, 0, WheelMoveWords};

inline constexpr std::array WheelDirectionInputWords{
    Instruction{0xd10203ff, 0xffffffff}, Instruction{0x6d0233ed, 0xffffffff}, Instruction{0x6d032beb, 0xffffffff},
    Instruction{0x6d0423e9, 0xffffffff}, Instruction{0xa90557f6, 0xffffffff}, Instruction{0xa9064ff4, 0xffffffff},
    Instruction{0xa9077bfd, 0xffffffff}, Instruction{0x9101c3fd, 0xffffffff}, Instruction{0x4ea11c28, 0xffffffff},
    Instruction{0x4ea01c09, 0xffffffff}, Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff}, Instruction{0x9140b109, 0xffffffff}, Instruction{0x39400128, 0xffc003ff},
    Instruction{0x36001408, 0xffffffff},
};
inline constexpr Signature WheelDirectionInput{0, 1, WheelDirectionInputWords};

inline constexpr std::array ActivateWheelButtonWords{
    Instruction{0x6dbb23e9, 0xffffffff}, Instruction{0xa9015ff8, 0xffffffff}, Instruction{0xa90257f6, 0xffffffff},
    Instruction{0xa9034ff4, 0xffffffff}, Instruction{0xa9047bfd, 0xffffffff}, Instruction{0x910103fd, 0xffffffff},
    Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0x9140b509, 0xffffffff}, Instruction{0x39400128, 0xffc003ff}, Instruction{0x36000d28, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0x9140a509, 0xffffffff},
    Instruction{0x39400128, 0xffc003ff},
};
inline constexpr Signature ActivateWheelButton{0, 1, ActivateWheelButtonWords};

inline constexpr std::array SettingsListCallbackWords{
    Instruction{0xa9be4ff4, 0xffffffff}, Instruction{0xa9017bfd, 0xffffffff}, Instruction{0x910043fd, 0xffffffff},
    Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0x91409d09, 0xffffffff}, Instruction{0x39400128, 0xffc003ff}, Instruction{0x360003c8, 0xffffffff},
    Instruction{0xf9400e60, 0xffffffff}, Instruction{0xb40003c0, 0xffffffff}, Instruction{0x39400262, 0xffc003ff},
    Instruction{0xb9400261, 0xffc003ff}, Instruction{0x94000000, 0xfc000000}, Instruction{0x90000014, 0x9f00001f},
    Instruction{0x91000294, 0xffc003ff},
};
inline constexpr Signature SettingsListCallback{0, 1, SettingsListCallbackWords};

} // namespace zzz::compatibility
