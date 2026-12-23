#include "user_order.h"
#include "frontend_scene.h"
#include "script_state.h"
#include "../commandtip_fixture.h"

namespace commandtip {
using bvser32::Word;
using frontend32::Byte;
using Value=stats32::Text;
static U Bits(float n) { U u;std::memcpy(&u,&n,4);return u; }
static U bp[0x960/4]{};
static U __fastcall Blueprint(U) { return P(bp); }
static U __fastcall Launcher(U u) { return Word(u+0x1a8)&1; }
static U __thiscall LookupAbility(const U* rules,const void*) { return rules[1]; }
static U __fastcall ColorLookup(const char* key) { return Shortage(key); }
static Value& Label(frontend32::Control& c) { return *reinterpret_cast<Value*>(c.data+0x7c/4); }
static void __stdcall Assign(frontend32::Control* c,const Value* value,U,U) {
    stats32::Take(Label(*c));
    stats32::Init(Label(*c),value->c_str());
}
struct Player {
    script32::State vm;
    frontend32::Control items[Count];
    frontend32::Scene panel;
    orders32::Unit units[4];
    U view[0x600/4]{},army[0x220/4]{},armies[1]{P(army)};
    U vt[40]{},rules[2]{P(vt),0},table[9]{};
    U weapons[2][0x150/4]{},pointers[2]{P(weapons),P(weapons[1])};
    U ability[0x380/4]{},records[2][14]{};
    U sender[32]{},style[32]{};
    Player() {
        for (U p:{0xb5d550,0x10699c0,0x10699e0}) Call(p);
        if (vm.Run(script)) std::abort();
        auto save=[&](const char* name,U dest) {
            Call(0x46f8c0,{},{vm.Get(),P(name)});
            Call(0x46f450,{0,dest},{P(vm.wrapper),~0u});
            Call(0x426690,{},{vm.Get(),1});
        };
        save("orders",0x18f3528);
        save("keys",0x18f353c);
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18ca63c)=P(view);
        panel.Reset(true,true);
        for (int i=0;i<Count;++i) {
            items[i].Init(names[i]);
            panel.Add(items[i]);
            Label(items[i]).capacity=15;
            if (i<8) Word(i<4?0x18f33dc+i*4:0x18f36f4+(i-4)*4)=items[i].Address();
        }
        vt[39]=P(reinterpret_cast<void*>(LookupAbility));
        table[8]=P(reinterpret_cast<void*>(Blueprint));
        view[0x30/4]=P(rules);
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+1);
        rules[1]=P(ability);
        sender[0x48/4]=P(style);
        records[0][1]=P(ability);
        bp[0x8e4/4]=P(pointers);
        bp[0x8e8/4]=bp[0x8ec/4]=P(pointers+2);
        weapons[0][0x134/4]=1;
        weapons[1][0x134/4]=0x100;
    }
    ~Player() {
        for (auto& item:items) stats32::Take(Label(item));
        Call(0x41f710,{0,0x18f353c});
        Call(0x41f710,{0,0x18f3528});
        Word(0x18ca654)=Word(0x18ca63c)=Word(0x18f33d0)=0;
    }
    void Apply(Trial t) {
        orders32::Selection members;
        for (int i=0;i<t.Units();++i) {
            auto& u=units[i];
            u.Init(100+2*i+t.Launcher(i));
            u.data[0x1c0/4]=P(table);
            u.data[0x4e8/4]=P(records);
            u.data[0x4ec/4]=P(records+1);
            Byte(u.Address()+0x1fc)=t.Other(i);
            members.Append(u.Address());
        }
        std::memcpy(view+0x4cc/4,members.data,sizeof members.data);
        Word(0x18f33d0)=t.Gate()==1?0:panel.Address();
        Byte(0x18f33d8)=t.Gate()!=2;
        view[0x4c0/4]=t.Gate()==3?~0u:0u;
        army[0x98/4]=Bits(t.Stored(1));
        army[0x9c/4]=Bits(t.Stored(0));
        for (int i=0;i<Count;++i) {
            auto& c=items[i];
            c.Flag(0x78)=(t.i+i)%2;
            c.data[0x4c/4]=100+i*3;
            c.data[0xe8/4]=0xabcd0000u+i;
            stats32::Take(Label(c));
            stats32::Init(Label(c),"prior");
        }
        for (int i=0;i<4;++i) {
            Word(0x18f3704+4*i)=U(t.Stock(i));
            Byte(0x18f3714+i)=i==0;
        }
        bp[0x660/4]=Bits(t.Cost(1));
        for (int i=0;i<2;++i) {
            weapons[i][0x90/4]=Bits(t.Cost(1+i));
            weapons[i][0x94/4]=Bits(t.Cost(i));
        }
        style[0x5c/4]=t.Slot();
        sender[0x50/4]=t.Ability()?P(ability):t.i&1;
        ability[0x18c/4]=Bits(t.Cost(2));
        ability[0x2a4/4]=U(t.Toggle());
        records[0][4]=U(t.Active());
        auto string=[this](U off)->Value& { return *reinterpret_cast<Value*>(ability+off/4); };
        stats32::Init(string(8),t.Id());
        stats32::Init(string(0x194),t.Source());
        stats32::Init(string(0x33c),t.Title());
        stats32::Init(string(0x358),t.ActiveTitle());
        auto& cmd=*reinterpret_cast<Value*>(0x18f3418+t.Slot()*28);
        stats32::Init(cmd,t.Command());
        Value arg{};
        stats32::Init(arg,t.Action());
        U a[7];
        std::memcpy(a,&arg,sizeof a);
        auto control=t.Gate()==0?0:P(sender);
        if (t.i%3==0) {
            U event[16]{};
            if ((Call(0xbcec10,{},{control,P(event),a[0],a[1],a[2],a[3],a[4],a[5],a[6]})&255)!=1)
                std::abort();
        } else Call(0xbccce0,{0,control},{a[0],a[1],a[2],a[3],a[4],a[5],a[6]});
        stats32::Take(cmd);
        for (U off:{8,0x194,0x33c,0x358}) stats32::Take(string(off));
        if (vm.Top()) std::abort();
    }
    int Flags() const {
        int mask=0;
        for (int i=0;i<4;++i) mask|=Byte(0x18f3714+i)<<i;
        return mask;
    }
    int Visible(int i) { return items[i].Flag(0x78); }
    int Order(int i) { return int(items[i].data[0x4c/4]); }
    U Color(int i) { return items[i].data[0xe8/4]; }
    const char* Text(int i) { return Label(items[i]).c_str(); }
};
} // namespace commandtip
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(commandtip::Assign));
    HookJump(0xb27c40,reinterpret_cast<void*>(commandtip::ColorLookup));
    HookJump(0xaacdb0,reinterpret_cast<void*>(commandtip::Launcher));
    return commandtip::Run<commandtip::Player>(argc>1?std::atoi(argv[1]):4096);
}
