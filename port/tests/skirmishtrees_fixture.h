#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace skirmishtrees {
using U=unsigned;
inline void Check(bool condition) { if (!condition) std::abort(); }
inline void Flag(int key,bool set) { std::printf(" %d=%u",key,unsigned(set)); }
inline void Level(int key,float value) {
    U bits;
    std::memcpy(&bits,&value,4);
    std::printf(" %d=%08x",key,bits);
}
inline void Name(const std::string& key,bool set) { std::printf(" %s=%u",key.c_str(),unsigned(set)); }

template<class Client> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Client view;
        U seed=i;
        auto next=[&] { seed=seed*1664525+1013904223;return seed>>9; };
        U size=next()%32;
        for (U j=0;j<size;++j) {
            int key=int(next()%37)-18;
            if (i%8==0) key=int(j);
            if (i%8==1) key=-int(j);
            if (i%8==2) key=j%2?-int(j):int(j);
            view.Set(key,(next()&1)!=0);
            view.AddLevel(key,float(int(next()%801)-400)*0.125f);
        }
        for (U j=0;j<i%12;++j) {
            auto key=(j%3?"AI-":"Player with a long name ")+std::to_string(next()%11);
            view.AddName(key,(j&1)!=0);
        }
        for (U j=0;j<6;++j) {
            int key=int(next()%39)-19;
            U pos=next()%(view.Size()+1);
            view.Insert(pos,key,(next()&1)!=0);
        }
        view.Dump();
        U first=next()%(view.Size()+1),last=next()%(view.Size()+1);
        if (first>last) std::swap(first,last);
        if (i%5==0) first=0;
        if (i%7==0) last=view.Size();
        view.Erase(first,last);
        view.Dump();
        view.Copies(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmishtrees
