#include "user_list.h"
#include "../userfire_fixture.h"

namespace userlist {
struct Commands : Original {
    void Test(U i) {
        Fire f{i};
        for (U j=0;j<3;++j) {
            U p=units[j].Address();
            Byte(p+0x15d)=f.Dead(j);
            Word(p+0x244)=f.Script(j);
            Word(p+0x668)=f.Caps(j);
            Word(p+0x66c)=f.Toggle(j);
            Word(p+0x670)=U(f.State(j));
        }
        Check(!ui.Run(f.Probe().c_str()));
        Submit(fireScript);
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    userlist::Prepare({0x106b8e0,0x106b900,0x108df20,0x108df30,0x108df40,0x108df50,0x108df60,0x108df70});
    return userlist::Run<userlist::Commands>(argc,argv);
}
