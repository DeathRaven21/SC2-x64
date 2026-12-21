#pragma once
#include "freshproduction_fixture.h"
#include "scm_fixture.h"

namespace entitymarkers {
using namespace freshproduction;
struct Trial : Plan {
    U bones;
    std::string probe;
    explicit Trial(U i) : Plan(i,false,nullptr) {
        if (i%4<2) records.insert(records.find("'SELECTABLE'"),"'HERO',");
        if (i%3==2) focusArmy=~0u;
        scmtest::Generate(i);
        bones=scmtest::Get(scmtest::file.data()+44);
        callbacks+="\nfunction unit:OnCreate() actor=self end\n";
        probe="local n="+std::to_string(i)+" local count="+std::to_string(bones)+R"lua(
local function spawn(spec)
    local t=setmetatable({},{__index=moho.entity_methods})
    assert(t==_c_CreateEntity(t,spec))
    return t
end
a=spawn()
b=spawn({Army=1})
c=spawn({Army=100,Owner=actor})
d=spawn({Owner=0,Army=12})
f=spawn(setmetatable({},{__index={Owner=0,Army=1}}))
a:SetAmbientSound('test sound event '..n)
b:SetAmbientSound('background',nil)
c:SetAmbientSound('', 'ignored')
d:SetAmbientSound('playing', 'tag')
assert(SetAmbientReverb('preset '..n)=='preset '..n)
assert(SetAmbientReverb('')=='')
assert(SetAmbientReverb(n,'top')=='top')
local e=moho.entity_methods
e.PlaySound(actor,'test sound '..n)
e.PlaySound(actor,'always',false)
e.PlaySound(actor,'',nil)
a:PlaySound('no army',false)
b:PlaySound('with army',nil)
for _,v in {0,-1,-2,count+1,count-0.25,'joint_0','joint_1000','missing','-2','1',false,{}} do
    result=result..(e.IsValidBone(actor,v) and 'Y' or 'n')..(e.IsValidBone(actor,v,true) and 'Y' or 'n')
end
actor:AddSparseBone(math.mod(n+2,count)+0.75)
actor:AddSparseBone('joint_'..math.mod(n,count))
actor:AddSparseBone('absent')
actor:HideBone('joint_0',true)
actor:ShowBone(math.mod(n,count)+.75,math.mod(n,3)==1)
actor:ShowBone('joint_'..math.mod(n+2,count),math.mod(n,3)==2)
actor:HideBone('-2',true)
actor:HideBone('missing')
actor:HideBone(-1)
)lua";
    }
    const char* steps[5]={
        "a:SetAmbientSound('other sound', 'second') actor:ShowBone(0,true)",
        "a:SetAmbientSound('other sound', 'second') actor:HideBone('joint_0',false)",
        "a:SetAmbientSound('replacement', 'second') a:SetAmbientSound(nil,'unknown')",
        "a:SetAmbientSound(nil) a:SetAmbientSound('', 'second')",
        "a:SetAmbientSound(nil,'second') a:SetAmbientSound(nil) actor:ShowBone('joint_0')"
    };
};
} // namespace entitymarkers
