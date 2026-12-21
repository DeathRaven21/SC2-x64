#pragma once
#include "scm_fixture.h"

namespace anilua {
using U=std::uint32_t;
using scmtest::Check;
using floats::Print;
inline void Show(U value) { std::printf("%x,",value); }
constexpr auto setup=R"lua(
sample='joint_1'
A=moho.BuilderArmManipulator
M=moho.manipulator_methods
C=CreateBuilderArmController
result=''
function emit(v) result=result..tostring(v)..',' end
emit(#A)
for i=1,#A do assert(A[i]==M) end
function count(...) emit(select('#',...)) end
count(C(unit,0))
count(C(unit,1,2))
count(C(unit,0,nil,0))
count(C(unit,'missing',0,1))
count(C(unit,0,1,'missing'))
count(C(unit,true,2,3))
count(C(unit,'1',2,3))
count(C(unit,-1,1,2))
a=C(unit,'joint_0','joint_1','joint_2')
b=C(unit,2.9,0,1)
c=C(unit,0,1,2,'ignored')
emit(type(a))
emit(a~=b)
emit(getmetatable(a)==A)
emit(M.SetPrecedence(c,'8')==c)
count(M.Disable(c))
count(M.Enable(a))
count(M.Disable(a))
count(M.Enable(a))
)lua";
constexpr auto state=R"lua(
local y,p=A.GetHeadingPitch(a)
emit(y) emit(p)
count(A.GetHeadingPitch(b))
count(A.SetHeadingPitch(c,'2.25','not a number'))
count(A.SetAimingArc(c,20))
emit(M.SetPrecedence(a,p0)==a)
emit(M.SetPrecedence(b,p1)==b)
emit(M.SetPrecedence(c,p2)==c)
count(a:SetHeadingPitch(y0,y1))
count(a:SetAimingArc(l0,l1,l2,l3,l4,l5))
local x,y=a:GetHeadingPitch()
assert(x==y0 and y==y1)
count(M.Enable(c))
count(M.Disable(b))
emit(M.SetPrecedence(c)==c)
)lua";
constexpr auto selectBones=R"lua(
local choices={0,1.75,2,-1,'joint_0','joint_?','joint*','missing','1'}
bone=choices[1+math.mod(n,#choices)]
count(U.EnableManipulators(unit,bone,false))
)lua";
constexpr auto finish=R"lua(
if math.mod(n,2)==0 then
    emit(U.KillManipulator(unit,b)==b)
else
    emit(U.KillManipulator(unit,b,'done')=='done')
end
emit(IsDestroyed(b))
count(U.KillManipulators(unit,bone))
emit(IsDestroyed(a))
emit(IsDestroyed(c))
count(M.Destroy(a))
count(M.Destroy(a))
emit(IsDestroyed(a))
emit(IsDestroyed(c))
count(M.Destroy(b))
count(M.Destroy(c))
)lua";
constexpr auto checkErrors=R"lua(
function bad(f,...)
    local ok,e=pcall(f,...)
    assert(not ok)
    emit(string.find(e,'Expected a game object',1,true)~=nil)
    emit(string.find(e,'Incorrect type',1,true)~=nil)
    emit(string.find(e,'has been destroyed',1,true)~=nil)
end
)lua";
inline constexpr const char* failures[]{
    "bad(A.GetHeadingPitch,{})", "bad(A.SetHeadingPitch,unit)", "bad(M.Destroy,{})",
    "bad(M.Disable,a)", "bad(A.SetAimingArc,a)", "bad(C,{},1,2,3)"
};

template<class T> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    T::Setup();
    floats::Random rng{0x70dcc0};
    for (U i=0;i<n;++i) {
        scmtest::trial=i;
        scmtest::Generate(7*(i+1));
        T test;
        test.Start(i%3==1);
        test.Trace();
        char source[512]{};
        std::snprintf(source,sizeof source,
            "n=%u p0=%d p1=%d p2=%d y0=%d/64 y1=%d/16 l0=%d l1=%d l2=%d l3=%d l4=%d l5=%d",
            i,int(i%3)-1,int(i%4)-1,int(i%7)-2,int(rng.Next()%480)-240,int(rng.Next()%180)-90,
            int(rng.Next()%720)-360,int(rng.Next()%720)-360,int(rng.Next()%180),
            int(rng.Next()%360)-180,int(rng.Next()%360)-180,int(rng.Next()%120));
        test.Run(source);
        test.Run(state);
        test.Trace();
        test.Run(selectBones);
        test.Trace();
        test.Run("count(U.EnableManipulators(unit,bone,true))");
        test.Trace();
        test.Run(finish);
        test.Finish(i%5==0);
        std::puts("");
    }
    T::Done();
    return 0;
}
} // namespace anilua
