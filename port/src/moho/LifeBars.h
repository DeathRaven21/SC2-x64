#pragma once
#include "Camera.h"
#include <cstdint>

namespace Moho {
class PrimitiveBatch;
class UserEntity;
namespace draw {

Point2 ToScreen(gpg::Vector3,Point2 size);                                   // 0xa64190

struct LifeBarStyle {
    float height=.125f,width=1.5f,distance=200,offset=.1f;                      // 0x15266c0..cc
    float blinkRate=.1f;                                                        // 0x15266e8
    std::uint32_t high=0xff00ff00,medium=0xffffff00,low=0xffff0000;           // 0x15266f0..f8
    float highThreshold=.75f,lowThreshold=.25f;
    std::uint32_t fuel=0xfff4ec4d,emptyFuel=0xffff0000,
                  shield=0xff00c3f7,progress=0xffff9900;                     // 0x1526704..10
};

// The caller binds the world bar texture and screen-space matrices once
// for a pass. The returned anchor sits at the bottom of the final bar.
Point2 EmitLifeBars(PrimitiveBatch&,const Camera&,const LifeBarStyle&,
                    const UserEntity&,gpg::Vector3 position,int tick,float fraction); // 0xa604b0
} // namespace draw
} // namespace Moho
