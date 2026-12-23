#include "user_order.h"
#include "frontend_scene.h"
#include "script_state.h"
#include "../controllerslots_fixture.h"

namespace controllerslots {
using frontend32::Control;
using frontend32::Byte;
using bvser32::Word;
using stats32::Text;
struct Record {
    U vt,bp;
    int activation,cooldown,state;
    bool enabled,activated;
    Text name;
    U task;
};
static_assert(sizeof(Record)==56);
static Result* output;
static Control *buttons,*costs,*totals;
static Trial selected{};
extern "C" __attribute__((used)) U __cdecl HasControllerCategory(U unit,const Text* name) {
    return selected.Category(Word(unit+0x1a8)-100,name->c_str());
}
static void __attribute__((naked)) Category() {
    asm volatile("push %eax;push %ecx;call _HasControllerCategory;add $8,%esp;ret");
}
static U __fastcall Attributes(U p) { return Word(p-0x1c0+0x6f4); }
static void Refresh(U p) {
    for (int i=0;i<8;++i) if (buttons[i].Address()==p) {
        ++output->slots[i].refresh;
        return;
    }
    std::abort();
}
static void __fastcall PrepareTexture(U) {}
static void __stdcall Assign(Control* c,const Text* text,U script,U truncate) {
    Check(!script && !truncate);
    for (int j=0;j<6;++j) if (c==totals+j) {
        output->captions[j]=text->c_str();
        return;
    }
    int i=int(c-costs);
    Check(i>=0 && i<16 && (i%4==2 || i%4==3));
    (i%4==2?output->mass:output->energy)=text->c_str();
}
static void __stdcall Texture(const char* name) { output->image=name; }
static U unitBp[0x960/4]{};
static U __fastcall Blueprint(U) { return P(unitBp); }
static U __thiscall Lookup(const U* rules,const Text*) { return rules[1]; }
static Text& Field(U* p,U offset) { return *reinterpret_cast<Text*>(p+offset/4); }
static Text& Name(int i) { return *reinterpret_cast<Text*>(0x18f3560+48*i); }
struct Original {
    script32::State vm;
    Control icons[8],flashes[8],bars[8],labels[16],counts[6];
    U table[18]{},vt[40]{},view[0x600/4]{},bp[0x380/4]{},rules[2]{P(vt),P(bp)};
    U condition[8]{2},army[0x220/4]{},armies[1]{P(army)};
    U attrs[3][0xb8/4]{},extra[0x380/4]{};
    orders32::Unit units[3];
    Record records[3][2]{};
    static constexpr U paths[]={0xa0,0xd8,0xbc,0xf4};
    Original() {
        for (U p:{0xb5d550,0x10699c0,0x10699e0}) Call(p);
        buttons=icons;
        costs=labels;
        totals=counts;
        table[17]=P(reinterpret_cast<void*>(Attributes));
        frontend32::refresh=Refresh;
        vt[39]=P(reinterpret_cast<void*>(Lookup));
        table[8]=P(reinterpret_cast<void*>(Blueprint));
        table[16]=0xab5270;
        view[0x30/4]=P(rules);
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+1);
        Word(0x18ca63c)=P(view);
        Word(0x18ca654)=P(vm.wrapper);
        Check(!vm.Run(script));
    }
    ~Original() { Word(0x18ca63c)=Word(0x18ca654)=0; }
    void Apply(Trial t,Result& out) {
        output=&out;
        selected=t;
        Call(0xbc29d0);
        Call(0x46f8c0,{},{vm.Get(),P("orders")});
        Call(0x46f450,{0,0x18f3528},{P(vm.wrapper),~0u});
        Call(0x426690,{},{vm.Get(),1});
        constexpr U inputs[]={8,10,11,9,5,4,3,2};
        for (int j=0;j<8;++j) {
            auto* d=reinterpret_cast<U*>(0x18f3550+48*j);
            d[0]=icons[j].Address();
            d[1]=flashes[j].Address();
            d[2]=bars[j].Address();
            d[3]=t.Initial(j);
            d[11]=j%4;
            Byte(0x18f2540+inputs[j])=t.Held(j);
            icons[j].Flag(0x78)=t.Prior();
            if (t.Prior()) stats32::Init(Name(j),"retained");
            icons[j].Flag(0x9d)=j%2;
            icons[j].data[0x98/4]=t.i%3;
            for (auto p:paths) stats32::Init(Field(icons[j].data,p),"old");
            flashes[j].Flag(0x78)=true;
            bars[j].Flag(0x78)=true;
            bars[j].data[0xa4/4]=Bits(.25f);
            bars[j].data[0xac/4]=1234;
        }
        Word(0x18f3770)=t.CostIndex();
        for (U j=0;j<16;++j) {
            Word(0x18f3730+4*j)=labels[j].Address();
            labels[j].Flag(0x78)=t.Prior() && j%4==0;
        }
        for (U k=0;k<6;++k) {
            Word(0x18f3718+4*k)=counts[k].Address();
            counts[k].Flag(0x78)=(t.i+k)%2;
        }
        Text id{};
        stats32::Init(id,t.Name());
        stats32::Init(Field(bp,8),t.Name());
        stats32::Init(Field(bp,0x64),t.Name());
        stats32::Init(Field(bp,0x194),"energy");
        bp[0x18c/4]=Bits(63.f);
        bp[0x2a4/4]=t.Type();
        bp[0x2a8/4]=Bits(.75f);
        bp[0x2ac/4]=Bits(.5f);
        bp[0x2b0/4]=Bits(t.group?t.Duration(0):.6f);
        Byte(P(bp)+0x2c7)=t.Allow();
        bp[0xc8/4]=P(condition);
        bp[0xcc/4]=bp[0xd0/4]=P(condition)+(t.Condition()?32:0);
        unitBp[0x660/4]=Bits(256.f);
        unitBp[0x658/4]=Bits(t.Duration(0));
        unitBp[0x664/4]=Bits(t.Duration(1));
        stats32::Init(Field(extra,8),"other_ability");
        stats32::Init(Field(extra,0x64),"other_ability");
        extra[0x2b0/4]=Bits(4.f);
        orders32::Selection members;
        for (U j=0;j<t.Units();++j) {
            auto& unit=units[j];
            unit.Init(100+j);
            auto* p=unit.data;
            p[0x1c0/4]=P(table);
            p[0x234/4]=t.Block();
            p[0x69c/4]=t.Mask(j);
            stats32::Init(Field(p,0x6a0),j?"other":t.Name());
            p[0x6f4/4]=P(attrs[j]);
            attrs[j][0xa8/4]=t.Mask(j);
            p[0x238/4]=t.Stamp(0);
            p[0x23c/4]=t.Stamp(1);
            for (U row=0;row<3;++row) for (U k=0;k<3;++k) p[0x264/4+3*row+k]=t.Ammo(row,k);
            p[0x248/4]=t.Building()?0x20:0;
            p[0x260/4]=Bits(t.Built());
            Record* next=records[j];
            for (U k=0;k<2;++k) if (k?t.Extra(j):t.HasAbility(j)) {
                auto& a=*next++;
                a.vt=0x1361d10;
                a.bp=P(k?extra:bp);
                a.activation=-1;
                a.cooldown=int(t.Start());
                a.state=t.StateFor(j+k);
                a.enabled=t.EnabledFor(j+k);
                stats32::Init(a.name,"entry");
            }
            p[0x4e8/4]=P(records[j]);
            p[0x4ec/4]=p[0x4f0/4]=P(next);
            members.Append(unit.Address());
        }
        view[0x4c0/4]=t.Focus()?0:~0u;
        view[0x474/4]=t.Tick();
        view[0x47c/4]=Bits(t.Fraction());
        Byte(P(army)+0x18e)=t.Escaped();
        army[0x1ec/4]=t.NoRush();
        U maps[2][3]{};
        for (U j=0;j<2;++j) {
            U address=0x18f33fc+j*12;
            if (t.Has(j)) Word(Call(0x513ee0,{0,P(&id)},{address}))=Bits(t.Value(j));
            if (!t.group) Call(0x8241b0,{address,0,0,0,P(maps[j])});
        }
        if (t.group) {
            if (t.Prior()) Call(0x59ba30,{0x18f33ec},{P(&id)});
            Call(0xbc8ba0,{},{members.Address(),U(t.Keep())});
            for (U j=0;j<6;++j) out.show[j]=counts[j].Flag(0x78);
            for (U j=0;j<2;++j) {
                U root=0x18f33fc+j*12;
                U head=Word(root+4);
                auto read=[&](auto&& self,U node)->void {
                    if (node==head) return;
                    self(self,Word(node));
                    auto& key=*reinterpret_cast<Text*>(node+12);
                    out.maps[j][key.c_str()]=Word(node+40);
                    self(self,Word(node+8));
                };
                read(read,Word(head+4));
                Check(out.maps[j].size()==Word(root+8));
            }
            for (U p=Word(0x18f33f0);p!=Word(0x18f33f4);p+=28)
                out.ids.emplace_back(reinterpret_cast<Text*>(p)->c_str());
        } else {
            // Both map arguments are copied by value. The game destroys those copies.
            Call(0xbca700,{},{members.Address(),P(&id),U(t.Ability()),U(t.Fixed()),
                 maps[0][0],maps[0][1],maps[0][2],maps[1][0],maps[1][1],maps[1][2]});
        }
        out.count=Word(0x18f3770);
        for (int j=0;j<4;++j) out.groups[j]=labels[j*4].Flag(0x78);
        for (int j=0;j<8;++j) {
            auto& s=out.slots[j];
            s.cap=Word(0x18f355c+48*j);
            s.id=Name(j).c_str();
            s.state=icons[j].data[0x98/4];
            s.enabled=icons[j].Flag(0x9d);
            s.visible=icons[j].Flag(0x78);
            s.flash=flashes[j].Flag(0x78);
            s.clock=bars[j].Flag(0x78);
            s.fill=bars[j].data[0xa4/4];
            s.color=bars[j].data[0xac/4];
            for (int k=0;k<4;++k) s.paths[k]=stats32::Take(Field(icons[j].data,paths[k]));
        }
        for (U j=0;j<t.Units();++j) {
            for (auto* a=records[j];P(a)!=units[j].data[0x4ec/4];++a) stats32::Take(a->name);
            stats32::Take(Field(units[j].data,0x6a0));
        }
        for (U offset:{8,0x64}) stats32::Take(Field(extra,offset));
        for (U offset:{8,0x64,0x194}) stats32::Take(Field(bp,offset));
        stats32::Take(id);
        Call(0xbc2c90);
        Check(!vm.Top());
    }
};
} // namespace controllerslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xaacdb0,reinterpret_cast<void*>(controllerslots::Category));
    HookJump(0xb28260,reinterpret_cast<void*>(controllerslots::PrepareTexture));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(controllerslots::Assign));
    HookJump(0xb17f00,reinterpret_cast<void*>(controllerslots::Texture));
    return controllerslots::Run<controllerslots::Original>(argc,argv);
}
