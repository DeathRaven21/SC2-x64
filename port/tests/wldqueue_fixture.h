#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace wldqueue {
using U=std::uint32_t;
inline void Require(bool ok) {
    if (!ok) std::abort();
}
inline void Bytes(const std::string& text) {
    std::printf("%u:",unsigned(text.size()));
    for (unsigned char c:text) std::printf("%02x",unsigned(c));
}
inline void Header(const char* name,const char* help) {
    Require(!std::strcmp(name,"PrefetchSession"));
    std::printf("%s %s\n",name,help);
}
inline void Entry(const std::string& path,const std::string& mods,
                  bool selected,bool running,bool discarded,bool ready,int status) {
    std::printf("[%d%d%d%d/%d ",selected,running,discarded,ready,status);
    Bytes(path);
    Bytes(mods);
    std::printf("]");
}
inline bool Load(const std::string& name,const std::string& mods) {
    std::printf("L");
    Bytes(name);
    Bytes(mods);
    return name!="error";
}
inline void Source(U index,const std::string& name,U id) {
    std::printf("S%x,",index);
    Bytes(name);
    std::printf(",%x ",id);
}
inline std::string Mods(U k) {
    std::string result("x\0y",3);
    result.append((k%4)*8,char('A'+k%7));
    result.push_back(char(k%11));
    return result;
}
inline const char* Path(U k) {
    constexpr const char* paths[]{"Tiny","/maps/MAP_A/MAP_A.scmap","TINY","error",
                                 "123456789012345","1234567890123456","New Map"};
    return paths[k%7];
}

template<class Host>
int Run(int argc,char** argv) {
    Host h;
    h.Begin(false);
    h.Prefetch("Cool","mods",false);
    h.Update();
    h.Prefetch("Hot",Mods(7),true);
    h.PauseUpdate();
    h.Paused("cool");
    h.Show();
    h.Update();
    h.Finish("hot");
    h.Update();
    h.Finish("cool");
    h.Update();
    h.Request("HOT",Mods(7));
    h.Update();
    h.Take();
    h.End();

    // Abort once while running, then once while a higher-priority job
    // has requested a pause but has not yet started.
    for (bool pause:{false,true}) {
        h.Begin(false);
        h.Prefetch("HOLD",Mods(2),true);
        h.Update();
        if (pause) {
            h.Request("Hot",Mods(3));
            h.PauseUpdate();
            h.Paused("hold");
            h.Show();
        }
        h.End();
    }

    U seed=0xa7f1c0;
    auto next=[&] { return seed=seed*1664525u+1013904223u; };
    int count=argc>1 ? std::atoi(argv[1]):1024;
    for (int i=0;i<count;++i) {
        h.Begin(true);
        std::string label=Path(i);
        label.append("\0suffix",7);
        h.Command(i,label,~U(i));
        if (i%8==0) {
            h.Script("PrefetchSession('Map A',{true,17,'a\\000b'},false)");
            h.Script("PrefetchSession('MaP A',{true,17,'a\\000b'},true)");
            h.Script("PrefetchSession('Map B',nil)");
            h.Script("PrefetchSession(213,'x',0)");
        }
        h.Prefetch("tiny",Mods(i),true);
        h.Prefetch("Tiny",Mods(i),false);
        h.Prefetch("Tiny",Mods(i+1),false);
        h.Prefetch("error",{},false);
        h.Update();
        for (int j=0;j<9;++j) {
            U path=next(),mods=next(),action=next()%7;
            if (!action) h.Request(Path(path),Mods(mods));
            else if (action==1) h.Update();
            else h.Prefetch(Path(path),Mods(mods),action<4);
        }
        if (i%3) h.Request(Path(i),Mods(i));
        h.Update();
        if (h.Ready()) h.Take();
        h.End();
    }
    return 0;
}
} // namespace wldqueue
