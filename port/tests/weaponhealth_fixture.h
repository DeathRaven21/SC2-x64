#pragma once
#include "projlaunch_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace weaponhealth {
using namespace projlaunch;
using Vec=gpg::Vector3;

constexpr char script[]=R"(
source={}
victim={}
function victim:CheckCanBeKilled(target)
    assert(target==self)
    note('can-kill')
    return true
end
function victim:SetDead() note('dead') end
function victim:OnKilled(by,why,ratio)
    assert(by==source and why=='Pierce')
    note('killed/'..ratio)
    killed=true
end
function victim:OnDamageBy(army) note('army/'..army) end
function victim:OnDamage(by,amount,v,reason)
    assert(by==source and reason=='Pierce')
    note('damage/'..amount..'/'..v[1]..','..v[2]..','..v[3])
    unit_methods.TakeDamage(self,by,amount,reason)
    dealt=true
end
function victim:OnHealthChanged(next,previous) note('hp/'..next..'/'..previous) end
function weapon:OnFire()
    note('fire')
    local p=self:CreateProjectile(-1)
    assert(p and projectile_methods.GetLauncher(p)==source)
    local amount=self:GetDamage()
    local origin=projectile_methods.GetCurrentTargetPosition(p)
    origin[3]=origin[3]-3
    function p:OnImpact(kind,entity)
        note('impact/'..kind)
        assert(not finished)
        if entity then
            assert(entity==victim)
            local by=projectile_methods.GetLauncher(self)
            assert(by==source)
            note('applied/'..Damage(by,origin,entity,amount,'Pierce'))
            assert(dealt)
        end
        finished=true
    end
    function p:OnDestroy() note('destroy') end
end
function ready()
    result=''
    finished=false
    killed=false
    dealt=false
end
)";
struct Battle {
    Sample settings;
    Vec launch,center,delta;
    float amount,health,scale;
    bool protectedUnit,air,gated,miss;
    explicit Battle(Sample v) : settings(v) {
        auto i=v.index;
        auto& c=settings;
        for (auto& f:c.flags) f=false;
        for (auto& a:c.attrs) a=0;
        c.follow=false;
        c.flags[4]=true;                         // CollideEntity
        c.attrs[4]=1;                            // ten ticks before expiry
        c.attrs[6]=20.f+float((i*3)%40);
        c.water=i%3==0;
        launch={v.origin[0],c.water ? 1.f:7.f,4};
        center={launch.x,launch.y+2.f,float(7+i%13)};
        gated=i%17==4;miss=i%7==2;
        if (miss) center.x+=3;
        delta={.75f,.75f,.75f};
        amount=2.f+float((i*17)%480)*.25f;
        health=32.f+float((i*11)%68);
        constexpr float factors[]{.25f,.5f,1.f,1.5f};
        scale=factors[(i/5)%4];
        protectedUnit=i%11==5;
        air=i%3==1;
    }
    bool Contact() const { return !miss && !gated; }
    float Remaining() const {
        float value=health-(Contact() && !protectedUnit?scale*amount:0.f);
        return value>0?value:0.f;
    }
    std::string Verify() const {
        return std::string("assert(finished and dealt==")+(Contact()?"true":"false")+
            " and killed=="+(Remaining()==0?"true":"false")+")";
    }
};
} // namespace weaponhealth