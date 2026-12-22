#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace wldsessionlua {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
constexpr U maxClients=33;
struct Case {
    U i;
    U Count() const {
        constexpr U sizes[]={1,3,2,4,7,32,33,3};
        return sizes[i%8];
    }
    U Phase() const { return i%15; }
    U Local() const { return (i*7+9)%Count(); }
    int Speed() const { return int(i%31)-15; }
    bool Present() const { return (i%13)!=1; }
    bool Replay() const { return (i/4)&1; }
    bool Restricted() const { return (i/2)&1; }
    int Focus() const { return i%3==0?-1:int(i%2); }
    bool Army() const { return Focus()>=0 && i%7!=4; }
    U Id(U slot) const { return ~0u-(i*32771+slot*709); }
    std::string Name(U slot) const { return (slot%3==1?"long player name ":"p")+std::to_string(slot); }
    bool Active(U slot) const { return ((slot+i)%3)!=1; }
    float Latency(U slot) const { return float(slot+i%5)*.25f; }
    float Quiet(U slot) const { return float(int(slot)-int(i%17))*.5f; }
    U Word(U slot,U w) const {
        if (w==0) return 1u<<((i+slot)&31);
        return slot%2 ? 1u<<((i+slot*3)&31):0;
    }
    U Requesters(U slot) const { return (slot+i)%3; }
    U Sender(U slot,U j) const { return (slot+4*j+1)%Count(); }
    bool Launch() const { return !(i%7); }
    std::string Script() const {
        static const char* speeds[]={"2","-4.75","'6.25'","false","nil","{}","2147483648","'oops'",""};
        static const char* sends[]={
            "'hello'","1,'local'","2,'other'","{1,1,2,3},'group'","'1','string'",
            "{x=1,y=4},42","33,'rotated'","0,'last'","-1,'penultimate'",
            "false, 'bad'","2.75,1,'final'","nil","{1},string.rep('x',320)",
            "{1,3},{'one',false,3}","{1,34,0},'a\\000b'","{1,'2',3},'mixed'",
            "1,function() end","{},true","1.9,'fractional'","{[4]=1,[8]=2},'sparse'"
        };
        std::string code="result='' function r(x) result=result..tostring(x)..',' end\n"
                         "r(WorldIsLoading()) r(WorldIsPlaying()) r(GetGameSpeed())\n"
                         "local c=GetSessionClients() r(table.getn(c))\n"
                         "for i=1,table.getn(c) do local v=c[i]\n"
                         "r(v.name) r(type(v.uid)) r(v.uid) r(v.connected) r(v.ping) r(v.quiet) r(v['local'])\n"
                         "r(table.concat(v.authorizedCommandSources,'/')) r(table.concat(v.ejectedBy,'/')) end\n";
        code+="SetGameSpeed("+std::string(speeds[i%9])+")\n";
        code+="EjectSessionClient("+std::to_string(i%Count()+1)+".75)\n";
        code+="SessionSendChatMessage("+std::string(sends[(i/3)%20])+")\n";
        if (Launch())
            code+="LaunchSinglePlayerSession({scenarioInfo={map='fixture'},scenarioMods={},"
                  "teamInfo={{name='first'}},RandomSeed=42,createReplay=false,playerName='local'})\n"
                  "r(WorldIsLoading()) r(WorldIsPlaying())\n";
        return code;
    }
};
inline void Speed(int n) { std::printf("S%d ",n); }
inline void Eject(U i) { std::printf("E%u ",i); }
inline void Send(U i,const void* data,U n) {
    std::printf("C%u/",i);
    for (U k=0;k<n;++k) std::printf("%02x",static_cast<const unsigned char*>(data)[k]);
    std::putchar(' ');
}
inline void Launch(U phase,const char* map,U count) { std::printf("L%u/%s/%u ",phase,map,count); }
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Host host;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        host.Test(Case{i});
    }
    return 0;
}
} // namespace wldsessionlua
