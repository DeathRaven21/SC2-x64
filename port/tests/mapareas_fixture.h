#pragma once
#include "../include/gpg/Rect.h"
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>

namespace mapareas {
using gpg::Rect2i;
struct Input {
    int seed;
    unsigned Count() const { return unsigned(seed)%49; }
    unsigned Old() const { return unsigned(seed*19+7)%27; }
    unsigned Pending() const { return unsigned(seed*31+3)%11; }
    Rect2i Playable() const {
        int x=seed%17;
        switch (seed%4) {
        case 0: return {0,0,64,32};
        case 1: return {x,5,32+x,27};
        case 2: return {x,9,90,48};
        default: return {72+x,8,124,18};
        }
    }
    Rect2i Area(int i) const { return {seed-i,3*i-seed,12+i*i,seed-11*i}; }
};

inline void Emit(Rect2i area) {
    if (std::fwrite(&area,sizeof(area),1,stdout)!=1) std::abort();
}

template<class Runner> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto* f=std::tmpfile();
    if (!f) return 2;
    int n=argc>1 ? std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        std::rewind(f);
        { Runner source; source.Save(f,Input{i}); }
        long bytes=std::ftell(f);
        std::rewind(f);
        char data[2048];
        if (bytes<=0 || bytes>long(sizeof(data)) ||
            std::fread(data,1,bytes,f)!=size_t(bytes)) std::abort();
        std::fwrite(data,1,bytes,stdout);
        std::rewind(f);
        Runner target;
        target.Load(f,Input{i});
        if (std::ftell(f)!=bytes) std::abort();
    }
    std::fclose(f);
    return 0;
}
} // namespace mapareas
