#pragma once
#include "gamefinder_fixture.h"
#include "matchmeta_fixture.h"

namespace steampublish {
using namespace gamefinder;
struct Data : Trial {
    unsigned state() const { return i%9?3u:i/9%7; }
    Id key() const { return (Id(Bits(i,4))<<32)|Bits(i,5); }
    unsigned type() const {
        const U types[]{3,4,~0u,1,2,3,4,0};
        return types[i%8];
    }
    unsigned rating() const { return i%3?Bits(i,1)%3200:Bits(i,8); }
    float range() const {
        return i%19?float(int(Bits(i,60)%45000)-3000)*.0625f:1.0e30f;
    }
    int ladder() const { return int(Bits(i,7)); }
    std::string tags() const {
        const char* const names[]={"small,2v2","",","," \t , x , a","one,a,,a","A LONG MATCHING TERM ,Second"};
        return names[(i/5)%6];
    }
    static bool Put(Id lobby,const char* key,const char* value) {
        std::printf(" %llx/%s(%s)",Wide(lobby),key,value);
        return key[0]!='S';
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Data data{{i}};
        std::printf("%u",i);
        Host::Publish(data);
        std::putchar('\n');
    }
    return 0;
}
} // namespace steampublish
