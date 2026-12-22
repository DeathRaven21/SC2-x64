#include "user_order.h"
#include "frontend_scene.h"
#include "script_state.h"
#include "../hudattack_fixture.h"

namespace hudattack {
using bvser32::Word;
using frontend32::Byte;
static void __cdecl Ignore() {}
static U __fastcall Launcher(U unit) { return Word(unit+0x1a8)&1; }

struct Player {
    script32::State vm;
    frontend32::Scene panel;
    frontend32::Control button;
    orders32::Unit units[4];
    stats32::Text* paths=reinterpret_cast<stats32::Text*>(button.data+0xa0/4);
    Player() {
        Word(0x18f33d0)=panel.Address();
        button.Init("orders_attack");
        for (U i=0;i<4;++i) stats32::Init(paths[i],"");
        std::string lua="return {unitcannon_fire={bitmapId='"+std::string(bitmap)+"'}}";
        if (script32::Load(vm.Get(),lua.c_str(),"@orders") ||
            Call(0xececf0,{},{vm.Get(),0,1,0})) std::abort();
        U ref[]{P(vm.wrapper),1};
        Call(0x4269b0,{0,0,0,0,0x18f3528,P(ref)});
        Call(0x426690,{},{vm.Get(),1});
    }
    ~Player() {
        Call(0x422870,{0,0x18f3528});
        for (U j=0;j<4;++j) stats32::Take(paths[j]);
        Word(0x18f33d0)=0;
    }
    void Select(const Frame& f) {
        orders32::Selection members;
        panel.Reset(true,true);
        if (f.present) panel.Add(button);
        for (U j=0;j<4;++j) {
            stats32::Take(paths[j]);
            stats32::Init(paths[j],"untouched");
        }
        Byte(0x18f36f0)=f.wasActive;
        for (U j=0;j<f.count;++j) {
            units[j].Init(100+2*j+U(f.Launcher(j)));
            Byte(units[j].Address()+0x1fc)=f.Other(j);
            members.Append(units[j].Address());
        }
        Call(0xbc4370,{},{members.Address()});
        if (vm.Top()) std::abort();
    }
    bool Active() const { return Byte(0x18f36f0); }
    std::string Path(U j) const { return paths[j].c_str(); }
};
} // namespace hudattack
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    script32::Runtime runtime;
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xaacdb0,reinterpret_cast<void*>(hudattack::Launcher));
    HookJump(0xb28260,reinterpret_cast<void*>(hudattack::Ignore));
    HookJump(0xb10000,reinterpret_cast<void*>(hudattack::Ignore));
    return hudattack::Run<hudattack::Player>(argc>1?std::atoi(argv[1]):2560);
}
