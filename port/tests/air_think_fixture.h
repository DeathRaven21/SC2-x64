#pragma once
#include "neural_air_fixture.h"
#include "blueprint_data.h"
#include <io.h>
#include <fcntl.h>

namespace airThink {
using namespace porder;
constexpr auto fixture=R"lua(
calls=0 circles=0
p={DrawDebugCircle=function(self,center,radius)
    assert(self==p and center[1] and radius)
    circles=circles+1
end}
function import(path)
    assert(path=="/lua/ai/skirmish/NeuralNetData.lua")
    calls=calls+1
    return data
end
actor={clears=0}
function actor:OnAttackerSetDesiredTarget(target)
    if target==nil then self.clears=self.clears+1 end
end
function actor:ShieldIsOn() return true end
function actor:GetShieldHealth() return 15 end
u1={} u2={} u3={} u4={}
)lua";
struct Plan {
    U n;
    bool supplied,surface;
    bool Naval() const { return surface && n%2; }
    bool Land() const { return surface && !Naval(); }
    int Outputs() const { return surface?15:12; }
    U Mode() const { return (n/2)%8; }
    bool Shared() const { return n%3==1; }
    bool Cache() const { return !supplied && Mode()<4; }
    int Width() const { return Mode()==0?89:2*(34+Outputs()); }
    const char* Key() const { return surface?(Naval()?"NavalAttack":"LandAttack")
                                            :(n%2?"BomberAttack":"AirAttack"); }
    U Type() const { return surface?(Naval()?24:21):22+n%2; }
    reconTarget::Scene Scene() const { return {4*(n/2)}; }
    bool Cut() const { return Mode()!=3 && Mode()!=7; }
    int Rethink() const { return 10+int(n/2%4)*5; }
    bool Announce() const { return n%7==5; }
    bool Random() const { return !supplied && n%7==4; }
    float Scale() const { return n%5==0?.625f:n%5==1?1.25f:0; }
    bool Retarget() const { return Mode()==1 || Mode()==5; }
    bool Drop() const { return Mode()==4 || Mode()==7; }
    float Done(int i) const { return i?1.f-.25f*((i+n)%3):1.f; }
    const char* Script(int j) const {
        constexpr const char* names[]={"actor","u1","u2","u3","u4"};
        return names[j];
    }
    int Score(int j) const { return int((n+23*j)%20); }
    U Seed() const { return n*37+19377; }
    void Validate(const std::string& kind) const { Check(kind==Key()); }
};

template<class Driver> int Cases(int argc,char** argv) {
    bool input=argc>1 && !std::strcmp(argv[1],"--input");
    if (input) _setmode(_fileno(stdin),_O_BINARY);
    int count=input?65536:argc>1?std::atoi(argv[1]):192;
    for (int i=0;i<count;++i) for (bool surface:{false,true}) {
        Plan plan{U(i),input,surface};
        Driver d(plan);
        if (input && !d.Read()) return 0;
        std::printf("case %d %s ",i,plan.Key());
        d.Begin();
        for (int j=0;j<4;++j) {
            if (!d.Step(j)) break;
        }
        d.Finish();
        std::puts("");
    }
    return input?1:0;
}
} // namespace airThink
