#include "frontend_scene.h"
#include "user_order.h"
#include "script_state.h"
#include "../commandpreview_fixture.h"

namespace commandpreview {
using frontend32::Word;
using stats32::Text;
static U Bits(float f) { U x;std::memcpy(&x,&f,4);return x; }
static U unitBp[0x960/4]{},soundTable[8]{};
static U __fastcall Blueprint(U) { return P(unitBp); }
static U __thiscall FindAbility(const U* owner,const Text* id) {
    Lookup(id->c_str());
    return owner[1];
}
static U labelAddress;
static std::string caption;
static void __thiscall Play(U self,const Text* name) {
    Check(self==0x18f0c20);
    Sound(name->c_str());
}
static void __stdcall SetText(U label,const Text* text,U script,U truncate) {
    Check(label==labelAddress && !script && !truncate);
    caption=text->c_str();
}
struct Original {
    script32::State vm;
    frontend32::Scene panel;
    frontend32::Control label;
    U view[0x600/4]{},army[0x200/4]{};
    U vt[40]{},rules[2]{P(vt),0},ability[0x300/4]{};
    U unitTable[9]{},weapons[2][0x150/4]{},pointers[2]{};
    orders32::Unit units[2];
    Original() {
        for (U p:{0xb5d550,0x10699c0,0x10699e0}) Call(p);
        HookJump(0xb1b3d0,reinterpret_cast<void*>(SetText));
        Word(0x18f0c20)=P(soundTable);
        soundTable[7]=P(reinterpret_cast<void*>(Play));
        label.Init("label_abil_name");
        labelAddress=label.Address();
        panel.Reset(true,true);
        panel.Add(label);
        vt[39]=P(reinterpret_cast<void*>(FindAbility));
        view[0x30/4]=P(rules);
        view[0x28/4]=P(vm.wrapper);
        Word(0x18f33d0)=panel.Address();
        Word(0x18ca63c)=P(view);
        Word(0x18ca654)=P(vm.wrapper);
        Check(!vm.Run(script));
        Call(0x46f8c0,{},{vm.Get(),P("orders")});
        Call(0x46f450,{0,0x18f3528},{P(vm.wrapper),~0u});
        Call(0x426690,{},{vm.Get(),1});
        stats32::Init(*reinterpret_cast<Text*>(ability+2),"controller_base_id");
        unitTable[8]=P(reinterpret_cast<void*>(Blueprint));
        for (int i=0;i<2;++i) {
            units[i].Init(100+i);
            units[i].data[0x1c0/4]=P(unitTable);
            pointers[i]=P(weapons[i]);
            weapons[i][0x90/4]=Bits(Trial::Cost(i,0));
            weapons[i][0x94/4]=Bits(Trial::Cost(i,1));
            weapons[i][0x134/4]=i?0x100:1;
        }
        unitBp[0x8e4/4]=P(pointers);
    }
    ~Original() {
        Call(0x41f710,{0,0x18f3528});
        stats32::Take(*reinterpret_cast<Text*>(ability+2));
        Word(0x18f33d0)=Word(0x18ca63c)=Word(0x18ca654)=0;
    }
    void Test(Trial t) {
        orders32::Selection selection;
        for (U i=0;i<t.Units();++i) selection.Append(units[i].Address());
        std::memcpy(view+0x4cc/4,selection.data,sizeof selection.data);
        rules[1]=t.Ability()?P(ability):0;
        unitBp[0x8e8/4]=unitBp[0x8ec/4]=P(pointers+t.Weapons());
        auto* first=units[0].data;
        first[0x180/4]=t.Owner()?P(army):0;
        for (int g=0;g<3;++g)
            for (int p=0;p<3;++p) first[0x264/4+g*3+p]=t.Stock(g,p);
        army[0x98/4]=Bits(t.Funds(0));
        army[0x9c/4]=Bits(t.Funds(1));
        caption="previous";
        label.Flag(0x78)=t.Visible();
        Text id{};
        stats32::Init(id,t.Id());
        Call(0xbc64c0,{},{t.Cap(),P(&id)});
        Check(stats32::Take(id)==t.Id() && !vm.Top());
        Report(label.Flag(0x78)!=0,caption);
    }
};
} // namespace commandpreview
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    return commandpreview::Run<commandpreview::Original>(argc,argv);
}
