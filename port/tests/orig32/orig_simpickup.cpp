#include "simdrive_original.h"
#include "command_build.h"
#include "script_task.h"
#include "../simpickup_fixture.h"

namespace simpickup {
struct World {
    script32::State vm;
    simdrive::Driver drive;
    U s=drive.game.sim,u=drive.game.u[0].Obj(),v=drive.game.u[1].Obj();
    U queue[2][12]{},rules[51]{},rule=P(rules),empty[10]{},db[22]{},children[2]{},p=0;
    static U __thiscall Lookup(U self,const char*) { return self+4; }
    World(const simbeat::Trial& trial,const Map& map,Cell goal,Mode mode,float range):drive(trial,map) {
        Check(!vm.Run(script));
        for (U a:{u,v}) {
            Call(0x4fb060,{},{a+8});unit32::SetupEntity(a+8,true);
            scripttask32::Attach(vm,a+8,a==u?"passenger":"carrier");
            Word(a+0x75c)=P(queue[a==v]);
        }
        Word(s+0x8dc)=P(vm.wrapper);
        rules[4]=drive.game.rules[4];rules[50]=P(reinterpret_cast<void*>(Lookup));
        Word(s+0x8cc)=P(&rule);
        auto owner=Call(0xb4dc70,{h,w},{P(&drive.paths),0});
        auto cells=reinterpret_cast<unsigned char*>(Word(Word(Word(owner))+12));
        std::memset(cells,1,w*h);
        if (mode==Split) cells[goal.z*w+goal.x]=2;
        drive.Begin(0,map.start[0],goal,false);
        drive.terrain[4]=w;drive.terrain[5]=h;
        Word(v+0x19c)=P(drive.bp);Word(v+0x1b0)=Word(u+0x1b0);Word(v+0x154)=1;
        Word(P(drive.bp)+0x7f0)=Bits(range);Word(P(drive.bp)+0x7f8)=3;
        Word(v+0x1e8)=Word(v+0x1ec)=P(children);Word(v+0x1f0)=P(children+2);
        Place(goal);Loading(mode!=Inactive);
        if (mode==Ferry) Word(u+0x318)|=1u<<22;
        auto current=Word(s+0x9cc);
        Pair(P(db)+0x18);Word(s+0x9cc)=P(db);
        p=Call(0x6a7240,{},{v});Word(v+0x864)=p;
        Word(s+0x9cc)=current;
        U tmp[2]{};
        Call(0x630920,{p+0xe8},{P(tmp),u});
        if (mode!=Delayed) Activate();
        auto& parent=drive.command[0];
        parent.unit=u;parent.sim=s;
        drive.Schedule(P(&parent),P(drive.commandVT),0x980);
        Check(Call(0x6ca5e0,{0,0,0,0,v,P(&parent)})!=0);
    }
    void Place(Cell point) { Word(v+0xb0)=Bits(point.x+.5f);Word(v+0xb8)=Bits(point.z+.5f); }
    void Activate() { Call(0x6a5b80,{0,p}); }
    void Loading(bool value) { Word(v+0x318)=U(value)<<8; }
    bool Tick(U frame) {
        drive.Advance(1);std::putchar('/');
        bool running=drive.command[0].thread!=0;
        if (frame%8==0 || !running) drive.Record(0);
        Show(Word(u+0x318));Show(Word(u+0xb0));Show(Word(u+0xb8));Show(Word(p+0x2c));
        Show(Word(u+0x77c)==v+4);Show(Byte(p+0x110));Show(Word(u+0x1f4)==v+12);
        std::putchar('\n');return running;
    }
    void End() {
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Byte(u+0x18d)=1;Call(0x6a6cd0,{0,p},{1});
        for (U a:{u,v}) Call(0x4fb400,{},{a+8});
    }
};
} // namespace simpickup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220}) Call(f);
    simdrive::Setup(true);
    int result=simpickup::Run<simpickup::World>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
