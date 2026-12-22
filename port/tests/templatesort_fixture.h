#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace templatesort {
using U=unsigned;
inline U trial;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"trial %u line %u\n",trial,line);
        std::abort();
    }
}
struct Row {
    U index,y,z;
    std::string name;
};
using Input=std::vector<Row>;
inline void Record(const Input& entries,float x,U y,U z,U index,const std::string& name) {
    Check(x>=0 && x<entries.size());
    auto& value=entries[U(x)];
    Check(value.index==index && value.name==name && value.z==z);
    Check(y==value.y || ((value.y&0x7f800000u)==0x7f800000u &&
                          (value.y&0x7fffffu) && y==(value.y|0x400000)));
    std::printf(" %u%c",U(x),y==value.y?'.':'!');
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):2048;
    floats::Random random{0xa935b0};
    for (trial=0;trial<n;++trial) {
        U count=trial%127;
        Input entries;
        for (U i=0;i<count;++i) {
            U key=random.Next();
            switch ((trial/11)%6) {
                case 0: key=i;break;
                case 1: key=~i;break;
                case 2: key%=5;break;
                case 3: key=99;break;
                case 4: key=0x80000000u-key%8;break;
            }
            U y=trial%9==8?((i&1?0xff800001u:0x7f800001u)+i):random.Next()&0xfeffffffu;
            std::string name(random.Next()%48,char(33+i));
            if (name.size()>15) name[5]=0;
            entries.push_back({key,y,random.Next()&0xfeffffffu,name});
        }
        std::printf("%u",trial);
        Driver::Sort(entries,trial%11);
        std::putchar('\n');
    }
    return 0;
}
} // namespace templatesort
