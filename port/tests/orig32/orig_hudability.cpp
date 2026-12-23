#include "user_order.h"
#include "frontend_scene.h"
#include "console.h"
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
    void Lookup(Trial t) {
        struct Blueprint { U prefix[2]{}; reftest::Text id; } bp[5];
        U records[5][0x38/4]{};
        auto* u=units[0].data;
        for (U i=0;i<t.AbilityCount();++i) {
            auto value=t.Blueprint(i);
            bp[i].id.assign(value.data(),value.size());
            records[i][1]=P(bp+i);
        }
        u[0x4e8/4]=P(records);
        u[0x4ec/4]=P(records+t.AbilityCount());
        auto index=[&](U p) { Show(p ? (p-P(records))/0x38 : ~0u); };
        for (int i:{-1,0,1,2,3,4,5,0x7fffffff})
            index(Call(0xab8070,{0,0,0,0,U(i),P(u)}));
        auto value=t.Lookup();
        reftest::Text id;
        id.assign(value.data(),value.size());
        index(Call(0xab80b0,{0,0,0,0,P(u)},{P(&id)}));
        u[0x4e8/4]=u[0x4ec/4]=0;
    }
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
        Result();
    }
    void Order(Trial t) {
        if (ui.Run(t.Setup().c_str())) std::abort();
        Call(0x46f8c0,{},{ui.Get(),P("UIOrdersTable")});
        Call(0x46f450,{0,0x18f3528},{P(ui.wrapper),U(-1)});
        Call(0x426690,{},{ui.Get(),1});
        auto name=t.Action();
        if (t.Button()) {
            U widget[32]{},style[32]{},event[12]{};
            U slot=t.i%8;
            auto* id=new(reinterpret_cast<void*>(0x18f3418u+28*slot)) reftest::Text();
            id->assign(name.data(),name.size());
            widget[0x48/4]=P(style);
            widget[0x50/4]=t.i&1;
            style[0x5c/4]=slot;
            event[0x18/4]=t.Primary()?1:2;
            if (!(Call(0xbceb10,{},{P(widget),P(event),0,0,0,0,0,0,15})&255)) std::abort();
            id->~Text();
        } else {
            // The PC callback takes ownership of the by-value string.
            U s[7]={0,0,0,0,0,0,15};
            Call(0x405770,{0,P(s)},{P(name.data()),U(name.size())});
            Call(0xbc69f0,{},{s[0],s[1],s[2],s[3],s[4],s[5],s[6]});
        }
        Call(0x41f710,{0,0x18f3528});
        Result();
    }
    static U __thiscall LookupKey(const U* rules,const stats32::Text* id) {
        std::printf("lookup[%s] ",id->c_str());
        return rules[1];
    }
    static inline U response=0;
    static void __stdcall Request(const char* text,const char* yes,U cb,const char* no,
                                  U a,U b,U c,U d,U e,U pause) {
        if (a || b || c || d || e || pause!=1 || cb!=0xbce330 || response) std::abort();
        Dialog(text,yes,no);
        response=cb;
    }
    void Controller(Trial t) {
        if (ui.Run(t.ControllerTable().c_str())) std::abort();
        Call(0x46f8c0,{},{ui.Get(),P("UIOrdersTable")});
        Call(0x46f450,{0,0x18f3528},{P(ui.wrapper),~0u});
        Call(0x426690,{},{ui.Get(),1});
        U old=Word(0x18ca654);
        Word(0x18ca654)=P(ui.wrapper);
        U bp[0x300/4]{},vt[40]{},rules[]{P(vt),P(bp)};
        vt[39]=P(reinterpret_cast<void*>(LookupKey));
        view.data[0x30/4]=P(rules);
        stats32::Text arg{};
        auto& id=*reinterpret_cast<stats32::Text*>(bp+0x64/4);
        auto& base=*reinterpret_cast<stats32::Text*>(bp+0x08/4);
        auto& current=*reinterpret_cast<stats32::Text*>(0x18f36d4);
        stats32::Init(id,t.Id().c_str());
        stats32::Init(base,"controller_base_id");
        stats32::Init(current,"previous");
        stats32::Init(arg,t.KeyArgument());
        bp[0x2a4/4]=t.Type();
        Word(0x18f36d0)=0x10;
        response=0;
        Call(0xbc5da0,{0,t.ControllerCommand()},{P(&arg)});
        State(Word(0x18f36d0),current.c_str());
        if (response && t.DoConfirm()) {
            Word(0x18f36d0)=t.OnConfirm(Word(0x18f36d0));
            Call(response);
        }
        if (t.CheckDirect()) {
            Word(0x18f36d0)=t.ControllerCommand();
            Call(0xbc6140);
        }
        stats32::Take(arg);
        stats32::Take(current);
        stats32::Take(base);
        stats32::Take(id);
        view.data[0x30/4]=0;
        Word(0x18ca654)=old;
        Call(0x41f710,{0,0x18f3528});
        Result();
    }
    void Hotkey(Trial t) {
        if (ui.Run("result='-'")) std::abort();
        U bp[0x300/4]{},vt[40]{},rules[]{P(vt),P(bp)};
        vt[39]=P(reinterpret_cast<void*>(LookupKey));
        view.data[0x30/4]=P(rules);
        auto* id=new(bp+0x64/4) reftest::Text();
        auto name=t.Id();
        id->assign(name.data(),name.size());
        bp[0x2a4/4]=t.Type();
        console32::TempArgs args;
        args.Push("UICommandSpecAbil");
        args.Push(t.KeyArgument());
        args.Push("trailing");
        if (t.Detached()) Word(0x18ca63c)=0;
        Call(0xbcf0b0,{},{P(&args)});
        Word(0x18ca63c)=view.Address();
        view.data[0x30/4]=0;
        id->~Text();
        Result();
    }
    void FixedButton(Trial t) {
        if (ui.Run("result='-'")) std::abort();
        constexpr U actions[]={0xbce530,0xbce600,0xbce6f0,0xbce7c0,0xbce890};
        U event[12]{};
        event[0x18/4]=t.Mouse();
        if (!(Call(actions[t.Fixed()],{},{0,P(event),0,0,0,0,0,0,15})&255)) std::abort();
        Result();
    }
    void Result() {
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
    cmd32::RegisterCommand();
    HookJump(0xa3d350,reinterpret_cast<void*>(&hudability::Original::Observe));
    HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
    Call(0x417a30);
    Call(0x420030);
    Call(0x10906f0);
    auto* command=console32::FindCommand("UICommandSpecAbil");
    if (P(command)!=0x18f3774 || command->value!=0xbcf0b0 ||
        std::strcmp(command->help,"UICommandSpecAbil - Called on key bound request to activate an ability."))
        return 3;
    frontend32::localize=hudability::Caption;
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xc88080,reinterpret_cast<void*>(hudability::Original::Request));
    int code=hudability::RunTrials<hudability::Original>(argc,argv);
    Call(0x10bfc20);
    if (console32::FindCommand("UICommandSpecAbil")) return 4;
    console32::FinishCommands();
    return code;
}
