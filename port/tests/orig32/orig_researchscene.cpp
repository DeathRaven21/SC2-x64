#include "frontend_scene.h"
#include "blueprint.h"
#include "../researchscene_fixture.h"

namespace researchscene {
using bvser32::Word;
using frontend32::Byte;
static auto& String(U p) { return *reinterpret_cast<stats32::Text*>(p); }
static U wrapper,handlers[9],bound,dropped,mainScene,tooltip,source;
static std::vector<std::string> queued;
static U secondaryScene,category,input[32];
static std::string points;
static U __cdecl Current() { return wrapper; }
static bool __cdecl Read(const char* path,U* env) {
    if (!std::strcmp(path,"/lua/user/ResearchBuffAccess.lua")) {
        Check(!env);return true;
    }
    bool definitions=!std::strcmp(path,"/lua/sim/Research.lua");
    Check(definitions || !std::strcmp(path,"/lua/ui/game/research/research_layout.lua"));
    U value[5]{};
    blueprint32::Get(wrapper,value,definitions?"definitions":"layouts");
    Call(0x426620,{0,P(env)},{P(value)});
    blueprint32::Release(value);
    return true;
}
static U __stdcall AddScene(const char* alias,const char* path) {
    Load(alias,path);
    return !std::strcmp(alias,"research")?mainScene:tooltip;
}
static void __stdcall DropScene(const char* alias) { Remove(alias); }
static void __cdecl Hidden(U scene) { Hide(scene==secondaryScene?2:scene==tooltip); }
static void __cdecl Shown(U scene) { Show(scene==secondaryScene?2:scene==tooltip); }
static U __thiscall Keyboard(void*) { return P(input); }
static void SetFocus(U element) {
    Check(element==category || element==0x18f3aa8);
    Focus(element==category);
}
static void __cdecl Disable() { Gesture(false); }
static void __cdecl Enable() { Gesture(true); }
extern "C" __attribute__((used)) void __cdecl ResearchMap(U visible) { Map(visible!=0); }
static __attribute__((naked)) void HudMap() {
    asm volatile("movzbl %al,%eax;pushl %eax;call _ResearchMap;addl $4,%esp;ret");
}
static void __stdcall NoUnits(U,U mask) { Check(mask==0x100); }
static void __stdcall SetLabel(U target,const stats32::Text* value,U wrap,U lines) {
    Check(target && !wrap && !lines);
    points.assign(value->c_str(),value->size);
}
static void __stdcall SetImage(const char* path) { Image(path); }
static void __stdcall Build(U forced) { Check(!forced);Rebuild(); }
static void Bind(const char* name,U method) {
    constexpr U expected[]{0xc02380,0xc02440,0xc025e0,0xc02720,0xc027e0,0xc02910,0xc02980,0xc029f0,0xc02a90};
    U i=bound++;
    Check(i<9 && !std::strcmp(name,actions[i]) && method==expected[i]);
    handlers[i]=method;
}
static void __fastcall Drop(U,const char* name) {
    constexpr U order[]{1,2,0,3,4,5,6,7,8};
    Check(dropped<9);
    auto index=order[dropped++];
    Check(!std::strcmp(name,actions[index]) && handlers[index]);
    handlers[index]=0;
}
static void __stdcall Queue(const stats32::Text* text) { queued.emplace_back(text->c_str()); }
static void __cdecl Refresh() {}
static void __stdcall Rollover(U node) { Check(node==source);Over(); }
struct Client {
    script32::State ui;
    frontend32::Scene tree,tip,secondary;
    frontend32::Control widget[6];
    U keyboard[1]{},slots[15]{};
    frontend32::Control frame,bg,land,group;
    U session[0x580/4]{},army[0x300/4]{},owner=P(army),def[31]{},radio[31]{};
    Plan p;
    explicit Client(Plan plan):p(plan) {
        wrapper=P(ui.wrapper);
        Check(!ui.Run(script,"@scene") && !ui.Run(p.Change().c_str(),"@case"));
        Call(0xbf8260);
        Word(0x18ca63c)=P(session);
        session[0x408/4]=P(&owner);
        session[0x4c0/4]=p.Army()?0:~0u;
        Byte(0x18ca540)=p.Controller();
        Word(0x18ca66c)=reinterpret_cast<U>(Hidden);
        stats32::Init(String(0x18f250c),p.Locale());
        Word(0x18ca770)=reinterpret_cast<U>(Shown);
        Word(0x18ca5d0)=P(keyboard);
        keyboard[0]=P(slots);
        slots[14]=reinterpret_cast<U>(Keyboard);
        input[0x5c/4]=0;
        Byte(0x18f253c)=0;
        secondary.Reset(p.SecondaryActive(),p.Active());
        secondaryScene=secondary.Address();
        Word(0x18f50a0)=p.Secondary()?secondaryScene:0;
        Byte(0x18f50a4)=p.SecondaryActive();
        Byte(0x18f50a5)=1;
        points.clear();
        army[0x188/4]=p.Faction();
        tree.Reset(p.Visible(),p.Active());
        for (unsigned i=0;i<6;++i) {
            widget[i].Init(names[i]);
            tree.Add(widget[i]);
        }
        category=widget[0].Address();
        tip.Reset(p.Visible(),p.Active());
        mainScene=tree.Address();
        tooltip=tip.Address();
        frame.Init("grid_frame");tree.Add(frame);
        bg.Init("bg");tree.Add(bg);
        land.Init("rb_land");
        source=land.Address();
        def[23]=7;
        Word(source+0x48)=Word(source+0x7c)=P(def);
        Word(source+0x54)=9;
        Word(group.Address()+0x48)=Word(group.Address()+0x7c)=P(radio);
        Word(group.Address()+0x54)=5;
        Word(group.Address()+0x80)=~0u;
        if (p.Radio()) Word(source+0x40)=group.Address();
        if (p.Button()) tree.Add(land);
        queued.clear();
        bound=dropped=0;
    }
    void Initialize() {
        Call(0xbf88b0);
        Check(Word(0x18f458c)==mainScene && (p.Controller() || Word(0x18f4590)==tooltip));
        Check(Word(0x18f46e4)==frame.Address() && Word(0x18f46e8)==bg.Address());
        Check(!Byte(0x18f4708) && !Byte(0x18f4709) && Byte(0x18f470a));
        Check(Word(0x18f4594)==wrapper && Word(0x18f45e4)==wrapper);
        Output(!tree.Visible(),!p.Controller()&&!tip.Visible(),bound,army[0x2b0/4]==0xc02b30,
               land.Flag(0x95),int(Word(group.Address()+0x80)),String(0x18f4630).c_str(),
               String(0x18f4614).c_str(),int(Word(0x18f4668)),queued);
    }
    bool Dispatch(int index,int key,int type,int button) {
        U event[16]{};
        event[0]=type;event[6]=key;event[14]=button;
        return frontend32::Dispatch(handlers[index],land,event,"long action argument");
    }
    void Ready(float value) {
        std::memcpy(army+0xa0/4,&value,sizeof value);
        Call(0xbfaa30);
    }
    void Request(bool value,bool hidden,bool locked,bool open) {
        Byte(P(session)+0x560)=hidden;
        Call(0xbf81c0,{U(locked)});
        if (open) Call(0xbfaeb0);
        else Call(0xbfa7c0,{},{U(value)});
        State(tree.Visible(),!p.Controller() && tip.Visible(),Byte(0x18f4588),
              Byte(P(input)+0x5c),Byte(0x18f253c),Byte(0x18f50a4),Byte(0x18f50a5),
              secondary.Visible(),String(0x18f4614).c_str(),points);
    }
    void Shutdown() {
        Call(0xbfa710);
        Check(dropped==9 && !Word(0x18f458c) && !Word(0x18f4700) && !Byte(0x18f470c));
        Word(0x18ca63c)=Word(0x18ca66c)=Word(0x18f4590)=0;
        Word(0x18ca770)=Word(0x18ca5d0)=Word(0x18f50a0)=0;
        Call(0xbf8530);
        stats32::Take(String(0x18f250c));
        Check(!ui.Top());
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    Call(0x1065f10);
    using namespace researchscene;
    frontend32::registration=Bind;
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0x503090,reinterpret_cast<void*>(Read));
    HookJump(0xb27830,reinterpret_cast<void*>(frontend32::Resolve));
    HookJump(0xb26ad0,reinterpret_cast<void*>(AddScene));
    HookJump(0xb26c20,reinterpret_cast<void*>(DropScene));
    HookJump(0xb27110,reinterpret_cast<void*>(frontend32::Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(Drop));
    HookJump(0x414940,reinterpret_cast<void*>(Queue));
    HookJump(0xb1f590,reinterpret_cast<void*>(Refresh));
    HookJump(0xbfea90,reinterpret_cast<void*>(Rollover));
    frontend32::focus=SetFocus;
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0xc28290,reinterpret_cast<void*>(Disable));
    HookJump(0xc283f0,reinterpret_cast<void*>(Enable));
    HookJump(0xbe3f00,reinterpret_cast<void*>(HudMap));
    HookJump(0x534de0,reinterpret_cast<void*>(NoUnits));
    HookJump(0xa3c9b0,reinterpret_cast<void*>(EndCommand));
    HookJump(0xbf2ee0,reinterpret_cast<void*>(HideObjective));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb17f00,reinterpret_cast<void*>(SetImage));
    HookJump(0xbfde40,reinterpret_cast<void*>(Prices));
    HookJump(0xbfb400,reinterpret_cast<void*>(Build));
    HookJump(0xbfff80,reinterpret_cast<void*>(Tooltip));
    int result=Execute<Client>(argc,argv);
    Call(0x109b920);
    return result;
}
