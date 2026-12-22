#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace unitatmouse {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Wire(const char* data,unsigned bytes) {
    std::printf(" packet");
    for (U i=0;i<bytes;++i) std::printf("%02x",unsigned(std::uint8_t(data[i])));
}
inline void Lookup(const char* key) { std::printf(" key<%s>",key); }
struct Plan {
    bool active,mobile;
    unsigned char x,z;
    float cursor[3];
    const char* name;
    char script[200];
    explicit Plan(U i) {
        active=i%13!=0;
        mobile=((i/12+i)%3)==0;
        x=1+((i/3)%9);
        z=1+(i*7+i/19)%12;
        cursor[0]=float(int(i*269%1579)-483)*.125f;
        cursor[1]=193.5f;
        cursor[2]=float(int(i*151%1343)-309)*.125f;
        name=(i+i/11)%2?"uxl0046":"UNITS/ACU_LongName_01.BP";
        static const char* const args[]={
            "",",0",",1.9,2.25,-3.75",",-2,0,0,0",",255,1,2,-1.75",",2,'2.5',4,'8.25'",
            ",nil,nil,false,'2'",",256,true,1.5,0.15",",1.25,-4.75,3.125,-0.0003,9",
            ",3,0.0004,0.01,1.570796",",32768,-33,0.75,0.25",",0,-0.5,-0.5,-0.5"};
        std::snprintf(script,sizeof(script),"CreateUnitAtMouse('%s'%s)",
                      i%4?"UxL0046":"TeSt\\\\Long_Name_Test.01",args[i%12]);
    }
};
template<class Runner> int Run(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):512;
    Runner runner;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        runner.Test(Plan(i));
        std::puts("");
    }
    return 0;
}
} // namespace unitatmouse
