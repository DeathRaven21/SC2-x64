#include "blueprint.h"
#include "../armyrelation_fixture.h"

namespace armyrelation {
using bvser32::Word;
struct Original {
    U view[0x500/4]{},army[4][0x2c0/4]{},masks[4][3]{},slots[4]{};
    script32::State script;
    Original() {
        Word(0x18ca63c)=P(view);
        view[0x408/4]=P(slots);
        view[0x40c/4]=P(slots+4);
        for (U a=0;a<4;++a) {
            slots[a]=P(army[a]);
            auto& text=*reinterpret_cast<stats32::Text*>(army[a]+1);
            text.size=U(std::strlen(names[a]));
            if (text.size<16) {
                text.capacity=15;
                std::memcpy(text.small,names[a],text.size+1);
            } else {
                text.capacity=text.size;
                text.heap=const_cast<char*>(names[a]);
            }
            for (U k=0;k<3;++k) {
                U p=P(&masks[a][k]);
                army[a][(0xe0+0x20*k)/4]=p;
                army[a][(0xe4+0x20*k)/4]=p+4;
            }
        }
        Call(0x500e80,{0x1528294,0,0,0,0,P(script.wrapper)});
    }
    ~Original() { Word(0x18ca63c)=0; }
    void Lookup(const std::string& source) {
        blueprint32::Run(script,source);
        U value[5]{};
        blueprint32::Get(P(script.wrapper),value,"sample");
        U p=Call(0xaae260,{},{value[0],value[1],value[2],value[3],value[4]});
        U id=0;
        for (U a=0;a<4;++a) if (p==slots[a]) id=a+1;
        Check(!p || id);
        std::printf("%u\n",id);
    }
    void Test(const Trial& q) {
        Word(0x18ca63c)=q.Active() ? P(view) : 0;
        for (U a=0;a<4;++a) {
            army[a][0]=q.Id(a);
            for (U k=0;k<3;++k) masks[a][k]=q.Mask(a,k);
        }
        blueprint32::Run(script,probe);
        std::puts(blueprint32::Result(script).c_str());
    }
};
} // namespace armyrelation
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    for (unsigned f:{0x1066560,0x108e090,0x108e0a0,0x108e0b0}) Call(f);
    return armyrelation::Run<armyrelation::Original>(argc,argv);
}
