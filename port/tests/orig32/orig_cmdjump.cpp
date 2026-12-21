#include "command_build.h"
#include "script_task.h"
#include "../cmdjump_fixture.h"

namespace cmdjump {
using bvser32::Word;
static B& Byte(U a) { return *reinterpret_cast<B*>(a); }
extern "C" void __cdecl LayerIndex(U n) { Show(0x600+(n&255)); }
static __attribute__((naked)) void Layer() {
    asm volatile("pushl %eax\n\tcall _LayerIndex\n\taddl $4,%esp\n\tret $4");
}
struct Navigator {
    U* vt;
    U prev=P(&prev),next=P(&prev);
    bool idle=false;
    bool Linked() const { return next!=P(&prev); }
    static void __thiscall Abort(Navigator* n,bool force) { Show(0x100+force+2*n->Linked()); }
    static void __thiscall SetMoving(Navigator* n,bool moving) { Show(0x200+moving+2*n->Linked()); }
    static bool __thiscall IsIdle(Navigator* n) { Show(0x300);return n->idle; }
    static bool __thiscall Set(Navigator* n,const Point* p,bool force) {
        Show(0x400+force+2*n->Linked());Vector(p->x,p->y,p->z);return false;
    }
    Navigator() {
        static U methods[20]{};
        methods[3]=P(reinterpret_cast<void*>(Set));
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[17]=P(reinterpret_cast<void*>(SetMoving));
        methods[19]=P(reinterpret_cast<void*>(IsIdle));
        vt=methods;
    }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    U u=unit.Obj();
    cmdlist32::Command command;
    Navigator nav;
    U agent[0x100/4]{},a=P(agent),desc[16]{},group[24]{},owner=P(group);
    U motion[0x100/4]{u},sim[0x940/4]{},map[0x1570/4]{},bp[0x900/4]{},planner=1;
    unsigned short samples[33*33]{};
    U heights[4]{P(samples),33,33};
    U costs[4]{0x200020,1024},regions[4]{0x200020,1024};
    U costRef[2]{P(costs),100},regionRef[2]{P(regions),100},handles[12]{};
    U grids[5]{0,P(handles),P(handles+6),P(handles+6),P(handles+12)},manager=P(grids);
    U abilities[7][14]{},abp[7][0x80/4]{};
    U stage[5]{},thread[7]{};
    command32::Task parent{};
    U task;
    U count;
    explicit Original(const Input& d) : count(d.count) {
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        Check(!vm.Run(source));scripttask32::Attach(vm,unit.Entity(),"actor");
        Word(0x18ca52c)=P(sim);Word(0x18ca514)=5;Byte(0x18ca50d)=d.water;
        Word(u+0x1ac)=P(sim);Word(u+0x19c)=P(bp);
        Word(u+0x858)=d.navigator?P(&nav):0;
        Word(u+0x758)=P(motion);Word(u+0x768)=a;
        sim[0x8d0/4]=P(map);sim[0x92c/4]=P(&manager);sim[0x930/4]=P(&planner);
        map[0]=P(heights);map[0x1534/4]=d.water;map[0x1538/4]=Bits(5.25f);
        for(U i=0;i<6;++i) {handles[i]=P(regionRef);handles[6+i]=P(costRef);}
        regions[3]=P(d.regions);costs[3]=P(d.costs);
        group[0x58/4]=Bits(d.bonus);
        Word(a+8)=P(desc);Word(a+0x44)=d.bonus?P(&owner):0;
        Word(a+0xac)=d.hasCosts?P(costRef):0;Word(a+0xb0)=P(regionRef);
        Byte(P(desc)+0x35)=B(d.start);
        bp[0x760/4]=Bits(d.speed);bp[0x658/4]=Bits(d.cooldown);bp[0x880/4]=2;
        Word(u+0x72c)=Bits(d.range);Word(u+0x6c8)=Bits(d.factor);Word(u+0x738)=d.caps;
        Word(u+0x358)=d.movement;Word(u+0x35c)=d.start;
        Word(u+0x154)=d.layer;Word(u+0x308)=d.previous;Advance(d.tick);
        Byte(command.Addr()+0x14b)=1;
        Word(u+0x5b8)=P(abilities);Word(u+0x5bc)=P(abilities+count);
        for (U j=0;j<count;++j) {
            auto* s=Name(j);U len=U(std::strlen(s)),p=P(abp+j)+0x64;
            Word(p+20)=len;Word(p+24)=len<16?15:len;
            if (len<16) std::memcpy(reinterpret_cast<void*>(p+4),s,len+1);
            else Word(p+4)=P(s);
            abilities[j][0]=0x1361d10;abilities[j][1]=P(abp+j);
            Byte(P(abilities+j)+20)=(d.enabled>>j)&1;
        }
        Position(d.pos);
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,P(sim),0});
        task=Call(0x6e6870,{},{P(&parent),command.Addr(),Bits(d.dest.x),Bits(d.dest.y),Bits(d.dest.z)});
        Check(Word(task)==0x1369c64 && Word(task+0x30)==0x1369c70 &&
              Word(task+0x3c)==P(&parent) && Word(task+0x4c)==command.Addr()+4 && thread[4]==task);
    }
    void Advance(U tick) { sim[0x920/4]=tick; }
    void Position(Point p) {
        std::memcpy(reinterpret_cast<void*>(u+0xb0),&p,12);
        Word(a+12)=Bits(p.x);Word(a+16)=Bits(p.z);Word(a+20)=Bits(p.y);
        Word(a+0x19)=Cell(int(p.x),int(p.z));
    }
    Point Destination() const { Point p;std::memcpy(&p,reinterpret_cast<void*>(task+0x40),12);return p; }
    void Land(U layer) { Word(u+0x154)=layer; }
    void Idle() { nav.idle=true; }
    void State() {
        Show(parent.result);Show(thread[5]);Show(thread[6]&255);
        Show(nav.Linked());Show(Byte(command.Addr()+0x14b));Show(command.head!=0);
        for(U j:{0x318,0x31c,0x154,0x358,0x35c,0x738,0x308}) Show(Word(u+j));
        for(U j:{0x365,0x18e,0x18f}) Show(Byte(u+j));
        for(U j:{0x48,0x60,0x64,0x74,0x80,0x90}) Show(motion[j/4]);
        Show(Byte(P(desc)+0x35));Show(Byte(a+0xa0));Show(Byte(a+0x18));
        Show(Word(a+0x19));Show(Word(a+0x1d));
        Show(Word(a+12));Show(Word(a+16));Show(Word(a+20));
        for (U j=0;j<count;++j) Show(Byte(P(abilities+j)+20));
    }
    void Snapshot() {
        Show(Word(task+0x24));
        for(U j:{0x40,0x44,0x48,0x54,0x58,0x5c,0x60,0x64,0x68,0x6c}) Show(Word(task+j));
        Show(Byte(task+0x80));Show(Byte(task+0x81));
        U p=Word(task+0x74),end=Word(task+0x78);
        Show((end-p)/32);
        for (;p<end;p+=32) {
            auto* s=reinterpret_cast<const char*>(Word(p+24)<16?p+4:Word(p+4));
            std::printf(" [%s:%u]",s,Byte(p+28));
        }
        State();
    }
    void Event(U index) {
        thread[5]=7;Call(0x4087f0,{P(thread)});
        Call(0x6e6570,{0,task+0x30},{index});Snapshot();
    }
    int Step() { int r=int(Call(0x6e5a40,{0,task}));Show(r);Snapshot();return r; }
    void Repeat(int n) { while(n--) Check(Call(0x6e5a40,{0,task})==1); }
    void UnrecognizedState() { Word(task+0x24)=7;Step(); }
    void Destroy(const Input& d) {
        Byte(u+0x18d)=d.dead;
        Word(u+0x738)|=1<<12;
        if (count) Byte(P(abilities)+20)=1;
        Call(0x6e65f0,{0,task},{1});
        Check(P(&parent)==thread[4]);State();
        parent.Drop();Call(0x408570,{},{P(thread)});
        Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x4fb400,{},{unit.Entity()});
        Word(0x18ca52c)=0;
    }
};
} // namespace cmdjump
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Word(0x18f8b20)=bvser32::Word(0x18f95e8)=bvser32::Word(0x18f95ec)=1;
    HookJump(0xb41a00,reinterpret_cast<void*>(cmdjump::Layer));
    cmdbuild32::Register();
    for(unsigned f:{0xb5ec70,0x10662a0,0x10662b0}) Call(f);
    int result=cmdjump::Run<cmdjump::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);
    cmdbuild32::Finish();
    return result;
}
