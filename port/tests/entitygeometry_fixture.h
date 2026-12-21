#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace entitygeometry {
using U=std::uint32_t;
using Vec=gpg::Vector3;
struct Case {
    U n,states;
    Vec position,pending;
    float rotation[4],height;
    std::uint8_t size[4];
    explicit Case(U i) : n(i),states((i*17977u&~(1u<<19))|((i&4)<<17)) {
        floats::Random r{0x773cf0+i};
        position={r.Value(),r.Value(),r.Value()};
        pending={r.Value(),r.Value(),r.Value()};
        rotation[0]=i%3==0 ? 1.f:.70710677f;
        rotation[1]=i%3==1 ? .70710677f:0.f;
        rotation[2]=i%3==2 ? -.70710677f:0.f;
        rotation[3]=0;
        height=.25f*float(i%30+1);
        for (auto& value:size) value=std::uint8_t(r.Next());
    }
};
inline constexpr char init[]=R"lua(
brain,other={},{}
local mt={__index=moho.entity_methods}
actor,plain=setmetatable({},mt),setmetatable({},mt)
function sample(i)
    result=''
    local function xyz(x,y,z)
        result=result..'/'..x..','..y..','..z
    end
    local function vector(v) xyz(v[1],v[2],v[3]) end
    for _,e in ipairs({actor,plain}) do
        result=result..' '..tostring(e:IsDeadForNow())..' '..tostring(e:IsResurrectable())
        result=result..' '..e:GetFootPrintSize()
        assert(select('#',e:GetPositionXYZ())==3)
        xyz(e:GetPositionXYZ())
        xyz(e:GetPositionXYZ(nil))
        xyz(e:GetBoneDirection(nil))
        for _,bone in ipairs({-2,-1,'-2','0','missing',0,1.75,false,{}}) do
            assert(select('#',e:GetBonePosition(bone))==1)
            local p=e:GetBonePosition(bone)
            vector(p)
            p[1]=-9
            assert(not rawequal(p,e:GetBonePosition(bone)))
            assert(select('#',e:GetBoneDirection(bone))==3)
            xyz(e:GetBoneDirection(bone))
            xyz(e:GetPositionXYZ(bone))
        end
        assert(select('#',e:GetCollisionExtents())==1)
        local b=e:GetCollisionExtents()
        if b then
            vector(b.Min)
            vector(b.Max)
            b.Min[2]=43
            vector(e:GetCollisionExtents().Min)
        else result=result..' nil' end
    end
end
)lua";
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) d.Play(Case(i));
    return 0;
}
} // namespace entitygeometry
