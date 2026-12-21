#include "weapon_archive.h"
#include "attacker_tasks.h"
#include "../attackerser_fixture.h"

namespace attackerser {
using namespace weapona32;
using scripttask32::Stage;
static U type,acquisition,driver,shot;
struct Original : World {
    static void Init() {
        RegisterWeapons();
        attacker32::RegisterTasks();
        for (U f:{0x695d30,0x695d60,0x699fd0,0x695d90,0x695e70,0x695ea0,0x69a030,0x695ed0,
                  0x106fb10,0x106fb50,0xb661b0}) Call(f);
        type=bptest::Describe(0x1545e44,0xb0);
        Check(Word(type+24)==0x695dc0 && Word(type+80)==0x69d060);
        Check(Word(type+28)==0x695e50 && Word(type+20)==0x695e60);
        acquisition=Lookup(0x1545e8c);
        driver=Lookup(0x1545e68);
        shot=Lookup(0x1550d48);
        Call(0x69d060,{},{0});
        Check(Call(0x69f690)==Lookup(0x1545f38));
        Check(Call(0x6a04a0)==Lookup(0x15460bc) && Call(0x699ec0)==type);
        U base[26]{},full[26]{};
        for (U i=0;i<2;++i) {
            U t=i?acquisition:driver;
            Call(i?0x69a090:0x699f20,{P(full)});
            Call(i?0x69ae90:0x69ada0,{P(base)});
            Call(i?0x69aea0:0x69adb0,{P(base)});
            for (U j:{18,20,21,23}) Check(full[j]==base[j] && base[j]==Word(t+j*4));
        }
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x409ab0));
        Call(0x10a7240);Call(0x10a7210);
        attacker32::ReleaseTasks();
        ReleaseWeapons();
    }
    static U New(U mode) {
        U result[6]{0,0,0,0,0,1};
        if (!mode) Call(0x695dc0,{},{0,0,0,P(result)});
        else Call(mode%2?0x69d080:0x695dd0,{0,0,0,0,P(result)});
        Check(result[0] && result[1]==type && result[4]==1 && result[5]==1);
        U alias[2]{};
        Call(0x69d090,{result[0],0,0,0,P(alias)});
        Check(alias[0]==result[0] && alias[1]==type && Call(0x69e9e0,{},{P(alias)})==result[0]);
        return result[0];
    }
    static U At(U obj,U offset,U i) {
        U first=Word(obj+offset+4),end=Word(obj+offset+8);
        return i<(end-first)/4?Word(first+4*i):0;
    }
    static U W(U p,U i) { return At(p,0x8c,i); }
    static U T(U p,U i) { return At(p,0x9c,i); }
    static void Resize(U p,U nw,U nt) {
        U empty=0;
        if (nw) Call(0x69b550,{nw},{p+0x8c,Word(p+0x94),P(&empty)});
        if (nt) Call(0x69b930,{nt},{p+0x9c,Word(p+0xa4),P(&empty)});
    }
    static U Thread(U stage,U task,bool owns,const Sample& s,U i) {
        U thread=Call(0x408e30,{0,0,0,0,task,stage},{U(owns)});
        Word(thread+20)=s.Ticks(i);
        if (s.Waiting(i)) Call(0x4087f0,{thread});
        return thread;
    }
    void Populate(U p,const Sample& s,Stage& army) {
        U owner=Word(p+64)=s.HasUnit()?unit.Obj():0;
        Word(p+80)=s.Retry();
        Word(p+0x68)=s.type;
        Call(0x664000,{p+0x6c,s.type==1?victim.Obj():0});
        Word(p+0x74)=floats::Bits(2.5f);Word(p+0x78)=floats::Bits(s.Amount(0));Word(p+0x7c)=floats::Bits(7);
        Word(p+0x80)=s.n%17;Byte(p+0x84)=s.n&1;
        Word(p+0x88)=s.Event();Byte(p+0xac)=s.Enabled();Byte(p+0xad)=s.Melee();
        Resize(p,s.weapons,s.tasks);
        for (U i=0;i<s.weapons;++i) if (s.HasWeapon(i)) {
            U w=Word(Word(p+0x90)+i*4)=NewWeapon(i);
            Word(w+0x44)=P(sim);Word(w+0x48)=P(&bp);Word(w+0x4c)=P(shell);Word(w+0x50)=p;Word(w+0x54)=owner;
            Word(w+0xa4)=P(&bp);Word(w+0xb0)=floats::Bits(s.Amount(i));
            Word(w+0x94)=i+1;Word(w+0x98)=~0u;Word(w+0x9c)=i;Word(w+0xa0)=s.n;
            Byte(w+0x10c)=s.Enabled();Byte(w+0x10d)=1;Byte(w+0x10e)=0;Byte(w+0x10f)=1;
            Word(w+0x5c)=0;Word(w+0x68)=Word(w+0x6c)=Word(w+0x70)=0;Word(w+0x74)=~0u;Byte(w+0x78)=0;
            Word(w+0x80)=Word(w+0x84)=0;Word(w+0x88)=floats::Bits(1);
            Word(w+0x7c)=Word(w+0x90)=0;Word(w+0x8c)=floats::Bits(10);
            if (s.Fire(i)) {
                U f=Word(w+0x58)=NewFireTask();
                Word(f+28)=owner;Word(f+32)=w;Word(f+36)=s.n;
                Thread(p+0x54,f,false,s,i);
            }
        }
        Word(p+0x44)=W(p,s.primary);
        for (U i=0;i<s.tasks;++i) if (s.HasTask(i)) {
            U t=Word(Word(p+0xa0)+i*4)=attacker32::NewTask(acquisition);
            Word(t+40)=W(p,s.Slot(i));Word(t+44)=p;Word(t+48)=owner;
            Thread(p+0x54,t,false,s,i+5);
        }
        if (s.Driver()) {
            U d=attacker32::NewTask(driver);
            Word(d+28)=p;
            U thread=Thread(P(&army),d,true,s,11);
            Call(0x4075c0,{p+72,thread});
        }
    }
    static void CheckThread(U t,U stage,bool owned,const Sample& s,U i) {
        U thread=Word(t+12);
        Check(thread && Word(thread+12)==stage && Word(thread+16)==t && Byte(t+20)==owned);
        Check(Byte(thread+24)==s.Waiting(i) && Word(thread+20)==s.Ticks(i)-!s.Waiting(i));
    }
    void Verify(U p,const Sample& s,Stage& army) {
        U owner=s.HasUnit()?unit.Obj():0;
        Check(Word(p+64)==owner && Word(p+68)==W(p,s.primary));
        Check(Word(p+80)==U(s.Retry()) && Word(p+0x88)==s.Event());
        Check(Byte(p+0xac)==s.Enabled() && Byte(p+0xad)==s.Melee());
        Check(Word(p+0x68)==s.type && Word(p+0x6c)==(s.type==1?victim.Obj()+4:0));
        Check(Word(p+0x78)==floats::Bits(s.Amount(0)) && Word(p+0x80)==s.n%17 && Byte(p+0x84)==(s.n&1));
        Check(Word(p+0x94)-Word(p+0x90)==s.weapons*4 && Word(p+0xa4)-Word(p+0xa0)==s.tasks*4);
        Call(0x408ec0,{0,p+0x54});army.Tick();
        for (U i=0;i<s.weapons;++i) {
            U w=W(p,i);Check(bool(w)==s.HasWeapon(i));
            if (!w) continue;
            Check(Word(w+0x44)==P(sim) && Word(w+0x48)==P(&bp) && Word(w+0x4c)==P(shell));
            Check(Word(w+0x50)==p && Word(w+0x54)==owner && Word(w+0xb0)==floats::Bits(s.Amount(i)));
            U f=Word(w+0x58);Check(bool(f)==s.Fire(i));
            if (f) {
                Check(Word(f+28)==owner && Word(f+32)==w && Word(f+36)==s.n);
                CheckThread(f,p+0x54,false,s,i);
            }
        }
        for (U i=0;i<s.tasks;++i) {
            U t=T(p,i);Check(bool(t)==s.HasTask(i));
            if (!t) continue;
            Check(Word(t+40)==W(p,s.Slot(i)) && Word(t+44)==p && Word(t+48)==owner);
            CheckThread(t,p+0x54,false,s,i+5);
        }
        U weak=Word(p+72);Check(bool(weak)==s.Driver());
        if (weak) {
            U d=Word(weak+8);Check(Word(d+28)==p);
            CheckThread(d,P(&army),true,s,11);
        }
    }
    static void Done(U p,Stage& army,U* listener,const Sample& s) {
        if (s.n&16) army.Destroy();
        Call(0x69d060,{},{p});
        Check(!listener[0]);
        if (!(s.n&16)) army.Destroy();
        Check(!taskcounts32::Count(0x7e71b0));
    }
    void Save(FILE* file,U n) {
        Sample s(n);
        U p=New(s.mode),listener[2]{},owner[2]{};
        Stage army;
        Populate(p,s,army);
        if (U t=T(p,0)) Call(0x69a2c0,{P(listener),t+24});
        Writer a(file);
        Bind(a,false);
        cmdlist32::Bind(a,false,P(&army),stageType);
        if (!s.Dynamic()) cmdlist32::Bind(a,false,p,type);
        if (s.ArmyFirst()) a.Write(stageType,&army);
        if (s.ListenerFirst()) a.Write(shot,listener);
        switch (s.mode) {
        case 0: a.Write(type,reinterpret_cast<void*>(p)); break;
        case 1: Call(0x695e60,{},{P(&a),p,0,0}); break;
        case 2: Call(n&8?0x69d0d0:0x69e7c0,{p},{P(&a)}); break;
        case 3: Call(0x69f8c0,{P(&a)},{p}); break;
        default: {
            U ref[]{p,type};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        }}
        if (!s.ArmyFirst()) a.Write(stageType,&army);
        if (!s.ListenerFirst()) a.Write(shot,listener);
        // Independent field and alias overloads exercise repeated references.
        Call(0x69f650,{},{P(&a),p+4,P(owner)});
        if (n&1) {
            Call(0x69fff0,{0,0,0,0,0,P(&a)},{p,P(owner)});
            Call(0x6a0030,{0,0,0,0,0,P(&a)},{p+0x68,P(owner)});
            Call(0x6a0070,{0,0,0,0,0,P(&a)},{p+0x88,P(owner)});
            Call(0x69ff00,{P(&p),P(owner)},{P(&a)});
        } else {
            Call(0x6a0380,{},{P(&a),p,P(owner)});
            Call(0x6a03f0,{},{P(&a),p+0x68,P(owner)});
            Call(0x6a0460,{},{P(&a),p+0x88,P(owner)});
            Call(0x6a0330,{P(&p),P(owner),0,0,0,P(&a)});
        }
        U d=attacker32::NewTask(driver);
        Word(d+28)=p;
        Call(n&1?0x69ce00:0x69e4b0,{0,0,0,0,0,P(&a)},{d});
        Call(0x69bc60,{},{d});
        Check(Call(0x69d0e0,{P(owner),0},{P(&a)})==P(&a));
        Done(p,army,listener,s);
    }
    void Load(FILE* file,U n) {
        Sample s(n);
        Stage army;
        U p=0,listener[2]{},owner[2]{};
        Reader a(file);
        Bind(a,true);
        cmdlist32::Bind(a,true,P(&army),stageType);
        if (!s.Dynamic()) {
            cmdlist32::Bind(a,true,p=New(s.mode),type);
            if (n&16) Resize(p,5,6);
        }
        if (s.ArmyFirst()) a.Read(stageType,&army);
        if (s.ListenerFirst()) a.Read(shot,listener);
        switch (s.mode) {
        case 0: a.Read(type,reinterpret_cast<void*>(p)); break;
        case 1: Call(0x695e50,{},{P(&a),p,0,0}); break;
        case 2: Call(n&8?0x69d0c0:0x69e7b0,{p},{P(&a)}); break;
        case 3: Call(0x69f720,{P(&a)},{p}); break;
        default: {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            p=Word(info);Check(p!=0);Word(info+16)=2;
        }}
        if (!s.ArmyFirst()) a.Read(stageType,&army);
        if (!s.ListenerFirst()) a.Read(shot,listener);
        U alias=0;
        Call(0x69f620,{0,0,0,0,P(&a)},{p+4,P(owner)});
        if (n&1) {
            Call(0x69ff30,{P(&a)},{p,P(owner)});
            Call(0x69ff70,{P(&a)},{p+0x68,P(owner)});
            Call(0x69ffb0,{P(&a)},{p+0x88,P(owner)});
            Call(0x69fef0,{P(owner),P(&a),0,0,0,P(&alias)});
        } else {
            Call(0x6a0350,{0,0,0,0,P(&a)},{p,P(owner)});
            Call(0x6a03c0,{0,0,0,0,P(&a)},{p+0x68,P(owner)});
            Call(0x6a0430,{0,0,0,0,P(&a)},{p+0x88,P(owner)});
            Call(0x6a0320,{P(owner),0,0,0,P(&a),P(&alias)});
        }
        Check(alias==p);
        U d=attacker32::NewTask(driver);
        Call(n&1?0x69cdd0:0x69e480,{0,d,0,0,P(&a)});
        Check(Word(d+28)==p);
        Call(0x69bc60,{},{d});
        U empty=~0u;
        Check(Call(0x69d140,{P(owner),0,0,0,0,P(&a)},{P(&empty)})==P(&a) && !empty);
        Check(listener[0]==(T(p,0)?T(p,0)+28:0));
        Verify(p,s,army);
        Done(p,army,listener,s);
        Check(!Word(victim.Obj()+4));
    }
};
} // namespace attackerser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdactionser::Cases<attackerser::Original>(argc,argv,"attackerser32.tmp");
}
