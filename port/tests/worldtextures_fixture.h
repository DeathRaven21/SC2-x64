#pragma once
#include "float_fixture.h"
#include <string>

namespace worldtextures {
using U=unsigned;
inline U trial,sequence,live;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
inline void Text(const std::string& s) {
    std::printf(" %u:",U(s.size()));
    std::fwrite(s.data(),1,s.size(),stdout);
}
inline std::string Name(U i) {
    if (i==0) return "";
    if (i==1) return "Sunny";
    if (i==2) return "sunny";
    if (i==3) return std::string("sunny\0east",10);
    return std::string((i%4)*8,'a'+i)+std::to_string(i);
}
inline std::string Path(U i) {
    if (i%7==0) return "";
    if (i%7==1) return std::string("short\0.dds",10);
    return "/textures/environment/cube"+std::to_string(i)+".dds";
}
inline U Request(const char* path) {
    Text(path);
    ++sequence;
    if (sequence%5==0) return 0;
    ++live;
    return sequence;
}
inline void Result(U id,U count) { std::printf(" %u.%u/%u",id,count,live); }
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xa95170};
    Driver::Prepare();
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        sequence=0;
        {
            Driver world;
            world.Trace();
            world.Set("<default>",Path(trial));
            world.Get("unlisted",true);
            for (U j=0;j<29;++j) {
                U i=trial%3==0?j%17:trial%3==1?16-j%17:random.Next()%17;
                std::string key=Name(i);
                world.Set(key,Path(random.Next()%87));
                world.Get(key,j%8==3);
                if (j%4==2) world.Remove(Name(random.Next()%20));
                if (j%7==1) world.Trace();
                if (j%8==5) world.Set("<default>",Path(j));
                world.Get("unlisted",false);
            }
            for (U j=0;j<11;++j) world.Remove(Name(random.Next()%17));
            world.Trace();
            if (trial%2) {
                world.Clear();
                world.Trace();
                world.Set("<default>",Path(2));
                world.Get("<default>",false);
            }
        }
        Check(!live);
        std::putchar('\n');
    }
    Driver::Limit();
    return 0;
}
} // namespace worldtextures
