#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace hoverexperience {
using U=std::uint32_t;
inline void Check(bool condition) { if (!condition) std::abort(); }
inline constexpr auto script=R"lua(
module={Experience={
    empty={ExperienceToLevel={}},
    normal={ExperienceToLevel={35,10,70,120,50}},
    repeated={ExperienceToLevel={21,5,5,21,1,3,0,3}},
    signed={ExperienceToLevel={7,-1,0,14,-12,34}},
    decimal={ExperienceToLevel={1.5,23.75,3.9,0,150.001}},
    large={ExperienceToLevel={2147483647,2,1000000000,300,50}},
}}
)lua";
inline constexpr const char* keys[]{"empty","normal","repeated","signed","decimal","large"};

struct Identity {
    std::vector<std::uintptr_t> nodes;
    std::vector<int> values;
    void Item(std::uintptr_t address,int value) {
        auto it=std::find(nodes.begin(),nodes.end(),address);
        if (it==nodes.end()) {
            nodes.push_back(address);
            values.push_back(value);
            std::printf("%02x:%d,",unsigned(nodes.size()),value);
        } else {
            auto index=it-nodes.begin();
            Check(values[index]==value);
            std::printf("%02x",unsigned(index+1));
        }
    }
};

template<class T>
void Lists(U seed) {
    T a,b;
    Identity ids;
    auto dump=[&] { std::putchar(' ');a.Print(ids);std::putchar('/');b.Print(ids); };
    U count=seed%48;
    for (U i=0;i<count;++i) {
        U bits=(seed+i*97)*2654435761u;
        int value=(bits&8)?int(bits%11)-5:int(bits);
        auto& list=(bits&2)?a:b;
        list.Insert((bits&1)?bits%(list.Size()+1):list.Size(),value);
    }
    dump();
    a.Swap(b);
    a.Swap(a);
    a.Sort();
    b.Sort();
    dump();
    a.Merge(b);
    a.Merge(a);
    dump();
    if (a.Size()>2) {
        U first=seed%(a.Size()-1);
        U n=1+seed%(a.Size()-first);
        b.Splice(0,a,first,n);
        if (b.Size()>1) b.Splice(0,b,1,b.Size()-1);
        dump();
    }
    U n=b.Size()?seed%(b.Size()+1):0;
    a.Copy(seed%(a.Size()+1),b,0,n);
    dump();
    a.Erase(a.Size());
    if (a.Size()) a.Erase(seed%a.Size());
    b.Clear();
    dump();
}

template<class Values,class Player>
int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):32;
    Player player;
    for (int i=0;i<n;++i) {
        U seed=U(i)*2654435761u;
        U points[]{0,5,10,21,50,120,150,0x7fffffffu,0xfffffff4u,0xffffffffu,seed%200,seed};
        auto rank=player.Read(keys[unsigned(i)%6],points[(unsigned(i)/6)%12]);
        std::printf("%d %u %u %u",i,rank[0],rank[1],rank[2]);
        Lists<Values>(seed);
        std::putchar('\n');
    }
    return 0;
}
} // namespace hoverexperience
