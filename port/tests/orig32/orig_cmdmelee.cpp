#include "command_map.h"
#include "command_build.h"
#include "script_task.h"
#include "unit_weapon.h"
#include "../cmdmelee_fixture.h"

namespace melee {
inline U& W(U p) { return bvser32::Word(p); }
inline B& Byte(U p) { return *reinterpret_cast<B*>(p); }
struct Nav {
    U* vt;
    Vector3 goal{};
    U status=0;
    static bool __thiscall Set(Nav*,const U* g,bool flag) {
        Check(!flag);Show(0x61);Cell(g[0],g[1]);return true;
    }
    static void __thiscall Abort(Nav*,bool force) { Check(force);Show(0x62); }
    static void __thiscall Move(Nav*,bool v) { Show(0x63+v); }
    static void __thiscall Track(Nav*,U e) { Check(e);Show(0x65); }
    static U __thiscall Goal(Nav* n,U out) { std::memcpy(reinterpret_cast<void*>(out),&n->goal,12);return out; }
    static U __thiscall Status(Nav* n) { return n->status; }
    Nav() {
        static U methods[20]{};
        methods[4]=P(reinterpret_cast<void*>(Set));methods[6]=P(reinterpret_cast<void*>(Track));
        methods[8]=P(reinterpret_cast<void*>(Abort));methods[12]=P(reinterpret_cast<void*>(Goal));
        methods[15]=P(reinterpret_cast<void*>(Status));methods[17]=P(reinterpret_cast<void*>(Move));
        vt=methods;
    }
};
struct Fighter {
    U data[0xb0/4]{},methods[43]{},blade[0x3c0/4]{};
    weaponunit32::Weapon w;
    U gun=w.Obj(),a=P(data);
    static void __thiscall Assign(Fighter* self,U* t) {
        Show(0x80+t[0]);Call(0x6926e0,{self->a+0x68,0,0,0,P(t)});
    }
    static void __thiscall Reset(Fighter*) { Show(0x83); }
    static void __thiscall Focus(Fighter*,U e) { Check(e);Show(0x84); }
    Fighter(U owner,U sim) {
        std::memcpy(methods,reinterpret_cast<void*>(0x1367f84),sizeof methods);
        methods[9]=P(reinterpret_cast<void*>(Assign));methods[29]=P(reinterpret_cast<void*>(Reset));
        methods[36]=P(reinterpret_cast<void*>(Focus));
        data[0]=P(methods);data[1]=data[2]=a+4;data[0x40/4]=owner;
        data[0x90/4]=P(&gun);data[0x94/4]=P(&gun)+4;
        Byte(a+0xad)=1;
        Call(0x5aa410,{0,0,0,0,P(blade)+0x288});
        blade[0x84/4]=6;Byte(P(blade)+0x12e)=1;
        W(gun+0x44)=sim;W(gun+0x48)=P(blade);W(gun+0x50)=a;W(gun+0x54)=owner;
        W(gun+0x7c)=127;Byte(gun+0x10c)=1;
    }
    ~Fighter() { Call(0x5a7c20,{P(blade)+0x288}); }
};
struct Live : destination::Original {
    script32::State vm;
    Nav navigators[actors];
    Fighter fighter{owner,P(sim)};
    U foe[3]{0,0,1},recon[20]{},visible[actors+1]{},motion[0x110/4]{owner};
    U queue[11]{},cmd[0x180/4]{},c=P(cmd),slots[4]{c+4,0,c+4,0};
    U stage[5]{},thread[7]{};
    command32::Task parent{};
    U task=0;
    static U __thiscall GetRecon(U* self) { return self[0x180/4]; }
    static U __thiscall Find(U* self,U unit) { return self[W(unit+0x198)+1]; }
    Live() {
        methods[8]=P(reinterpret_cast<void*>(GetRecon));
        recon[19]=P(reinterpret_cast<void*>(Find));visible[0]=P(recon);army[0x180/4]=P(visible);
        U p=P(army);
        W(p+0x128)=p+0x138;W(p+0x12c)=p+0x13c;W(p+0x138)=2;
        W(owner+0x75c)=P(queue);W(owner+0x848)=fighter.a;
        queue[4]=P(slots);W(c+0x34)=W(c+0x38)=c+0x34;
        Call(0x4fb060,{},{owner+8});unit32::SetupEntity(owner+8,true);
        Check(!vm.Run(source));scripttask32::Attach(vm,owner+8,"actor");
        for (U j=0;j<actors;++j) W(units[j].Obj()+0x198)=j;
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),owner,P(sim),0});
    }
    void Start(const Trial& d) {
        Begin(d);
        rules.rebuilding=d.n%7==2;
        bp[0].data[0x260/4]=Bits(d.range);
        W(owner+0x858)=P(navigators);Byte(owner+0x9b2)=0;
        for (auto& type:bp) W(type.Obj()+0xb4)=Bits(1);
        navigators[0].status=d.n%3;
        for (U j=1;j<actors;++j) {
            auto v=units[j].Obj();
            W(v+0x1b4)=Bits(1);std::memcpy(reinterpret_cast<void*>(v+0x1c4),&d.actor[j].p,12);
            W(v+0x1b0)=d.Enemy(j)?P(foe):P(army);
            visible[j+1]=d.Seen(j)?v:0;
            W(v+0x758)=d.actor[j].moving?P(motion):0;
            W(v+0x858)=P(navigators+j);
            W(v+0x848)=d.Melee(j)?fighter.a:0;
            W(v+0x318)=d.Attacking(j)?8:0;
            Call(0x664000,{v+0x78c,d.Engaged(j)?owner+8:0});
            auto point=d.actor[j].p;
            navigators[j].goal={point.x+1,point.y,point.z-1};
        }
        W(c+0x98)=d.group?13:12;
        Byte(c+0x14c)=0;W(c+0x124)=d.ground?2:1;
        Call(0x664000,{c+0x128,d.ground?0:units[d.selected].Entity()});
        Byte(c+0x140)=d.mobile;W(c+0x13c)=~0u;std::memcpy(cmd+0x130/4,&d.point,12);
        queue[5]=P(slots)+(d.multistep?16:8);
        if (!d.n) {
            U storage[0x84/4]{},blank=P(storage);
            Check(Call(0x6e7810,{},{blank})==blank);
            Check(W(blank+0x50)==1 && W(blank+0x68)==~0u && Byte(blank+0x82));
            Show(W(blank+0x7c));
            W(blank+0x1c)=owner;W(owner+0x858)=W(owner+0x848)=0;
            Call(0x6e9860,{},{blank});
            W(owner+0x858)=P(navigators);W(owner+0x848)=fighter.a;Byte(owner+0x9b2)=0;
        }
        task=d.group?Call(0x6bc340,{},{P(&parent),c+0x124}):Call(0x6bc2b0,{},{P(&parent),c+0x124,0});
        Check(W(task)==0x1369cd8 && thread[4]==task && W(task+0x48)==P(&parent));
        Show(Call(0x6e8df0,{0,task}));
        if (!W(task+0x4c)) Call(0x6e8c60,{0,task});
        W(task+0x24)=3;
        Show(Call(0x6e8df0,{0,task}));
        Show(Call(0x6e8df0,{0,task}));
    }
    void Measure(const Trial& d) {
        Show(Call(0x6e7cf0,{0,0,0,0,0,task})&255);
        Call(0x6e7e90,{task});
        Call(0x6e7c90,{0,0,0,0,0,task});
        U fp=Call(0x75e4b0,{0,owner+8});
        Call(0x63d530,{0,fp,owner+0xb0},{task+0x7c});
        Show(Call(0x6e7f40,{},{task})&255);
        Show(Call(0x7037d0,{0,0,0,0,owner},{P(&d.point)})&255);
        B found=0;
        auto chosen=Call(0x6e82a0,{},{task,P(&found)});
        Show(chosen?W(chosen+0x198):0);Show(found);
        Show(W(task+0x7c));
    }
    void Choose(const Trial& d) {
        W(task+0x24)=2;
        Show(Call(0x6e8df0,{0,task}));
        if (W(task+0x24)==5) {
            Show(Call(0x6e7f40,{},{task})&255);
            if (d.n%2==0) {
                U fp=Call(0x75e4b0,{0,owner+8});
                Call(0x541cf0,{fp,owner+0xb0,0,0,0,W(P(sim)+0x8d0)},{task+0x7c});
            }
            Show(Call(0x6e8df0,{0,task}));
            if (W(task+0x24)==6) Show(Call(0x6e8df0,{0,task}));
        } else if (W(task+0x24)==7) {
            Show(Call(0x6e8df0,{0,task}));
            Show(Call(0x6e8df0,{0,task}));
        }
    }
    void Snapshot() {
        Show(0xee);Show(W(task+0x24));Show(Byte(task+0x80));Show(Byte(task+0x81));
        Show(Byte(task+0x83));Show(Byte(task+0x82));Show(W(task+0x50));
        auto e=W(task+0x54);
        Show(e?W(e+0x18c):0);
        Show(parent.result);Show(Byte(P(thread)+0x18));Show(thread[5]);
        Show(W(task+0x34)!=task+0x34);Show(W(task+0x40)!=task+0x40);
        Show(!!(W(owner+0x318)&8));Show(Byte(owner+0x9b2));
        e=W(owner+0x78c);Show(e?W(e+0x18c):0);
        Show(W(task+0x7c));
        Cell(W(owner+0x8b4),W(owner+0x8b8));Cell(W(owner+0x8bc),W(owner+0x8c0));
        Point(*reinterpret_cast<Vector3*>(task+0x70));
    }
    void Events(const Trial& d) {
        thread[5]=13;Call(0x4087f0,{P(thread)});
        if (d.invalid) {
            U empty[8]{1,0,0,0,0,0,~0u,0};
            Call(0x6926e0,{task+0x50,0,0,0,P(empty)});
        }
        Call(0x6e9550,{0,task+0x30},{d.event});
        Snapshot();
        Call(0x6e97f0,{0,task+0x3c},{d.n%2});
        if (Byte(P(thread)+0x18)) Call(0x408830,{P(thread)});
        thread[5]=0;
    }
    void End() {
        Call(0x6e7910,{0,task},{1});
        Check(thread[4]==P(&parent));
        Show(!!(W(owner+0x318)&8));Show(Byte(owner+0x9b2));Show(W(fighter.a+0x68));
        Check(!W(owner+0x78c));
        Check(!vm.Run("result=tostring(hits)"));
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        Show(U(std::atoi(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})))));
        Call(0x426690,{},{vm.Get(),1});
    }
    ~Live() {
        parent.Drop();
        Call(0x408570,{},{P(thread)});
        Call(0x664000,{c+0x128,0});
        for (U j=1;j<actors;++j) Call(0x664000,{units[j].Obj()+0x78c,0});
        Call(0x4fb400,{},{owner+8});
    }
};
} // namespace melee
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    script32::Runtime runtime;
    cmdbuild32::Register();
    buildcheck::Prepare();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x1097ec0,0x1074bb0,0x1072be0,0x1073160}) Call(f);
    bvser32::Word(0x18f95e8)=1;
    int result=melee::Run<melee::Live>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);
    cmdbuild32::Finish();
    return result;
}
