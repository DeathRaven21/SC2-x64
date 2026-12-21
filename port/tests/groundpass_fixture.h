#pragma once
#include "groundmesh_fixture.h"
#include "../include/gpg/Collision.h"
#include <cstring>

namespace groundpass {
using namespace groundmesh;
inline U serial=0,step=0;
inline U trace=0;
inline void Bytes(const void* data,std::size_t size) {
    auto* p=static_cast<const std::uint8_t*>(data);
    for (std::size_t i=0;i<size;++i) trace=(trace^p[i])*16777619u;
}
inline void Event(std::initializer_list<U> fields) {
    Bytes(fields.begin(),fields.size()*sizeof(U));
}
inline void Text(const char* name) {
    Bytes(name,std::strlen(name)+1);
}
inline int Program(const char* file,const char* name,const char* state,U type,U a,U b) {
    Event({23,type,a&255,b&255});
    Text(file);Text(name);Text(state);
    return int(17+serial++);
}
inline U Slot(U id,const char* name,const char* sampler) {
    Event({24,id});
    Text(name);Text(sampler);
    return (id-17)*2+(name[0]=='N');
}
inline U Path(const char* name) {
    Event({25});
    Text(name);
    return name[0]=='D' ? 1 : 2;
}
inline bool Ready(U id) {
    Event({26,id});
    return step>1 || trial%13!=id;
}
inline U Stage(U slot,U i) { return (slot*2+i)%16; }
inline U Count(U slot) { return (slot+trial)%3; }
struct Buffer {
    U id;
    std::vector<unsigned char> data;
    Buffer(U kind,U n,U stride):id(kind),data(n*stride,0x57) {
        Event({27,kind,n,stride});
    }
    void* Lock(U pos,U size,U flags) {
        Event({28,id,pos,size,flags});
        return data.data();
    }
    void Unlock() {
        Event({29,id});
        Bytes(data.data(),data.size());
    }
};
inline void Trace(U show) {
    std::printf(" %u:%08x",show,trace);
    trace=2166136261u;
}
struct Decal {
    Vector3 pos;
    U mask,id,order,expires;
};
template<class Fixture> void Test(const Sample& sample) {
    serial=0;
    trace=2166136261u;
    Sample source=sample;
    if (!trial) {
        source.size={9,4,9};
        source.rotation={};
    }
    Fixture scene(source);
    std::vector<Decal> items;
    for (U i=0;i<8;++i) {
        auto p=sample.position;
        p.x+=.125f*i;
        items.push_back({p,1+(i%3),8+i,i%2 ? 0xfff80000u : 14u,
                         i%4==0 ? 3u : (i%4==3 ? ~0u : 0u)});
    }
    if (!trial) {
        // Over 65535 vertices switch the aggregate index buffer to 32 bits.
        floats::Random rng{0x9d1060};
        for (U i=0;i<7300;++i) {
            auto pos=[&]{ return -4.f-(rng.Next()%8192)*.0001f; };
            items.push_back({{pos(),0,pos()},3,100+i,18,0});
        }
    }
    if (trial%11==5) items[7].id=9;
    // Two views of the same retained groups, delayed explicit removal, exact
    // expiry and an insertion into a previously emptied material group.
    for (step=0;step<6;++step) {
        int tick=step==5?101:int(step);
        std::vector<Decal> added;
        if (step==0) added=items;
        if (step==4) added.push_back({items[0].pos,1,15,14,100});
        std::vector<U> removed;
        if (step==1) removed={9,10,0x80000000};
        if (step==3) removed={13};
        scene.Update(added,removed,tick);
        Trace(0);
        float x=step==5||trial%7==3 ? 25.f : float(int(trial%9)-4)*.75f;
        gpg::Plane planes[6]={{{1,0,0},x+2},{{-1,0,0},2-x},{{0,1,0},6},{{0,-1,0},6},
                              {{0,0,1},2},{{0,0,-1},2}};
        Trace(scene.Project(planes));
    }
}
} // namespace groundpass
