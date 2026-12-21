#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace lightqueue {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Out(U v) { std::printf(" %x",v); }

struct Light {
    U handle,id;
    float x,y,z,dx,dy,dz,radius;
    int index;
    float fadeIn,duration,fadeOut;
    U entity;
    int bone;
};
static_assert(sizeof(Light)==60);
inline Light Make(U i,U j) {
    U w=i*0xfd81de29u+j*0xe8fe95a7u;
    auto coord=[&](int n) { return float(int((w>>n)&1023)-512)*.125f; };
    return {w%9,w^0xf4010u,coord(3),coord(4),coord(6),coord(15),coord(18),coord(19),
            float(w%100),int(w%91),coord(0),coord(7),coord(10),w+3,int(w%32)-1};
}
template<class T> inline void Show(const T& item) {
    static_assert(sizeof(T)==sizeof(Light));
    U values[15];
    std::memcpy(values,&item,sizeof item);
    for (U v:values) Out(v);
}
inline Light Source(U i,U j) {
    Light record=Make(i,j);
    U raw[15];
    std::memcpy(raw,&record,sizeof raw);
    // Copy construction loads every float through x87. Integer slots with
    // identical bit patterns must remain unchanged.
    for (U k=0;k<15;++k) if ((k+i+j)%3==1)
        raw[k]=0x7f800001u|((i+j+k)<<31)|k*7919;
    std::memcpy(&record,raw,sizeof record);
    return record;
}
template<class Host> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Host host;
        U n=i%11,m=(i/3)%10;
        host.Copy(i,n);
        host.Begin(0,(i&1)?18:n);
        host.Begin(1,(i&2)?17:m);
        for (U j=0;j<n;++j) host.Push(0,Make(i,j));
        for (U j=0;j<m;++j) host.Push(1,Make(i,j+17));
        host.Assign(0,0);
        host.Assign(1,0);
        host.Dump(1);
        for (U j=0;j<4;++j) {
            U at=j==0?n:j==1?0:(i+j)%(n+1);
            U source=n && j%2?(i+j*3)%n:n;
            host.Insert(at,source,Make(i,j+31));
            ++n;
        }
        host.Dump(0);
        host.Assign(1,0);
        host.Clear(0);
        host.Assign(1,0);
        host.Dump(1);
        host.Push(1,Make(i,70));
        host.Dump(1);
        std::puts("");
    }
    return 0;
}
} // namespace lightqueue
