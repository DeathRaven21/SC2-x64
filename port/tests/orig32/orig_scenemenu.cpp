#include "bdf.h"
#include "spatial_entities.h"
#include "vector_unwind.h"
#include "../scenemenu_fixture.h"

namespace scenemenu {
using vector32::Read;
struct Widget { U data[32]{}; };
struct Original {
    Case c;
    U scene[17]{},menu;
    std::vector<Widget> widgets;
    std::vector<U> layers;
    Original(File& file,Case trial):c(trial),widgets(c.Count()) {
        U data=scene[0]=P(file.Data(0));
        for (U i=0;i<c.Count();++i) {
            U p=P(&widgets[i]);
            layers.push_back(p);
            if (i<c.Groups()) Call(0xb115c0,{},{p,Read(data+20)+108*i,P(scene),3,0});
            else if (i<c.Groups()+c.Buttons())
                Call(0xb115c0,{},{p,Read(data+60)+136*(i-c.Groups()),P(scene),7,0});
            else {
                U def=Read(data+140);
                menu=Call(0xb1d9f0,{P(scene),0,0,0,p,def});
                Check(menu==p && Read(menu)==0x13a52dc && Read(menu+84)==18 && Read(menu+124)==def);
                Check(Call(0xb1d990,{menu})==menu+36);
                constexpr U read[]={0xb1d9a0,0xb1d9e0,0xb1d9b0,0xb1d9c0,0xb1d9d0};
                for (U j=0;j<5;++j) Check(Call(read[j],{menu})==Read(def+108+j*4));
            }
        }
        scene[2]=P(layers.data());
        scene[3]=scene[4]=scene[2]+4*c.Count();
        for (U p:layers) Call(p==menu?0xb1da40:0xb11770,{0,p});
        Check(Read(menu+120)&256);
        Call(0xb1da60,{0,menu},{1234});
        Call(0xb1da70,{0,menu});
        Call(0xb21240,{0,0,0,0,0,P(scene)},{1280,720});
    }
    ~Original() {
        for (U p:layers) {
            if (p!=menu) Call(0xb11690,{0,p});
            else if (c.i&1) Call(0xb1da30,{0,p});
            else Check(Call(0xb1da10,{0,p},{0})==p);
        }
    }
    void Expand(U id) { Call(0xb1da80,{0,0,0,0,0,menu},{Call(0xb210c0,{0,P(scene),id})}); }
    void Collapse() { Call(0xb1dca0,{0,0,0,0,0,menu}); }
    void Dump() {
        for (auto& node:widgets) {
            auto* a=node.data;
            State(int(a[2]),int(a[4]),int(a[3]),int(a[5]),a[30]&1);
        }
    }
};
void Copies() {
    vector32::Cleanup(0xb1dcb0,{0xb1dd59});
    U input[]={0,5,7,9,1,11},output[6]{};
    for (U n=0;n<=6;++n) {
        for (U fn:{0xb1dd70,0xb1dda0}) {
            std::memset(output,0,sizeof(output));
            Check(Call(fn,{},{P(input),P(input+n),P(output)})==P(output+n));
            Check(!std::memcmp(input,output,n*4));
        }
        if (n<6) {
            output[n]=~0u;
            Call(0xb1de10,{P(output+n),P(input+n)});
            Check(output[n]==input[n]);
        }
    }
}
} // namespace scenemenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    spatial32::Prepare();
    scenemenu::Copies();
    return scenemenu::Run<scenemenu::Original>(argc,argv);
}