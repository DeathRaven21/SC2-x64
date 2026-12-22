#pragma once
#include "terraindraw_fixture.h"

namespace terraingpu {
using namespace mapdata;
enum : U { IB=1,VB=2,Layout=5 };
inline Bytes vertices,indices;
inline std::vector<U> events;
inline void InitBuffer(U kind,U count,U stride) {
    Check(stride==(kind==VB?44:4) && count && count<=UINT32_MAX/stride);
    events.insert(events.end(),{kind,count,stride});
    (kind==VB ? vertices:indices).assign(count*stride,0xcd);
}
inline void* Lock(U kind,U offset,U size,U flags) {
    Check(!offset && !size && !flags);
    events.push_back(100+kind);
    return (kind==VB ? vertices:indices).data();
}
inline void Unlock(U kind) { events.push_back(200+kind); }
inline void Drop(U kind) { events.push_back(300+kind); }

// Give each texture a distinct ID and each successful program 22 distinct
// sampler/stage pairs so wrong slots cannot hide behind repeated resources.
inline U serial,programs,loads,queries,bindings;
inline bool alpha,blend;
inline void Begin(U i) {
    serial=i;
    for (U j=0;j<22;++j) {
        stageWords[j][0]=(i+j)%16;
        stageWords[j][1]=(i+j+9)%16;
    }
    programs=loads=queries=bindings=0;
    alpha=false;
    blend=(i&2)!=0;
}
inline U LoadPath(const char* path) {
    std::printf("T%u/",++loads);
    terrainview::Trace(path);
    return loads;
}
inline void Resolve(U id) {
    if (drawing) calls.insert(calls.end(),{19,id});
    else std::printf("R%u ",id);
}
inline void Define(const char* name,const char* value) {
    if (!_stricmp(name,"ALPHA_TEST")) alpha=true;
    std::printf("%s=%s ",name,value);
}
inline int Program(const char* file,const char* name,const char* state,U type,bool a,bool b) {
    bindings=0;
    ++programs;
    int id=(serial+programs)%13==0?-1:int(programs);
    std::printf("P%d:%s/%s/%s/%u/%u/%u ",id,file,name,state,type,U(a),U(b));
    return id;
}
inline U Binding(int id,const char* name,const char* sampler) {
    Check(id==int(programs) && bindings<22);
    std::printf("%s/%s ",name,sampler);
    ++queries;
    return bindings++;
}
inline bool Test(int program) {
    std::printf("A%d ",program);
    return program>=0 && alpha;
}
template<class Device>
int Run(int argc,char** argv) {
    bool real=argc>1 && !std::strcmp(argv[1],"--maps");
    if (real) _setmode(_fileno(stdin),_O_BINARY);
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):512;
    Reader reader;
    floats::Random rng{0x9cef50};
    for (U i=0;real || i<count;++i) {
        if (real) {
            if (!reader.Input()) break;
        } else terrainview::Generate(reader,i);
        File file(reader);
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("terrain",ticks,bytes) && file.Count()==2);
        U n,nv,ni;
        std::memcpy(&n,file.Data(0)+4,4);
        std::memcpy(&nv,file.Data(1)+4,4);
        std::memcpy(&ni,file.Data(1)+12,4);
        if (!real) {
            // Copy arbitrary 16-byte ranges, then erase an interior span and
            // walk the remaining ranges and the independent light candidates.
            U words[4*32],n=i%33;
            for (U j=0;j<n*4;++j) words[j]=(i*0xf1b42a5du+j)*0x1b873593u;
            U first=(i/3)%(n+1),last=first+(i/7)%(n+1-first);
            Device::Ranges(words,n,first,last);
            auto* src=const_cast<uint8_t*>(file.Resolve(1,8));
            Check(src && nv<512);
            for (U j=0;j<nv*32;j+=4) {
                auto value=rng.Next();
                std::memcpy(src+j,&value,4);
            }
        }
        Print(n);Print(nv);Print(ni);
        events.clear();
        Begin(i);
        Device::Publish(file);
        Check(indices.size()==4ull*ni && vertices.size()==44ull*nv);
        Check(programs>=4*n && programs<=6*n && queries%22==0);
        Print(Digest(indices.data(),indices.size()));
        Print(Digest(vertices.data(),vertices.size()));
        Print(U(events.size()));
        for (auto value:events) Print(value);
        for (U v:{i%1024,(i%1024)<<10,(i%1024)<<20,0x20080200u,rng.Next()})
            Device::Axis(v);
        std::putchar('\n');
        if (real) std::fflush(stdout);
    }
    return 0;
}
} // namespace terraingpu
