#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace scenebind {
using U=unsigned;
inline void Check(bool yes) { if (!yes) std::abort(); }
inline std::string Name(U n) {
    switch (n%25) {
    case 0: return "";
    case 1: return "Action";
    case 2: return "action";
    case 3: return "ACTION";
    case 4: return std::string("action\0tail",11);
    case 5: return std::string(15,'z');
    case 6: return std::string(16,'z');
    default: return "a_long_menu_action_"+std::to_string(n%25);
    }
}
inline std::string Parameter(U i) {
    switch (i%6) {
    case 0: return "";
    case 1: return std::string("a\0b",3);
    case 2: return std::string(16,'a');
    case 3: return std::string(15,'a');
    case 4: return "remove";
    default: return "parameter for scene action "+std::to_string(i);
    }
}
inline bool Trace(U code,U id,U event,const std::string& arg) {
    std::printf(" C%u@%u.%u[%s]",code,id,event,arg.c_str());
    Check(arg.size()==std::char_traits<char>::length(arg.c_str()));
    return ((code+id+event+arg.size())%3)!=0;
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    U seed=0xb27110;
    auto next=[&]{ seed=1664525*seed+1013904223;return seed>>8; };
    for (U i=0;i<count;++i) {
        Probe probe(i);
        std::printf("%u",i);
        for (U n=0;n<i%32+2;++n) {
            auto name=Name(next());
            probe.Bind(name,next()%4);
            if (n%4==1) probe.Bind(name,next()%4);
            if (n%8==2) probe.Unbind(Name(next()));
        }
        for (U j=0;j<8;++j) {
            auto name=j<4?Name(j+1):Name(next());
            auto arg=Parameter(i+j);
            U event=(i+2*j)%3+1;
            bool result=probe.Invoke(name,arg,event);
            std::printf(" D%d.%u",result,probe.Size());
            if (j%2) probe.Unbind(name);
            probe.Bind(name,next()%4);
            probe.Append(name,arg,event);
        }
        for (U event=1;event<=4;++event) {
            bool result=probe.Submit(event);
            std::printf(" A%d.%u",result,probe.Size());
        }
        std::puts("");
    }
    return 0;
}
} // namespace scenebind