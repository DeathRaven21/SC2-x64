#include "user_order.h"
#include "script_state.h"
#include "spatial_entities.h"
#include "ref_view.h"
#include "../hudability_fixture.h"

namespace hudability {
using bvser32::Word;
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    script32::State ui;
    U send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db;
    orders32::Unit units[2];
    orders32::Selection selection;
    orders32::View view{db,driver};
    U controller[16]{};
    static void __cdecl Observe(U list) {
        Show(0xc01);
        for (U p=Word(list);p<Word(list+4);p+=4) Show(Word(Word(p)+0x1a8));
    }
    explicit Original(Trial t) : db(t.Source()) {
        Call(0x7f0970,{P(send),P(&manager)});
        driver.Set(t.i+1,0,1);
        controller[0x30/4]=view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(controller);
        if (ui.Run(script)) std::abort();
        for (U i=0;i<t.Selection();++i) {
            units[i].Init(12+i);
            selection.Append(units[i].Address());
        }
        std::memcpy(view.data+0x4cc/4,selection.data,sizeof selection.data);
    }
    ~Original() { Word(0x18ca5d0)=0; }
    void Test(Trial t) {
        U bp[0x300/4]{};
        auto name=t.Id();
        auto* id=new(bp+0x64/4) reftest::Text();
        id->assign(name.data(),name.size());
        bp[0x2a4/4]=t.Type();
        if (t.Button()) {
            U widget[32]{},style[32]{},event[12]{};
            widget[0x48/4]=P(style);
            widget[0x50/4]=P(bp);
            event[0x18/4]=t.Primary()?1:2;
            if (!(Call(0xbceb10,{},{P(widget),P(event),0,0,0,0,0,0,15})&255)) std::abort();
        } else Call(0xbccb70,{0,P(bp)});
        id->~Text();
        if (ui.Top()) std::abort();
        Call(0x46f8c0,{},{ui.Get(),P("result")});
        auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)}));
        if (!text) std::abort();
        std::puts(text);
        Call(0x426690,{},{ui.Get(),1});
    }
};
} // namespace hudability

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    spatial32::Prepare();
    clients::Init();
    Call(0x10671e0);
    HookJump(0xa3d350,reinterpret_cast<void*>(&hudability::Original::Observe));
    return hudability::RunTrials<hudability::Original>(argc,argv);
}
