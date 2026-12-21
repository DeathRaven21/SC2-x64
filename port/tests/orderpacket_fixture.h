#pragma once
#include "simcommand_fixture.h"

namespace orders {
using simcon::U;
using simcon::Check;
using simcon::Output;
struct Trial {
    U kind,words[32];
    bool clear,immediate;
    std::vector<U> ids,cells;
    std::string blueprint,lua;
    Trial(U i) {
        floats::Random r{0x7f2430u+i};
        kind=i%3;
        for (U& word:words) word=r.Next();
        words[3]=i%46;
        words[4]=(i/3)%4;
        words[9]=(i/12)%4;
        if (i%9==6) words[6]=0x7f800001;
        if (i%9==7) words[13]=0xff800001;
        if (i%2==0) words[14]=~0u;
        if (i%11==0) words[15]=words[19]=words[30]=0x7f800011;
        clear=(i/3)&1;immediate=(i/6)&1;
        for (U k=0;k<i%22;++k) ids.push_back(0x200000u+(r.Next()%15)*59);
        for (U k=0;k<i%19;++k) cells.push_back(r.Next());
        constexpr const char* blueprints[]={"","UeF\\unit","Long\\BlueprintName_123","MiSSing","A",""};
        blueprint=blueprints[(i/5)%6];
        constexpr const char* payload[]={"nil","3.125","-0.0625","'order'","{}",
            "{'attack',32,true,{42,false}}","{x=13}","false","true","'long message for unit'"};
        lua=std::string("v=")+payload[i%10];
    }
};
struct Wire {
    std::vector<char> bytes;
    void Capture(const char* data,U count) {
        Check(count>3 && U(data[0])>=15 && U(data[0])<=17);
        bytes.assign(data,data+count);
        for (char b:bytes) std::printf("%02x",uint8_t(b));
        std::putchar('|');
    }
};
template<class Driver> int Cases(int n) {
    Driver d;
    for (int i=0;i<n;++i) {
        d.Run(Trial(i));
        std::puts("");
    }
    return 0;
}
} // namespace orders
