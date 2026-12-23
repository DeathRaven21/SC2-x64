#include "frontend_scene.h"
#include "../hudtopsample_fixture.h"

namespace hudtopsample {
using frontend32::Word;
using frontend32::Byte;
constexpr U panel=0x18f3d98;
static frontend32::Scene scene;
static frontend32::Control items[Count];
static U world[0x600/4]{},mini[0x160/4]{},miniOps[10]{},terrain[15]{},resource[2]{},map[6]{},grid[3]{};
static U army[0x300/4]{},armies[1]{},units[2][0x720/4]{},quick[4]{},queue[28]{};
static std::string labels[Count];
static std::uint64_t ticks;
static bool hidden;
static U __thiscall Hidden(void*) { return hidden; }
static std::uint64_t __cdecl Time() { return ++ticks; }
static void __stdcall Label(U item,stats32::Text* value,U a,U b) {
    Check(!a && !b);
    for (U i=0;i<Count;++i) if (items[i].Address()==item) {
        labels[i]=value->c_str();
        return;
    }
    std::abort();
}
static U __fastcall Color(const char* name) {
    Check(!std::strcmp(name,"units_maxed_out"));return unitsColor;
}
extern "C" __attribute__((used)) void __cdecl ChangeStatusIcon(U item,const char* texture) {
    Check(item==items[Idle].Address() || item==items[Obj].Address());
    labels[item==items[Idle].Address()?Idle:Obj]=texture;
}
static __attribute__((naked)) void Icon() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ChangeStatusIcon;addl $8,%esp;ret $4");
}
static std::string Text(const char* table,const char* key) {
    Check(!std::strcmp(table,"x360_warning") && !std::strcmp(key,"network_lost"));
    return "lost";
}
template<class F> static void Hook(U a,F f) { HookJump(a,reinterpret_cast<void*>(f)); }
struct Original {
    Trial plan{};
    Original() {
        frontend32::Prepare();frontend32::localize=Text;
        Hook(0xb81330,Time);Hook(0xf21edc,stats32::Format);
        Hook(0xb1b3d0,Label);Hook(0xb17f00,Icon);Hook(0xb27c40,Color);
        Word(0x18ca790)=1024;Word(0x18ca794)=0;Word(0x18ca78c)=Bits(1.f/1024);
        Word(0x18ca63c)=P(world);world[0x34/4]=P(terrain);terrain[0x34/4]=P(resource);
        resource[1]=P(map);map[0]=P(grid);grid[1]=width+1;grid[2]=height+1;
        mini[0x28/4]=P(miniOps);miniOps[8]=P(reinterpret_cast<void*>(Hidden));
        world[0x408/4]=P(armies);
    }
    void Message(const char* text) {
        stats32::Text t{};stats32::Init(t,text);
        Call(0xbe4dd0,{P(&t)});
        stats32::Take(t);
    }
    void Begin(Trial t) {
        plan=t;ticks=0;
        Call(0xbe37f0);
        Call(0xbe3fa0);
        Call(0xbe4be0,{},{panel});
        scene.Reset(true,true);
        for (U i=0;i<Count;++i) {
            auto& item=items[i];
            item.Init(names[i]);
            item.Flag(0x78)=i!=Info && i!=Back;
            item.data[0xe8/4]=original;
            labels[i].clear();
            if (t.Present(i)) scene.Add(item);
        }
        auto frame=t.Frame();
        U* group=items[Group].data+2;
        group[0]=U(frame.x0);group[1]=U(frame.x1);group[2]=U(frame.y0);group[3]=U(frame.y1);
        group[4]=0x23232323;group[5]=0x456789ab;group[6]=Bits(1.75f);
        std::memset(items[Map].data+2,0,7*4);
        auto* uv=items[Map].data+0xb4/4;
        uv[0]=uv[1]=0;uv[2]=uv[3]=Bits(1);
        items[Bar].data[0xa4/4]=0;
        Word(panel)=scene.Address();
        Word(0x18f3dac)=t.Pad()?0:P(mini);
        Word(0x18f3dc0)=items[Map].Address();
        Word(0x18f3dc4)=items[Idle].Address();
        Word(0x18f3dc8)=items[Obj].Address();
        Word(0x18f3dcc)=items[Back].Address();
        Word(0x18f3dd0)=items[Info].Address();
        Word(0x18f3dd4)=items[Voice].Address();
        Word(0x18f3de4)=t.Present(Cap)?items[Cap].Address():0;
        Word(0x18f3de8)=items[Pause].Address();
        Byte(0x18ca540)=t.Pad();
        Byte(P(world)+0x4bc)=t.Replay();
        world[0x4c0/4]=t.HasArmy() || t.MissingArmy()?0:~0u;
        armies[0]=t.HasArmy()?P(army):0;
        for (U offset:{0x278,0x284}) Call(0x9ca190,{0,P(army)+offset});
        if (t.Engineer()) Call(0xaa3380,{P(units[0]),P(army)});
        if (t.Factory()) Call(0xaa3480,{P(units[1]),P(army)});
        quick[0]=P(units[0]+2);quick[1]=0;quick[2]=P(units[1]+2);quick[3]=0;
        for (int j=0;j<2;++j) {
            units[j][0x680/4]=P(queue);Byte(P(units[j])+0x292)=j==0?!t.IdleFirst():t.IdleFirst();
        }
        army[0x26c/4]=P(quick);army[0x270/4]=P(quick+(t.Unit()?4:0));army[0x274/4]=P(quick+4);
        if (t.Message()) Message(t.Notice());
    }
    void Advance(int step,int delta) {
        if (step==1 && plan.n%2==0) Call(0xbe4be0,{},{panel});
        ticks+=delta;
        auto r=plan.Area(step);
        map[2]=r.x0;map[3]=r.y0;map[4]=r.x1;map[5]=r.y1;
        hidden=plan.HiddenMap() && step<2;
        U n=plan.n+U(step);
        world[0x474/4]=U(plan.Tick(step));world[0x47c/4]=Bits(plan.Fraction(step));
        Byte(P(world)+0x480)=n%2;Byte(P(world)+0x488)=n%5<3;Byte(P(world)+0x489)=n%3!=1;
        Byte(P(world)+0x490)=n%4<2;Byte(0x18f0c18)=n%3==0;Byte(0x18f43c5)=n%7<3;
        for (U i=0;i<5;++i) army[0x98/4+i]=Bits(plan.Value(i,step));
        army[0x204/4]=Bits(plan.Value(5,step));army[0x208/4]=Bits(plan.Value(6,step));
        Call(0xbe3fa0);
    }
    void Inspect() {
        U flags=0,colors[Count]{};
        for (U i=0;i<Count;++i) {
            flags|=U(items[i].Flag(0x78))<<i;
            colors[i]=items[i].data[0xe8/4];
        }
        Print(flags,items[Map].data+2,items[Map].data+0xb4/4,items[Bar].data[0xa4/4],labels,colors);
    }
    void End() {
        for (U offset:{0x278,0x284}) Call(0x9ca100,{0,P(army)+offset});
        Check(!units[0][2] && !units[1][2]);
        Word(panel)=0;
    }
};
} // namespace hudtopsample

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    bvser32::Redirect();
    return hudtopsample::Run<hudtopsample::Original>(argc,argv);
}
