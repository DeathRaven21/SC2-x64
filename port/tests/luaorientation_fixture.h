#pragma once
#include "luavectors_fixture.h"

namespace luavectors {
template<class VM>
int TestOrientation(int count) {
    VM vm;
    vm.Run(R"(
local meta=getmetatable(Vector())
local id=OrientFromDir({})
assert(id.x==0 and id.y==0 and id.z==0 and id[4]==1)
assert(EulerToQuaternion()[4]==1)
assert(EulerToQuaternion(false,'0',nil)[4]==1)
assert(MinLerp('0.5',id,id)[4]==1 and MinSlerp(0,id,id)[4]==1)
function evaluate()
    direction=OrientFromDir(v)
    euler=EulerToQuaternion(v.x,v.y,v.z)
    lerp=MinLerp(m.x,L,R)
    slerp=MinSlerp(m.x,L,R)
    lerp2=MinLerp(m.y,direction,euler)
    slerp2=MinSlerp(m.y,direction,euler)
    assert(getmetatable(direction)==meta and getmetatable(euler)==meta and
           getmetatable(lerp)==meta and getmetatable(slerp)==meta)
end
)");
    floats::Random random{0x544060};
    auto value=[&] { return float(int(random.Next()%6001)-3000)/1000; };
    for (int i=0;i<count;++i) {
        float v[]{value(),value(),value()};
        float a[]{value(),value(),value(),value()},b[]{value(),value(),value(),value()};
        float m[]{value(),float(random.Next()%8193)/8192};
        switch (i%13) {
        case 0: v[0]=v[1]=v[2]=0; m[0]=0; break;
        case 1: v[0]=v[2]=0; v[1]=1; m[0]=1; break;
        case 2: v[0]=v[2]=0; v[1]=-1; m[0]=.5f; break;
        case 3: std::memcpy(b,a,sizeof a); break;
        case 4: for (int j=0;j<4;++j) b[j]=-a[j]; break;
        case 5: std::memset(a,0,sizeof a); break;
        case 6: std::memset(b,0,sizeof b); break;
        case 7: v[0]=1.e-7f; v[1]=v[2]=-0.f; break;
        case 8: std::memcpy(b,a,sizeof a); b[3]+=.0000001f; break;
        case 9: v[1]=1.e19f; break;
        default: break;
        }
        vm.Set("v",XYZ,v);
        vm.Set("L",WXYZ,a);
        vm.Set("R",WXYZ,b);
        vm.Set("m",XY,m);
        vm.Run("evaluate()");
        for (auto name:{"direction","euler","lerp","slerp","lerp2","slerp2"})
            vm.Print(name,WXYZ);
        std::putchar('\n');
    }
    return 0;
}
} // namespace luavectors
