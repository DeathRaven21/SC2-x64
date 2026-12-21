#pragma once
#include "scm_fixture.h"
#include <array>

namespace scmgpu {
using namespace scmtest;
enum : U { VB=1,IB=2 };
inline U api,stride;
inline std::vector<uint8_t> vertices,indices;
inline std::vector<U> events;
inline void Event(U value) { events.push_back(value); }
inline void InitBuffer(U kind,U count,U bytes) {
    Check(count==Get(file.data()+(kind==VB ? 24 : 32)));
    if (kind==VB) {
        stride=bytes;
        Check(api==2 ? stride==64 : stride==36 || stride==44);
    } else Check(bytes==2);
    Event(kind);
    Event(count);
    Event(bytes);
    (kind==VB ? vertices : indices).assign(count*bytes,0xcd);
}
inline void* Lock(U kind,U offset,U size,U flags) {
    Check(!offset && !size && !flags);
    Event(100+kind);
    return (kind==VB ? vertices : indices).data();
}
inline void Unlock(U kind) { Event(200+kind); }
inline void Drop(U kind) { Event(300+kind); }

inline void Output(const void* data,size_t size,bool binary) {
    if (binary) Check(std::fwrite(data,1,size,stdout)==size);
    else Words(data,size-size%4);
}

// Omit only those bytes originally read from untouched stack lanes.
// Each subsequent carry, including repeated inactive weights, must match.
inline void CheckVertices() {
    U count=Get(file.data()+24);
    U weights=Get(file.data()+20);
    U first=Get(file.data()+16);
    U palette[256]{},next=1;
    U prev[4]{};
    for (U i=0;i<count;++i) {
        auto* dest=vertices.data()+stride*i;
        for (U lane=0;lane<4;++lane) {
            U weight=weights ? uint8_t(file[weights+i*4+lane]) : (lane ? 0 : 255);
            if (weight) {
                auto& index=palette[uint8_t(file[first+i*68+64+lane])];
                if (!index) index=next++;
                prev[lane]=index;
            }
            if (stride==36) {
                if (!lane && !prev[lane]) {
                    if (sizeof(void*)==4) dest[6]=dest[7]=0;
                    else Check(!dest[6] && !dest[7]);
                }
            } else {
                auto* ids=dest+(api==2 ? 12 : 8);
                Check(ids[4+lane]==weight);
                if (!prev[lane] && sizeof(void*)==4) ids[lane]=0;
                Check(ids[lane]==(prev[lane] ? prev[lane]-1 : 0));
            }
        }
    }
}
template<class Driver> void Trace(const std::string& name,bool binary) {
    for (api=1;api<=2;++api) {
        vertices.clear();
        indices.clear();
        events.clear();
        bool create=binary || trial%11!=2,discard=!binary && trial%13==7;
        Driver::Publish(name,create,discard);
        if (discard) Check(events.empty());
        else Check(events.size()>=4);
        if (create && !discard) {
            Check(!vertices.empty() && !indices.empty());
            CheckVertices();
            Check(!std::memcmp(indices.data(),file.data()+Get(file.data()+28),indices.size()));
        } else Check(vertices.empty() && indices.empty());
        if (!events.empty()) Output(events.data(),events.size()*4,binary);
        if (!vertices.empty()) Output(vertices.data(),vertices.size(),binary);
        if (!indices.empty()) {
            if (!binary && indices.size()%4) indices.resize(indices.size()+2);
            Output(indices.data(),indices.size(),binary);
        }
        if (!binary) std::puts("");
    }
}

template<class Driver> int Run(int argc,char** argv) {
    if (argc>1 && std::string(argv[1])=="--input") {
        _setmode(_fileno(stdin),_O_BINARY);
        _setmode(_fileno(stdout),_O_BINARY);
        U h[3]{};
        while (std::fread(h,sizeof h,1,stdin)) {
            Check(h[0] && h[0]<4096 && h[1]>=64 && h[1]<=(32u<<20));
            std::string name(h[0],0);
            file.resize(h[1]);
            Check(std::fread(name.data(),1,h[0],stdin)==h[0]);
            Check(std::fread(file.data(),1,h[1],stdin)==h[1]);
            Check(Get(file.data())==Get("MODL"));
            Trace<Driver>(name,true);
            ++trial;
        }
        Check(std::feof(stdin));
        return 0;
    }
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (trial=0;trial<n;++trial) {
        Generate(trial);
        U weights=Get(file.data()+20);
        if (weights && trial%3==1) Put(file.data()+weights,0);
        Trace<Driver>("/test/upload-"+std::to_string(trial)+".scm",false);
    }
    return 0;
}
} // namespace scmgpu
