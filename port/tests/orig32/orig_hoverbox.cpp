#include "frontend_scene.h"
#include "blueprint.h"
#include "../hoverbox_fixture.h"

namespace hoverbox {
using frontend32::Word;
using frontend32::Byte;
static frontend32::Scene scene;
static U wrapper,env[3];
static Input current;
static U __cdecl Current() { return wrapper; }
static bool __cdecl Read(const char* path,U* value) {
    Script(path);
    Check(value && value[0]==wrapper);
    std::copy_n(value,3,env);
    std::printf(" R%d",current.Script());
    return current.Script();
}
static void __thiscall List(void*,const char* root,const char* wildcard,U recurse,U out) {
    Path(root,wildcard,recurse!=0);
    for (const auto& name:current.Files()) {
        stats32::Text value{};
        stats32::Init(value,name.c_str());
        Call(0x414940,{out},{P(&value)});
        stats32::Take(value);
    }
}
static U __stdcall Load(const char* alias,const char* name) {
    Alias(alias);
    Alias(name);
    std::printf(" L");
    return scene.Address();
}
static void __stdcall Remove(const char* alias) { Alias(alias);std::printf(" X"); }
static void __cdecl Show(U p) { Check(p==scene.Address());std::printf(" S"); }
static void __cdecl Hide(U p) { Check(p==scene.Address());std::printf(" H"); }

struct Original {
    script32::State vm;
    U view[0x564/4]{},disk[23]{},ops[7]{},files=P(ops);
    std::vector<std::string> keys=Names();
    std::array<frontend32::Control,160> items{};
    Original() {
        wrapper=P(vm.wrapper);
        Word(0x18ca63c)=P(view);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x18ca488)=P(disk);
        disk[22]=P(&files);
        ops[6]=P(reinterpret_cast<void*>(List));
        for (U i=0;i<keys.size();++i) items[i].Init(keys[i].c_str());
    }
    void Item(U p) {
        U index=p?1+(p-items[0].Address())/sizeof(items[0]):0;
        if (p) Check(index<=keys.size() && items[index-1].Address()==p);
        std::printf("%02x",index);
    }
    void Test(Input t) {
        current=t;
        scene.Reset(t.Visible(),t.Active());
        for (U i=0;i<keys.size();++i) if (t.Include(i)) scene.Add(items[i]);
        Byte(0x18ca540)=t.Controller();
        std::memset(reinterpret_cast<void*>(0x18f50a0),0,0x2bc);
        Check(Call(0xc19e70)==0x18f50a0);
        Check(!Word(0x18f50a0) && !Byte(0x18f50a4) && Byte(0x18f50a5) && !Word(0x18f50a8));
        Call(0xc1bda0,{0,1});
        Check(!Byte(0x18f50a4));
        Call(0x40f270,{0x18f2574});
        Call(0xc1a040);
        Check(Word(0x18f50a0)==scene.Address() && Word(0x18f50a8)==wrapper);
        Check(!std::memcmp(env,reinterpret_cast<void*>(0x18f50a8),sizeof env));
        auto& prefix=*reinterpret_cast<stats32::Text*>(0x18f5340);
        std::printf(" %s ",prefix.c_str());
        for (U i=0;i<6;++i) {
            for (U j=0;j<24;++j) if (j!=17) Item(Word(0x18f50bc+0x60*i+4*j));
        }
        for (U p=0x18f52fc;p<0x18f5340;p+=4) Item(Word(p));
        for (U p=Word(0x18f2578);p<Word(0x18f257c);p+=28)
            std::printf(" q%s",reinterpret_cast<stats32::Text*>(p)->c_str());
        Call(0x40f410,{0,0,0,0,0x18f2574});
        Byte(0x18f50a5)=t.Allowed();
        for (U i=0;i<4;++i) {
            Byte(P(view)+0x560)=t.Hidden(i);
            Call(0xc1bda0,{0,U(t.Request(i))});
            Trace(scene.Visible(),Byte(0x18f50a4),Byte(0x18f50a5));
        }
        Call(0xc1ae00);
        Check(!Word(0x18f50a0));
        Call(0xc19f80);
        Check(!prefix.size && prefix.capacity==15 && !Word(0x18f50a8) && !vm.Top());
    }
};
} // namespace hoverbox

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0x47b920,reinterpret_cast<void*>(blueprint32::Once));
    HookJump(0xac1100,reinterpret_cast<void*>(hoverbox::Current));
    HookJump(0x503090,reinterpret_cast<void*>(hoverbox::Read));
    HookJump(0xb26ad0,reinterpret_cast<void*>(hoverbox::Load));
    HookJump(0xb26c20,reinterpret_cast<void*>(hoverbox::Remove));
    return hoverbox::Run<hoverbox::Original>(argc,argv);
}
