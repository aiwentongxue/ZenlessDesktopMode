#pragma once

#include "DesktopSignatures.hpp"
#include <array>

namespace zzz::compatibility {

using desktop::compat::Instruction;
using desktop::compat::Signature;

inline constexpr std::array ApplyDesktopLayoutWords{
    Instruction{0xa9bc5ff8, 0xffffffff}, Instruction{0xa90157f6, 0xffffffff}, Instruction{0xa9024ff4, 0xffffffff},
    Instruction{0xa9037bfd, 0xffffffff}, Instruction{0x9100c3fd, 0xffffffff}, Instruction{0xaa0203f3, 0xffffffff},
    Instruction{0xaa0103f5, 0xffffffff}, Instruction{0xaa0003f6, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff}, Instruction{0x91413509, 0xffffffff}, Instruction{0x39400128, 0xffc003ff},
    Instruction{0x36000e68, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0x9140a909, 0xffffffff},
};
inline constexpr Signature ApplyDesktopLayout{0, 1, ApplyDesktopLayoutWords};

inline constexpr std::array KeyboardAWords{
    Instruction{0x54000181, 0xffffffff}, Instruction{0x14000000, 0xfc000000}, Instruction{0x7100129f, 0xffffffff},
    Instruction{0x54000300, 0xffffffff}, Instruction{0x71001a9f, 0xffffffff}, Instruction{0x54000241, 0xffffffff},
    Instruction{0x5286d948, 0xffffffff}, Instruction{0x6b08027f, 0xffffffff}, Instruction{0x540001e1, 0xffffffff},
    Instruction{0x14000000, 0xfc000000}, Instruction{0x7100069f, 0xffffffff}, Instruction{0x54000181, 0xffffffff},
    Instruction{0x5286d948, 0xffffffff}, Instruction{0x6b08027f, 0xffffffff}, Instruction{0x54000121, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f},
};
inline constexpr Signature KeyboardA{0, 7, KeyboardAWords};

inline constexpr std::array KeyboardBWords{
    Instruction{0x37000d20, 0xffffffff}, Instruction{0xb9402660, 0xffffffff}, Instruction{0x9140c2a8, 0xffffffff},
    Instruction{0xf9400108, 0xffc003ff}, Instruction{0x39434d09, 0xffffffff}, Instruction{0x34001229, 0xffffffff},
    Instruction{0x52800021, 0xffffffff}, Instruction{0x52800002, 0xffffffff}, Instruction{0x94000000, 0xfc000000},
    Instruction{0x37000c00, 0xffffffff}, Instruction{0xb9402674, 0xffffffff}, Instruction{0x9140c2a8, 0xffffffff},
    Instruction{0xf9400100, 0xffc003ff}, Instruction{0x39434c08, 0xffffffff}, Instruction{0x34001268, 0xffffffff},
    Instruction{0xaa1403e0, 0xffffffff},
};
inline constexpr Signature KeyboardB{0, 4, KeyboardBWords};

inline constexpr std::array NativeKeyEventWords{
    Instruction{0xa9be4ff4, 0xffffffff}, Instruction{0xa9017bfd, 0xffffffff}, Instruction{0x910043fd, 0xffffffff},
    Instruction{0xaa0103f4, 0xffffffff}, Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff}, Instruction{0xf9400100, 0xffffffff}, Instruction{0xb40000a0, 0xffffffff},
    Instruction{0x7100029f, 0xffffffff}, Instruction{0x1a9f07e2, 0xffffffff}, Instruction{0xaa1303e1, 0xffffffff},
    Instruction{0x94000000, 0xfc000000}, Instruction{0x94000000, 0xfc000000}, Instruction{0x39516408, 0xffffffff},
    Instruction{0x34000088, 0xffffffff},
};
inline constexpr Signature NativeKeyEvent{0, 10, NativeKeyEventWords};

inline constexpr std::array NotifyDeviceWords{
    Instruction{0xa9be4ff4, 0xffffffff}, Instruction{0xa9017bfd, 0xffffffff}, Instruction{0x910043fd, 0xffffffff},
    Instruction{0xaa0103f3, 0xffffffff}, Instruction{0xaa0003f4, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff}, Instruction{0x91407109, 0xffffffff}, Instruction{0x3968bd28, 0xffffffff},
    Instruction{0x36000328, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0x9140a109, 0xffffffff}, Instruction{0xf9768520, 0xffffffff}, Instruction{0x39434c08, 0xffffffff},
    Instruction{0x340002a8, 0xffffffff},
};
inline constexpr Signature NotifyDevice{0, 8, NotifyDeviceWords};

