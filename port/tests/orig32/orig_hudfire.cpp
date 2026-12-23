#include "user_list.h"
#include "frontend_scene.h"
#include "../hudfire_fixture.h"

namespace userlist {
// Keep the real button setter and read its four strings. Neither drawing
// the button nor enqueueing a device texture is needed for this comparison.
static void __cdecl Ignore() {}

struct FireProbe : Original {
    frontend32::Scene scene;
    frontend32::Control group,button;
    FireProbe() {
        scene.Reset(true,true);
        group.Init("g_firemode");
        button.Init("orders_firemode");
        scene.Add(group);
        scene.Add(button);
        Word(0x18f33d0)=scene.Address();
    }
    ~FireProbe() { Word(0x18f33d0)=0; }
    void Test(U i) {
        FireCase trial{i};
        orders32::Selection members;
        Session(true);
        for (U j=0;j<trial.Count();++j) {
            U p=units[j].Address();
            Byte(p+0x15d)=trial.Dead(j);
            Word(p+0x668)=trial.Caps(j);
            Word(p+0x670)=U(trial.State(j));
            members.Append(p);
        }
        std::memcpy(view.data+0x4cc/4,members.data,sizeof members.data);
        group.Flag(0x78)=1;
        auto* paths=reinterpret_cast<stats32::Text*>(button.data+0xa0/4);
        for (U k=0;k<4;++k) stats32::Init(paths[k],"");
        if (trial.NoView()) Word(0x18ca63c)=0;
        switch (trial.Action()) {
        case 0: Call(0xbcbe20,{},{members.Address()});break;
        case 1: Call(0xbcbc80,{},{trial.Mode()});break;
        case 2:
            if (trial.ViaLua()) {
                Check(!ui.Run(cycleScript) && !ui.Top());
            } else Call(0xbcba90);
            break;
        }
        Word(0x18ca63c)=view.Address();
        trial.Report(group.Flag(0x78),stats32::Take(paths[0]),stats32::Take(paths[1]),
                     stats32::Take(paths[2]),stats32::Take(paths[3]));
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    userlist::Prepare({0x106b8e0,0x106b900,0x1090720});
    using bvser32::Word;
    userlist::Check(Word(0x1528298)==0x18f3784 && Word(0x18f3798)==0xbcf160 &&
        !std::strcmp(reinterpret_cast<const char*>(Word(0x18f3788)),"UISetNextSelectionFireMode") &&
        !std::strcmp(reinterpret_cast<const char*>(Word(0x18f3790)),userlist::cycleHelp));
    HookJump(0xb28260,reinterpret_cast<void*>(userlist::Ignore));
    HookJump(0xb10000,reinterpret_cast<void*>(userlist::Ignore));
    return userlist::Run<userlist::FireProbe>(argc,argv);
}
