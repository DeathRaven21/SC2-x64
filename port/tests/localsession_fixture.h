#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace localsession {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::int64_t Ticks(U i) { return 0x1fffff630LL+4567LL*i; }
inline std::string Script(U i) {
    static const char* seeds[]={"nil","0","1","-1993","42.875","'4321'","-0.9","false","'bad'",
                                "2147483648","4294967295","-2147483650","'4294967298'"};
    static const char* flags[]={"false","true","nil","0","'on'","{}"};
    static const char* mods[]={"{}","nil","{true,false}","{'abc\\000def',{'x','y'}}",
                               "{a={version=3,active=false},[12]='names'}"};
    std::string out="local teams={}\n";
    for (U j=0;j<i%17;++j) {
        auto v=std::to_string((j+1)*543+i);
        auto key=(i&1)?"'army"+v+"'":std::to_string(j+1);
        out+="teams["+key+"]={name='Name"+v+"',id="+v+",group={"+v+",false,'abc'}}\n";
    }
    auto name=std::string((i*7)%67,char('A'+i%26));
    auto map=std::string((i*11)%97,char('a'+i%26));
    out+="setup={scenarioInfo={map='"+map+"',nested={1,2.5,'3',false}},scenarioMods=";
    out+=mods[(i/3)%5];
    out+=",teamInfo=teams,RandomSeed=";
    out+=seeds[(i/3)%13];
    out+=",createReplay=";
    out+=flags[(i/7)%6];
    out+=",playerName='"+name+"'}\n";
    if (i%13==0) out+="setmetatable(setup,{__index={RandomSeed=555,createReplay=true,scenarioMods={7}}})\n";
    return out;
}
inline void Show(U seed,U armies,bool record,const std::string& map,const std::string& name) {
    std::printf("%u %u %d [%s] [%s]",seed,armies,record,map.c_str(),name.c_str());
}
inline void Bytes(const std::string& data) {
    std::putchar(' ');
    for (unsigned char c:data) std::printf("%02x",c);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Driver driver;
    for (U i=0;i<n;++i) {
        driver.Test(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace localsession
