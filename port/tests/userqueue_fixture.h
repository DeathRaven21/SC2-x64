#pragma once
#include "usercommands_fixture.h"

namespace userqueue {
using namespace usercommands;

template<class Driver> void Case(U i) {
    Driver q;
    U beat=0xfffffffd+i;
    U ids[12];
    for (U k=0;k<12;++k) ids[k]=k%5 ? k%8:33;
    q.Apply(ids,i%13);
    q.Read();
    q.Add(1,beat,~0u);
    q.Add(2,beat,0xff000004);
    q.Add(4,beat+1,3);
    q.Add(5,beat+1,33);
    q.Remove(1,beat+2);
    q.Read();
    q.Advance(beat);
    q.Read();
    q.Apply(ids,8);
    q.Read();
    q.Advance(beat+1);
    q.Read();
    q.Advance(beat+2);
    q.Read();
    for (U k=0;k<20;++k) q.Add((i+k)%8,beat+3+k/5,~0u);
    q.Read();
    q.Clear(beat+7);
    q.Read();
    q.Add(3,beat+7,~0u);
    q.Add(3,beat+8,~0u);
    q.Add(6,beat+8,3);
    q.Remove(3,beat+9);
    q.Read();
    q.Advance(beat+7);
    q.Read();
    q.Advance(beat+9);
    q.Read();
    q.Apply(ids,0);
    q.Read();
    std::putchar('\n');
}
template<class Driver> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<count;++i) Case<Driver>(i);
    return 0;
}
} // namespace userqueue