inline constexpr std::array FindManagedMethodWords{
    Instruction{0xd10343ff, 0xffffffff}, Instruction{0xa90a57f6, 0xffffffff}, Instruction{0xa90b4ff4, 0xffffffff},
    Instruction{0xa90c7bfd, 0xffffffff}, Instruction{0x910303fd, 0xffffffff}, Instruction{0xaa0303f3, 0xffffffff},
    Instruction{0xaa0203f6, 0xffffffff}, Instruction{0xaa0103f5, 0xffffffff}, Instruction{0xaa0003f4, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0xf9400108, 0xffc003ff}, Instruction{0xf9400108, 0xffffffff},
    Instruction{0xf81d83a8, 0xffffffff}, Instruction{0x94000000, 0xfc000000}, Instruction{0xb4000080, 0xffffffff},
    Instruction{0xaa1303e1, 0xffffffff},
};
inline constexpr Signature FindManagedMethod{0, 0, FindManagedMethodWords};

inline constexpr std::array StringNewWords{
    Instruction{0xa9be4ff4, 0xffffffff}, Instruction{0xa9017bfd, 0xffffffff}, Instruction{0x910043fd, 0xffffffff},
    Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x94000000, 0xfc000000}, Instruction{0xaa0003e1, 0xffffffff},
    Instruction{0xaa1303e0, 0xffffffff}, Instruction{0xa9417bfd, 0xffffffff}, Instruction{0xa8c24ff4, 0xffffffff},
    Instruction{0x14000000, 0xfc000000}, Instruction{0xd10143ff, 0xffffffff}, Instruction{0xa90257f6, 0xffffffff},
    Instruction{0xa9034ff4, 0xffffffff}, Instruction{0xa9047bfd, 0xffffffff}, Instruction{0x910103fd, 0xffffffff},
    Instruction{0x2a0103e1, 0xffffffff},
};
inline constexpr Signature StringNew{0, 8, StringNewWords};

inline constexpr std::array RefreshCaptionWords{
    Instruction{0xa9be4ff4, 0xffffffff}, Instruction{0xa9017bfd, 0xffffffff}, Instruction{0x910043fd, 0xffffffff},
    Instruction{0xaa0003f3, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0x9140d909, 0xffffffff}, Instruction{0x39400128, 0xffc003ff}, Instruction{0x36000a28, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0x9140d109, 0xffffffff},
    Instruction{0x39400128, 0xffc003ff}, Instruction{0x7100051f, 0xffffffff}, Instruction{0x540009a0, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f},
};
inline constexpr Signature RefreshCaption{0, 1, RefreshCaptionWords};

inline constexpr std::array CursorWrapperWords{
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0xf9479500, 0xffffffff},
    Instruction{0xd61f0000, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0xf9479901, 0xffffffff}, Instruction{0xd61f0020, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff}, Instruction{0xf9479d00, 0xffffffff}, Instruction{0xd61f0000, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0xf947a101, 0xffffffff},
    Instruction{0xd61f0020, 0xffffffff},
};
inline constexpr Signature CursorWrapper{0, 6, CursorWrapperWords};

inline constexpr std::array ScreenWrapperWords{
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0xf9428900, 0xffffffff},
    Instruction{0xd61f0000, 0xffffffff}, Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff},
    Instruction{0xf9428d00, 0xffffffff}, Instruction{0xd61f0000, 0xffffffff}, Instruction{0x90000008, 0x9f00001f},
    Instruction{0x91000108, 0xffc003ff}, Instruction{0xf9429100, 0xffffffff}, Instruction{0xd61f0000, 0xffffffff},
    Instruction{0x90000008, 0x9f00001f}, Instruction{0x91000108, 0xffc003ff}, Instruction{0xf9429501, 0xffffffff},
    Instruction{0xd61f0020, 0xffffffff},
};
inline constexpr Signature ScreenWrapper{0, 14, ScreenWrapperWords};

inline constexpr std::array ParameterCountWords{
    Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000},
    Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000},
    Instruction{0x14000000, 0xfc000000}, Instruction{0xa9bf7bfd, 0xffffffff}, Instruction{0x910003fd, 0xffffffff},
    Instruction{0x94000000, 0xfc000000}, Instruction{0xa8c17bfd, 0xffffffff}, Instruction{0xd65f03c0, 0xffffffff},
    Instruction{0x94000000, 0xfc000000}, Instruction{0x94000000, 0xfc000000}, Instruction{0xd2800000, 0xffffffff},
    Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000},
    Instruction{0x14000000, 0xfc000000}, Instruction{0x14000000, 0xfc000000}, Instruction{0xf9400408, 0xffffffff},
    Instruction{0x39435908, 0xffffffff}, Instruction{0x721c011f, 0xffffffff}, Instruction{0x928001e8, 0xffffffff},
};
inline constexpr Signature ParameterCount{0, 11, ParameterCountWords};


} // namespace zzz::compatibility
