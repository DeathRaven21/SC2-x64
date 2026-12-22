#include "template_selection.h"
#include "blueprint.h"
#include "../templatelua_fixture.h"

namespace templategen {
struct OriginalLua : Original {
    OriginalLua() {
        W(0x193d3d0)=1; // CRT SSE2 integer conversion
        for (U f:{0x1066560,0x108b490,0x108b4a0,0x108b4b0,0x108b4c0}) Call(f);
        for (U p=W(0x1528298);p;p=W(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(W(p+4)),reinterpret_cast<char*>(W(p+8)),
                                     reinterpret_cast<char*>(W(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
    }
    void Eval(const std::string& script) {
        blueprint32::Run(ui,script);
        std::printf(" [%s] ",blueprint32::Result(ui).c_str());
    }
    void Duplicates() {
        Check(!Call(0xa460e0));
        Show();
        Check(!Call(0xa469b0));
        Show();
    }
};
} // namespace templategen
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=templategen::LuaTests<templategen::OriginalLua>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
