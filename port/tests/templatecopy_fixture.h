#pragma once
#include "float_fixture.h"
#include <string>

namespace templatecopy {
using U=unsigned;
inline U trial;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
inline U Bits(U id,U dim) {
    switch ((id+dim)%6) {
        case 0: return 0x7f800001+id;
        case 1: return 0xff800001+id;
        case 2: return 0x80000000;
        case 3: return 0x7fc00005+id;
        default: return 0x3e800000u+(id<<6)+dim;
    }
}
inline std::string Name(U id) {
    std::string name(id%42,char(32+id%90));
    if (name.size()>11) name[8]=0;
    return name;
}
inline void Header(U size,U capacity,bool local,U width,U height) {
    std::printf(" [%u/%u/%u/%08x/%08x]",size,capacity,local,width,height);
}
inline void Item(U id,U x,U y,U z,const std::string& name) {
    Check(name==Name(id));
    U quiet=0,dim=0;
    for (U value:{x,y,z}) {
        U raw=Bits(id,dim);
        if (raw!=value) {
            Check((raw&0x7f800000)==0x7f800000 && value==(raw|0x400000));
            quiet|=1u<<dim;
        }
        ++dim;
    }
    std::printf(" %u.%u",id,quiet);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    floats::Random random{0xa90e20};
    for (trial=0;trial<n;++trial) {
        Driver source,dest;
        std::printf("%u",trial);
        U size=trial%45;
        source.Insert(0,size,0);
        source.Stamp();
        source.Trace();
        source.Snapshot();
        dest.Insert(0,(trial*13)%39,100);
        dest.Set(source);
        dest.Trace();
        source.Set(source);
        source.Trace();
        U add=random.Next()%32;
        source.Insert(random.Next()%(size+1),add,200);
        size+=add;
        source.Trace();
        source.Stamp();
        U first=random.Next()%(size+1);
        source.Erase(first,first+random.Next()%(size-first+1));
        source.Trace();
        dest.Set(source);
        dest.Trace();
        source.Clear();
        dest.Set(source);
        dest.Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace templatecopy
