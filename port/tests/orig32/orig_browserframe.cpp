#include "frontend_scene.h"
#include "gsm_game.h"
#include "../browserframe_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace browserframe {
using frontend32::Word;
using frontend32::Byte;
constexpr U owner=0x18f6158;
static frontend32::Control* items;
static U player[0x360/4]{},input[11]{},inputOwner=P(input);
static std::string gamer;
static void __cdecl Mods() { Send("mods"); }
static U __cdecl Catalog() { return 0x18f95a0; }
static void __stdcall Load(U p,U single,U dlc) { Check(p==0x18f95a0 && !single);Send("load",dlc); }
static void __stdcall Refresh(U self) { Check(self==owner);Send("refresh"); }
static void __cdecl Clear() { Send("clear"); }
static void __thiscall QueryTerm(const stats32::Text* text,U self) {
    Check(self==P(player));Locate(text->c_str());
}
static void __thiscall Begin(U self,U callback,U kind,U filter,U password,U dlc) {
    Check(self==P(player) && callback==(kind==1?0xc4e850:0xc4e840));
    Find(kind,filter,password,dlc);
}
static void __stdcall Listen(U cb) { Check(cb==0xc4e080);Send("frame",1); }
static void __stdcall Unlisten(U cb) { Check(cb==0xc4e080);Send("frame"); }
static void __cdecl Stop() { Send("stop"); }
static U __cdecl Lan() { return P(player); }
static void __thiscall StopLan(U self) { Check(self==P(player));Send("lan"); }
static void __thiscall Release(U self) {
    Check(self==P(&inputOwner) || self==items[SearchBox].Address());
    Send("release");
}
static void __cdecl Shown(U scene) { Check(scene==Word(owner));Send("show"); }
static void __cdecl Hidden(U scene) { Check(scene==Word(owner));Send("hide"); }
static void __stdcall Close(U value) { Check(!value);Send("close"); }
static void __stdcall Skirmish(U mode,U show) { Check(mode==1 && show);Send("skirmish"); }
static void __cdecl Reset() { Send("reset"); }
static void __stdcall Dialog(const char* text,const char* label,U a,U b,U c,U d,U e,U f,U g,U pause) {
    Check(!a && !b && !c && !d && !e && !f && !g && pause==1);Prompt(text,label);
}
static U __thiscall NameText(char** result) {
    *result=static_cast<char*>(std::malloc(11));
    std::strcpy(*result,"local user");
    return P(result);
}
static void __stdcall Write(U p,const stats32::Text* value,U a,U b) {
    Check(p==items[Tag].Address() && !a && b==1);
    gamer=value->c_str();
}
__attribute__((naked)) static void User() {
    asm volatile("movl $19,(%esi);movl $0,4(%esi);movl %esi,%eax;ret");
}
static U __fastcall HasAvatar(U* w,U* h,U self,U,U low,U high) {
    Check(self==P(player) && low==19 && !high);
    *w=*h=0;
    Send("avatar");
    return Bit(7);
}
static void __stdcall Apply(U p,U,U,U,U,U) { Check(p==items[Avatar].Address());Send("apply"); }
static void __thiscall Toggle(U p,bool checked,bool notify) {
    Check(notify);
    Byte(p+0x95)=checked;
    Send(p==items[Server].Address()?"server":"row",checked);
}
static U __thiscall Event(U p,U* e) {
    Check(p==items[Region].Address() || p==items[Password].Address());
    bool value=Byte(p+0x84);
    Check(e[0]==(value?21u:23u));
    Send(p==items[Region].Address()?"region":"password",value);
    return 0;
}
static std::int64_t __cdecl Ticks() { return 0; }
static U __cdecl Exit(U fn) { Check(fn==0x10c0850);return 0; }
static void __cdecl NoOp() {}
static void __cdecl Card() { Send("card"); }
static void __thiscall Main(U self,U visible) { Check(self==0x18f6ae8);Send("main",visible); }
static void __thiscall Focus(U p,U visible) {
    Check(p==items[SearchBox].Address() && visible);
    Word(0x18c98a8)=p;
    Send("focus");
}
static void Setup() {
    frontend32::Prepare();
    frontend32::localize=Localize;
    Word(0x18f207c)=P(player);
    Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
    input[9]=P(reinterpret_cast<void*>(Focus));
    input[10]=P(reinterpret_cast<void*>(Release));
    Word(0x18c98a8)=P(&inputOwner);
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xefdfec,reinterpret_cast<void*>(Exit));
    HookJump(0xc4c5e0,reinterpret_cast<void*>(Mods));
    HookJump(0xaff250,reinterpret_cast<void*>(Catalog));
    HookJump(0xac1c80,reinterpret_cast<void*>(Load));
    HookJump(0xc4fee0,reinterpret_cast<void*>(Refresh));
    HookJump(0xb03260,reinterpret_cast<void*>(Clear));
    HookJump(0xb03510,reinterpret_cast<void*>(QueryTerm));
    HookJump(0xb03960,reinterpret_cast<void*>(Begin));
    HookJump(0xb27530,reinterpret_cast<void*>(Listen));
    HookJump(0xb275d0,reinterpret_cast<void*>(Unlisten));
    HookJump(0xb03c40,reinterpret_cast<void*>(Stop));
    HookJump(0xae5570,reinterpret_cast<void*>(Lan));
    HookJump(0xaf6a30,reinterpret_cast<void*>(StopLan));
    HookJump(0xc87f20,reinterpret_cast<void*>(Close));
    HookJump(0xc6f290,reinterpret_cast<void*>(Skirmish));
    HookJump(0xc4b180,reinterpret_cast<void*>(Reset));
    HookJump(0xc88080,reinterpret_cast<void*>(Dialog));
    HookJump(0xb02e40,reinterpret_cast<void*>(NameText));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Write));
    HookJump(0xb031f0,reinterpret_cast<void*>(User));
    HookJump(0xb06390,reinterpret_cast<void*>(HasAvatar));
    HookJump(0xb18110,reinterpret_cast<void*>(Apply));
    HookJump(0xb1f4e0,reinterpret_cast<void*>(Toggle));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xb10f60,reinterpret_cast<void*>(NoOp));
    HookJump(0xc4ea00,reinterpret_cast<void*>(NoOp));
    HookJump(0xb03e40,reinterpret_cast<void*>(Card));
    HookJump(0xc59130,reinterpret_cast<void*>(Main));
}
struct Original {
    frontend32::Scene scene;
    frontend32::Control controls[Count];
    frontend32::Control group;
    U definition[27]{};
    U records[5][0x114/4]{};
    stats32::Text& Field(U index,U offset) {
        return *reinterpret_cast<stats32::Text*>(P(records[index])+offset);
    }
    U Mapped(const char* key) {
        reftest::Text text;
        text.assign(key,std::strlen(key));
        return Call(0x7632d0,{0,P(&text)},{owner+0x2c8});
    }
    void Publish() {
        gsmgame::Record game;
        Call(0xc4e3b0,{0,P(&game)});
        Call(0xc4e6a0,{0,P(&game)});
    }
    Original() {
        Word(0x18c98a8)=P(&inputOwner);
        items=controls;
        gamer.clear();
        scene.Reset(Bit(2),Bit(3));
        for (U i=0;i<Count;++i) {
            items[i].Init(names[i]);
            items[i].Flag(0x78)=1;
            scene.Add(items[i]);
        }
        Word(controls[SearchBox].Address())=P(input);
        stats32::Init(*reinterpret_cast<stats32::Text*>(controls[SearchBox].Address()+0x80),SearchValue());
        std::memset(reinterpret_cast<void*>(owner),0,0x2d4);
        Call(0x10931e0);
        Word(0x18f95a4)=P(records);
        Word(0x18f95a8)=P(records)+Maps()*0x114;
        for (U i=0;i<Maps();++i) {
            stats32::Init(Field(i,0),MapID(i).c_str());
            stats32::Init(Field(i,0x70),Name(i).c_str());
        }
        Byte(0x18ca540)=Controller();
        Byte(0x18f60e3)=Bit(5);
        Byte(P(player)+0x359)=Bit(6);
        Word(owner)=scene.Address();
        Byte(owner+0x26c)=1;
        Word(owner+0x5c)=Filter();
        Byte(owner+0x274)=Bit(4);
        Word(owner+0x58)=Tab();
        Word(owner+0x268)=Selected();
        Word(owner+0x2ac)=1;
        Word(owner+0x2b0)=40;
        Call(0x405770,{0,owner+0x2c},{P(Query()),U(std::strlen(Query()))});
        for (U i=0;i<13;++i) Word(owner+0x68+0x28*i)=items[Row].Address();
        Call(0x405770,{0,Mapped("old")},{P("remove"),6});
        Publish();
    }
    ~Original() {
        stats32::Take(*reinterpret_cast<stats32::Text*>(controls[SearchBox].Address()+0x80));
        Call(0x10c0850);
        for (U i=0;i<Maps();++i) {
            stats32::Take(Field(i,0));
            stats32::Take(Field(i,0x70));
        }
        Word(0x18f95a4)=Word(0x18f95a8)=0;
    }
    void Open() {
        Call(Mode()==1?0xc4e040:0xc4e060);
        if (!Controller() && Bit(6) && Mode()==2) TagName(gamer.c_str());
    }
    void Close() { Call(0xc4db10,{0,owner},{0}); }
    void Search() { Call(0xc4e8b0,{},{owner}); }
    void Update() {
        Word(owner+0x58)=Tab();
        Word(owner+0x268)=Selected();
        Word(owner+0x2ac)=Status();
        Word(owner+0x2b0)=Reason();
        Publish();
        Byte(owner+0x2c4)=Bit(10);
        Byte(owner+0x2c5)=Bit(11);
        Call(0xc4e080);
    }
    void StartInput() {
        Word(owner+0x48)=7;
        Word(owner+8)=group.Address();
        group.Flag(0x78)=1;
        Word(items[Row].Address()+0x48)=P(definition);
        definition[23]=SourceIndex();
        for (U i=0;i<13;++i) Word(owner+0x84+0x28*i)=U(Index(i));
    }
    void HideInput() { group.Flag(0x78)=0; }
    bool Action(U action,U key,const char* argument) {
        constexpr U handlers[]{0xc516f0,0xc51760,0xc517e0,0xc51850,0xc518b0,0xc51910,0xc51a70,
            0xc51c00,0xc51d90,0xc51eb0,0xc51f40,0xc51fe0,0xc52080,0xc52120,0xc521a0,
            0xc52220,0xc522a0,0xc523a0,0xc52520,0xc52590,0xc52660};
        U event[15]{11};
        event[6]=key;
        auto& item=items[action==16?Password:action==17?Region:action==20?SearchBox:Row];
        return frontend32::Dispatch(handlers[action],item,event,argument);
    }
    void List() {
        U ascending=0;
        for (U i=0;i<4;++i) if (Byte(owner+0x290+i)) ascending|=1u<<i;
        auto* query=reinterpret_cast<stats32::Text*>(owner+0x2c);
        ListState(Word(owner+0x48),Word(owner+0x58),Word(owner+0x294),Word(owner+0x298),ascending,
                  Word(owner+0x268),Word(owner+0x5c),Byte(owner+0x274),items[Mark].Flag(0x78),
                  items[Lock].Flag(0x78),query->c_str());
    }
    void Show() {
        U flags=items[Mark].Flag(0x78)|(items[Lock].Flag(0x78)<<1)|
                (items[Region].Flag(0x84)<<2)|(items[Password].Flag(0x84)<<3);
        U count=Word(owner+0x2d0);
        Frame(scene.Visible(),Word(owner+0x54),Word(owner+0x58),Word(owner+0x268),
              Byte(owner+0x2c4)|(Byte(owner+0x2c5)<<1),flags,Word(owner+0x2ac),Word(owner+0x2b0),
              count,Word(owner+0x280),Word(owner+0x28c));
        for (U i=0;i<count;++i) {
            U ptr=Mapped(Controller()?"old":MapID(i).c_str());
            std::printf(" <%s>",reinterpret_cast<stats32::Text*>(ptr)->c_str());
        }
        Check(Word(owner+0x2d0)==count);
    }
};
} // namespace browserframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    browserframe::Setup();
    return browserframe::Run<browserframe::Original>(argc,argv);
}