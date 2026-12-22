#include "frontend_scene.h"
#include "async_network.h"
#include "../boardmenu_fixture.h"

namespace boardmenu {
using frontend32::Word;
using frontend32::Byte;
constexpr U owner=0x18f6460;
static frontend32::Scene *panel,*previous;
static frontend32::Control* controls;
static U exits[2]{};
static int exitCount=0;
static std::string title;
static int __cdecl OnExit(U callback) {
    Check(exitCount<2);exits[exitCount++]=callback;return 0;
}
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return panel->Address();
}
static void __cdecl Shown(U ptr) {
    Check(ptr==previous->Address() && previous->Visible() && previous->Active());
    mainmenu::Transition(true);
}
static void __cdecl Hidden(U ptr) {
    Check(ptr==panel->Address() && !panel->Visible() && panel->Active());
    mainmenu::Transition(false);
}
static void __stdcall Text(U ptr,const stats32::Text* value,U a,U b) {
    Check(!a && !b);
    if (ptr==controls[Title].Address()) title.assign(value->c_str(),value->size);
    else {
        Check(value->size==0);
        if (ptr) Byte(ptr+0x1f0)=1;
    }
}
static void __thiscall SetRadio(U ptr,U value,U notify) {
    Check((value&255)==1 && (notify&255)==1);
    Check(ptr>=controls[FirstButton].Address() && ptr<=controls[FirstButton+2].Address());
    Byte(ptr+0x94)=1;
}
static void __stdcall Listen(U f) { Check(f==0xc58af0);Frame(true,true); }
static void __stdcall Ignore(U f) { Check(f==0xc57c50);Frame(false,false); }
static void __fastcall Play(U object,U,const stats32::Text* arg) {
    Check(object==0x18f0c20);
    Sound(arg->c_str());
}
static void Prepare() {
    frontend32::Prepare();
    asyncnetwork32::Prepare();
    frontend32::registration=[](const char* name,U handler) {
        Check(handler==0xc57930 || handler==0xc57a60);
        mainmenu::Add(name,handler==0xc57a60);
    };
    frontend32::focus=[](U ptr) {
        Check(ptr==controls[Wheel].Address());mainmenu::Service("focus",true);
    };
    frontend32::localize=Lookup;
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
    Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Text));
    HookJump(0xb1f4e0,reinterpret_cast<void*>(SetRadio));
    HookJump(0xb27530,reinterpret_cast<void*>(Listen));
    HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
    HookJump(0xefdfec,reinterpret_cast<void*>(OnExit));
}
struct Original {
    frontend32::Scene board,live;
    frontend32::Control items[Count];
    U vt[8]{};
    Original() {
        panel=&board;
        previous=&live;
        controls=items;
        exitCount=0;
        Byte(owner+0x5e8)=0;
        Call(0x10932d0);
        Call(0x10933c0);
        Check(exitCount==2 && exits[0]==0x10c0880 && exits[1]==0x10c08b0);
        Check(Word(owner+0x10)==1 && !Word(owner+0x30) && !Word(owner+0x5d8));
        for (U j=0;j<360;++j) Check(!Word(owner+0x34+j*4));
        Check(!Call(0xc582e0) && !Byte(0x18f6a98));
        vt[7]=P(reinterpret_cast<void*>(Play));
        Word(0x18f0c20)=P(vt);
        Byte(0x18ca540)=trial.Controller();
        Byte(0x18f253c)=1;
        Byte(0x18f6ab8)=0;
        title.clear();
        board.Reset(trial.i&1,trial.i&2);
        live.Reset(false,true);
        for (int j=0;j<Count;++j) {
            items[j].Init(names[j].c_str());
            if (trial.Has(j)) (j==Wheel?live:board).Add(items[j]);
        }
        Word(0x18f6ab4)=live.Address();
        Check(Call(0xc582e0)==live.Address());
        items[Wheel].Flag(0x94)=1;
        Call(0xc582d0,{items[Wheel].Address()});
        Check(!items[Wheel].Flag(0x94));
    }
    ~Original() {
        Word(0x18f0c20)=Word(0x18f6ab4)=0;
        Call(trial.i%2?exits[1]:0xc58360);
        Call(exits[0]);
        Check(!asyncnetwork32::liveEvents && !asyncnetwork32::schedule.pending);
    }
    void Init() { Call(0xc56100,{},{owner}); }
    void Rows() {
        for (int r=0;r<36;++r) for (int c=0;c<10;++c) {
            int index=slots[r][c];
            U expected=index && trial.Has(index)?items[index].Address():0;
            Check(Word(owner+0x34+(10*r+c)*4)==expected);
            if (expected && c>0 && c<9) Check(Byte(expected+0x1f0));
        }
    }
    void Show() {
        U flags=Byte(owner+0x18)|Byte(owner+0x5e7)<<1|Byte(owner+0x5e8)<<2|
                Byte(owner+0x5e4)<<3|Byte(owner+0x5e5)<<4|Byte(owner+0x5e6)<<5|
                board.Visible()<<6|live.Visible()<<7|Byte(0x18f253c)<<8|Byte(0x18f6ab8)<<9;
        U buttons=0;
        for (int i=0;i<3;++i) buttons|=items[FirstButton+i].Flag(0x94)<<i;
        State(Word(owner+4),Word(owner+8),Word(owner+12),Word(owner+20),Word(owner+28),
              Word(owner+32),Word(owner+36),Word(owner+40),Word(owner+44),flags,buttons,title);
    }
    void PrepareScroll() {
        Word(owner+4)=trial.First();Word(owner+8)=trial.Selected();Word(owner+20)=trial.Max();Word(owner+12)=4;
    }
    void Analog(int axis,int y,int trigger) {
        U event[15]{};
        event[10]=axis;event[11]=U(y)<<16;event[13]=trigger;
        Check(frontend32::Dispatch(0xc57930,items[Title],event,"a long ignored argument"));
    }
    void Button(int type,int button) {
        U event[15]{U(type)};event[14]=button;
        Check(frontend32::Dispatch(0xc57a60,items[Title],event,""));
    }
    void Scroll(bool up) { Call(up?0xc57860:0xc57880,{owner}); }
    void Select(int category,bool refresh) { Call(0xc57530,{U(category),owner},{U(refresh)}); }
    void SetOption(int type,int option,bool refresh) { Call(0xc576a0+type*0x30,{U(option),owner},{U(refresh)}); }
    void Step(int direction) { Call(direction<0?0xc57730:0xc577e0,{owner}); }
    void Refresh() { Call(0xc574e0,{0,0,0,0,0,owner}); }
    void Filter() { Call(0xc578c0,{0,0,0,0,0,owner}); }
    void Update() { Call(0xc57c50); }
    void Pump() { asyncnetwork32::Pump(); }
    void Close() { Call(0xc572c0,{0,0,0,0,0,owner}); }
    void Stop() { Call(0xc57280);Check(!Byte(owner+0x5e6)); }
};
} // namespace boardmenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    boardmenu::Prepare();
    return boardmenu::Run<boardmenu::Original>(argc,argv);
}