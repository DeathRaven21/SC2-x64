#pragma once
#include "float_fixture.h"
#include <string>

namespace attacklua {
using U=std::uint32_t;
inline void Check(bool ok,const char* file=__builtin_FILE(),int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"attacker check failed in %s on line %d\n",file,line);
        std::abort();
    }
}
inline void Binding(const char* name,const char* category,const char* help) {
    std::printf("%s [%s] [%s]\n",name,category,help);
}
constexpr char setup[]=R"(
owner={} victim={}
attacker=setmetatable({},{__index=moho.CAiAttackerImpl_methods})
local a=attacker
local function out(v)
    if v==a then v="self" end
    result=result.." "..tostring(v)
end
local function target(t)
    if t==nil then out("nil") return end
    out(t.Type)
    if t.Position then
        local p=t.Position
        out(p.x) out(p.y) out(p.z)
    end
    if t.Entity then out(t.Entity==victim) end
end
function owner:OnAttackerSetDesiredTarget(t)
    out(self==owner and (t==victim and "entity" or t==nil and "empty"))
end
function owner:OnAssignedFocusEntity() out(self==owner and "focus") end
function bad(probe,arg)
    local ok,msg=pcall(probe,arg)
    assert(not ok)
    for _,s in ipairs({"Expected a game object","Incorrect type","has been destroyed"}) do
        out(string.find(msg,s,1,true)~=nil)
    end
end
function change(i)
    result=""
    local v={i%13-6,0,0}
    local e=AITarget(victim)
    local t=({e,AITarget(v),AITarget(nil)})[i%3+1]
    out(a:GetUnit()==owner)
    out(select("#",a:SetDesiredTarget(t)))
    target(a:GetDesiredTarget())
    out(a:IsTargetExempt(victim))
    out(select("#",a:ForceEngage(victim)))
    out(select("#",a:Stop()))
    target(a:GetDesiredTarget())
    out(select("#",a:ResetReportingState()))
end
function query(i)
    local v={i%13-6,0,0}
    local ground=AITarget(v)
    out(a:AttackerWeaponsBusy())
    out(a:GetWeaponCount())
    out(a:GetMaxWeaponRange())
    out(a:GetPrimaryWeapon())
    out(a:GetPrimaryWeapon(111))
    out(a:FindBestEnemy())
    out(a:FindBestEnemy(i+0.25))
    out(a:CanAttackTarget(ground))
    local w=a:GetTargetWeapon(ground)
    out(w==ground and "input" or w)
    out(a:IsWithinAttackRange(v))
    out(a:IsWithinAttackRange(ground))
    for _,index in ipairs({0,0.75,-1,3}) do
        out(a:IsWithinAttackRange(index,v))
        out(a:IsWithinAttackRange(index,ground))
    end
    out(a:IsTooClose(ground))
    target(a:HasSlavedTarget())
end
)";
struct Sample {
    U i;
    bool Bit(U n) const { return (i&(1u<<n))!=0; }
    bool Armed() const { return !Bit(0); }
    bool Primary() const { return Armed() && Bit(1); }
    int Index() const { return int(i%51)-13; }
    float Radius() const { return float((i/5)%5+1); }
    std::string CallScript(const char* name) const {
        return std::string(name)+"("+std::to_string(i)+")";
    }
};
inline void Show(const std::string& result,U desired,U event,bool focus,bool flag) {
    std::printf("%s %u %u %u %u\n",result.c_str(),desired,event,unsigned(focus),unsigned(flag));
}
template<class Driver> int Run(int count) {
    Driver driver;
    for (U i=0;i<U(count);++i) driver.Step(Sample{i});
    driver.Errors();
    return 0;
}
} // namespace attacklua
