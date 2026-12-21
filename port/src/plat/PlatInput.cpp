// SC2 imports XInputGetState and XInputSetState from XINPUT1_3.dll.
// Link the native Windows backend with -lxinput1_3.
#include "gpg/Input.h"
#include <windows.h>
#include <xinput.h>
#include <cstring>
#include <cstddef>

using gpg::ial::PacketXI;
using gpg::ial::VibrationXI;
static_assert(sizeof(XINPUT_STATE) == sizeof(PacketXI));
static_assert(offsetof(XINPUT_STATE, Gamepad) == offsetof(PacketXI, buttons));
static_assert(sizeof(XINPUT_VIBRATION) == sizeof(VibrationXI));

uint32_t PLAT_XInputGetState(uint32_t slot, PacketXI* packet) {
    XINPUT_STATE state;
    std::memcpy(&state, packet, sizeof state);
    DWORD result = XInputGetState(slot, &state);
    std::memcpy(packet, &state, sizeof state);
    return result;
}

uint32_t PLAT_XInputSetState(uint32_t slot, VibrationXI* vibration) {
    XINPUT_VIBRATION motors{vibration->left, vibration->right};
    return XInputSetState(slot, &motors);
}
