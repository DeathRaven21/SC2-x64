#include "frontend_scene.h"
#include "gsm_game.h"
#include "../browserjoin_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace browserjoin {
using frontend32::Byte;
using frontend32::Word;
constexpr U owner=0x18f6158;
static U cancel,table[11]{};
static U __cdecl Exit(U fn) { Check(fn==0x10c0850);return 0; }
static std::int64_t __cdecl Ticks() { return 0; }
static void __stdcall Close(U immediate) { Check(!immediate); }
static void __cdecl Reset() { Word(0x18f2088)=0; }
static bool __thiscall NoMap(U) { return false; }
static U __stdcall PlayerName(stats32::Text* out) { stats32::Init(*out,LocalName());return P(out); }
static void __thiscall Toggle(U p,bool checked,bool notify) {
    Check(!checked && notify);
    Byte(p+0x95)=checked;
    Send("clear");
}
static void __thiscall Focus(U p,U on) {
    Check(p==Word(owner+12) && on);
    Word(0x18c98a8)=p;
    Send("focus");
}
static void __thiscall Release(U p) {
    Check(p==Word(owner+12));
    Word(0x18c98a8)=0;
    Send("release");
}
static void __stdcall Dialog(const char* text,const char* label,U cb,U a,U b,U c,U d,U e,U f,U pause) {
    Check(cb==0xc51110 && !a && !b && !c && !d && !e && !f && pause);
    cancel=cb;
    Byte(0x18cae00)=1;
    Prompt(text,label);
}
static void __stdcall Hide(U value) { Check(!value);Byte(0x18cae00)=0;Send("hide"); }
struct Copy { U data[0x1b8/4]; };
static bool __stdcall Join(U user,Copy copy) {
    U p=P(&copy);
    bool result=Submit(reinterpret_cast<stats32::Text*>(user+0x40)->c_str(),Word(p+0x38),
                       Word(user+0x10),Byte(p+0x25),Word(0x18f2088)==Word(0x18f60b4));
    Call(0xa77ab0,{},{p});
    return result;
}
static void Setup() {
    frontend32::Prepare();
    frontend32::localize=Localize;
    Word(0x18f2084)=0xad53c0;
    table[9]=P(reinterpret_cast<void*>(Focus));
    table[10]=P(reinterpret_cast<void*>(Release));
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xefdfec,reinterpret_cast<void*>(Exit));
    HookJump(0xaea910,reinterpret_cast<void*>(Close));
    HookJump(0xaea9c0,reinterpret_cast<void*>(Reset));
    HookJump(0xad95e0,reinterpret_cast<void*>(NoMap));
    HookJump(0xaeaf00,reinterpret_cast<void*>(Join));
    HookJump(0xc4ae70,reinterpret_cast<void*>(PlayerName));
    HookJump(0xb1f4e0,reinterpret_cast<void*>(Toggle));
    HookJump(0xc88080,reinterpret_cast<void*>(Dialog));
    HookJump(0xc87f20,reinterpret_cast<void*>(Hide));
}
struct Original {
    frontend32::Control button,group,edit;
    stats32::Text& Text() { return *reinterpret_cast<stats32::Text*>(edit.Address()+0x80); }
    Original() {
        std::memset(reinterpret_cast<void*>(owner),0,0x2d4);
        Call(0x10931e0);
        Word(0x18c98a8)=Word(0x18f60b4)=cancel=0;
        Byte(0x18cae00)=0;
        if (Busy()) {
            Word(0x18f60b4)=Call(0xad53c0);
            Call(0xaea750,{},{Word(0x18f60b4)});
        }
        Word(edit.Address())=P(table);
        stats32::Init(Text(),"");
        Word(owner+8)=group.Address();
        Word(owner+12)=edit.Address();
        Word(owner+0x268)=Selected();
        Word(owner+0x58)=Tab();
        Word(owner+0x2b0)=37;
        for (U i=0;i<13;++i) {
            Word(owner+0x68+i*0x28)=button.Address();
            Word(owner+0x60+i*0x28)=73;
        }
        if (Exists()) for (bool friends:{false,true}) {
            gsmgame::Record record;
            U p=P(&record);
            Word(p+0x38)=73;
            Byte(p+0x25)=friends?3:8;
            Byte(p+0x17c)=Locked(friends);
            Call(0x405770,{0,p+0x180},{P(Phrase()),U(std::strlen(Phrase()))});
            Call(friends?0xc4e6a0:0xc4e3b0,{0,p});
        }
    }
    ~Original() {
        if (U p=Word(0x18f60b4)) Call(bvser32::Slot(p,2),{0,p},{1});
        Check(!Word(0x18f2088));
        stats32::Take(Text());
        Call(0x10c0850);
    }
    bool KeyEvent(U fn,U key) {
        U event[15]{11};
        event[6]=key;
        return frontend32::Dispatch(fn,edit,event,"synthetic join action");
    }
    void Request() { Check(KeyEvent(0xc517e0,trial%7==2?2:1)); }
    void Input() {
        Check(KeyEvent(0xc52590,9)==bool(group.Flag(0x78)));
        if (!group.Flag(0x78)) return;
        auto* value=Bit(8)?Phrase():"different";
        Call(0x405770,{0,P(&Text())},{P(value),U(std::strlen(value))});
        switch (Way()) {
        case 0: Check(KeyEvent(0xc52220,Key()));break;
        case 1: Check(KeyEvent(0xc52590,27));break;
        case 2: Check(KeyEvent(0xc52520,Key()));break;
        case 3: Check(KeyEvent(0xc52590,9));break;
        case 4: Check(KeyEvent(0xc52590,65));break;
        case 5: Check(KeyEvent(0xc521a0,Key()));break;
        default: Check(KeyEvent(0xc52590,13));break;
        }
    }
    void Finish() {
        if (!cancel) return;
        if (Bit(4)) {
            if (Bit(6)) Byte(0x18cae00)=0;
            Call(cancel);
        } else {
            gsmgame::Record game;
            gsmplayer::Record player;
            Call(0xad8d50,{0,Word(0x18f60b4),0,0,0,Error()},{U(Bit(2)),P(&game),P(&player)});
        }
    }
    void Show() {
        U editPtr=edit.Address();
        State(group.Flag(0x78),Word(0x18c98a8)==editPtr,Word(editPtr+0xf0)>Word(editPtr+0xec),
              Byte(0x18cae00),Word(owner+0x2ac),Word(owner+0x2b0),Word(owner+0x280),Word(owner+0x28c),
              Word(0x18f60b4)!=0,Word(0x18f2088)!=0,Text().c_str());
    }
};
} // namespace browserjoin
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    browserjoin::Setup();
    return browserjoin::Run<browserjoin::Original>(argc,argv);
}