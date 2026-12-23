#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <vector>

namespace controllerslots {
using U=unsigned;
inline U Bits(float f) { U v;std::memcpy(&v,&f,4);return v; }
inline void Check(bool condition) { if (!condition) std::abort(); }
inline constexpr const char* script=R"lua(
orders={
 RULEUCC_Move={behavior="StandardOrderBehavior",bitmapId="move",slot_pos=0},
 RULEUCC_Stop={behavior="MomentaryOrderBehavior",bitmapId="stop",slot_pos=3},
 RULEUCC_Patrol={behavior="StandardOrderBehavior",bitmapId="patrol"},
 RULEUCC_Attack={behavior="StandardOrderBehavior",bitmapId="attack_long_identifier",slot_pos=1},
 RULEUCC_Dive={behavior="Immediate",bitmapId="dive"},
 RULEUCC_Teleport={behavior="StandardOrderBehavior",bitmapId="teleport",slot_pos=2},
 RULEUCC_Reclaim={behavior="StandardOrderBehavior",bitmapId="reclaim",exclude_gamepad_menu=true},
 RULEUCC_Guard={behavior="StandardOrderBehavior"},
 RULEUCC_Capture={behavior="StandardOrderBehavior",bitmapId="capture",slot_pos=4},
 RULEUCC_Jump={behavior="StandardOrderBehavior",bitmapId="jump",slot_pos=-1},
 acu_hunker={bitmapId="hunker",slot_pos=1},
 escapepod={bitmapId="evacuate",slot_pos=3},
 long_ability_identifier={bitmapId="long_ability_icon"},
 special={bitmapId="special",slot_pos=2},
 overcharge={bitmapId="overcharge",slot_pos=0}
}
)lua";
struct Trial {
    U i;
    bool group=false;
    U Choice() const { return group?11+i%5:i%16; }
    bool Keep() const { return (i/7)%4==1; }
    bool Prior() const { return group && i%3==0; }
    bool HasAbility(U u) const { return u && group?(i/23+u)%4!=1:Present(); }
    bool EnabledFor(U u) const { return u && group?(i/11+u)%3!=2:Enabled(); }
    U StateFor(U u) const { return u && group?(u+i/31)%4:State(); }
    bool Extra(U u) const { return group && (i/37+u)%4>=2; }
    U Mask(U u) const {
        constexpr U caps[]={0,1,3,0x1f,0x20,0x1000,0x101000,0x1000000,0x1010000,
            0x101001f,0x200000,0x100002,0x300018,0x300017,0x10000f,0x7f7110ff};
        return caps[(i/3+u*(i%5))%16];
    }
    float Fraction() const { return group?(i%4)*.25f:0.f; }
    int Stamp(U key) const { return int((i/(key?43:71))%9)*7-1; }
    float Duration(U key) const { return (i/(key?13:11)%6)+.75f; }
    int Ammo(U row,U k) const { return row?int(500*row+k+i%17):int(i/(k+3)%7)-1; }
    bool Category(U u,const char* name) const {
        if (!std::strcmp(name,"STRATEGIC")) return i%7!=0;
        if (!std::strcmp(name,"SILO")) return i%11!=0;
        if (!std::strcmp(name,"NUKE")) return i%2==0;
        if (!std::strcmp(name,"ANTIMISSILE")) return i%3==1;
        if (!std::strcmp(name,"ARTILLERY")) return (i/5+u)%3!=1;
        std::abort();
    }
    const char* Name() const {
        constexpr const char* names[]={"RULEUCC_Move","RULEUCC_Stop","RULEUCC_Patrol","RULEUCC_Attack",
            "RULEUCC_Dive","RULEUCC_Teleport","RULEUCC_Reclaim","RULEUCC_Guard","RULEUCC_Capture",
            "RULEUCC_Jump","missing","acu_hunker","escapepod","long_ability_identifier","special","overcharge"};
        return names[Choice()];
    }
    bool Ability() const { return Choice()>=11; }
    bool Fixed() const {
        bool fixed=Choice()!=2 && Choice()!=4 && Choice()!=13;
        return (i/16%7==3)?!fixed:fixed;
    }
    U Type() const { return i/16%3; }
    U Units() const { if (group) return (i/29%7==6)?0:(1+(i/29)%3);constexpr U counts[]={1,2,1,1,0,1,1};return counts[(i/48)%7]; }
    bool NoRush() const { return i/17%3==0; }
    bool Escaped() const { return i/37%2; }
    bool Allow() const { return i/71%3==2; }
    bool Focus() const { return i/53%9!=1; }
    U Tick() const { return group?i/5%96:i/24%20+1; }
    bool Present() const { return i/27%3!=2; }
    U State() const { return i/15%5; }
    U Start() const { return i/153%3==1?U(-1):4; }
    bool Enabled() const { return i/26%4!=2; }
    bool Held(U k) const { return ((i/5)*5617u>>(k%8))&1; }
    U Initial(U k) const {
        if (i/129%17==9 || (i/43%5==2 && (i+k)%3)) return 4;
        return 0x80000000u;
    }
    int Block() const { return i/116%5==3?1:0; }
    U CostIndex() const { return i/85%4; }
    bool Condition() const { return Units() && ((i/60)&1); }
    bool Building() const { return (i/17)&1; }
    float Built() const { return (i/23%6)*.25f; }
    bool Has(U k) const { return i/(k?29:17)%5!=0; }
    float Value(U k) const {
        constexpr float values[]={0,.125f,.5f,.99f,1,1.5f,2,3,-1};
        return values[i/(k?13:19)%9];
    }
};
struct Slot {
    U cap=0,state=0,refresh=0,color=0,fill=0;
    bool enabled=false,visible=false,flash=false,clock=false;
    std::string id;
    std::array<std::string,4> paths;
};
struct Result {
    std::array<Slot,8> slots;
    std::array<bool,4> groups{};
    std::string mass,energy,image;
    U count=0;
    bool group=false;
    std::array<bool,6> show{};
    std::array<std::string,6> captions;
    std::array<std::map<std::string,U>,2> maps;
    std::vector<std::string> ids;
    void Print() const {
        if (group) {
            for (U j=0;j<show.size();++j) std::printf(" %d:%s",int(show[j]),captions[j].c_str());
            for (auto& m:maps) {
                std::printf(" [");
                for (auto& pair:m) std::printf("%s:%x,",pair.first.c_str(),pair.second);
                std::printf("]");
            }
            for (auto& id:ids) std::printf(" {%s}",id.c_str());
        }
        for (auto& s:slots) {
            std::printf(" %x.%x.%d%d%d%d.%u.%x.%x.%s",s.cap,s.state,int(s.enabled),int(s.visible),
                int(s.flash),int(s.clock),s.refresh,s.color,s.fill,s.id.c_str());
            if (s.visible) for (auto& p:s.paths) std::printf(" %s",p.c_str());
        }
        std::printf(" %u/%d%d%d%d/%s/%s/%s\n",count,int(groups[0]),int(groups[1]),int(groups[2]),
                    int(groups[3]),image.c_str(),mass.c_str(),energy.c_str());
    }
};
template<class Player> int Run(int argc,char** argv) {
    Player host;
    U trials=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<trials;++i) {
        Result result;
        std::printf("%u",i);
        host.Apply({i},result);
        result.Print();
        Result refresh;
        refresh.group=true;
        std::printf("g%u",i);
        host.Apply({i,true},refresh);
        refresh.Print();
    }
    return 0;
}
} // namespace controllerslots
