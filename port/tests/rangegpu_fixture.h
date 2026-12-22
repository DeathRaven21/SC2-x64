#pragma once
#include "float_fixture.h"
#include <array>

namespace rangegpu {
using U=unsigned;
using floats::Print;
inline void Check(bool test) { if (!test) std::abort(); }

struct Case {
    U width,height,head,flags,serial;
    bool missing=false;
    U target=0,buffer=0;
    unsigned char vertices[75*20]{};
    uint16_t indices[333]{};
    float quad[32]{};

    int Token(const char* name) {
        if ((flags&2) && !std::strcmp(name,"Frame")) return -1;
        return int(serial++);
    }
    U Allocate(U w,U h,U fmt,U texture) {
        Check(target<6);
        std::printf("Target %u %u %u %u\n",w,h,fmt,texture&255);
        return target++;
    }
    U Buffer(U type,U usage,U count,U stride,U flag) {
        std::printf("Buffer %u %u %u %u %u\n",type,usage,count,stride,flag&255);
        return buffer++;
    }
    void* Lock(U type,U offset,U count,U flags) {
        std::printf("Lock %u %u %u %u\n",type,offset,count,flags);
        if (type==0) return vertices;
        if (type==1) return indices;
        return quad;
    }
    void Unlock(U type) {
        if (type==0) Print(vertices);
        else if (type==1) for (auto index:indices) std::printf("%u ",U(index));
        else Print(quad);
        std::puts("Unlock");
    }
};
inline Case data{};
inline void Release() { std::puts("Release"); }
inline void Draw(U first,U last,U base,U topology) {
    std::printf("Draw %u %u %u %u\n",first,last,base,topology);
}
inline void Apply(U token) { std::printf("Select %u\n",token); }
inline void State() { std::puts("Preset"); }
inline void Tombstone(U index) { std::printf("Delete %u\n",index); }

template<class Renderer>
int Run(int argc,char** argv) {
    floats::Random random{0xb35cd13u};
    unsigned n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        data={random.Next()%4097,random.Next()%2449,i%2,i,random.Next()%0x10000};
        Renderer scene;
        for (U pass=0;pass<2;++pass) {
            data.buffer=0;
            data.missing=(i&1)==pass;
            scene.Range();
            Check(data.buffer==34);
        }
        data.missing=(i&8)!=0;
        scene.Bloom();
        Check(data.target==6);
    }
    return 0;
}
} // namespace rangegpu