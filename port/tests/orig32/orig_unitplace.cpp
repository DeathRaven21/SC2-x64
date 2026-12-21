#include "statvalues.h"
#include "../unitplace_fixture.h"

namespace placement {
struct Original {
    U data[0x900/4]{};
    U rng[627]{};
    stats32::Text choices[8]{};
    stats32::Text& TextAt(unsigned offset) { return *reinterpret_cast<stats32::Text*>(P(data)+offset); }
    Original() {
        stats32::Init(TextAt(0x40),source);
        stats32::Init(TextAt(0x444),mainMesh);
        for (U i=0;i<8;++i) stats32::Init(choices[i],paths[i]);
    }
    ~Original() {
        stats32::Take(TextAt(0x40));
        stats32::Take(TextAt(0x444));
        for (auto& text:choices) stats32::Take(text);
    }
    void Seed(U seed) { Call(0x411510,{seed,0,P(rng)}); }
    std::string Sample(const Input& input) {
        U p=P(data),c=P(input.center),bounds[4]{};
        data[0xdc/4]=input.x|(U(input.z)<<8);
        std::memcpy(data+0x784/4,input.skirt,sizeof input.skirt);
        data[0x4d8/4]=P(choices);
        data[0x4dc/4]=P(choices+input.count);
        data[0x4e0/4]=P(choices+8);
        Check(Call(0x591b20,{c,P(bounds)},{p})==P(bounds));
        floats::Print(bounds);
        Check(Call(0x591c50,{P(bounds),0,c},{p})==P(bounds));
        floats::Print(bounds);
        U cell=0;
        Check(Call(0x5a7730,{0,p+0xdc,c},{P(&cell)})==P(&cell));
        floats::Print(cell);
        stats32::Text mesh{};
        Check(Call(0x591940,{0,p},{P(&mesh),input.random ? P(rng) : 0u})==P(&mesh));
        floats::Print(rng[624]);
        return stats32::Take(mesh);
    }
};
} // namespace placement

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return placement::Run<placement::Original>(argc>1 ? std::atoi(argv[1]) : 8192);
}
