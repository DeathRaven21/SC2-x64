#pragma once
#include "groundpass_fixture.h"
#include "map_bdf.h"
#include <algorithm>

namespace groundatlas {
using namespace groundpass;

inline void Generate(unsigned invalid=0) {
    using floats::Bits;
    const bool empty=trial%9==2;
    const U tree=16,root=tree+108;
    ::Bytes b(root+56*3);
    std::vector<U> slots;
    auto ptr=[&](unsigned pos,U offset) { Put(b,pos,offset); slots.push_back(pos); };
    auto str=[&](unsigned pos,const char* name) {
        if (!name) return ptr(pos,~0u);
        ptr(pos,U(b.size()));
        b.insert(b.end(),name,name+std::strlen(name)+1);
    };
    Put(b,0,3);
    str(4,trial%8==3 ? nullptr : trial&1 ? "D.DDS" : "");
    str(8,trial%8==5 ? nullptr : trial&2 ? "N.dds" : "");
    ptr(12,empty?~0u:tree);
    const U split=trial%2?1497:1500;
    const U count=1800+split;
    if (!empty) {
        Put(b,tree,200); Put(b,tree+4,30); Put(b,tree+8,Bits(200));
        ptr(tree+32,root);
        for (U off:{44,64,84}) for (U j=0;j<3;++j) ptr(tree+off+4*j,~0u);
        for (U i=0;i<3;++i) {
            auto p=root+56*i;
            Put(b,p,Bits(i==2?2:-6)); Put(b,p+4,Bits(-2)); Put(b,p+8,Bits(-2));
            Put(b,p+12,Bits(i==1?-2:6)); Put(b,p+16,Bits(2)); Put(b,p+20,Bits(2));
            Put(b,p+24,i!=0); Put(b,p+28,i!=0);
            Put(b,p+32,i==2?6:0); Put(b,p+36,i==1?2:8);
            Put(b,p+40,i==2?900+split:0); Put(b,p+44,i?300:count/3);
            ptr(p+48,i?~0u:root+56);
            ptr(p+52,i?~0u:root+112);
        }
    }
    while (b.size()%32) b.push_back(0);
    const auto gpu=U(b.size());
    const U vb=20,ib=vb+9*76;
    b.resize(gpu+ib+4*count);
    Put(b,gpu,1); Put(b,gpu+4,empty?0:9); ptr(gpu+8,empty?~0u:vb);
    Put(b,gpu+12,empty?0:count); ptr(gpu+16,empty?~0u:ib);
    floats::Random r{0xa18eb0+trial};
    for (U i=vb;i<ib;i+=4) Put(b,gpu+i,Bits(float(r.Next()%1000)*.001f));
    for (U i=0;i<count;++i) Put(b,gpu+ib+4*i,(i<900?0:i<900+split?3:6)+i%3);
    switch (invalid) {
    case 1: Put(b,gpu+8,U(b.size())-gpu-4); break;
    case 2: Put(b,gpu+ib,9); break;
    case 3: Put(b,root+52,root+56); break;
    case 4: Put(b,root+48,root); break;
    case 5: Put(b,root+44,~0u); break;
    case 6: Put(b,tree+12,1); break;
    case 7: Put(b,gpu+4,~0u); break;
    case 8: Put(b,0,4); break;
    case 9: Put(b,root+56+36,1); break;
    }
    std::sort(slots.begin(),slots.end());
    auto& file=mapbdf::payload;
    file.assign(32+((4*(slots.size()+2)+31)&~std::size_t(31)),0);
    std::memcpy(file.data(),"MFDB",4);
    Put(file,4,7);Put(file,8,2);Put(file,24,U(slots.size()));Put(file,28,2);
    for (U i=0;i<slots.size();++i) Put(file,32+4*i,slots[i]);
    Put(file,36+4*U(slots.size()),gpu);
    AppendStoredBody(file,b);
}

template<class Fixture> void Test(const Sample& sample) {
    serial=step=0;
    trace=2166136261u;
    Generate();
    Fixture host(sample);
    host.Load();
    Trace(0);
    std::vector<U> removed;
    if (trial%3) host.Update({{sample.position,3,1,2,3}},removed,0);
    // The five views exercise both disjoint leaves, either one, neither,
    // and the full root. The gap straddles the 1500-index merge cutoff.
    for (;step<5;++step) {
        float x=step==1?4:step==2?-4:step==3?48:0;
        float extent=step==4 ? 12 : step==0 ? 5 : 2;
        gpg::Plane planes[6]={{{1,0,0},x+extent},{{-1,0,0},extent-x},{{0,1,0},6},
                             {{0,-1,0},6},{{0,0,1},6},{{0,0,-1},6}};
        if (step==4) host.RestoreHeads();
        Trace(host.Project(planes,(trial+step)%4!=0));
    }
    host.Reset();
}
} // namespace groundatlas
