#include "frontend_scene.h"
#include "user_order.h"
#include "script_state.h"
#include "../commandshortcut_fixture.h"

namespace shortcut {
using bvser32::Word;
using stats32::Text;
static frontend32::Control* controls;
static std::string caption;
static U visiblePage;
static void __stdcall Label(U id,const Text* text,U script,U trim) {
    Check(id==controls[8].Address() && !script && !trim);
    caption=text->c_str();
}
static void __cdecl Open(U page) { Check(visiblePage==page);Show(true); }
static void __cdecl Close(U page) { Check(visiblePage==page);Show(false); }
static void RefreshButton(U address) {
    for (U k=0;k<4;++k) if (controls[k].Address()==address) {
        Refresh(k,controls[k].Flag(0x9d));
        return;
    }
    std::abort();
}
static U __fastcall Attributes(U owner) { return Word(owner-0x1c0+0x6f4); }
struct Original {
    script32::State vm;
    frontend32::Control elements[11];
    frontend32::Scene panel;
    U table[18]{},view[0x600/4]{},attrs[3][0xb0/4]{};
    U definition[6]{P("fade_out"),20,0,5,0,0},anim[7]{},entry[1]{P(anim)};
    orders32::Unit units[3];
    Original() {
        controls=elements;
        visiblePage=panel.Address();
        for (int k=0;k<11;++k) elements[k].Init(names[k]);
        frontend32::refresh=RefreshButton;
        HookJump(0xb10000,reinterpret_cast<void*>(frontend32::Refresh));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Close));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Open));
        Word(0x18ca63c)=P(view);
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18f33d4)=panel.Address();
        table[17]=P(reinterpret_cast<void*>(Attributes));
        for (U j=0;j<3;++j) {
            units[j].Init(100+j);
            units[j].data[0x1c0/4]=P(table);
            units[j].data[0x6f4/4]=P(attrs[j]);
        }
        Check(!vm.Run(script));
        Call(0x46f8c0,{},{vm.Get(),P("orders")});
        Call(0x46f450,{0,0x18f3528},{P(vm.wrapper),~0u});
        Call(0x426690,{},{vm.Get(),1});
        Check(Call(0xb0f130,{P(anim),P(definition)},{panel.Address()})==P(anim));
    }
    ~Original() {
        Call(0xb0f160,{P(anim)});
        Call(0x41f710,{0,0x18f3528});
        Word(0x18ca66c)=Word(0x18ca770)=Word(0x18ca63c)=Word(0x18ca654)=Word(0x18f33d4)=0;
    }
    void Test(Trial t) {
        panel.Reset(t.Visible(),t.Active());
        panel.data[6]=P(entry);
        panel.data[7]=P(entry+U(t.Fade()));
        anim[2]=3;
        anim[4]=0x3f800000;
        anim[6]=0;
        for (int k=0;k<11;++k) {
            panel.Add(elements[k]);
            elements[k].Flag(0x78)=t.Shown(k);
            elements[k].Flag(0x9d)=t.Enabled(k);
        }
        orders32::Selection selection;
        for (U j=0;j<t.Selection();++j) {
            attrs[j][0xa8/4]=t.Caps(j);
            selection.Append(units[j].Address());
        }
        std::memcpy(view+0x4cc/4,selection.data,sizeof selection.data);
        caption="previous";
        Text order{};
        stats32::Init(order,t.Order());
        auto ready=Call(0xbcdb50,{},{t.Slot(),P(&order)})&255;
        Check(stats32::Take(order)==t.Order() && !vm.Top());
        for (auto& e:elements) ElementState(e.Flag(0x78),e.Flag(0x9d));
        State(ready,panel.Visible(),caption,anim[6]!=0);
        if (anim[6]) {
            Check(anim[6]==0xbce2e0 && !anim[2] && !anim[4]);
            Call(anim[6]);
        }
        ElementState(panel.Visible(),panel.Active());
    }
};
} // namespace shortcut
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    return shortcut::Run<shortcut::Original>(argc,argv);
}
