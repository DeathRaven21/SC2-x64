#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace mapsort {
using U=unsigned;
inline void Check(bool b) { if (!b) std::abort(); }
inline std::string Title(U n,U i,U count) {
    U key=(i*179u+n*97u+i*i*3u+19u)%(n%9+2);
    switch (n%7) {
    case 0:return "same title";
    case 1:return std::to_string(count-i);
    case 2:return std::to_string(i);
    case 3:return i%3?"a":"Aa";
    case 4:return key%2?std::string():"long localized title for a map";
    default:return "Arena "+std::to_string(key);
    }
}
inline void Row(U i,const char* name,U pack,U one,U two,U starts) {
    std::printf("|%u %s %u %u%u %u",i,name,pack,one,two,starts);
}
inline void Point(const char* army,int x,int z) {
    std::printf(" %s/%d/%d",army,x,z);
}
template<class Client> int Run(int argc,char** argv) {
    const U counts[]{0,1,2,3,7,15,31,32,33,39,40,41,42,43,48,64,77,99,128,161};
    int trials=argc>1?std::atoi(argv[1]):512;
    for (int n=0;n<trials;++n) {
        Client c;
        U count=counts[n%20];
        for (U i=0;i<count;++i) {
            U at=n%3?i:(i*79u+U(n)*7u+9u)%(i+1);
            c.Add(at,i,Title(n,i,count),(i+n)%4);
        }
        c.StartsAndChoices(n,count);
        if (count>1 && n%7==0) c.PopEqualHeap(count);
        else if (count>1 && n%4==3) c.Shift(count);
        int budget=n/20%4==0?int(count):n/20%4==1?0:n/20%4==2?1:3;
        c.Sort(budget);
        c.Show();
        U first=count?U(n)%count:0,end=first+(count-first)/2;
        c.Erase(first,end);
        c.Show();
        std::putchar('\n');
    }
    Client::Limits();
    return 0;
}
} // namespace mapsort
