#pragma once
#include "animcontrol_fixture.h"

namespace animlua {
using U=std::uint32_t;
using scmtest::Check;
inline constexpr auto run=R"lua(
local A=moho.AnimationManipulator
local M=moho.manipulator_methods
player=CreateAnimator(unit)
assert(getmetatable(player)==A and A[1]==M)
result=''
local function emit(...)
    local v=select(1,...)
    result=result..select('#',...)..':'..(v==player and 'self' or tostring(v))..','
end
local function read()
    emit(player:GetRate())
    emit(player:GetAnimationDuration())
    emit(player:GetAnimationFraction())
    emit(player:GetAnimationTime())
end
function sample(k)
    read()
    emit(player:PlayAnim(nil))
    emit(player:PlayAnimRaw(nil))
    emit(player:PlayAnimRaw('missing'))
    emit(player:PlayAnimRaw('EMPTY'))
    local loop=k%2==1
    local rate=(k%13-6)*.5
    if k%3==0 then emit(player:PlayAnim('clip.sca',loop,k%5==1))
    elseif k%3==1 then emit(player:PlayAnimRaw('RAW',loop,k%7==1))
    else emit(player:PlayAnim('clip.sca')) end
    emit(player:SetRate(rate,'extra'))
    emit(player:SetOverwriteMode(k%3==0))
    emit(player:SetDisableOnSignal(k%5==2))
    emit(player:SetDirectionalAnim(k%7==1))
    read()
    local value=(k%17-4)*.125
    emit(player:SetAnimationTime(value))
    read()
    emit(player:SetNormalizedAnimationTime(value,'extra'))
    read()
    emit(player:SetAnimationFraction(value))
    read()
    if k%3==0 then emit(player:SetBoneEnabled('joint_0',false))
    else emit(player:SetBoneEnabled(4.5,false,k%3==1)) end
end
function finish()
    emit(player:PlayAnim('missing.sca',false))
    read()
end
function destroy()
    emit(M.Destroy(player))
end
)lua";
inline void Show(U value) { std::printf("%x,",value); }

template<class Driver> int Cases(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U k=0;k<n;++k) {
        scmtest::trial=k;
        animtest::Generate(k);
        U bones=scmtest::Get(scmtest::file.data()+44);
        if (k%3) std::memcpy(scmtest::file.data()+64,"4.5",4);
        Driver d(k);
        d.Trace(bones);
        d.Finish();
        std::puts("");
    }
    Driver::Done();
    return 0;
}
} // namespace animlua
