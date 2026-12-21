#include "ability_runtime.h"
#include "command_build.h"
#include "client32.h"
#include "script_task.h"
#include "../ability_order_fixture.h"

namespace abilityorder {
using modifiers::Word;
using modifiers::Byte;
using modifiers::Literal;
struct Index {
    struct Node {
        Node *left,*parent,*right;
        U key,value;
        unsigned char color=1,nil=0;
    };
    U proxy=0;
    Node* head=&end;
    U size=1;
    Node item{},end{};
    explicit Index(U entity) {
        end.nil=1;end.left=end.parent=end.right=&item;
        item.left=item.parent=item.right=head;item.key=unitId;item.value=entity;
    }
};
struct Recorder {
    U* vt;
    U cursors[6]{},slots[9]{};
    Recorder() : vt(slots) {
        slots[0]=P(reinterpret_cast<void*>(&Destroy));
        slots[7]=P(reinterpret_cast<void*>(&Write));
        slots[8]=P(reinterpret_cast<void*>(&Flush));
    }
    static void __thiscall Destroy(Recorder*,U flags) { Check(flags==1); }
    static bool __thiscall Write(Recorder*,const char* bytes,U n) { Record(bytes,n);return true; }
    static bool __thiscall Flush(Recorder*) { return true; }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    U u=unit.Obj();
    Index entities{unit.Entity()};
    alignas(8) U memory[0xb70/4]{},commands[0xcd0/4]{},normal[18]{},il[18]{},army[0x350/4]{};
    U sim=P(memory),db=P(commands),armyVt[72]{},economy[70]{},bp[0x380/4]{},info[14]{},mask=0;
    U a=P(normal),b=P(il),c=0;
    cmdqueue32::Queue q{u};
    cmdlist32::Immediate immediate{u};
    static U __thiscall GetEconomy(U p) { return Word(p+0x268); }
    clients::Host local{1,3,false};
    Recorder recorder;
    U slots[30]{},names[9*9]{},send[2]{},decode[7]{};
    static void __thiscall Advance(U,U delta) { Check(delta==1); }
    explicit Original(const Input& t) {
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        Check(!vm.Run(script));scripttask32::Attach(vm,unit.Entity(),"actor");
        std::memcpy(slots,reinterpret_cast<void*>(0x1381b24),sizeof slots);
        slots[28]=P(reinterpret_cast<void*>(&Advance));
        Word(sim)=P(slots);Word(sim+0x8dc)=P(vm.wrapper);Word(sim+0x9cc)=P(&entities);
        Word(sim+0x948)=P(names);Word(sim+0x94c)=P(names+81);
        Call(0x5ddf70,{0,local.m},{P("local"),0,42,t.sender});
        Call(0x7f0970,{P(send),local.m});
        U replay=P(&recorder);
        Call(0x7ee400,{P(decode),0,P(&replay)},{sim,0,P(vm.wrapper)});
        Call(0x4a4330,{local.m+4},{0,31,P(decode)});
        if (t.wire) Call(0x7f09a0,{0,P(send)},{t.sender});
        Word(sim+0x9d0)=db;Word(sim+0x954)=t.sender;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Word(0x18ca52c)=sim;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        armyVt[9]=P(reinterpret_cast<void*>(GetEconomy));
        army[0]=P(armyVt);Word(P(army)+0x268)=P(economy);
        mask=1u<<t.sender;
        Word(P(army)+0x150)=P(&mask);Word(P(army)+0x154)=P(&mask)+4;
        Byte(P(army)+0x1e8)=!t.authorized;
        Word(u+0x1ac)=sim;Word(u+0x1b0)=P(army);Word(u+0x198)=unitId;
        Word(u+0x75c)=P(&q);Word(u+0x764)=P(&immediate);
        Word(u+0x738)=t.allow?0x4000000:0;
        Word(u+0x5b8)=P(info);Word(u+0x5bc)=P(info+14);
        info[0]=0x1361d10;info[1]=P(bp);info[2]=info[3]=~0u;info[5]=t.enabled;
        Literal(P(info)+24,"slot");Literal(P(bp)+8,"base");Literal(P(bp)+0x64,"alpha");
        Literal(P(bp)+0x2e8,"Launch");Literal(P(bp)+0x304,t.module?"mod.lua":"");
        Word(P(bp)+0x2b0)=Bits(t.cooldown);Word(P(bp)+0x2b4)=Bits(t.duration);
        Byte(P(bp)+0x2c0)=t.coolAfter;Byte(P(bp)+0x2c1)=1;
        Byte(P(bp)+0x2c4)=Byte(P(bp)+0x2c5)=1;
        Call(0x408d00,{sim+0x980});
        Check(Call(0x651f20,{},{a,u,0})==a);
        Check(Call(0x6528c0,{0,u},{b})==b);
        Word(u+0x84c)=a+0x30;Word(u+0x854)=b+0x30;
    }
    void Order(const Input& t) {
        U ids[10]{},output[3]{};
        Call(0x402ec0,{0,P(ids+2)});
        Call(0x404650,{0,0,0,0,unitId,P(output)},{P(ids+2)});
        cmd32::Command order(45);
        order.values[0]=t.id;
        Call(0x46f8c0,{},{vm.Get(),P(keys[t.key])});
        Call(0x46f450,{0,P(&order)+0x80},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        if (t.wire) Call(0x7f1480,{0,P(send)},{P(ids),P(&order),t.clear,t.immediate});
        else Call(0x87c520,{0,sim},{P(ids),P(&order),t.clear,t.immediate});
        Call(0x402df0,{0,P(ids+2)});
    }
    void Deliver(const Input& t) {
        if (t.wire) {
            Check(!Word(db+12));
            Call(0x7f2190,{0,P(send)},{1});
            Call(0x5df390,{0,local.m},{1});
        }
        c=Call(0x7ebdc0,{0,0,0,0,db},{t.id});
    }
    void Tick(U tick) {
        Word(sim+0x920)=tick;Call(0x408ec0,{0,sim+0x980});Trace();
    }
    void Trace() {
        Show(Word(db+12));Show(q.values.Size());Show(immediate.values.Size());
        Show(Byte(normal[3]+0x18));Show(Byte(il[3]+0x18));
        Show(Byte(a+0x40));Show(il[17]);Show(c && Word(c+0x100)!=Word(c+0x104));
        Show(info[2]);Show(info[3]);Show(info[4]);Show(Byte(P(info)+21));
        Show(Byte(u+0x18e));
    }
    void Finish(const Input&) {
        Call(0x7ee440,{},{P(decode)});
        Call(0x657420,{0,a+0x30},{0});Call(0x657410,{0,b+0x30},{0});
        Call(0x408d40,{},{sim+0x980});
        Check(!q.values.Size() && !immediate.values.Size());
        if (c) {
            Check(Word(c+0x100)==Word(c+0x104));
            Call(0x7f3070,{0,c},{1});
        }
        Check(!Word(db+12));
        U digest[4]{};Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto x:digest) Show(x);
        Call(0x7eb9a0,{},{db});Word(0x18ca52c)=0;
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0x4fb400,{},{unit.Entity()});
    }
};
} // namespace abilityorder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0}) Call(f);
    clients::Init();
    int result=abilityorder::Cases<abilityorder::Original>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();
    return result;
}
