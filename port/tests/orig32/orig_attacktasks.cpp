#include "attacker_tasks.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../cmdactionser_fixture.h"

namespace attacktasks {
using namespace bvser32;
using cmdlist32::Bind;
using attacker32::NewTask;
using anires::Check;
static U driver,task,event,shot,beam,shotListener,beamListener;

struct Original {
    attacker32::Attacker owner;
    unit32::Unit unit;
    weaponunit32::Weapon weapon;
    static void Init() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        Call(0x107c620);
        attacker32::RegisterTypes();
        for (U f:{0x693420,0x693450,0x699f40,0x693480,0x6974c0,0x6974f0,0x69a0b0,0x697520}) Call(f);
        attacker32::RegisterTasks();
        Call(0xb661b0);
        event=bptest::Describe(0x154dbfc,4);
        std::printf("%s",reinterpret_cast<char*>(Word(event+0x64)));
        for (U p=Word(event+0x6c);p!=Word(event+0x70);p+=8)
            std::printf(" %d:%s",Word(p),reinterpret_cast<const char*>(Word(p+4)));
        std::puts("");
        beam=bptest::Describe(0x154dc50,8);
        beamListener=bptest::Describe(0x1546078,8);
        shot=bptest::Describe(0x1550d48,8);
        shotListener=bptest::Describe(0x1546030,8);
        driver=bptest::Describe(0x1545e68,0x20);
        task=bptest::Describe(0x1545e8c,0x34);
        Check(Call(0x69b030)==driver && Call(0x69b050)==task);
        U start=Word(task+44);
        Check(Word(start+8)==0 && Word(start+28)==0x18 && Word(start+48)==0x20);
        for (U t:{driver,task}) {
            U buf[13]{},ref[2]{};
            Call(Word(t+0x54),{},{P(ref),0});
            Check(!ref[0] && ref[1]==t);
            Call(Word(t+0x54),{},{P(ref),P(buf)});
            Check(ref[0]==P(buf) && ref[1]==t);
            Call(Word(t+0x5c),{},{P(buf)});
            Call(Word(t+0x50),{},{0});
        }
    }
    static void Finish() {
        for (U t:{driver,task,shotListener,beamListener,shot,beam}) bptest::ReleaseType(t);
        U data[30]{};
        Call(0x41f430,{},{P(data)});data[0]=Word(event);
        Call(0x7584d0,{0,P(data)},{0});
        Check(data[0]==0x131f4a4);
        Call(0x41f430,{},{P(data)});
        Call(0x7584f0,{0,0,0,0,P(data)});
        for (U i=0;i<2;++i) {
            Call(0xb5cb00,{0,P(data)});
            if (i) Call(0x696620,{0,0,0,0,P(data)});
            else Call(0x6933a0,{P(data)});
            Check(data[12]-data[11]==20*(2*i+1));
            Call(i?0x6965e0:0x693360,{0,0,0,0,P(data)});
            Check(!data[11] && data[0]==0x131f4a4);
        }
        for (U f:{0x10ac690,0x10ac6c0,0x10ada50,0x10ada80}) Call(f);
        attacker32::ReleaseTasks();
        attacker32::ReleaseTypes();
        scripttask32::Finish();
    }
    template<class A> void BindRoots(A& a,bool read) {
        Bind(a,read,owner.Obj(),Lookup(0x1545e44));
        Bind(a,read,unit.Obj(),Lookup(0x1541984));
        Bind(a,read,weapon.Obj(),Lookup(0x1545264));
    }
    void Save(FILE* f,U n) {
        U d=NewTask(driver),t=NewTask(task),projectile[2]{},ray[2]{},ref[2]{};
        Word(d+28)=n&4?owner.Obj():0;
        Word(t+40)=n&8?weapon.Obj():0;
        Word(t+44)=n&16?owner.Obj():0;
        Word(t+48)=n&32?unit.Obj():0;
        if (n&64) Call(0x69a2c0,{P(projectile),t+24});
        if (n&128) Call(0x69a3b0,{P(ray),t+32});
        Writer a(f);
        BindRoots(a,false);
        if (n&256) Call(0x69f6e0,{0,0,0,0,0,P(&a)},{d});
        else a.Write(driver,reinterpret_cast<void*>(d));
        if (n%4<2) {
            Bind(a,false,t,task);
            if ((n&257)==257) Call(0x69d350,{t},{P(&a)});
            else if (n%4) Call(0x6974b0,{},{P(&a),t,0,0});
            else a.Write(task,reinterpret_cast<void*>(t));
        }
        auto own=[&](U p) { Check(Call(0x69d110,{P(ref),p},{P(&a)})==P(&a)); };
        if (n%4==2) own(t);
        a.Write(shot,projectile);
        a.Write(beam,ray);
        if (n%4==3) own(t);
        own(0);
        Check(Call(0x69f510,{P(ref),n&256?t:0},{P(&a)})==P(&a));
        Check(Call(0x6a0660,{P(ref),n&4?owner.Obj():0},{P(&a)})==P(&a));
        Call(0x69bc60,{},{d});
        Call(0x69bd70,{},{t});
        Check(!projectile[0] && !ray[0]);
    }
    void Load(FILE* f,U n) {
        U d=NewTask(driver),t=0,projectile[2]{},ray[2]{},ref[2]{};
        Reader a(f);
        BindRoots(a,true);
        if (n&256) Call(0x69f6b0,{0,d,0,0,P(&a)});
        else a.Read(driver,reinterpret_cast<void*>(d));
        if (n%4<2) {
            Bind(a,true,t=NewTask(task),task);
            if ((n&257)==257) Call(0x69d340,{t},{P(&a)});
            else if (n%4) Call(0x6974a0,{},{P(&a),t,0,0});
            else a.Read(task,reinterpret_cast<void*>(t));
        }
        auto own=[&](U& p) { Check(Call(0x69d1b0,{P(ref),0,0,0,0,P(&a)},{P(&p)})==P(&a)); };
        if (n%4==2) own(t);
        a.Read(shot,projectile);
        a.Read(beam,ray);
        if (n%4==3) own(t);
        U empty=t;
        own(empty);
        U alias=0,source=0,result=0,object[]{t,task};
        Check(Call(0x69f4b0,{P(ref),0,0,0,P(&a),P(&alias)})==P(&a));
        Check(Call(0x6a0600,{P(ref),0,0,0,P(&a),P(&source)})==P(&a));
        Check(alias==(n&256?t:0) && source==Word(d+28));
        Check(Call(0x69e980,{},{P(object)})==t);
        Call(0x69c640,{},{P(&result),P(object)});
        Check(result==t);
        Check(!empty && t && Word(d+28)==(n&4?owner.Obj():0));
        Check(Word(t+40)==(n&8?weapon.Obj():0) && Word(t+44)==(n&16?owner.Obj():0));
        Check(Word(t+48)==(n&32?unit.Obj():0));
        Check(projectile[0]==(n&64?t+28:0) && ray[0]==(n&128?t+36:0));
        Call(0x69bc60,{},{d});
        Call(0x69bd70,{},{t});
        Check(!projectile[0] && !ray[0]);
    }
};
} // namespace attacktasks

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdactionser::Cases<attacktasks::Original>(argc,argv,"attacktasks32.tmp");
}
