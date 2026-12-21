#pragma once
#include "neuraldraw_fixture.h"

namespace neuraltext {
using neuraldraw::Bits;
using neuraldraw::Check;
using neuraldraw::Record;
using neuraldraw::U;

struct Entry {
    float x,y;
    std::string name;
    int height;
    U color;
};
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver::Setup();
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        U seed=0x6695f0+i;
        auto next=[&] { seed=seed*1664525+1013904223;return seed>>8; };
        U lengths[]={0,1,15,16,17,27,112};
        U reserve=i%3 ? 18:i%6;
        Driver d(reserve,i%2);
        for (U j=0;j<10;++j) {
            U length=lengths[(i+j)%7];
            Entry item{float(next()%400)*.375f,-float(next()%200)*.125f,
                       std::string(length,char('a'+j)),int(10+j),next()|0xff000000};
            U index=j%3==0 ? j:next()%(j+1);
            d.Insert(index,item);
        }
        d.Alias(i%4,i%10);
        d.Alias(11,i%11);
        d.Dump();
        d.Truncate(i%12);
        d.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace neuraltext