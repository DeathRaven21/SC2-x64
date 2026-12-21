#pragma once
#include "simcommand_fixture.h"

namespace orderflow {
using simcon::Check;
using simcon::Number;
using simcon::U;
using simcmd::Id;
constexpr U nUnits=6;
struct Input {
    U trial;
    U mode,source,number,flags[nUnits],type;
    bool cheats,clear,repeat,stop,eject;
    std::vector<U> selected;
    bool validate;
    bool Mobile(U j) const { return ((j+trial)%3)!=0; }
    U Capabilities(U j) const { return (j+trial)%7 ? ~0u : 0; }
    explicit Input(U i,bool useValidator) : trial(i),validate(useValidator) {
        floats::Random random{0x87c520u+i};
        mode=i%4;
        source=i%37==0?5:i%3;
        number=((i%13 ? source : (source+1)%3)<<24)+i+1;
        type=i%9==8 ? 33 : i%7==6 ? 12 : 2;
        cheats=(i/4)%2;clear=(i/8)%2;
        repeat=i%5==0;
        stop=i%11==0;
        eject=i%17==0;
        for (U j=0;j<nUnits;++j) {
            flags[j]=i%16<4?1:random.Next()%7;
            if (i%29 && random.Next()%5) selected.push_back(Id(j));
        }
        selected.push_back(Id(nUnits+3));
        if (validate) {
            type=(i&2) ? 3 : 41; // submerge and position escort
            mode=(i&1)*2;
            for (U j=0;j<nUnits;++j) if (!flags[j]) flags[j]=1;
        }
    }
};
struct Edit {
    U id,offset,unit,amount,decrement,newType,target[5];
    bool cells,cancel,deny;
    float point[3]{};
    std::vector<U> packed;
    Edit(const Input& t) {
        U i=t.trial;
        floats::Random random{0x7f37d0u+i};
        id=t.number+(i%19==3);offset=i%5;
        unit=Id(offset);
        U values[]={0,1,2,3,10,~0u,0x7fffffffu};
        amount=values[(i/4)%7];decrement=values[(i/19)%7];
        newType=(i/4)%5==1?2:9;
        cells=i%7<4;cancel=i%11<6;deny=i%8==5 || i%13==8;
        target[0]=(i/7)%3;target[1]=Id(47);
        for (U j=0;j<3;++j) {
            target[2+j]=random.Next();
            auto v=random.Next();
            std::memcpy(point+j,&v,4);
        }
        for (U j=0;j<i%29;++j) packed.push_back(random.Next());
    }
};
inline void Record(const char* bytes,U size) {
    std::putchar('R');
    for (U i=0;i<size;++i) std::printf("%02x",uint8_t(bytes[i]));
}
inline void Wake(U i) { std::putchar('W');Number(i); }
inline void ReportAdvance(U beat) { std::putchar('B');Number(beat); }
inline bool Admit(U id,U type,bool clear,const std::vector<U>& selected) {
    std::putchar('A');Number(id);Number(type);Number(clear);
    for (U u:selected) Number(u);
    return id!=Id(4);
}
template<class Driver> int Cases(unsigned count,bool validate=false) {
    for (U i=0;i<count;++i) {
        Input trial(i,validate);
        {
            Driver driver(trial);
            driver.Run(trial);
        }
        std::puts("");
    }
    return 0;
}
} // namespace orderflow
