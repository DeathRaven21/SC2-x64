#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace abilityslots {
using U=std::uint32_t;
inline U Bits(float value) { U out;std::memcpy(&out,&value,4);return out; }
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr int count=5;
constexpr const char* fixed[]={"orders_move","orders_attack","orders_patrol","orders_stop","orders_assist","orders_firemode"};
constexpr const char* ids[count]={"escapepod","hunker","beam_weapon_long_identifier","shield","jump"};
constexpr const char* script=R"lua(
orders={
    RULEUCC_Capture={preferredSlot=8},RULEUCC_Repair={preferredSlot=8},
    RULEUCC_Reclaim={preferredSlot=10},RULEUCC_Dive={preferredSlot=9},
    RULEUCC_Ferry={preferredSlot=13},RULEUCC_Ability={preferredSlot=11},
    escapepod={preferredSlot=7},hunker={preferredSlot=7},
    beam_weapon_long_identifier={preferredSlot=8},shield={preferredSlot=9},jump={preferredSlot=14}
}
)lua";
inline std::string Key(int i) { return "orders_abil_0"+std::to_string(i+1); }

struct Trial {
    int i;
    bool setup=false;
    U Pick(U v) const {
        U k=0x89cd2105u+U(i)*0x9e3779b9u+v*0x7ac216ddu;
        k=(k^(k>>16))*0x85ebca6bu;
        return k^(k>>13);
    }
    bool Build() const { return i%11==0; }
    bool Building() const { return Build() && i%3!=0; }
    bool Keep() const { return i%3==1 && !Build(); }
    int Units() const { return setup && i%29==1?0:Build()?1:1+int(Pick(0)%4); }
    U Caps(int u) const { return Pick(430+u)&(Build()?0x3fu:0x46020ffu); }
    bool Unfinished(int u) const { return !Build() && Pick(440+u)%6==1; }
    bool Present(int unit,int j) const {
        if (setup && !Build() && Pick(450+unit)%13==0) return false;
        return Build()?j==0:(j==0 || Pick(20+unit*count+j)%7!=0);
    }
    bool Available(int j) const { return Build()?j==0:(i%17!=2 && Pick(80+j)%6!=1); }
    int State(int u,int j) const { return Build()?0:int(Pick(50+u*count+j)%4); }
    bool Enabled(int u,int j) const { return Build() || Pick(100+u*count+j)%5!=0; }
    int Type(int j) const { return int(Pick(122+j)%3); }
    int Start(int u,int j) const { return State(u,j)==2?int(Pick(135+u*count+j)%180):-1; }
    int Stamp(int u,int j) const { return Pick(170+u*count+j)%7? -1:99; }
    float Delay(int j) const { return float(Pick(210+j)%8)*.5f; }
    float Duration(int j) const { return float(Pick(220+j)%31)*.25f; }
    bool Show(int j) const { return bool(Pick(240+j)%2); }
    bool Allow(int j) const { return bool(Pick(260+j)%2); }
    const char* Source(int j) const {
        constexpr const char* names[]={"Energy","mAss","other"};
        return names[Pick(280+j)%3];
    }
    float Price(int j) const { return float(Pick(300+j)%5)*10.5f; }
    const char* Bitmap(int j) const {
        return Pick(320+j)%3?ids[j]:"";
    }
    bool Reserved(int slot) const { return !Build() && Pick(330+slot)%6==3; }
    int Prior(int slot) const {
        if (Reserved(slot)) return -2;
        return !Build() && Pick(350+slot)%4==0?int(Pick(370+slot)%count):-1;
    }
    bool Block() const { return Pick(400)%5==0; }
    bool Escape() const { return Pick(401)%7==0; }
    bool NoRush() const { return Pick(402)%4==0; }
    bool Focus() const { return Pick(403)%8!=0; }
    float Progress() const { return float(int(Pick(404)%11)-1)/8.f; }
    int Tick() const { return 97+int(Pick(405)%45); }
    float Fraction() const { return float(Pick(406)%4)*.25f; }
    float Funds(int j) const { return float(Pick(410+j)%130); }
    const char* Tag(int j) const { return Pick(420+j)%3?"sample":"long_instance_ability_name"; }
};
struct Slot {
    int owner=-1;
    unsigned refresh=0,fill=0,color=0;
    bool enabled=false,visible=false;
    std::array<std::string,4> path;
    void Show() const {
        std::printf(" %d,%u,%u,%u,%08x,%08x",owner,refresh,unsigned(enabled),unsigned(visible),fill,color);
        for (auto& p:path) std::printf(" <%s>",p.c_str());
    }
};
struct Result {
    Slot slots[8];
    void Record(int j,int state,bool enabled,int tick,const char* name) const {
        std::printf(" +%d,%d,%d,%d,%s",j,state,int(enabled),tick,name);
    }
    void Selection(U mask) const { std::printf(" caps=%08x",mask); }
    void Fixed(bool enabled) const { std::printf(" %u",unsigned(enabled)); }
    void Tag(const char* s) const { std::printf(" [%s]",s); }
    void Name(const char* id) const { std::printf(" /%s",id); }
};
template<class Engine> int Run(int n) {
    Engine p;
    for (int i=0;i<n;++i) for (bool setup:{false,true}) {
        std::printf("%d%c",i,setup?'s':'u');
        Result out;
        p.Apply({i,setup},out);
        for (auto& s:out.slots) s.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace abilityslots
