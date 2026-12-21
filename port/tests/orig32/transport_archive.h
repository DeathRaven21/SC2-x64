#pragma once
#include "transport_collections.h"
#include "transport_events.h"

namespace transport32 {
// Requires units, transforms, entity sets, SCoordsVec2, formations and string.
inline void RegisterTransport() {
    RegisterEvents();
    for (U f:{0x1070220,0x1070240,0x1070260}) Call(f);
    RegisterRecords();
    for (U f:{0x1070110,0x1070130,0x1070170}) Call(f);
}
inline void FinishTransport() {
    for (U f:{0x10a7a80,0x10a7a50,0x10a79f0}) Call(f);
    FinishEvents();
    for (U f:{0x10a7ab0,0x10a7ae0,0x10a7b10,0x10a7bd0,0x10a7c30,0x10a7c90}) Call(f);
    for (U f:{0x10a7930,0x10a78d0,0x10a78a0,0x10a7840,0x10a7810,0x10a77b0}) Call(f);
}
} // namespace transport32
