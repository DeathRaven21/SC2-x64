#pragma once
#include "float_fixture.h"
#include "../include/gpg/Input.h"

using namespace gpg::ial;
using State = Controller::CONTROLLER_STATE;
static PacketXI packets[4];
static uint32_t reads[4], writes[4], errors[4];
static bool changeOnRead, writeError;
static uint32_t readTrace, writeTrace;
static VibrationXI motors[4];
static uint32_t ReadInput(uint32_t slot, PacketXI* p) {
    if (slot >= 4) std::abort();
    readTrace = readTrace * 5 + slot + 1;
    ++reads[slot];
    if (errors[slot]) return errors[slot];
    *p = packets[slot];
    if (changeOnRead) {
        ++packets[slot].number;
        packets[slot].buttons ^= 0x2222;
    }
    return 0;
}
static uint32_t WriteInput(uint32_t slot, VibrationXI* v) {
    if (slot >= 4) std::abort();
    writeTrace = writeTrace * 5 + slot + 1;
    ++writes[slot];
    motors[slot] = *v;
    return writeError ? 1167 : 0;
}
static unsigned releases;
static void Released(unsigned i) { releases = releases * 10 + i; }
