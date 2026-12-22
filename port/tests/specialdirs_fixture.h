#pragma once
#include "userdirectories_fixture.h"
#include <string>

namespace specialdirs {
using userdirectories::Check;
using userdirectories::U;
struct Trial : userdirectories::Trial {
    bool Available() const { return i%5<3; }
    const char* Input() const {
        constexpr const char* values[]={"SaveGame","Replay","CampaignSave","SFT_SaveGame",
            "SFT_CAMPAIGNSAVE","SFT_Replay","sft_Replay","ScReEnShOt","0","1","2","3","-1",
            "SaveGame|Replay","Replay|2","0x80","replay","SFT_"," SFT_Replay",""};
        return values[i%20];
    }
    std::string Setup() const {
        const char* values[]={"true","false","nil","1","0","'false'","{}","''"};
        return Script()+" enabled="+values[(i/3)%8];
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t{{i}};
        d.Setup(t);
        int value=int(0x13579bdfu+i);
        bool ok=d.Parse(t.Input(),value);
        std::printf("%u %d %d %d ",i,ok,value,d.Enabled());
        for (U k=0;k<5;++k) std::printf("[%s]",d.Part(k).c_str());
        std::putchar('\n');
    }
    return 0;
}
} // namespace specialdirs