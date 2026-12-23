#include "frontend_scene.h"
#include "save_load_files.h"
#include "../saveloadrows_fixture.h"

namespace saveloadrows {
using frontend32::Byte;
static U __stdcall Suggest(U p,Text* out) {
    Check(p==menu);
    stats32::Init(*out,suggestion);
    return P(out);
}
static U __thiscall Color(const char* key) { Check(!std::strcmp(key,"save_active"));return color; }
static void __stdcall Set(U p,const Text* value,U a,U b) {
    Check(!a && !b);
    Label(reinterpret_cast<Text*>(p+0x58)->c_str(),value->c_str());
}
static void Changed(U p) { Refresh(reinterpret_cast<Text*>(p+0x58)->c_str()); }

struct Original : OriginalServices {
    Original() {
        frontend32::Prepare();
        frontend32::refresh=Changed;
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Set));
        HookJump(0xb27c40,reinterpret_cast<void*>(Color));
        HookJump(0xc8f800,reinterpret_cast<void*>(Suggest));
    }
    void Test() {
        Begin();
        frontend32::Scene scene;
        scene.Reset(true,true);
        frontend32::Control widgets[Count];
        U defs[N][32]{};
        for (int j=0;j<Count;++j) {
            auto& control=widgets[j];
            control.Init(NameAt(j).c_str());
            control.Flag(0x78)=1;
            control.data[0x50/4]=41;
            control.data[0xe8/4]=0xffffffffu;
            if (j<N) {
                defs[j][0x5c/4]=U(j);
                control.data[0x48/4]=P(defs[j]);
                control.data[0x98/4]=U((i+j)%3);
            }
            scene.Add(control);
        }
        Text strings[128]{};
        stats32::Init(strings[0],"previous");
        auto* list=widgets[List].data;
        list[0xc4/4]=P(strings);
        list[0xc8/4]=P(strings+1);
        list[0xcc/4]=P(strings+128);
        list[0xd0/4]=0;
        list[0xd4/4]=3;
        list[0xd8/4]=4;
        Byte(0x18ca540)=Pad();
        Word(menu)=scene.Address();
        Word(menu+4)=LoadMode();
        Word(menu+0x28)=Pad()?widgets[0].Address():0;
        Check((Call(0xc8ff80)&255)==Pad());
        if (Pad()) Call(0xc8ff20,{0,0,0,0,widgets[Selected()].Address()});
        Word(menu+0x2c)=U(First());
        Word(menu+0x30)=17;
        Call(0xc8e200,{},{menu});
        ListState(int(Call(0xc8c360)),int(list[0xd0/4]),int(list[0xd8/4]),int(list[0xd4/4]));
        Check(list[0xc4/4]==P(strings) && list[0xc8/4]<=P(strings+128));
        for (U j=0;P(strings+j)<list[0xc8/4];++j) std::printf(" (%s)",stats32::Take(strings[j]).c_str());
        if (Pad()) {
            Check(!(Call(0xc8ff80)&255));
            Call(0xc8ff20,{0,0,0,0,0});
            Check(!Call(0xc8c330));
            for (int j=0;j<N;++j)
                RowState(widgets[j].Flag(0x78),int(widgets[j].data[0x98/4]),int(widgets[j].data[0x50/4]),
                         widgets[Keys+j].data[0xe8/4]);
            for (int j=3*N;j<Count;++j) if (j!=List) Check(!widgets[j].Flag(0x78));
        }
        Word(menu)=Word(menu+0x28)=0;
    }
};
} // namespace saveloadrows
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return saveloadrows::Run<saveloadrows::Original>(argc,argv);
}
