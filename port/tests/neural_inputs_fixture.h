#pragma once
#include "platoon_order_fixture.h"

namespace forceTest {
using namespace porder;
constexpr char exclude[]="SILO STRUCTURE, STRUCTURE ARTILLERY SIZE16";
constexpr char script[]=R"lua(
actor={}
function actor:ShieldIsOn() return true end
function actor:GetShieldHealth() return 37.125 end
extra={}
function extra:ShieldIsOn() return 0 end
function extra:GetShieldHealth() return "44.625" end
off={}
function off:ShieldIsOn() return false end
function off:GetShieldHealth() return 2 end
missing={}
bad={}
function bad:ShieldIsOn() return true end
function bad:GetShieldHealth() return false end
)lua";
constexpr const char* names[]{"actor","extra","off","missing","bad"};
constexpr int layers[]{1,16,8};

struct Scenario {
    int i;
    int Kind(int j) const { return (i+7*j)%19; }
    bool Member(int j) const { return i%29 && (Kind(j)%3 || i%5==0); }
    bool Excluded(int j) const { return Kind(j)==9; }
    bool Upgrade(int j) const { return Kind(j)==11; }
    bool Commander(int j) const { return j==0 || Kind(j)==10; }
    bool State(int j) const { return Upgrade(j) || Kind(j)==3; }
    bool Dead(int j) const { return Kind(j)==5; }
    bool Armed(int j) const { return Kind(j)!=6; }
    bool Mobile(int j) const { return (i+j)&1; }
    float Health(int j) const { return Kind(j)==7?0.f:Kind(j)==8?-2.f:float((7*i+3*j)%777+1)/7.f; }
    float Speed(int j) const { return float(Kind(j)-2); }
    float Done(int j) const { return (i+j)%3?1.f:float((2*i+3*j)%9)/8.f; }
    float Mass(int j) const { return float((11*i+3*j)%27)/7.f; }
    float Energy(int j) const { return float((13*i+2*j)%541)/3.f; }
    float Build(int j) const { return float((i+5*j)%6); }
    float Repair(int j) const { return float((3*i+j)%11+1); }
    int Shots(int j) const { return (j*7+i)%5-1; }
    unsigned Flags(int j) const { return (i+5*j)%4==3?25:layers[(i+j)%3]; }
    float Damage(int j) const { return float((13*i+47*j)%285)/7.f; }
    float Rate(int j) const { return float((i+j)%14)/9.f; }
    float Radius(int j) const { return float(5*((3*i+5*j)%13)); }
    bool Enabled(int j) const { return (i+j)%7; }
    int Score(int cell,int index) const {
        return i%4?(i*73+cell*91+37*index)%127-30:0;
    }
    float Scale() const { return float(1+i%10)/7.f; }
    float Range() const { return float((i*13)%76+1); }
    Point Center() const { return {float((i*17)%113),0,float((i*37)%117)}; }
    const char* Script(int j) const { return names[(i/5+j)%N]; }
};
template<class Test> int Cases(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):384;
    for (int i=0;i<count;++i) {
        std::printf("%d ",i);
        Test fixture(Scenario{i});
        fixture.Compare();
        std::puts("");
    }
    return 0;
}
} // namespace forceTest
