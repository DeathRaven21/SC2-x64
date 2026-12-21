#pragma once
#include "aimcontrol_fixture.h"

namespace aimtest {
constexpr auto create=R"lua(
result=''
function emit(x) result=result..tostring(x)..',' end
function count(...) emit(select('#',...)) end
A=moho.AimManipulator
M=moho.manipulator_methods
C=CreateAimController
emit(#A)
for j=1,#A do assert(A[j]==M) end
a=C(weapon,'Main','joint_0','joint_1','joint_2')
b=C(weapon,123,1)
c=C(weapon,'A long secondary label','1','missing',nil)
d=C(weapon,'Blank',-1,nil,-1,77)
e=C(weapon,'Second',-2,3.9)
emit(type(a))
emit(a~=b)
emit(getmetatable(c)==A)
emit(a:OnTarget())
count(b:GetHeadingPitch())
count(c:SetHeadingPitch('3.25','not numeric'))
count(c:SetFiringArc(30))
count(d:SetEnabled(0))
count(d:SetFrozen(nil))
count(e:SetResetPoseTimer('1e30'))
count(e:SetResetPoseTime(-1.28))
count(a:SetAimHeadingOffset(90))
)lua";
constexpr auto change=R"lua(
emit(a:OnTarget())
count(a:SetFiringArc(-112,120,s,-30,20,45))
count(a:SetHeadingPitch(x,y))
count(a:SetResetPoseTime(n))
count(a:SetResetPoseTimer(t))
count(a:SetAimHeadingOffset(o))
local h,p=a:GetHeadingPitch()
emit(h==x)
emit(p==y)
count(a:SetEnabled(enabled))
emit(a:OnTarget())
count(a:SetFrozen(frozen))
count(b:SetResetPoseTimer())
count(b:SetResetPoseTime(true))
count(b:SetEnabled())
count(b:SetFrozen(''))
emit(M.SetPrecedence(a,3)==a)
)lua";
constexpr auto finish=R"lua(
count(M.Destroy(a))
count(M.Destroy(a))
count(M.Destroy(b))
count(M.Destroy(c))
count(M.Destroy(d))
emit(IsDestroyed(e))
count(M.Destroy(e))
emit(IsDestroyed(e))
function bad(f,value)
    local ok,msg=pcall(f,value)
    assert(not ok)
    for _,s in ipairs({'Expected a game object','Incorrect type','has been destroyed'}) do
        emit(string.find(msg,s,1,true)~=nil)
    end
end
)lua";
inline constexpr const char* failures[]{"bad(A.OnTarget,{})","bad(C,{})","bad(A.SetEnabled,weapon)",
                                       "bad(A.SetHeadingPitch,a)","bad(C,b)"};

template<class Driver> int LuaCases(U n) {
    Driver::Setup();
    floats::Random rng{0x709060};
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        scmtest::Generate(7*(i+1));
        Driver driver{Data(i)};
        driver.Bind(i%3==0);
        driver.Run(create);
        driver.Trace();
        char input[256]{};
        std::snprintf(input,sizeof input,
            "s=%d/8 x=%d/64 y=%d/64 n=%d/128 t=%d/128 o=%d/16 enabled=%s frozen=%s",
            int(rng.Next()%1800),int(rng.Next()%720)-360,int(rng.Next()%720)-360,
            int(rng.Next()%2000)-1000,int(rng.Next()%2000)-1000,int(rng.Next()%720)-360,
            i&1 ? "true":"false",i&2 ? "1":"false");
        driver.Run(input);
        driver.Run(change);
        driver.Trace();
        driver.Run(finish);
        driver.Finish(i%5==0);
        std::puts("");
    }
    Driver::Done();
    return 0;
}
} // namespace aimtest
