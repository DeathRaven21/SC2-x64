#pragma once
#include "bvser.h"
#include "../pathturn_fixture.h"

namespace pathturn {
struct Body {
    U raw[0xb00/4]{},methods[24]{},entity[24]{};
    U blueprint[0x820/4]{},attributes[0x60/4]{};
    Vector3 velocity{};
    U p=P(raw);
    static U __thiscall Blueprint(Body* b) { return P(b->blueprint); }
    static U __thiscall Attributes(Body* b) { return P(b->attributes); }
    static U __thiscall Position(Body* b) { return b->p+0xb0; }
    static U __thiscall Rotation(Body* b) { return b->p+0xa0; }
    static U __thiscall Velocity(U* base,Vector3* out) {
        *out=reinterpret_cast<Body*>(base-2)->velocity;
        return P(out);
    }
    Body() {
        Call(0x10790e0);
        Require(bvser32::Word(0x18de5ec)==0x7f800000);
        raw[0]=P(methods);
        methods[6]=P(reinterpret_cast<void*>(Position));
        methods[7]=P(reinterpret_cast<void*>(Rotation));
        methods[8]=P(reinterpret_cast<void*>(Blueprint));
        methods[18]=P(reinterpret_cast<void*>(Attributes));
        raw[2]=P(entity);
        entity[18]=P(reinterpret_cast<void*>(Velocity));
    }
    void Configure(const Input& d) {
        auto* r=blueprint+0x724/4;
        r[0x3c/4]=Bits(d.maxSpeed);r[0x40/4]=Bits(d.maxReverse);
        r[0x30/4]=Bits(d.acceleration);r[0x34/4]=Bits(d.brake);
        r[0x44/4]=Bits(d.steer);r[0x5c/4]=Bits(d.threshold);
        r[0x70/4]=Bits(d.facingRate);r[0x74/4]=Bits(d.radius);
        r[0x78/4]=Bits(d.turnRate);r[0x9c/4]=d.rotate;
        attributes[0x38/4]=Bits(d.speedScale);
        attributes[0x3c/4]=Bits(d.accScale);
        attributes[0x40/4]=Bits(d.turnScale);
        raw[0x8a0/4]=Bits(d.cap);
        std::memcpy(raw+0xa0/4,d.rotation,16);
        std::memcpy(raw+0xb0/4,&d.from,12);
    }
};
} // namespace pathturn