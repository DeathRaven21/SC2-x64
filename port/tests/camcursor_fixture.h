#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
struct CursorCase {
    const Trial& t;
    bool Active() const { return t.n%7!=0; }
    bool Defeated() const { return t.n%5==0; }
    bool Fixed() const { return t.n&1; }
    bool Alternate() const { return t.n%11==0; }
    Vector3 Eye() const { return {140,42,161}; }
    Vector3 Target() const { return t.n%13==0 ? Vector3{120,113,211}:Vector3{127,3,128}; }
    Vector3 Cursor() const {
        if (t.n%17) return t.point;
        return Defeated()?Vector3{128,3,128}:Vector3{120,3,115};
    }
    float Distance() const {
        const float ranges[]{0,15,59.999f,60,60.01f,140,313};
        return ranges[t.n/2%7];
    }
    float X() const { return 404.f+float(int((t.n*17)%504)-252); }
    float Y() const { return 306.f+float(int((t.n*41)%320)-160); }
};
} // namespace camfocus