#pragma once
#include "scenecheck_fixture.h"

namespace radiodraw {
using scenecheck::U;
using scenecheck::Bits;
using scenecheck::Load;
using scenecheck::Get;
using scenecheck::Draw;
using scenecheck::State;
using scenecheck::serial;
using scenecheck::config;
using scenecheck::Data;
using scenecheck::Event;
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"radio %d\n",line); std::abort(); }
}
template<class Probe> int Run(int argc,char** argv) {
    auto n=argc>1?U(std::atoi(argv[1])):256;
    (void)&uiscene::Generate;
    for (U i=0;i<n;++i) {
        config={{i}};
        serial=0;
        std::printf("%u",i);
        Probe p;
        p.Report();p.Refresh();p.Report();p.Finish();
        p.Report();p.Render();
        p.Change();
        p.SetState(int(i%6)-1);
        p.Refresh();p.Report();
        p.Select(i&4);p.Render();
        auto event=[&](U type,U key,float x,float y) {
            bool result=p.Event(type,key,x,y);
            std::printf(" =%d",result);
        };
        event(2,0,80,72);
        event(5,2,80,72);
        event(5,1,80,72);
        event(4,0,-80,-72);
        event(2,1,80,72);
        p.Report();
        event(7,1,i&8?80:-80,72);
        event(7,1,80,72);
        event(4,0,-80,-72);
        p.Report();
        p.Enable();
        p.SetState(2);
        p.Report();p.Render();
        p.SetState(1);p.SetState(1);
        p.Select(false);
        p.Report();
        std::putchar('\n');
    }
    return 0;
}
} // namespace radiodraw