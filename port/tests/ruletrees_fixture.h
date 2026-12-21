#pragma once
#include "rulecatalog_fixture.h"
#include <algorithm>
#include <iterator>

namespace ruletrees {
using namespace rulecatalog;
inline void Record(const std::string& key,const void* value) {
    Print(key);
    std::printf("%u ",Index(value));
}
template<class Map> void Trial(Map& map,unsigned type,unsigned round) {
    floats::Random rng{0x5d1f20+type+round*21};
    auto keys=Names(round);
    for (unsigned i=0;i<14;++i) keys.push_back(std::string(i+12,'m')+std::to_string(i));
    if (round%4<2) {
        std::sort(keys.begin(),keys.end());
        if (round%4) std::reverse(keys.begin(),keys.end());
    } else for (unsigned i=keys.size();i>1;--i) std::swap(keys[i-1],keys[rng.Next()%i]);
    map.Erase(0,0);
    for (unsigned i=0;i<keys.size();++i) {
        map.Insert(keys[i],tokens[type]+i);
        map.Insert(keys[rng.Next()%(i+1)],tokens[type]+31);
    }
    map.Dump();
    map.Erase(1,1);
    map.Erase(0,1);
    map.Erase(map.Size()-1,map.Size());
    for (unsigned i=0;i<4;++i) {
        auto first=rng.Next()%(map.Size()-3);
        map.Erase(first,first+1+rng.Next()%3);
    }
    map.Dump();
    if (round%2==0) map.Erase(0,map.Size());
    for (unsigned i=0;i<6;++i) map.Insert(keys[rng.Next()%keys.size()],tokens[type]+i);
    if (round%3==2) while (map.Size()) {
        auto index=rng.Next()%map.Size();
        map.Erase(index,index+1);
    }
    map.Dump();
    std::putchar('\n');
}
} // namespace ruletrees
