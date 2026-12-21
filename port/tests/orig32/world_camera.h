#pragma once
#include "world_click.h"

namespace worldselect {
// Real name lookup walks the registry in reverse order. Keep a distinct
// camera after the WorldCamera and restore the registry before exit.
struct CameraRegistry {
    U start=Call(0x9c12a0),previous[3]{},otherVT[2]{},other[2]{P(otherVT),0};
    U slots[2]{0,P(other)};
    static const char* __thiscall Name(U*) { return "StrategicCamera"; }
    static const char* __thiscall Main(U*) { return "WorldCamera"; }
    CameraRegistry() {
        otherVT[1]=P(reinterpret_cast<void*>(Name));
        std::memcpy(previous,reinterpret_cast<void*>(start+4),sizeof previous);
    }
    void Bind(U* camera,bool active) {
        Word(*camera+4)=P(reinterpret_cast<void*>(Main));
        slots[0]=P(camera);
        Word(start+4)=P(slots+(active?0:1));
        Word(start+8)=Word(start+12)=P(slots+2);
    }
    ~CameraRegistry() { std::memcpy(reinterpret_cast<void*>(start+4),previous,sizeof previous); }
};
} // namespace worldselect
