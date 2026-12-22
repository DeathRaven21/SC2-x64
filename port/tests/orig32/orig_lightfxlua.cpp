#include "game_light_fx.h"
#include "../lightfxlua_fixture.h"

namespace gamelightfx {
struct OriginalVM:Original {
    OriginalVM() {
        Begin();
        Call(0x1066540);
        Call(0x1066560);
        Check(!Word(0x1528288) && !Word(0x1528298));
        Check(Call(0xc98270)==0x18f7444 && Call(0xc98370)==0x18f74dc);
        U p=Word(0x1528288);
        Check(p==0x18f74dc && Word(p+16)==0x18f7444 && !Word(0x18f7454));
        for (;p;p=Word(p+16)) {
            Check(!Word(p+24));
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        }
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Check(!Word(0x1528298));
    }
    ~OriginalVM() { End(); }
};
} // namespace gamelightfx
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gamelightfx::Environment environment;
    return gamelightfx::Commands<gamelightfx::OriginalVM>(argc,argv);
}
