#include "frontend_scene.h"
#include "../researchtabs_fixture.h"

namespace researchtabs {
using bvser32::Word;
using frontend32::Byte;
using frontend32::Check;
static auto& String(U addr) { return *reinterpret_cast<stats32::Text*>(addr); }
static std::string labelText;
static void __stdcall Label(U target,const stats32::Text* value,U wrap,U lines) {
    Check(target && !wrap && !lines);
    labelText.assign(value->c_str(),value->size);
}
static void __stdcall Image(const char* name) { Texture(name); }
static void __stdcall Refresh(U forced) {
    Check(!forced);
    Rebuild(String(0x18f4630).c_str());
}
static void __stdcall ButtonTexture(U) {}
static U __fastcall Event(U item,U,U* e) {
    Send(int(Word(item+0x50)),int(*e));
    return 1;
}
struct Original {
    frontend32::Control choices[count],group,label,image;
    frontend32::Scene layer;
    U defs[count+1][39]{},children[count]{};
    explicit Original(int i) {
        layer.Reset(true,true);
        group.Init("rg_unit_type");
        layer.Add(group);
        label.Init("label_unit_type");
        if (!(i&4)) layer.Add(label);
        const U root=group.Address();
        for (unsigned k=0;k<count;++k) {
            choices[k].Init(options[k]);
            U p=children[k]=choices[k].Address();
            Word(p+0x40)=root;
            Word(p+0x54)=9;
            Word(p+0x50)=k;
            Word(p+0x48)=Word(p+0x7c)=P(defs[k]);
            defs[k][23]=k;
            Byte(p+0x9d)=1;
        }
        Word(root+0x48)=Word(root+0x7c)=P(defs[count]);
        Word(root+0x54)=5;
        Word(root+0x28)=P(children);
        Word(root+0x2c)=Word(root+0x30)=P(children+count);
        Word(root+0x80)=U(i%3-1);
        Word(0x18f458c)=layer.Address();
        Byte(0x18ca540)=i&1;
        Word(0x18f46e8)=(i&2)?0:image.Address();
        stats32::Init(String(0x18f4614),(i&8)?"EXTENDED_USER_FACTION":"UEF");
        stats32::Init(String(0x18f4630),"LAND");
        stats32::Init(String(0x18f464c),"DIRECT_PANEL_JUMP");
        labelText.clear();
    }
    ~Original() {
        for (auto a:{0x18f4614,0x18f4630,0x18f464c}) stats32::Take(String(a));
    }
    void Select(const char* tab) {
        U s[7]{};
        stats32::Init(String(P(s)),tab);
        Call(0xc008f0,{},{s[0],s[1],s[2],s[3],s[4],s[5],s[6]});
    }
    void Command(const char* tab) {
        U e[16]{};
        std::printf("cmd%d ",frontend32::Dispatch(0xc02720,group,e,tab));
    }
    void State(bool force) {
        U mask=0;
        for (auto& c:choices) mask=mask*2+c.Flag(0x95);
        stats32::Text result{};
        Check(Call(0xc00840,{},{P(&result),U(force)})==P(&result));
        auto* faction=reinterpret_cast<const char*>(Call(0xbf8080));
        auto* category=reinterpret_cast<const char*>(Call(0xbf80a0));
        Dump(faction,category,stats32::Take(result),labelText.c_str(),
             int(Word(group.Address()+0x80)),mask);
    }
};
}
int main(int argc,char** argv) {
    using namespace researchtabs;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    HookJump(0xbfb400,reinterpret_cast<void*>(Refresh));
    HookJump(0xbfff80,reinterpret_cast<void*>(Tip));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xb1f380,reinterpret_cast<void*>(ButtonTexture));
    return Run<Original>(argc,argv);
}
