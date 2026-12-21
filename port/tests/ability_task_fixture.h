#pragma once
#include "ability_modifiers_fixture.h"
#include <string>

namespace abilitytask {
using modifiers::Check;
using modifiers::U;
using modifiers::Show;
using floats::Bits;
inline constexpr const char* buffs[]={"first","long-ability-buff-name","last"};
inline constexpr const char* script=R"(
result=''
__blueprints={[0]={name='alpha'}}
actor={}
function report(self,bp,phase,pos)
  if self~=actor or bp~=__blueprints[0] then result=result..'bad' end
  result=result..phase
  if pos then result=result..pos[1]..pos[2]..pos[3] end
end
actor.Launch=report
function import(path)
  result=result..'<'..path..'>'
  return {
    OnAbility=report,
    ApplyBuff=function(u,name) if u==actor then result=result..'+'..name end end,
    RemoveBuff=function(u,name) if u==actor then result=result..'-'..name end end
  }
end
)";
struct Data {
    U mode,phase,id,count,source,caps,tick,elapsed,start,prior;
    bool root,module,interrupt,require,coolAfter,ignore,agent,air,restoreCaps,restorePush,
        enableAttack,disableAttack,attack,primary,replace,uiActivate,uiDeactivate,remove,clear,emit,save,change;
    float duration,cooldown,range;
    U flags[10];
    explicit Data(U i,floats::Random& r) {
        mode=i%3;phase=(i/3)%7;id=(i/21)%4;count=r.Next()%4;source=r.Next()%4;caps=r.Next();
        tick=r.Next()%300;elapsed=r.Next()%25;start=r.Next()%6;prior=r.Next()%6;
        auto f=r.Next();
        root=f&1;module=f&2;interrupt=f&4;require=f&8;coolAfter=f&16;ignore=f&32;
        agent=f&64;air=f&128;restoreCaps=f&256;restorePush=f&512;enableAttack=f&1024;
        disableAttack=f&2048;attack=f&4096;primary=f&8192;replace=f&16384;uiActivate=f&32768;
        uiDeactivate=f&65536;remove=f&131072;clear=f&262144;emit=f&524288;save=f&1048576;
        change=f&2097152;
        for (auto& v:flags) v=r.Next();
        float times[]={.04f,.1f,1.99f,2.25f,3.f,0,-.5f};
        duration=times[r.Next()%7];cooldown=times[r.Next()%7];range=root?0:float(int(r.Next()%11)-1);
    }
    std::string Script() const {
        const char* values[]={"0","0.75","'alpha'","'alpha'"};
        return std::string(script)+"data={AbilityId="+values[id]+",AbilitySlot='other'}";
    }
};
inline void Attack(U type,U x,U y,U z,U weapon) {
    Show(0x6bc2b0);Show(type);Show(x);Show(y);Show(z);Show(weapon);
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0x6b0370};
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Data d(i,random);
        Driver runner(d);
        runner.State();
        if (d.phase) {
            int result=runner.Step();
            if (result!=-1 && d.phase>1 && runner.Phase()==1) {
                runner.Tick(d.tick+1);
                result=runner.Step();
            }
            if (result!=-1 && d.phase>2 && runner.Phase()==2) {
                runner.Tick(d.tick+d.elapsed);
                result=runner.Step();
            }
            if (result!=-1 && d.phase>3 && runner.Phase()==3) {
                runner.Tick(d.tick+d.elapsed+U(result));
                result=runner.Step();
            }
            if (d.phase==6 && runner.Phase()==4) Check(runner.Step()==-1);
        }
        runner.Drop();
        std::puts("");
    }
    return 0;
}
} // namespace abilitytask
