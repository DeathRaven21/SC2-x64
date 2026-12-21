#pragma once
#include "manip_probe.h"
#include "../include/gpg/Geometry.h"

namespace maniptest {
inline constexpr auto setup=R"lua(
local source=k%3==0 and 'joint_1' or (k%3==1 and 3 or 2)
manip=CreateSlaver(unit,k%2==0 and 'joint_2' or 2,source)
assert(getmetatable(manip)==moho.SlaveManipulator)
result=''
function rate(...)
    local function report(...)
        result=result..select('#',...)..':'..(select(1,...)==manip and 'self' or 'other')..','
    end
    report(manip:SetMaxRate(...))
end
)lua";
inline const char* Action(U j) {
    switch (j) {
    case 1:return "rate(0)";
    case 3:return "rate(90.25)";
    case 6:return "rate(k%360+1,'extra')";
    case 9:return "rate(1800)";
    case 11:return "rate(-1)";
    case 15:return "rate()";
    case 17:return "rate(25.125)";
    case 19:return "rate(45)";
    case 21:return "rate(-10)";
    default:return nullptr;
    }
}
inline float Value(U i) { return float(int((i*17)%127)-63)*.125f; }
inline void Matrices(U k,gpg::Matrix3& a,gpg::Matrix3& b) {
    floats::Random rng{k+0x723bc0};
    for (auto* m:{&a,&b}) for (auto& v:m->row) v={rng.Value(),rng.Value(),rng.Value()};
}
inline const float* Frame(U k,U j) {
    static const float rotations[][4]{
        {1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1},
        {.8f,.6f,0,0},{-.8f,0,.6f,0},{.6f,0,0,-.8f},{.5f,-.5f,.5f,-.5f},
        {.9238795f,.38268343f,0,0},{.70710677f,0,.70710677f,0},
        {.70710677f,0,0,-.70710677f},{.75f,.25f,-.5f,.35355338f}};
    return rotations[(k+5*j+j%7)%12];
}
inline void Show(const gpg::Matrix3& m) {
    for (auto& v:m.row) { Emit(Bits(v.x));Emit(Bits(v.y));Emit(Bits(v.z)); }
}
} // namespace maniptest
