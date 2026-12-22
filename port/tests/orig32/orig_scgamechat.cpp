#include "frontend_scene.h"
#include "gsm_adapter.h"
#include "../scgamechat_fixture.h"

namespace scgamechat {
using frontend32::Word;
using gsmadapter32::B;
using gsmadapter32::Field;
using stats32::Text;
static Text& At(U p) { return *reinterpret_cast<Text*>(p); }
static std::string Read(U p) { auto& text=At(p);return {text.c_str(),text.size}; }
static void __fastcall Send(U channel,const char** text) { Sent(channel&255,*text); }
static void __stdcall Label(U control,const Text* text,U a,U b) {
    Check(!a && !b);
    stats32::Take(At(control+0x7c));
    stats32::Init(At(control+0x7c),text->c_str());
}
static void __fastcall Bottom(U control) { Scroll(Read(control+0x7c)); }

struct Original {
    gsmadapter32::Adapter adapter;
    void Step(Trial t) {
        U s=Call(0xc942f0);
        U world[0x580/4]{};
        Word(P(world)+0x564)=s;
        Word(0x18ca63c)=P(world);
        Word(0x18f60b4)=Field(0x28)=s;
        Word(s+0x1d0)=42;
        gsmgame::PlayerPair pair{0,{}};
        U p=P(&pair.data);
        Word(p+16)=42;
        Call(0x405770,{0,p+64},{P(t.Name()),U(std::strlen(t.Name()))});
        U out[2]{};
        Check(Call(0xadd560,{s+48,0,0,0,P(out)},{P(&pair)})==P(out));

        frontend32::Control edit,label;
        frontend32::Scene scene;
        scene.Reset(true,true);
        edit.Init("editbox_chat");
        label.Init("label_chat_area");
        U e=edit.Address(),l=label.Address();
        stats32::Init(At(e+0x80),t.Text());
        stats32::Init(At(l+0x7c),t.Initial());
        Word(e+0xe8)=4;
        Word(e+0xf8)=2;
        Word(e+0xfc)=7;
        if (t.Edit()) scene.Add(edit);
        if (t.Label()) scene.Add(label);
        Word(0x18f77bc)=t.Scene()?scene.Address():0;
        B(0x18f77c4)=t.Summary();
        Word(0x18f3348)=t.Log()?scene.Address():0;
        stats32::Init(At(0x18f3360),t.Existing());
        auto deliver=[&](U j) {
            auto message=t.Message(j);
            U view[]{0,0,P(message.data()),P(message.data()+message.size())};
            Call(0xaf1020,{},{42,P(view)});
        };
        auto dump=[&] {
            Snapshot(Read(0x18f3360),Read(l+0x7c),Read(e+0x80),
                     Word(e+0xe8),Word(e+0xf8),Word(e+0xfc));
        };
        deliver(0);
        if (t.Marked()) Call(bvser32::Slot(s,19),{0,s});
        deliver(1);
        dump();
        Call(0xad8070,{0,0,0,0,s});
        deliver(2);
        deliver(3);
        dump();
        if (t.Scene()) {
            Call(0xcab970);
            Call(0xcab970);
        }
        dump();
        stats32::Take(At(e+0x80));
        stats32::Take(At(l+0x7c));
        stats32::Take(At(0x18f3360));
        Word(0x18ca63c)=Word(0x18f60b4)=Field(0x28)=Word(0x18f3348)=Word(0x18f77bc)=0;
        B(0x18f77c4)=0;
        Call(bvser32::Slot(s,2),{0,s},{1});
    }
};
} // namespace scgamechat
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xb81330,reinterpret_cast<void*>(scgameowner::Ticks));
    HookJump(0xad8420,reinterpret_cast<void*>(scgamechat::Send));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(scgamechat::Label));
    HookJump(0xb1c280,reinterpret_cast<void*>(scgamechat::Bottom));
    return scgamechat::Run<scgamechat::Original>(argc,argv);
}
