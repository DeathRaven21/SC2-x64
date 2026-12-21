#pragma once
#include "float_fixture.h"
#include <string>

namespace damagehit {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok,int line=__builtin_LINE()) { if (!ok) {std::fprintf(stderr,"damagehit:%d\n",line);std::abort();} }
constexpr char setup[]=R"(
shooter={label='shooter'}
target={label='target'}
other={label='other'}
shot={label='shot'}
function trace(k) result=result..'/'..tostring(k) end
function onDamageBy(self,index) trace('by') trace(index) end
function onExtra(self,kind) trace('extra') trace(kind) end
function onDamage(self,from,amount,vector,kind)
    trace('hit') trace(self.label) trace(from and from.label) trace(amount)
    trace(vector[1]) trace(vector[2]) trace(vector[3]) trace(kind)
end
function absorb(self,from,amount,kind)
    trace('shield') trace(from and from.label) trace(amount) trace(kind)
    return factor
end
function configure(mode)
    result=''
    factor=mode==0 and '3.5' or mode==1 and true or mode==2 and -1 or 42
    for _,object in ipairs({target,other}) do
        object.OnDamageBy=mode~=3 and onDamageBy
        object.OnExtraDamageDealt=mode~=2 and onExtra
        object.OnDamage=mode~=1 and onDamage
        object.OnGetDamageAbsorption=mode~=4 and absorb
    end
end
)";
inline const char* names[]={"shooter","target","other","shot"};
inline const char* paths[]={"DamageStats_TotalDamageDealt","DamageStats_TotalDamageReceived",
    "Units_TotalDamageDealt","Units_TotalDamageReceive"};
struct Sample {
    U source,target,launcher;
    float amount,scale;
    const char* type;
    bool self;
    U flags;
    std::string script;
    explicit Sample(U i) {
        floats::Random r{0x873382u+i*0x91887u};
        target=1+r.Next()%2;
        source=r.Next()%5; // Source 4 is nil.
        launcher=r.Next()%4;
        self=r.Next()&1;
        flags=r.Next();
        amount=float(int(r.Next()%28)-9)/4;
        scale=float(int(r.Next()%21)-5)/4;
        type=(r.Next()%4)? "Armor":(i&1) ? "armor":"VeryLongDamageTypeName";
        script="configure("+std::to_string(r.Next()%5)+")";
    }
};
template<class D> int Cases(int argc,char** argv) {
    D d;
    U n=argc>1?U(std::strtoul(argv[1],nullptr,10)):2048;
    for (U i=0;i<n;++i) d.Step(Sample(i));
    return 0;
}
} // namespace damagehit
