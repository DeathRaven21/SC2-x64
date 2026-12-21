#include "simdrive_original.h"
#include "command_build.h"
#include "client32.h"
#include "script_task.h"
#include "../simorder_fixture.h"

namespace simorder {
struct Recorder {
    U* vt;
    U cursors[6]{},slots[9]{};
    Recorder() : vt(slots) {
        slots[0]=P(reinterpret_cast<void*>(&Destroy));
        slots[7]=P(reinterpret_cast<void*>(&Write));
        slots[8]=P(reinterpret_cast<void*>(&Flush));
    }
    static void __thiscall Destroy(Recorder*,U flags) { Check(flags==1); }
    static bool __thiscall Write(Recorder*,const char* bytes,U n) { Replay(bytes,n);return true; }
    static bool __thiscall Flush(Recorder*) { return true; }
};
struct ClientWorld {
    script32::State vm;
    simdrive::Driver drive;
    U sim=drive.game.sim,u=drive.game.u[0].Obj();
    alignas(8) U commands[0xcd0/4]{},normal[18]{},army[0x350/4]{};
    U armyVT[48]{},rules[51]{},rule=P(rules),empty[10]{};
    static U __thiscall Lookup(void* self,const char* name) {
        Check(!std::strcmp(name,"ESCAPEPOD") || !std::strcmp(name,"PARALLELBUILDER"));
        return P(self)+4;
    }
    U db=P(commands),a=P(normal),mask=0;
    cmdqueue32::Queue q{u};
    clients::Host local{1,3,false};
    Recorder recorder;
    U names[9*9]{},send[2]{},decode[7]{};
    ClientWorld(const simbeat::Trial& t,const Map& map,U sender,Mode mode) : drive(t,map) {
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        Check(!vm.Run(script));scripttask32::Attach(vm,u+8,"actor");
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x948)=P(names);Word(sim+0x94c)=P(names+81);
        Call(0x5ddf70,{0,local.m},{P("local"),0,42,sender});
        Call(0x7f0970,{P(send),local.m});
        U replay=P(&recorder);
        Call(0x7ee400,{P(decode),0,P(&replay)},{sim,0,P(vm.wrapper)});
        Call(0x4a4330,{local.m+4},{0,31,P(decode)});
        Call(0x7f09a0,{0,P(send)},{sender});
        Word(sim+0x9d0)=db;Word(sim+0x954)=sender;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        drive.Begin(0,map.start[0],map.goal[0],false);
        drive.terrain[4]=w;drive.terrain[5]=h;
        std::memcpy(armyVT,drive.game.armyVT,sizeof(drive.game.armyVT));
        armyVT[47]=0x80b870;army[0]=P(armyVT);
        rules[4]=drive.game.rules[4];rules[50]=P(reinterpret_cast<void*>(Lookup));
        Word(sim+0x8cc)=P(&rule);
        mask=1u<<sender;
        Word(P(army)+0x150)=P(&mask);Word(P(army)+0x154)=P(&mask)+4;
        Word(u+0x1b0)=P(army);Word(u+0x75c)=P(&q);
        Byte(P(army)+0x1e8)=mode==Unauthorized;
        Word(u+0x738)=mode==NoMove ? 2:3;
        Check(Call(0x651f20,{},{a,u,0})==a);
        Word(u+0x84c)=a+0x30;
    }
    void Order(U id,Cell goal,bool clear,bool stop=false) {
        U ids[10]{},output[3]{};
        Call(0x402ec0,{0,P(ids+2)});
        Call(0x404650,{0,0,0,0,unitId,P(output)},{P(ids+2)});
        U existing=Call(0x7ebdc0,{0,0,0,0,db},{id});
        cmd32::Command order(stop ? 1:2);
        order.values[0]=id;
        if (!stop) {
            order.values[4]=2;
            order.values[6]=Bits(goal.x+.5f);order.values[8]=Bits(goal.z+.5f);
        }
        Call(0x7f1480,{0,P(send)},{P(ids),P(&order),clear,0});
        Call(0x402df0,{0,P(ids+2)});
        Check(Call(0x7ebdc0,{0,0,0,0,db},{id})==existing);
    }
    void Edit(U id,Cell goal,bool cancel) {
        U target[]{2,0xf0000000u,Bits(goal.x+.5f),0,Bits(goal.z+.5f)};
        if (cancel) Call(0x7f1df0,{0,P(send)},{id,unitId});
        else Call(0x7f1af0,{0,P(send)},{id,P(target)});
    }
    bool Tick(U frame,U id) {
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{frame});
        std::putchar('/');
        U c=Call(0x7ebdc0,{0,0,0,0,db},{id});
        Show(Word(sim+0x920));Show(Word(db+12));Show(q.values.Size());
        Show(Byte(normal[3]+0x18));Show(Byte(a+0x40));Show(Byte(a+0x41));
        Show(normal[11]);Show(q.type);Show(q.lastType);
        Show(c && Word(c+0x100)!=Word(c+0x104));
        drive.Record(0);
        return q.values.Size()!=0;
    }
    void Finish(U id) {
        Call(0x7ee440,{},{P(decode)});
        Call(0x657420,{0,a+0x30},{0});
        Check(!q.values.Size());
        for (U j=0;j<4;++j) if (U c=Call(0x7ebdc0,{0,0,0,0,db},{id+j})) {
            Check(Word(c+0x100)==Word(c+0x104));
            Call(0x7f3070,{0,c},{1});
        }
        Check(!Word(db+12));
        U digest[4]{};Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto x:digest) Show(x);
        Call(0x7eb9a0,{},{db});
        Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace simorder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0}) Call(f);
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    simdrive::Setup(true);
    clients::Init();
    int result=simorder::Run<simorder::ClientWorld>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();
    return result;
}
