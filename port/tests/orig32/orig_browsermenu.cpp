#include "frontend_scene.h"
#include "../browsermenu_fixture.h"

namespace browsermenu {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f6158;
static frontend32::Control* items;
static frontend32::Scene* scene;
static std::string labels[3];
static U __stdcall Load(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return scene->Address();
}
static void Bind(const char* name,U handler) {
    constexpr U callbacks[]{0xc516f0,0xc51760,0xc517e0,0xc51850,0xc518b0,0xc51910,0xc51a70,
        0xc51c00,0xc51d90,0xc51eb0,0xc51f40,0xc51fe0,0xc52080,0xc52120,0xc521a0,0xc52220,
        0xc522a0,0xc523a0,0xc52520,0xc52590,0xc52660};
    U id=0;
    while (id<21 && callbacks[id]!=handler) ++id;
    Check(id<21);
    mainmenu::Add(name,id);
}
static void __cdecl Hide(U p) { Check(p==scene->Address());mainmenu::Transition(false); }
static void __stdcall Write(U p,const stats32::Text* text,U a,U b) {
    Check(!a && !b);
    U i=p==items[Connect].Address()?0:p==items[Cancel].Address()?1:2;
    Check(p==items[Connect+i].Address());
    labels[i].assign(text->c_str(),text->size);
}
static void __thiscall Toggle(U p,bool value,bool notify) {
    Check(p==items[Search].Address());
    Byte(p+0x95)=value;
    Select(value,notify);
}
static void __stdcall RefreshRows(U p) { Check(p==self);ScrollTo(int(Word(p+0x48))); }
struct Original {
    frontend32::Scene menu;
    frontend32::Control nodes[Size];
    Original() {
        scene=&menu;
        items=nodes;
        menu.Reset(Visible(),Active());
        std::memset(reinterpret_cast<void*>(self),0,0x2d4);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(&Hide));
        Byte(0x18ca540)=Controller();
        for (U i=0;i<Size;++i) if (Include(i)) {
            items[i].Init(Name(i).c_str());
            items[i].Flag(0x78)=1;
            menu.Add(items[i]);
        }
        items[Search].Flag(0x95)=Checked();
        Word(self+0x4c)=Maximum();
        Word(self+0x50)=FriendMaximum();
        Word(self+0x2ac)=17;
        Word(self+0x2b0)=29;
        for (auto& s:labels) s.clear();
    }
    void Initialize() {
        Call(0xc4d1e0,{0,self});
        if (Controller()) {
            Check(!Byte(self+0x26c) && !Word(self) && Word(self+0x2ac)==17 && Word(self+0x2b0)==29);
            return;
        }
        Check(Byte(self+0x26c) && !Word(self+0x2ac) && !Word(self+0x2b0) && Word(self)==menu.Address());
        for (U i=0;i<count;++i)
            Check(Word(self+0x68+(i/7)*0x28+4*(i%7))==(Include(i)?items[i].Address():0));
        for (U i=0;i<3;++i) Check(Word(self+4+4*i)==items[Bar+i].Address());
        for (U i=0;i<4;++i) Check(Word(self+0x29c+4*i)==items[NameArrow+i].Address());
        U bar=items[Bar].Address();
        Check(Word(self+0x270)==items[Online].Address() && Byte(bar+0xc0));
        Check(Word(bar+0xd4)==0xc51630 && Word(bar+0xd8)==0xc51670 && Word(bar+0xdc)==0xc516c0);
        Label(labels[0].c_str());Label(labels[1].c_str());
    }
    void SetTab(U tab) {
        Word(self+0x58)=tab;
        Call(0xc4ea00,{0,self});
        Label(labels[2].c_str());
        Flags(menu.Visible(),items[Online].Flag(0x78),items[Friend].Flag(0x78),items[Game].Flag(0x78),
              items[Refresh].Flag(0x78),items[Search].Flag(0x95));
    }
    void Scroll(U kind,float value) {
        U bar=items[Bar].Address();
        Call(Word(bar+0xd4+4*kind),{},{0,0,Bits(value)});
        Call(0xc51080,{self});
        float range[4];
        std::memcpy(range,reinterpret_cast<void*>(bar+0xc4),sizeof range);
        Range(range[0],range[1],range[2],range[3]);
    }
    void Shutdown() {
        Call(0xc4da00);
        Check(!Byte(self+0x26c));
        Word(0x18ca66c)=0;
    }
};
void Redirect() {
    frontend32::Prepare();
    frontend32::registration=Bind;
    frontend32::localize=Localize;
    HookJump(0xb26ad0,reinterpret_cast<void*>(Load));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Write));
    HookJump(0xb1f4e0,reinterpret_cast<void*>(Toggle));
    HookJump(0xc4fee0,reinterpret_cast<void*>(RefreshRows));
}
} // namespace browsermenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    browsermenu::Redirect();
    return browsermenu::Run<browsermenu::Original>(argc,argv);
}