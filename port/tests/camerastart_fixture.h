#pragma once
#include "camerafocus_fixture.h"

namespace camfocus {
struct InitialView {
    int n,size;
    float x,y,width,height,range;
    Vector3 focus;
    bool partial,wet;
    float Time() const { return float(n)*.25f+5; }
    Trial TrialData() const { Trial t{};t.n=n;return t; }
};

template<class Map,class Check> int Start(int argc,char** argv,Check check) {
    Map small(256,256),large(512,512);
    for (auto* m:{&small,&large}) {
        for (int z=0;z<m->Height();++z)
            for (int x=0;x<m->Width();++x)
                m->Data()[m->Width()*z+x]=std::uint16_t(64+((x+z*2)%63)*3);
        m->UpdateRanges({0,0,m->Width()-1,m->Height()-1});
    }
    constexpr float views[][2]={{800,600},{1440,900},{1920,1080},{1024,1024},{600,800}};
    constexpr float ranges[]={0,40,64,127.25f,260,18,144};
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        int size=i%2 ? 512 : 256;
        auto view=views[(i/2)%5];
        InitialView t{i,size,float(i%13),float(i%7),view[0],view[1],ranges[(i/3)%7],
            {32.5f+float(i*29%(size-64)),float(i%7),31.5f+float(i*23%(size-64))},
            i%4<2,i%5<2};
        Print(U(i));
        check(t,i%2 ? large : small);
        std::puts("");
    }
    return 0;
}
} // namespace camfocus
