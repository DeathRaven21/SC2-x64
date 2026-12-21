#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace armyability {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Sample {
    U i;
    std::string name,script;
    int tick;
    Sample(U i) : i(i),name(i*13%42,'a'+i%26),tick(int(i)*15) {
        const char* fields[]={"nil","0","-1","1","2.95","-2.75","false","'9'","{}","17","-2147483648"};
        script=std::string("x=setmetatable({InitialUses=")+fields[i%11]+",MaxUses="+fields[i/11%11]+
            "},{__index={InitialUses=19,MaxUses=21}})";
    }
};

inline void Show(bool enabled,bool active,int state,int activation,int cooldown,
                 int uses,int maxUses,const char* name) {
    std::printf("%d%d %d %d %d %d %d %s|",enabled,active,state,activation,cooldown,uses,maxUses,name);
}

template<class Driver>
int Cases(unsigned count,const char* path) {
    Driver::Init();
    for (U i=0;i<count;++i) {
        Sample s(i);
        Driver driver(s);
        driver.Timers(s.tick);
        driver.Arrays(s.i);
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        driver.Save(file);
        long size=std::ftell(file);
        Check(size>64);
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        driver.Load(file);
        Check(std::ftell(file)==size);
        std::fclose(file);
        std::putchar('\n');
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace armyability
