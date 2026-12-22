#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace cursorstats {
using U=std::uint32_t;
constexpr int side=32;
struct Sample {
    const char* name;
    float position[3],metric[4],focus,distance;
    bool valid;
    explicit Sample(U n) {
        const char* names[]={"Unknown","WorldCamera","minimap","MiniMap","worldcamera",
                             "WoRlDcAmErA","WorldCamera!","MINIMAP","","Camera"};
        name=names[n%10];
        valid=(n%3)!=1;
        U seed=0x892e8a5fu*(n+3);
        auto next=[&](int scale) {
            seed=seed*1664525u+1013904223u;
            return float(int(seed>>16)-32768)/float(scale);
        };
        for (auto& v:position) v=next(1024);
        for (auto& v:metric) v=next(8192);
        focus=next(8);
        distance=next(131072);
        switch (n%7) {
        case 0: position[0]=0;position[2]=-0.f;break;
        case 1: position[0]=float(n%40);position[2]=float(int(n%40)-8);break;
        case 2: position[0]=32768.5f;position[2]=-65538.f;break;
        case 3: focus=0x1p22f;break;
        case 4: distance=next(2);break;
        case 5: position[0]=-.125f;position[1]=1.375f;position[2]=31.5f;break;
        }
    }
};
inline void Init(std::uint16_t* p) {
    for (int i=0;i<(side+1)*(side+1);++i) p[i]=std::uint16_t(i*i+317*i+51);
}
template<class Node> void Trace(Node* root) {
    for (auto* node=root->FirstChild();node;node=node->NextSibling()) {
        // Only the native harness constructs a complete camera object.
        if (!std::strcmp(node->mName.c_str(),"Instance Counts")) continue;
        std::printf("%s/%d/%d/%08x/%s ",node->mName.c_str(),int(node->mType),
                    int(node->mMode),U(node->mValue),node->mString.c_str());
        Trace(node);
    }
}
template<class Driver> void Run(int argc,char** argv) {
    Driver d;
    U n=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<n;++i) {
        Sample s(i);
        d.Step(s);
        Trace(d.Root());
        std::puts("");
        if (i==4) d.Pulse();
    }
}
} // namespace cursorstats
