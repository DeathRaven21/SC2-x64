#include "platoon_cargo_host.h"
#include "waypoint_graph.h"
#include "../platoon_flight_fixture.h"
#include <new>

namespace flight {
using namespace platoon32;
// The fallback for units unable to load only writes X and Z. Start with
// cleared stack space to give the untouched Y coordinate a stable value.
static __attribute__((naked)) int ExecuteWithZeroStack(U) {
    asm volatile(
        "pushl %edi\n\t"
        "subl $2048,%esp\n\t"
        "movl %esp,%edi\n\t"
        "xorl %eax,%eax\n\t"
        "movl $512,%ecx\n\t"
        "cld\n\t"
        "rep stosl\n\t"
        "addl $2048,%esp\n\t"
        "popl %edi\n\t"
        "movl 4(%esp),%ecx\n\t"
        "movl $0x9036f0,%eax\n\t"
        "jmp *%eax\n\t");
}

struct Original : pcargo::Original {
    Scenario q;
    Grids data;
    marker32::Utility markers{sim};
    Graph graph;
    U root=0,task=0,base[0xc4/4]{};
    struct Grid {
        std::uint16_t w=32,h=32;
        U pad=0,origin=0;
        const std::uint8_t* bytes;
        explicit Grid(const std::uint8_t* p) : bytes(p) {}
    } region{data.region},cost{data.cost};
    U r=P(&region),c=P(&cost),grids[16]{},path[5]{0,P(grids),P(grids+8),P(grids+8),P(grids+16)},manager=P(path);
    bool stored=false;
    static U __thiscall Stored(void*,UnitSet* out) {
        new (out) UnitSet;
        auto* self=static_cast<Original*>(current);
        if (self->stored) {
            U result[2]{};
            Call(0x630920,{P(out)},{P(result),self->units[0].Obj()});
        }
        return P(out);
    }
    explicit Original(Scenario scenario) : pcargo::Original(scenario.Base()),q(scenario),data(q) {
        Word(sim+0x8f4)=markers.obj;
        markers.words[9]=Bits(q.Weight());
        graph.Attach(markers,"AirGraph",q.Graph(),q.Start(),q.Waypoint(),q.Goal(),0);
        if (q.Disconnected()) graph.node[0][23]=graph.node[0][22];
        Word(sim+0x92c)=P(&manager);
        for (U i=0;i<8;++i) { grids[i]=P(&r);grids[8+i]=P(&c); }
        map[0x1534/4]=q.Water();map[0x1538/4]=Bits(4.f);
        Word(army+0x1ec)=Bits(q.Origin().x);Word(army+0x1f0)=Bits(q.Origin().z);
        auto home=q.Home();std::memcpy(base+0xa0/4,&home,12);
        if (!q.NoBase()) platoon.At(0xfc)=P(base);
        if (q.MissingPool()) platoon32::Assign(pool.Obj()+0xa0,"Other");
        methods[0x78/4]=P(reinterpret_cast<void*>(Stored));
        for (int i=0;i<N;++i) {
            U unit=units[i].Obj();
            Word(unit+0x18c)=q.Dead(i)?256:0;
            Word(unit+0x738)=q.Eligible(i)?~0u:0;
            Word(unit+0x35c)=q.Move(i);
            if (i>=3) ships[i][13]=q.Slots(i);
        }
        if (q.Kind()==18) Word(types[0].Obj()+0x7f8)=0;
        platoon.At(0x12c)=U(q.Initial())<<24;
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
    }
    void Begin() {
        U blank[0xa0/4]{};
        Check(Call(0x902f20,{0,0,0,0,P(blank)})==P(blank));
        Check(blank[0]==0x1387bdc && !blank[3] && !blank[7] && blank[0x6c/4]==Bits(-1.f));
        blank[7]=platoon.Obj();blank[0x68/4]=q.Initial();
        Call(0x903040,{0,0,0,0,0,P(blank)});
        auto p=q.Goal(),b=test.Base();
        Call(0x904960,{},{root,Bits(p.x),Bits(p.y),Bits(p.z),Bits(b.x),Bits(b.y),Bits(b.z)});
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x1387bdc && Word(task+0x28)==root+0x3c);
        if (q.Kind()==19) Word(task+0x24)=5;
        Trace();
    }
    int Phase() const { return Word(task+0x24); }
    void Trace() {
        Value(Phase());Value(Word(root+0x3c));
        for (int i=0;i<4;++i) Value(Word(task+0x64)>>(8*i)&255);
        Value(Word(task+0x68)&255);Value(platoon.At(0x12c)>>24);Value(platoon.At(0x130)>>16&255);
        Value(Word(task+0x6c));Value(Word(task+0x70));Value(markers.words[9]);
        Value((Word(task+0x84)-Word(task+0x80))/4);
        for (U i=0x40;i<0x64;i+=4) Value(Word(task+i));
        auto& links=*reinterpret_cast<cmdlist32::Vector*>(task+0x2c);
        Value(links.Size());
        for (U i=0;i<links.Size();++i) Value(links.At(i)?Word(links.At(i)+0x40):0);
    }
    void Resolve() {
        Report();
        std::vector<U> pending;
        for (auto& queue:queues) {
            for (U j=0;j<queue.values.Size();++j) {
                U cmd=queue.values.At(j);
                if (std::find(pending.begin(),pending.end(),cmd)==pending.end()) pending.push_back(cmd);
            }
            Call(0x7fafc0,{},{P(&queue)});
        }
        Check(pending.size()==Word(db+12));
        for (U cmd:pending) Call(0x7f3070,{0,cmd},{1});
        Check(!Word(db+12));
    }
    int Step() {
        int result=q.NoBase()?ExecuteWithZeroStack(task):int(Call(0x9036f0,{0,task}));
        Value(result);Trace();return result;
    }
    void Reduce() { ships[3][13]=ships[4][13]=1; }
    void Hold(bool active) { stored=active; }
    void Payload() { for (int i=0;i<3;++i) if (q.Loaded(i)) Word(units[i].Obj()+0x318)|=1<<14; }
    void Kill() { for (int i=0;i<3;++i) Word(units[i].Obj()+0x18c)=256; }
    void Close() {
        Call(0x900960,{0,root},{1});platoon.At(0x100)=0;
        Value(platoon.At(0x12c)>>24);Value(platoon.At(0x130)>>16&255);
        platoon.At(0xfc)=0;
    }
};
} // namespace flight
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    Call(0x1083d40);
    int result=flight::Cases<flight::Original>(argc>1?std::atoi(argv[1]):384);
    porder::Finish();
    return result;
}
