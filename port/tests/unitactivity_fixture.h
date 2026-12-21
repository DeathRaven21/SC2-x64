#pragma once
#include "float_fixture.h"

namespace unitactivity {
using U=std::uint32_t;
struct Trial {
    U mode,queue,caps,toggles,path,inv,stun,base,mask,experience;
    explicit Trial(U i) {
        floats::Random r{i+0x7c49b0};
        mode=i%3;queue=(i/3)%4;path=i%7;
        caps=i&16 ? 0x100000:0;toggles=i&32 ? 64:0;
        inv=i%71==0 ? 0x80000000u:i%67==0 ? 0x7fffffffu:r.Next()%4;stun=i%3==0?r.Next()%32:0;
        base=r.Next();mask=r.Next();experience=r.Next();
    }
};
inline const char* init=R"(
brain,other,actor={},{},{}
local i=0
local args={false,0,true,'bad',-1.25,'0.3',1.125,0.09,0.1,1.9,1e20}
function actor:OnStunned(flag) result=result..(flag and 'S' or 's') end
function actor:OnPaused() result=result..'P' end
function actor:OnUnpaused() result=result..'p' end
function sample()
    result=''
    local m,u=unit_methods,actor
    local function query(...)
        assert(select('#',...)==1 and type(...)=='boolean')
        result=result..(... and '1' or '0')
    end
    local function states()
        query(m.IsIdleState(u))
        query(m.IsStunned(u))
        query(m.IsInvulnerable(u))
        query(m.IsPaused(u))
        query(m.IsBuildDisabled(u))
        query(m.IsValidTarget(u))
    end
    states()
    local function set(method,j)
        assert(select('#',method(u,args[1+math.mod(i+j,12)]))==0)
    end
    local what=math.mod(i,8)
    if what==0 or what>=4 then set(m.SetIgnoreFriction,2) end
    if what==1 or what>=4 then set(m.SetIgnoreSteering,5) end
    if what==2 or what>=4 then set(m.SetImmobile,1) end
    if what>=3 then set(m.SetStunned,0) end
    set(m.SetPaused,7)
    set(m.SetInvulnerable,3)
    set(m.SetIsValidTarget,8)
    set(m.SetExperienceDisabled,4)
    states()
    if math.mod(i,3)==0 then
        set(m.SetInvulnerable,0)
        set(m.SetPaused,11)
        set(m.SetStunned,4)
        states()
    end
    result=result..'/'..m.GetCurrentExperience(u)
    i=i+1
end
)";
inline void Show(U inv,U stun,U lo,U hi,U paused,U changed,U disabled,U valid,U dirty,U ignore,U flags,U speed) {
    std::printf("%x %x %x %x %u%u%u%u%u %x %x %08x\n",inv,stun,lo,hi,paused,changed,disabled,valid,
                dirty,ignore,flags,speed);
}
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unitactivity
