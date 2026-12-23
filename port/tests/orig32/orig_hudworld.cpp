#include "frontend_scene.h"
#include "../hudworld_fixture.h"

namespace hudworld {
using frontend32::Word;
using frontend32::Byte;
constexpr U layer=0x18f3aa8;
static U cleanup;
static int __cdecl RegisterCleanup(U address) { cleanup=address;return 0; }
template<U N> static void __stdcall Activated(U state) { Switch(N,state); }
static void Prepare() {
    bvser32::Redirect();
    HookJump(0xefdfec,reinterpret_cast<void*>(RegisterCleanup));
    HookJump(0xbd0ad0,reinterpret_cast<void*>(Activated<0>));
    HookJump(0xbfa7c0,reinterpret_cast<void*>(Activated<1>));
    HookJump(0xc08d10,reinterpret_cast<void*>(Activated<2>));
    HookJump(0xbed5a0,reinterpret_cast<void*>(Activated<3>));
    HookJump(0xbe1d00,reinterpret_cast<void*>(Activated<4>));
}
struct Original {
    Trial t;
    frontend32::Control items[3];
    frontend32::Scene panel;
    explicit Original(Trial trial):t(trial) {
        cleanup=0;
        Call(0x1090a90);
        Check(cleanup==0x10bfcf0 && Word(layer)==0x13aa754 && !Byte(layer+0x7d));
        Check(!Word(layer+0x88) && !Word(layer+0xa0) && Word(layer+0xa4)==15);
        Check(Word(layer+0xa8)==0xbf800000 && !Byte(layer+0xac));
        Check(!(Call(0xbdf9a0)&255));
        Call(0xbdf990,{U(t.Loaded())});
        Check((Call(0xbdf9a0)&255)==t.Loaded());
        panel.Reset(false,true);
        for (U i=0;i<t.Count();++i) panel.Add(items[i]);
    }
    void CheckExit() {
        Byte(0x18f3314)=t.CampaignSummary();
        Byte(0x18f77c4)=t.MultiplayerSummary();
        Byte(0x18f60e0)=t.Changed();
        Byte(0x18ca5e6)=t.Pending();
        Word(0x18ca630)=t.Phase();
        Check((Call(0xbdfa10)&255)==t.CampaignSummary() && (Call(0xbdfa20)&255)==t.MultiplayerSummary());
        unsigned data[128]{};
        Call(0xbdfa70,{},{P(data)});
        Call(0xbdfa40,{},{U(t.Reason())});
        std::printf(" exit %u%u %u",Byte(0x18f60e0),Byte(0x18ca5e6),Word(0x18ca630));
    }
    void Start() { Call(0xbe0920); }
    void Scenes() {
        unsigned view[600]{};
        Word(0x18f3b28)=t.Attached()?P(view):0;
        Word(0x18ca548)=t.Current()?items[t.Current()-1].Address():0;
        std::printf(" focus");
        for (auto handler:{0xbe0c70u,0xbe0cb0u}) {
            Byte(P(view)+0x8e2)=0;
            Call(handler,{},{t.HasScene()?panel.Address():0});
            std::printf(" %u",Byte(P(view)+0x8e2));
        }
        Word(0x18f3b28)=Word(0x18ca548)=0;
    }
    void Show(U index,bool button,bool enabled,bool tips) {
        auto& item=items[index];
        Word(item.Address()+0x54)=button?7:9;
        item.Flag(0x9d)=enabled;
        Call(0xbdf9b0,{U(tips)});
        U event[16]{};
        bool result=frontend32::Dispatch(0xbe0950,item,event,t.Key(index).c_str());
        U id=0;
        for (U i=0;i<3;++i) if (Word(layer+0x88)==items[i].Address()) id=i+1;
        Tip(result,id,reinterpret_cast<stats32::Text*>(layer+0x8c)->c_str(),
            *reinterpret_cast<float*>(layer+0xa8));
    }
    ~Original() {
        if (t.n&1) Call(cleanup);
        else Check(Call(0xbdfb60,{0,layer},{0})==layer);
        Check(!Word(layer+0xa0) && Word(layer+0xa4)==15);
    }
};
} // namespace hudworld

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    hudworld::Prepare();
    return hudworld::Run<hudworld::Original>(argc,argv);
}
