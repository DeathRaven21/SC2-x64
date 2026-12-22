#pragma once

namespace Moho {
// Same order as the thirteen wx mouse handlers at 0x1529920.
enum class MauiMouseMessage {
    LeftDown,LeftUp,MiddleDown,MiddleUp,RightDown,RightUp,Motion,
    LeftDClick,MiddleDClick,RightDClick,Enter,Leave,Wheel
};

struct MauiMouseEvent {
    MauiMouseMessage message;
    int x=0,y=0;
    bool left=false,middle=false,right=false,control=false,shift=false,alt=false;
    int wheelRotation=0,wheelDelta=0;
    bool skipped=false;

    bool ButtonDClick(int selector=-1) const;                                  // 0xcc6030
    bool ButtonDown(int selector=-1) const;                                    // 0xcc60c0
    bool ButtonUp(int selector=-1) const;                                      // 0xcc6150
    bool Button(int selector=-1) const;                                        // 0xcc61e0
    bool IsButtonDown(int selector=-1) const;                                  // 0xcc62b0
    int GetButton() const;                                                     // 0xcc6310
    unsigned Modifiers() const;
};
} // namespace Moho
