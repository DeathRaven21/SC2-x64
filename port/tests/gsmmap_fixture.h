#pragma once
#include "disk_fixture.h"
#include <direct.h>
#include <process.h>

namespace gsmmap {
using U=unsigned;
using Byte=unsigned char;
struct Player {
    U id;
    Byte slot,start;
    void Print(U kind,U reason=0) const {
        std::printf(" %u:%u.%u.%u.%u",kind,id,slot,start,reason);
    }
};
struct Trial {
    U i;
    bool Direct() const { return i%4==0; }
    bool Change() const { return i%4!=2; }
    std::string Path() const {
        const char* paths[]={"lobby","nested","noffa","group","empty","unrelated","missing","none","over"};
        return std::string("/maps/")+paths[(i/4)%9]+".lua";
    }
    const char* Map(bool old) const {
        if (old && Change()) return i&1?"SC2_MP_303":"other_long_map_identifier";
        return "sc2_mp_303";
    }
    U Size(bool old) const {
        if (i%7==6) return 3;
        return old ? (i/9)%8:(i/7+i*3)%8;
    }
    Player Entry(bool old,U j) const {
        U rank=old || i%7==6 ? j : (j+(i/11)%5)%9;
        Byte slot=(i%11==5) ? j/2:Byte(Size(old)-1-j);
        return {i*100+(i%13==7?rank/2:rank),slot,Byte((rank+i+(old?0:i%2))%8)};
    }
};
inline void Check(bool result,int line=__builtin_LINE()) {
    if (!result) { std::fprintf(stderr,"gsmmap check %d\n",line);std::abort(); }
}
template<class Client> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1?U(std::atoi(argv[1])):128;
    auto dir="tmp_gsmmap_"+std::to_string(_getpid());
    Check(!_mkdir(dir.c_str()));
    std::vector<std::string> paths;
    auto save=[&](const char* id,std::string body) {
        paths.push_back(dir+"/"+id+".lua");
        disk_fixture::Save(paths.back().c_str(),disk_fixture::Bytes(body.begin(),body.end()));
    };
    auto teams=[&](const char* id,std::string body) {
        save(id,"ScenarioInfo={Configurations={standard={teams={"+body+"}}}}");
    };
    save("dataInit","army='ARMY_1'");
    teams("lobby","{name='FFA',armies={army,'ARMY_2'}},{name='2v2',armies={'Z'}}");
    teams("nested","side={name='fFa',armies={one=1,[6]=false,[80]=3}},{name='Ffa',armies={9}}");
    teams("noffa","{name='other',armies={2,4}}, {name=' FFA',armies={3,5}}");
    teams("group","{name='FFA',armies={}}");
    teams("empty","");
    save("unrelated","ScenarioInfo={Configurations={alternate={}}}");
    save("none","scenario='absent'");
    std::string many;
    for (int i=0;i<261;++i) many+="1,";
    teams("over","{name='FFA',armies={"+many+"}}");
    {
        Client client(dir.c_str());
        for (U i=0;i<n;++i) {
            std::printf("%u",i);
            client.Step(Trial{i});
            std::putchar('\n');
        }
    }
    for (const auto& path:paths) Check(!std::remove(path.c_str()));
    Check(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace gsmmap
