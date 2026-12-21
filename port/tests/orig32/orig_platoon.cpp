#include "platoon.h"
#include "../platoon_fixture.h"

namespace platoontest {
using namespace platoon32;
struct Attacker {
    U* vt;
    U n=0,calls=0;
    U weapons[3][0x110/4]{};
    static U __thiscall Count(Attacker* self) { ++self->calls; return self->n; }
    static U __thiscall At(Attacker* self,U j) {
        Check(j<self->n);
        ++self->calls;
        return P(self->weapons[j]);
    }
    Attacker() {
        static U methods[]{0,0,0,0,0,0,P(reinterpret_cast<void*>(Count)),P(reinterpret_cast<void*>(At))};
        vt=methods;
    }
};

struct Original {
    World world;
    Platoon p[groups];
    unit32::Unit u[count];
    Attacker attack[count];
    U bp[3][0x264/4]{};
    static int Instances() { return taskcounts32::Count(0x8497c0); }
    static void Describe() {
        bptest::Describe(0x155abd8,0x60);
        Check(bptest::Describe(0x154199c,0x150)==Call(0x83f940));
        U empty[0x60/4]{};
        Check(Call(0x83fe70,{},{P(empty)})==P(empty));
        Check(!empty[10] && !empty[0x58/4] && empty[0]==P(empty));
        Call(0x83ffd0,{0,0,0,0,P(empty)});
        // Spare capacity, insert past the tail and before a longer suffix.
        U items[]{1,2,3,4,5};
        for (auto f:{0x849890,0x8142b0}) {
            U data[12]{};
            data[0]=data[1]=data[3]=P(data+4);
            data[2]=P(data+12);
            for (U j=0;j<3;++j) {
                U at=j==1 ? 2:0, n=j ? 2:3;
                Call(f,{P(data)},{data[0]+4*at,P(items+j),P(items+j+n)});
            }
            for (U i=data[0];i<data[1];i+=4) Print(Word(i));
        }
        Print(Instances());
    }
    static U Kind(U squad) { return Call(0x83f910,{squad}); }
    static void Dump(U set) {
        for (U a=Word(set+8);a<Word(set+12);a+=4) Print(Word(Word(a)+0x190));
        std::printf(". ");
    }
    void List(U n) {
        world.army[0x2c4/4]=P(world.list+n);
        U copy[12]{};
        auto addr=P(copy);
        Check(Call(0x80b830,{0,P(world.army)},{addr})==addr);
        Check(copy[1]-copy[0]==n*4);
        for (U j=0;j<n;++j) Check(Word(copy[0]+4*j)==p[j].Obj());
        Print(n);
        if (copy[0]!=copy[3]) Call(0xefe003,{},{copy[0]});
    }
    explicit Original(U trial) {
        for (U k=0;k<groups;++k) {
            p[k].Init(world,GroupName(k),GroupAI(k),GroupTemplate(k));
            bptest::CheckObject(p[k].Obj(),0x18e3e78);
        }
        List(0);
        List(trial%groups);
        List(groups);
        Print(Instances());
        U army=P(world.army);
        for (auto* text:{"land","AIR","aa","EXAMPLE TEMPLATE NAME","GUARD",longName,"other"}) {
            U value=Call(0x80ee50,{0,army},{P(text)});
            Print(value ? (value-P(p))/sizeof(Platoon)+1:0);
            Print(Call(0x80f240,{0,army},{P(text)}));
            Print(Call(0x80f290,{0,army},{P(text)}));
        }
        if (trial%8) p[0].Add(0,"None");
        for (U j=0;j<11;++j) p[1].Add(1+j%5,Formation(j));
        p[2].Add(0,Formation(trial));
        Check(!p[1].Get(0));
        Print(world.LinkCount());
        for (U j=0;j<3;++j) {
            auto addr=P(bp[j]);
            Word(addr+8+24)=15;
            platoon32::Assign(addr+8,j==1 ? other:prototype);
            Word(addr+0x5c)=Ordinal(j);
            Word(addr+0x260)=Bits(Radius(trial,j));
        }
        for (U j=0;j<count;++j) {
            auto obj=u[j].Obj();
            auto states=States(trial,j);
            std::memcpy(reinterpret_cast<void*>(obj+0x318),&states,8);
            Word(obj+0x198)=Id(j);
            Word(obj+0x19c)=P(bp[Type(trial,j)]);
            auto pos=Position(trial,j);
            std::memcpy(reinterpret_cast<void*>(obj+0xb0),&pos,sizeof pos);
            U f=Flags(trial,j);
            Word(obj+0x18c)=U(f==1)+(U(f==2)<<8);
            Word(obj+0x1a8)=U(f==3)<<8;
            auto& a=attack[j];
            a.n=Weapons(trial,j)%4;
            if (Weapons(trial,j)<4) Word(obj+0x848)=P(&a);
            for (U k=0;k<3;++k) {
                a.weapons[k][0x10c/4]=Enabled(trial,k+j);
                a.weapons[k][0xc4/4]=Bits(Max(trial,k+j));
            }
        }
        for (U off=0x104;off<=0x110;off+=4) p[1].At(off)=123;
        Call(0x842470,{p[1].Obj()});
        for (U off=0x104;off<=0x110;off+=4) Check(!p[1].At(off));
    }
    ~Original() {
        for (auto& b:bp) Call(0x4034a0,{0,P(b)+8});
    }
    void Assign(U owner,U kind,U j) {
        Call(0x83f9a0,{p[owner].Obj(),1});
        Call(0x8421d0,{0,0,0,0,0,kind},{p[owner].Obj(),u[j].Obj()});
        Check(!(p[owner].At(0x12c)&0xff0000));
    }
    void Beacons(U owner,U trial) {
        U cmd[count][0x170/4]{},queue[count][8]{},refs[count][4]{};
        for (U j=0;j<count;++j) {
            auto mode=BeaconMode(trial,j);
            auto obj=u[j].Obj();
            Word(obj+0x318)=mode==0?0:1u<<21;
            if (mode==1) continue;
            Word(obj+0x75c)=P(queue[j]);
            queue[j][4]=P(refs[j]);
            queue[j][5]=queue[j][4]+(mode==2?0:16);
            if (mode!=3) refs[j][0]=P(cmd[j])+4;
            refs[j][2]=P(cmd[0])+4;
            if (mode!=4) cmd[j][0x160/4]=u[BeaconId(trial,j)].Obj()+4;
        }
        UnitSet result;
        Check(Call(0x842a80,{},{p[owner].Obj(),P(&result)})==P(&result));
        Dump(P(&result));
        for (auto& unit:u) Word(unit.Obj()+0x75c)=0;
    }
    void Snapshot(U owner,U kind) {
        auto platoon=p[owner].Obj();
        category32::Category category{};
        category.Init();
        category.Add(110);
        Print(Call(0x8426c0,{0,platoon},{P("ueb001")}));
        Print(Call(0x842700,{0,platoon},{P(&category)}));
        category.Reset();
        U s=p[owner].Get(kind);
        for (U state:{0u,13u,21u,32u,63u,64u,277u}) {
            if (s) Print(Call(0x8409e0,{},{s,state})&255);
            for (U k=0;k<=7;++k) Print(Call(0x848f60,{k},{platoon,state})&255);
        }
        if (!s) { std::printf("- "); return; }
        Print(Kind(s));
        std::printf("%s ",Text(s+0x2c));
        Print(Call(0x840710,{0,s}));
        Dump(s);
        Point c;
        Check(Call(0x840080,{0,0,0,0,P(&c)},{s})==P(&c));
        Print(c);
        Print(CallSSE(0x840180,{0,0,0,0,0,s}));
        Print(CallSSE(0x8401e0,{},{s}));
        Print(CallSSE(0x8402a0,{},{s}));
        U total=0;
        for (auto& a:attack) total+=a.calls;
        Print(total);
        for (auto& unit:u) Print(Call(0x840370,{0,s,0,0,unit.Obj()})&255);
    }
    void Filter(int limit) {
        auto s=p[1].Get(1);
        category32::Category category{};
        category.Init();
        category.Add(32);
        category.Add(110);
        const char* text=limit%2 ? "ueb001":"zzg0123456789ABCDEF";
        Print(Call(0x8404a0,{},{s,P(text)}));
        Print(Call(0x840530,{0,0,0,0,0,P(&category)},{s}));
        UnitSet names,ordinals;
        Call(0x8405c0,{},{s,P(text),U(limit),P(&names)});
        Call(0x840660,{0,0,0,0,0,P(&category)},{s,U(limit),P(&ordinals)});
        Dump(P(&names));
        Dump(P(&ordinals));
        category.Reset();
    }
    void Change(U trial) {
        UnitSet source;
        for (U k=0;k<4;++k) {
            Word(source.end)=u[(trial+k*5)%count].Entity();
            source.end+=4;
        }
        if (trial%4==0) Call(0x840420,{0,0,0,0,0,P(&source)},{p[1].Get(1)});
        else if (trial%4==1) Call(0x842170,{p[2].Obj()},{P(&source)});
        else Call(0x80f190,{0,P(world.army)},{P(&source),P(trial%4==2 ? longName:"missing")});
        Assign(1,2,(trial+1)%count);
        Assign(1,0,(trial+2)%count);
        U defaultSquad=p[1].Get(0);
        Check(defaultSquad && !std::strcmp(Text(defaultSquad+0x2c),"None"));
    }
    void CheckMembership() {
        Print(world.LinkCount());
        Print((p[1].At(0x3c)-p[1].At(0x38))/4);
        for (auto& unit:u) {
            auto value=Word(unit.Obj()+0x888);
            Print(value ? (value-P(p))/sizeof(Platoon)+1:0);
        }
    }
    void Transfer() {
        Call(0x842300,{},{p[1].Obj(),p[0].Obj()});
        Call(0x842300,{},{p[2].Obj(),p[0].Obj()});
    }
};
} // namespace platoontest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    int status=platoontest::Run<platoontest::Original>(argc,argv);
    Call(0x10b1060);
    Call(0x10b0fa0);
    return status;
}
