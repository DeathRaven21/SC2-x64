#pragma once

namespace sceneruntime {
using scenestack::Check;
using scenestack::Memory;
using scenestack::U;
using scenestack::Case;
inline void Open(const char* path) { std::printf(" open[%s]",path); }
inline void Button(bool disabled) { std::printf(" input%d",int(disabled)); }
inline void Layer(U id) { std::printf(" layer%u",id); }
inline void Name(const char* name) { std::printf(" [%s]",name); }
inline void Hooks(U i,bool enabled) { std::printf(" %u/%d",i,int(enabled)); }
template<class Probe> int Run(int argc,char** argv) {
    auto count=argc>1?U(std::atoi(argv[1])):256;
    (void)&uiscene::Generate;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Probe p(Case{i});
        p.Input(i&1,false);
        p.Input(false,true);
        p.Input(i&1,true);
        p.Enter("UILoadScene");
        p.Enter("UICloseScene");
        p.Enter("UILoadScene test");
        p.Enter("UILoadScene \"a second scene with spaces\" extra");
        if (i%3==1) p.Enter("uiloadscene test");
        p.Enter("UICloseScene TEST");
        p.Resume();
        p.Choose();
        p.Enter(i&1?"UICloseScene test":"UICloseScene \"a second scene with spaces\"");
        p.Verify(i&1);
        p.Enter("UICloseScene test ignored");
        p.Enter("UICloseScene \"a second scene with spaces\"");
        p.Verify(true);
        if (i%5==2) p.Enter("UILoadScene tail");
        std::puts("");
    }
    return 0;
}
} // namespace sceneruntime