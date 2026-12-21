#pragma once
#include "damageforce_fixture.h"
namespace damageactions {
using namespace force;
constexpr char install[]=R"(
for i=0,7 do
    local u=_G['u'..i]
    u.TakeDamage=unit_methods.TakeDamage
    u.OnDamage=function(self,by,amount,v,reason)
        result=result..'D'..self.id..'/'..amount..'/'..v[1]..','..v[2]..','..v[3]..';'
        self:TakeDamage(by,amount,reason)
    end
    u.OnHealthChanged=function(self,next,prev)
        result=result..'H'..self.id..'/'..next..'/'..prev..';'
    end
end
function observe(...)
    result=result..'R'..select('#',...)
    local v=...
    if type(v)=='table' then v=v.id end
    result=result..'/'..tostring(v)..';'
end
)";
struct Sample : Trial {
    U action,victim;
    bool agent;
    float radius;
    std::string command;
    explicit Sample(U i) : Trial(i) {
        action=i%8;
        victim=action==0?2:(i/8)%num;
        agent=action>=5 && action<7 && (mask&0x40000);
        radius=1.f+float((mask>>22)%50)*.25f;
        std::string target="u"+std::to_string(victim);
        std::string from=source==3 ? "nil":"e"+std::to_string(source);
        if (i%11==0 && action!=7) from="expired";
        std::string value=std::to_string(amount);
        std::string center="{12,4,12}";
        std::string args=from+","+center+",";
        std::string min=std::to_string(inner),max=std::to_string(outer);
        std::string options=friendly ? ",true":",false";
        if (mask&0x10000) options+=self ? ",true":",false";
        if (mask&0x20000) options+=",true,1";
        switch (action) {
        case 0: command="Damage("+args+"e2,"+value+",'raw')"; break;
        case 1: command="Damage("+args+target+","+value+",'impact')"; break;
        case 2:
            // Filled areas with shields require a defined x86 absorption.
            command="DamageArea("+args+min+","+(amount>0?value:"1.375")+",'area'"+options+")";
            break;
        case 3: command="DamageRing("+args+min+","+max+","+value+",'ring'"+options+")";break;
        case 4:
            if (mask&0x80000) options.clear();
            command="MetaImpact("+args+(i%13==0?"0":min)+","+value+",'"+category+"'"+options+")";
            break;
        case 5:
            if (mask&0x20000) value="'"+value+"'";
            command="Knockback("+center+","+target;
            if (mask&0x10000) command+=","+value+(mask&0x80000?",true":"");
            command+=")";
            break;
        case 6:
            command="KnockbackScaledByRadius("+center+","+target+","+value;
            if (mask&0x10000) command+=mask&0x20000?",nil":",8";
            command+=")";
            break;
        default: command=target+":TakeDamage("+from+","+value+",'direct')";
        }
        command="observe("+command+")";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):1024;
    Driver driver;
    for (U i=0;i<count;++i) driver.Step(Sample(i));
    return 0;
}
} // namespace damageactions