#include "user_order.h"
#include "frontend_scene.h"
#include "script_state.h"
#include "../abilityslots_fixture.h"

namespace abilityslots {
using frontend32::Control;
using frontend32::Byte;
using bvser32::Word;
using stats32::Text;
using stats32::Vector;
struct Record {
    U vt,bp;
    int activation,cooldown,state;
    bool enabled,activated;
    Text name;
    U task;
};
static_assert(sizeof(Record)==56);
static Control* base;
static Result* target;
static void Refresh(U address) {
    for (int i=0;i<8;++i) if (base[i].Address()==address) {
        ++target->slots[i].refresh;
        return;
    }
    // The six ordinary command controls refresh independently.
}
static U __fastcall Category(U) { return 0; }
static U __fastcall Attributes(U self) { return Word(self-0x1c0+0x6f4); }
static void __fastcall PrepareTexture(U) {}
static Text& Field(U* data,U off) { return *reinterpret_cast<Text*>(data+off/4); }
static auto& list=*reinterpret_cast<Vector<Record>*>(0x18f34f8);
static auto& names=*reinterpret_cast<Vector<Text>*>(0x18f3508);
static auto& available=*reinterpret_cast<Vector<Text>*>(0x18f3518);

struct Player {
    script32::State vm;
    Control buttons[8],clocks[8],counts[8],basic[6];
    U table[18]{},attrs[4][0xb0/4]{};
    frontend32::Scene panel;
    orders32::Unit units[4];
    U bp[count][0x380/4]{},condition[8]{2};
    U view[0x600/4]{},army[0x220/4]{},armies[1]{P(army)};
    Record records[4][count]{};
    static constexpr U paths[]={0xa0,0xd8,0xbc,0xf4};
    Player() {
        base=buttons;
        frontend32::refresh=Refresh;
        panel.Reset(true,true);
        table[16]=0xab5270;
        table[17]=P(reinterpret_cast<void*>(Attributes));
        for (int k=0;k<6;++k) { basic[k].Init(fixed[k]);panel.Add(basic[k]); }
        for (int i=0;i<8;++i) {
            buttons[i].Init(Key(i).c_str());
            clocks[i].Init(("sb_"+Key(i)).c_str());
            panel.Add(buttons[i]);
            counts[i].Init((Key(i)+"_num").c_str());
            panel.Add(clocks[i]);
            panel.Add(counts[i]);
        }
        Word(0x18f33d0)=panel.Address();
        Word(0x18ca63c)=P(view);
        Word(0x18ca654)=P(vm.wrapper);
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+1);
        Check(!vm.Run(script));
        Call(0x46f8c0,{},{vm.Get(),P("orders")});
        Call(0x46f450,{0,0x18f3528},{P(vm.wrapper),~0u});
        Call(0x426690,{},{vm.Get(),1});
    }
    ~Player() {
        Call(0xbcf330,{P(&list)});
        for (auto* v=names.begin;v!=names.end;++v) stats32::Take(*v);
        if (names.begin) Call(0xbbc8a0,{},{P(names.begin)});
        names={};
        Call(0x41f710,{0,0x18f3528});
        Word(0x18ca654)=Word(0x18ca63c)=Word(0x18f33d0)=0;
    }
    int Id(U p) {
        if (p==1) return -2;
        if (!p) return -1;
        for (int i=0;i<count;++i) if (p==P(bp[i])) return i;
        std::abort();
    }
    void Apply(Trial t,Result& result) {
        target=&result;
        Text choices[count]{};
        available={0,choices,choices,choices+count};
        for (int j=0;j<count;++j) {
            auto* b=bp[j];
            stats32::Init(Field(b,8),ids[j]);
            stats32::Init(Field(b,0x64),ids[j]);
            stats32::Init(Field(b,0x320),t.Bitmap(j));
            stats32::Init(Field(b,0x194),t.Source(j));
            b[0x18c/4]=Bits(t.Price(j));
            b[0x2a4/4]=t.Type(j);
            b[0x2a8/4]=Bits(.75f);
            b[0x2ac/4]=Bits(t.Delay(j));
            b[0x2b0/4]=Bits(t.Duration(j));
            Byte(P(b)+0x2c6)=t.Show(j);
            Byte(P(b)+0x2c7)=t.Allow(j);
            b[0xc8/4]=P(condition);
            b[0xcc/4]=b[0xd0/4]=P(condition)+(t.Build()?32:0);
            if (t.Available(j)) stats32::Init(*available.end++,ids[j]);
        }
        orders32::Selection members;
        for (int u=0;u<t.Units();++u) {
            auto& unit=units[u];
            unit.Init(100+u);
            auto* p=unit.data;
            p[0x1c0/4]=P(table);
            p[0x6f4/4]=P(attrs[u]);
            attrs[u][0xa8/4]=t.Caps(u);
            Byte(P(p)+0x15c)=t.Unfinished(u);
            p[0x234/4]=t.Block();
            p[0x248/4]=t.Building()?0x20:0;
            p[0x260/4]=Bits(t.Progress());
            auto* end=records[u];
            for (int j=0;j<count;++j) if (t.Present(u,j)) {
                auto& r=*end++;
                r.vt=0x1361d10;
                r.bp=P(bp[j]);
                stats32::Init(r.name,t.Tag(j));
                r.activation=t.Stamp(u,j);
                r.cooldown=t.Start(u,j);
                r.state=t.State(u,j);
                r.enabled=t.Enabled(u,j);
            }
            p[0x4e8/4]=P(records[u]);
            p[0x4ec/4]=p[0x4f0/4]=P(end);
            members.Append(unit.Address());
        }
        view[0x4c0/4]=t.Focus()?0:~0u;
        view[0x474/4]=t.Tick();
        view[0x47c/4]=Bits(t.Fraction());
        army[0x98/4]=Bits(t.Funds(1));
        army[0x9c/4]=Bits(t.Funds(0));
        Byte(P(army)+0x18e)=t.Escape();
        army[0x1ec/4]=t.NoRush();
        auto* commands=reinterpret_cast<Text*>(0x18f3418);
        for (int i=0;i<8;++i) {
            stats32::Init(commands[i],t.Reserved(i)?"command":"");
            buttons[i].Flag(0x9d)=i%2;
            buttons[i].data[0x50/4]=t.Prior(i)<0?U(t.Reserved(i)):P(bp[t.Prior(i)]);
            for (int k=0;k<4;++k) stats32::Init(Field(buttons[i].data,paths[k]),("old"+std::to_string(k)).c_str());
            clocks[i].Flag(0x78)=1;
            clocks[i].data[0xac/4]=2222;
            clocks[i].data[0xa4/4]=Bits(.25f);
        }
        if (t.setup) {
            for (auto& button:basic) button.Flag(0x9d)=0;
            Call(0xbc84f0,{},{members.Address()});
            result.Selection(Word(0x18f3414));
            for (auto& button:basic) result.Fixed(button.Flag(0x9d));
            Check(available.begin==choices);
            for (auto* id=available.begin;id!=available.end;++id) result.Tag(id->c_str());
            for (int i=0;i<8;++i) result.Tag(commands[i].c_str());
        } else Call(0xbc6d80,{},{members.Address(),U(t.Keep())});
        for (auto* a=list.begin;a!=list.end;++a)
            result.Record(Id(a->bp),a->state,a->enabled,a->cooldown,a->name.c_str());
        for (auto* id=names.begin;id!=names.end;++id) result.Name(id->c_str());
        for (int i=0;i<8;++i) {
            auto& s=result.slots[i];
            s.owner=Id(buttons[i].data[0x50/4]);
            s.enabled=buttons[i].Flag(0x9d);
            s.visible=clocks[i].Flag(0x78);
            s.color=clocks[i].data[0xac/4];
            s.fill=clocks[i].data[0xa4/4];
            for (int k=0;k<4;++k) s.path[k]=stats32::Take(Field(buttons[i].data,paths[k]));
            stats32::Take(commands[i]);
        }
        for (int u=0;u<t.Units();++u)
            for (auto* a=records[u];P(a)!=units[u].data[0x4ec/4];++a) stats32::Take(a->name);
        for (auto* id=available.begin;id!=available.end;++id) stats32::Take(*id);
        available={};
        for (auto& b:bp) for (U off:{8,0x64,0x320,0x194}) stats32::Take(Field(b,off));
        Check(!vm.Top());
    }
};
} // namespace abilityslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xaacdb0,reinterpret_cast<void*>(abilityslots::Category));
    HookJump(0xb28260,reinterpret_cast<void*>(abilityslots::PrepareTexture));
    return abilityslots::Run<abilityslots::Player>(argc>1?std::atoi(argv[1]):512);
}
