#pragma once
#include "disk_fixture.h"
#include <direct.h>
#include <process.h>

namespace gsmsession {
using U=unsigned;
using Byte=unsigned char;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"gsmsession check %d\n",line);std::abort(); }
}
inline const char* const init=R"(
function import(path)
    return {SetupCampaignSession=function(scenario,name,count,one,two,three)
        return {scenarioInfo=scenario,scenarioMods={path},teamInfo={{name,count,one,two,three}},
                RandomSeed=93217,createReplay=true,playerName=name}
    end}
end
)";
struct Trial {
    U i;
    bool Large() const { return i%23<5; }
    U Flags() const {
        if (i%29==5) return 5;
        constexpr U flags[]={1,0,2,3,4,6};
        return flags[i%6];
    }
    bool Campaign() const { return i%17==12; }
    U Humans() const { return Large()?4+(i/5)%5:1+(i/6)%3; }
    bool Extra() const { return Humans()<8 && (i/5)%2 && !(Flags()&4); }
    bool Observer(U j) const { return j && (j+1==Humans()) && (i/4)%2; }
    U Count() const { return Humans()+Extra(); }
    U Id(U j) const {
        const U ids[]={57,0x80001234,32,9,501,15,2048,0xfffffe02};
        return j<Humans()?ids[(j+i/3)%(Large()?8:3)]:122;
    }
    U Local() const { return Id((i/7)%Humans()); }
    std::string Name(U j) const { return std::string((i/3+j)%26,char(65+j))+"_"+std::to_string(i); }
    Byte Faction(U j) const { return Byte((i+3*j)%4); }
    U Seed() const { return 0xa3524c89u*(i+1); }
    bool Opt() const { return i%5<2; }
    bool Ranked() const { return i%7>2; }
    int Owner() const { return (i%11==3)?-1:int(3+i); }
    bool ViaLaunch() const { return (i/9)%2; }
    std::vector<U> Peers() const {
        std::vector<U> result;
        if (Campaign() || (std::strcmp(Map(),"test") && std::strcmp(Map(),"longname") && std::strcmp(Map(),"eight"))) return result;
        for (U j=0;j<Humans();++j)
            if (Id(j)!=Local() && (i+j)%4!=1) result.push_back(Id(j));
        if (i%3==1) result.push_back(0xff006543);
        if (i%5==4) result.push_back(39);
        return result;
    }
    const char* Map() const {
        if (i%31==30) return "missing";
        if (!Campaign()) {
            if (i%13==11) return "incomplete";
            if (i%19==18) return "tiny";
            if (i%11==9) return "other";
        }
        if (Large()) return "eight";
        return (i/3)%2?"longname":"test";
    }
};
inline void Player(U slot,U id,int army,int index,int team,Byte faction,bool human,bool observe,
                   U source,const std::string& name,const std::string& group) {
    std::printf(" p%u.%u.%d.%d.%d.%u.%u.%u.%u[%s][%s]",slot,id,army,index,team,
                faction,human,observe,source,name.c_str(),group.c_str());
}
inline void Launch(U a,U b,U c,U index,const std::string& name,int army,U flag,U seed) {
    std::printf(" L%u.%u.%u.%u[%s].%d.%u.%u",a,b,c,index,name.c_str(),army,flag,seed);
}
inline void Bytes(const std::string& data) {
    static const char hex[]="0123456789abcdef";
    std::string out(" ");
    for (unsigned char ch:data) {
        out+=hex[ch>>4];
        out+=hex[ch&15];
    }
    std::fwrite(out.data(),1,out.size(),stdout);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    auto dir="tmp_gsmsession_"+std::to_string(_getpid());
    Check(!_mkdir(dir.c_str()));
    std::vector<std::string> paths;
    auto save=[&](const char* name,std::string code) {
        paths.push_back(dir+"/"+name);
        disk_fixture::Save(paths.back().c_str(),disk_fixture::Bytes(code.begin(),code.end()));
    };
    save("dataInit.lua","a='ARMY_1'");
    auto scenario=[&](const char* name,std::string teams) {
        save(name,"ScenarioInfo={map='/maps/test/Skirmish land.scmap',Configurations={standard={"+teams+"}}}");
    };
    scenario("test_scenario.lua","teams={{name='FFA',armies={a,'ARMY_2','ARMY_3','ARMY_4'}}}");
    scenario("longname_scenario.lua","teams={{name='custom'},{name='ffa',armies={a,'ARMY_22','ThirdArmyWithLongName','z','y','x'}},{name='FFA',armies={'late'}}}");
    scenario("incomplete_scenario.lua","");
    scenario("eight_scenario.lua","teams={{name='FFA',armies={a,'ARMY_2','ARMY_3','ARMY_4','ARMY_5','ARMY_6','ARMY_7','ARMY_8'}}}");
    scenario("tiny_scenario.lua","teams={{name='FFA',armies={a}}}");
    scenario("other_scenario.lua","teams={{name='other',armies={a,'ARMY_2'}}}");
    {
        Driver driver(dir.c_str());
        for (U i=0;i<n;++i) {
            std::printf("%u",i);
            driver.Step(Trial{i});
            std::putchar('\n');
        }
    }
    for (auto& f:paths) Check(!std::remove(f.c_str()));
    Check(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace gsmsession
