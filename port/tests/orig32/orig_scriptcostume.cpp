#include "fresh_script.h"
#include "../scriptcostume_fixture.h"

namespace scriptcostume {
static void Play(U sim,const Trial& d) {
    float pos[]={d.x,d.z};
    Call(0x80b6f0,{0,Word(Word(sim+0x938))},{P(pos)});
    Run(d.create);
    U unit=Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{0})-8;
    for (auto* action:d.actions) {
        Run(action);
        Show(Word(unit+0x834)!=0);
        U m=Word(unit+0x840);
        Show(m!=0);
        if (!m) continue;
        Show(Call(0x7b0180,{0,m}));
        Show(Word(m+0x38));
        for (U off:{4,20}) {
            U p=Word(m+off+4),end=Word(m+off+8);
            Show((end-p)/4);
            for (;p!=end;p+=4) {
                auto& id=*reinterpret_cast<reftest::Text*>(Word(p)+8);
                std::printf("[%s]",reftest::Data(id));
            }
        }
    }
}
} // namespace scriptcostume

int main(int argc,char** argv) {
    return freshscript::Cases<scriptcostume::Trial>(argc,argv,
        {0x1068a60,0x1068a80,0x1068aa0,0x1068ad0,0x1068b10,0x1068b30,0x1068b50,
         0x1068b80,0x1068bc0,0x1068be0,0x106a2d0,0x106a2e0,0x107a100,0xb661b0,
         0x107c080,0x107c090,0x107c0a0,0x81e2b0,0x81ec70,0x81f320,0x81f5f0,
         0x81f750,0x81f8a0,0x81f990,0x81fab0,0x81fbd0,0x81fcf0,0x820a50,0x820b60},
         scriptcostume::Play);
}
