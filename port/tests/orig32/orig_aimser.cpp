#include "posearchive.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "weapon.h"
#include "../aimser_fixture.h"

namespace aimser {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    animarchive::PoseRegistry poses;
    unit32::Unit unit;
    weaponunit32::Weapon weapon;
    blueprint32::Spec spec;
    weapon32::Weapon bp{};
    alignas(8) U sim[0xb70/4]{0x1381b24};
    U shell[0x280/4]{},actor[6]{0,0,0,0,P(actor)+16,P(actor)+16};
    U type,weak,u=unit.Obj(),w=weapon.Obj();
    Original() {
        unit32::RegisterUnits(false,false,false);
        HookJump(0x47b920,reinterpret_cast<void*>(blueprint32::Once));
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        for (U f:{0xb5d110,0xb5d330,0xb5d770,0xb5d990,0xb5dbb0,0xb5ddd0,
                  0xb5dff0,0xb5e210,0xb5e520,0xb5ea60,0xb65e60,0x1068810,
                  0x1063ec0,0x1063f00,0x10655e0,0x1065600,0x10675d0,0x1067b10,
                  0x1067cf0,0x1067d10,0x1067e10,0x1067e30,0x1067ff0,0x1068010,
                  0x1068a30,0x1068a10,0x1069070,0x1069090,0x10690b0,0x10690d0}) Call(f);
        rules32::RegisterRules();
        weapon32::RegisterWeapon();
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x10755e0,0x1075620,0x1075660,0x1075680,0x1075780,
                  0x1075700,0x1075070,0x107fdd0,0x7dceb0,0x1074d90,0x1074db0,0x1077f80,0xb661b0,
                  0x706ec0,0x70a060,0x706ef0,0x706e90,0xb661b0}) Call(f);
        type=bptest::Describe(0x1549d94,0x110);
        weak=bptest::Describe(0x1549ddc,8);
        U ops[26]{};
        for (U f:{0x70a040,0x70a110,0x70a120}) Call(f,{P(ops)});
        for (U i:{18u,20u,21u,23u}) Check(ops[i]==Word(type+4*i));
        Check(Word(type+20)==0x706e80 && Word(type+28)==0x706e70);
        Check(Word(weak+20)==0x75adb0 && Word(weak+28)==0x75ad80);
        Check(Call(0x709f60)==Lookup(0x1549db8) && Call(0x70a020)==type && Call(0x70b420)==weak);
        U m=New(),ref[]{m,type};
        Check(Call(0x70a9b0,{},{P(ref)})==m);
        Call(0x70a1e0,{},{m});
        bp.Init(spec,"wpn");
        reftest::Text name;
        name.assign("shell",5);
        Check(Call(0x5785a0,{P(&spec),P(&name),0,0,P(shell)})==P(shell));
        Check(Call(0x70b5a0,{P(&bp),0,0,0,P(ref)})==P(ref));
        Check(ref[1]==Call(0x70b600) && Call(0x70b560,{},{P(ref)})==P(&bp));
        Check(Call(0x70b5f0,{P(shell),0,0,0,P(ref)})==P(ref));
        Check(ref[1]==Call(0x70b620) && Call(0x70b5b0,{},{P(ref)})==P(shell));
    }
    ~Original() {
        Call(Slot(P(shell),2),{0,P(shell)},{0});
        bp.Drop();
        for (U t:{type,weak}) bptest::ReleaseType(t);
        for (U f:{0x10ac6f0,0x10ac630,0x10aa140,0x10aa0e0,0x10aa2a0,0x10aa660,
                  0x10aa780,0x10aa720,0x10aa690,0x10aa6c0,0x10aa5d0,0x10aa570,
                  0x10aa540,0x10aa510,0x10aa4b0,0x10aa240,0x10aa600,0x10a4040}) Call(f);
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,u,Lookup(0x1541984));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,reading,P(actor),Lookup(0x154a9e4));
        cmdlist32::Bind(a,reading,w,Lookup(0x1545264));
        cmdlist32::Bind(a,reading,P(&bp),Lookup(0x153a3dc));
        cmdlist32::Bind(a,reading,P(shell),Lookup(0x15377c0));
    }
    U New() {
        U ref[2]{};
        Call(0x70a160,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    U Physics(Sample s) { return s.Sentinel()?P(sim):0; }
    void CheckCache(U m,Sample s) {
        U expected=s.Weapon()&&s.Projectile()?P(shell)+0x1f4:Physics(s);
        Check(Word(m+0xb0)==expected);
        Emit(expected==P(shell)+0x1f4?2:expected!=0);
    }
    static constexpr U offsets[]{0xb8,0xbc,0xc8,0xcc,0xd0,0xd4,0xd8,0xdc,0xec,0xf0,0xf4,0xf8,
                                 0xfc,0x100,0x104,0x108,0x10c};
    void Set(U m,Sample s) {
        Word(m+0x70)=P(actor);
        Word(m+0x74)=s.Bit(0,0)?P(sim):0;
        Byte(m+0x78)=s.Bit(0,1);Byte(m+4)=s.Bit(0,2);
        Word(m+0x4c)=s.Priority(0);
        for (U j=0;j<s.Bones(0);++j) {
            U record[]{U(s.Index(0,j)),s.Data(0,j)};
            Call(0x713c00,{m+0x50,0,P(record)});
        }
        Call(0x65a020,{m+0x80,s.Bit(0,3)?u:0});
        Call(0x75aed0,{m+0x88,s.Weapon()?w:0});
        auto label=s.Label();
        Call(0x405770,{0,m+0x90},{P(label.data()),U(label.size())});
        Word(m+0xac)=s.Blueprint()?P(&bp):0;
        Byte(m+0xb4)=s.Bit(0,4);Byte(m+0xb5)=s.Bit(0,5);
        Word(m+0xc0)=s.Aim(0);Byte(m+0xc4)=s.Bit(0,6);Byte(m+0xe0)=s.Bit(0,7);
        Word(m+0xe4)=s.ResetTime();Word(m+0xe8)=s.ResetTimer();
        U i=0;
        for (U off:offsets) Word(m+off)=floats::Bits(s.Number(i++));
    }
    void Trace(U m,Sample s) {
        Check(Word(m+0x70)==P(actor) && Word(m+0x74)==(s.Bit(0,0)?P(sim):0));
        Check(Word(m+0x80)==(s.Bit(0,3)?u+4:0));
        Check(reftest::Data(*reinterpret_cast<reftest::Text*>(m+0x90))==s.Label());
        Check(Word(m+0xac)==(s.Blueprint()?P(&bp):0));
        Check(Byte(m+4)==s.Bit(0,2) && Byte(m+0x78)==s.Bit(0,1) && Word(m+0x4c)==U(s.Priority(0)));
        Check(Byte(m+0xb4)==s.Bit(0,4) && Byte(m+0xb5)==s.Bit(0,5));
        Check(Word(m+0xc0)==U(s.Aim(0)) && Byte(m+0xc4)==s.Bit(0,6) && Byte(m+0xe0)==s.Bit(0,7));
        Check(Word(m+0xe4)==U(s.ResetTime()) && Word(m+0xe8)==U(s.ResetTimer()));
        U i=0;
        for (U off:offsets) Check(Word(m+off)==floats::Bits(s.Number(i++)));
        Check(Word(m+0x54)-Word(m+0x50)==8*s.Bones(0));
        for (U j=0;j<s.Bones(0);++j) {
            U b=Call(0x709f50,{m+0x50,0,j});
            Check(b==Word(m+0x50)+8*j);
            Check(Word(b)==U(s.Index(0,j)) && Word(b+4)==s.Data(0,j));
        }
        U slot=m+0x88,expected=s.Weapon()?w:0,ref[2]{},input[]{slot,weak};
        U index=Call(0x75a970,{0,weak});
        Check(index==weak+0x64 && Call(0x75a980,{0,weak})==index);
        Check(Call(0x75a990,{0,index},{slot})==U(s.Weapon()));
        Call(0x75a9c0,{0,index},{P(ref),slot,0});
        Check(ref[0]==expected && (!expected || ref[1]==Lookup(0x1545264)));
        reftest::Text result;
        Call(0x75a7f0,{0,weak},{P(&result),P(input)});
        s.CheckLexical(reftest::Data(result));
        U one[2]{},two[2]{};
        Call(0x709fb0,{P(one),expected});Call(0x709fb0,{P(two),expected});
        Check(Call(0x70a000,{P(one)})==expected && Call(0x70a010,{P(two)})==expected);
        Call(0x709fe0,{0,P(one)});Call(0x709fe0,{0,P(two)});
        Check(!expected || Word(w+0x14)==slot);
        Call(0x712950,{P(actor)},{m});
        Call(s.k%2?0x709f00:0x70a0c0,{m+0x44});
        Check(actor[4]==P(actor)+16 && actor[5]==P(actor)+16);
        constexpr U reset[]{0x709f20,0x70a0e0,0x70a130};
        Call(reset[s.k%3],{0,0,0,0,m+0x50});
        Check(Word(m+0x54)==Word(m+0x50) && Word(m+0x58)==Word(m+0x50)+16);
    }
    void Save(FILE* f,actorser::Sample row) {
        Sample s(row);
        Writer a(f);
        Bind(a,false);
        U m=New();
        Set(m,s);
        Word(m+0xb0)=Physics(s);
        Word(w+0x4c)=s.Projectile()?P(shell):0;
        if (!s.mode) a.Write(type,reinterpret_cast<void*>(m));
        else if (s.mode==1) Call(0x706e80,{},{P(&a),m,0,0});
        else if (s.mode==2) Call(0x70ae40,{P(&a)},{m});
        else Call(s.mode==3?0x70a320:0x70a880,{m},{P(&a)});
        CheckCache(m,s);
        if (s.k%2) {
            Call(0x70b1e0,{0,0,0,0,0,P(&a)},{m,0});
            Call(0x70b220,{0,0,0,0,0,P(&a)},{m+0x88,0});
            Call(0x70b530,{Word(w+0x4c),P(&a)},{0});
        } else {
            Call(0x70b2f0,{},{P(&a),m,0});
            Call(0x70b360,{},{P(&a),m+0x88,0});
            Call(0x70b290,{w+0x4c,P(&a)},{0});
        }
        Call(0x70b3b0,{m+0xac,0,0,0,0,P(&a)},{0});
        Call(0x70b3f0,{w+0x4c,0,0,0,0,P(&a)},{0});
        Call(0x70a1e0,{},{m});
        Check(!Word(u+4) && !Word(w+0x14));
    }
    void Load(FILE* f,actorser::Sample row) {
        Sample s(row);
        Reader a(f);
        Bind(a,true);
        U m=New();
        Word(m+0xb0)=Physics(s);
        Word(w+0x4c)=s.Projectile()?0:P(shell);
        if (!s.mode) a.Read(type,reinterpret_cast<void*>(m));
        else if (s.mode==1) Call(0x706e70,{},{P(&a),m,0,0});
        else if (s.mode==2) Call(0x70aba0,{P(&a)},{m});
        else Call(s.mode==3?0x70a310:0x70a870,{m},{P(&a)});
        CheckCache(m,s);
        Check(Word(w+0x4c)==(s.Projectile()?0:P(shell)));
        Trace(m,s);
        Call(0x75aed0,{m+0x88,s.Weapon()?0:w});
        if (s.k%2) {
            Call(0x70b140,{P(&a)},{m,0});
            Call(0x70b180,{P(&a)},{m+0x88,0});
        } else {
            Call(0x70b2c0,{0,0,0,0,P(&a)},{m,0});
            Call(0x70b330,{0,0,0,0,P(&a)},{m+0x88,0});
        }
        Trace(m,s);
        U result=~0u;
        Call(0x70b1d0,{0,P(&a),0,0,0,P(&result)});
        Check(result==(s.Projectile()?P(shell):0));
        Call(0x70b3a0,{0,0,0,0,P(&a),P(&result)});
        Check(result==(s.Blueprint()?P(&bp):0));
        Call(0x70b3e0,{0,0,0,0,P(&a),P(&result)});
        Check(result==(s.Projectile()?P(shell):0));
        Call(0x70a1e0,{},{m});
        Check(!Word(u+4) && !Word(w+0x14));
    }
};
} // namespace aimser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=actorser::Cases<aimser::Original>(argc,argv,"aimser32.tmp");
    scripttask32::Finish();
    return result;
}
