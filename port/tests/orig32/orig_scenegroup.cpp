#include "bdf.h"
#include "spatial_entities.h"
#include "vector_unwind.h"
#include "../scenegroup_fixture.h"

namespace scenegroup {
using vector32::Read;
struct Widget { U fields[32]{}; };
static U Id(U control) { return control?Read(Read(control+0x48)+28):0; }
struct Original {
    File file;
    U scene[17]{};
    std::vector<Widget> widgets;
    std::vector<U> layers;
    explicit Original(Memory& io):file(io) {
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("fixture",ticks,bytes));
        U p=scene[0]=P(file.Data(0));
        widgets.resize(Read(p+16));
        for (U j=0;j<widgets.size();++j) {
            U target=P(&widgets[j]),definition=Read(p+20)+108*j;
            Check(Call(0xb177d0,{P(scene),0,0,0,target,definition})==target);
            Check(Read(target)==0x13a509c && Read(target+0x54)==3);
            layers.push_back(target);
        }
        scene[2]=P(layers.data());
        scene[3]=scene[4]=scene[2]+U(layers.size())*4;
        for (U node:layers) Call(0xb17820,{0,node});
        if (!layers.empty()) Call(0xb21be0,{},{scene[2],scene[3],U(layers.size()),0});
        Call(0xb21240,{0,0,0,0,0,P(scene)},{1280,720});
    }
    ~Original() {
        for (U node:layers) {
            Call(0xb17810,{0,node});
            Check(!Read(node+0x38));
        }
    }
    void Step(U trial) {
        U n=0;
        for (U node:layers) {
            Call(0xb177c0,{node,U(Skip(trial,n++))});
            Widget before;
            std::memcpy(&before,reinterpret_cast<void*>(node),sizeof(before));
            Check(Read(Read(node)+8)==0xb17830 && Read(Read(node)+72)==0xb17840);
            Call(0xb17830,{0,node},{floats::Bits(Elapsed(trial))});
            Call(0xb17840,{0,node});
            Check(!std::memcmp(&before,reinterpret_cast<void*>(node),sizeof(before)));
        }
    }
    U Pick(int x,int y,bool mode) { return Id(Call(0xb212a0,{P(scene),0,U(mode),0,0,U(y)},{U(x)})); }
    void Reverse(U trial,bool changed) {
        // The four-byte PC iterator helpers act on control-pointer lists.
        std::vector<U> copy(layers.size());
        for (U n=0;n<copy.size();++n) {
            Call(0xb1de30,{P(&copy[n]),P(&layers[n])});
            Check(copy[n]==layers[n]);
        }
        U src[]={0,P(copy.data()),P(copy.data())+4*U(copy.size()),P(copy.data())+4*U(copy.size())};
        U snapshot[4]{};
        Check(Call(0xb1dcb0,{},{P(snapshot),P(src)})==P(snapshot));
        Check(snapshot[2]==snapshot[3] && snapshot[2]-snapshot[1]==4*layers.size());
        if (!copy.empty()) Check(src[1]!=snapshot[1]);
        for (auto& item:copy) {
            auto prior=item;
            Call(0xb1de20,{P(&item)});
            Call(0xb1de40,{P(&item)});
            Check(item==prior);
            item=0;
        }
        U begin=0,end=0,first=0,last=0;
        Call(0xb176a0,{P(&end),P(snapshot)});
        Call(0xb176b0,{P(&begin),P(snapshot)});
        Call(0xb176f0,{P(&first),P(snapshot)});
        Call(0xb17700,{P(&last),P(snapshot)});
        Check(first==begin && last==end);
        U it=0,stop=0;
        Call(0xb17710,{P(&it)},{end});
        Call(0xb17750,{P(&stop)},{begin});
        U n=U(layers.size());
        while (Call(0xb17780,{P(&it),0,P(&stop)})&255) {
            Check(n && !(Call(0xb17790,{P(&it),0,P(&stop)})&255));
            --n;
            U prev=0,mirror=0;
            Call(0xb176d0,{P(&prev),P(&it)});
            Call(0xb177b0,{P(&mirror),P(&prev)});
            Check(prev==mirror && prev==Call(0xb176e0,{P(&it)}));
            constexpr U decrement[]={0xb176c0,0xb17720,0xb17730,0xb17740,0xb17760,0xb17770};
            Call(decrement[n%6],{P(&it)});
            Check(it==prev && Read(it)==layers[n]);
            U node=Read(it);
            bool skip=(Read(node+0x78)&0xff00)!=0;
            Check(skip==(!changed || Skip(trial,n)));
            Entry(Id(node),skip);
        }
        Check(!n && (Call(0xb177a0,{P(&it),0,P(&stop)})&255));
        if (snapshot[1]) Call(0xbbc8a0,{},{snapshot[1]});
    }
};
} // namespace scenegroup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    spatial32::Prepare();
    return scenegroup::Run<scenegroup::Original>(argc,argv);
}
