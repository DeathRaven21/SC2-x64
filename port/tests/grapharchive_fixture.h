#pragma once
#include "aniresource_fixture.h"
#include "platoon_order_fixture.h"

namespace grapharchive {
using anires::Check;
using anires::U;
struct Data {
    U i;
    bool Active() const { return i%5!=0; }
    const char* Name() const { return i%3==1 ? "AirGraph" : "LandGraph"; }
    float Distance() const { return float(int(i%127)-51)*0.25f; }
    float Penalty() const { return float(i%71)*0.125f; }
    porder::Point Position(U j) const {
        return {float((i+j*3)%701),Distance()+float(j),float(int(i%129)-int(j))};
    }
};
} // namespace grapharchive
