#pragma once
#include "asyncnetwork_fixture.h"
#include <array>
#include <cstring>

namespace gamefinder {
using asyncnetwork::U;
using asyncnetwork::Check;
using gsmreceive::Bits;
using Id=std::uint64_t;
inline unsigned long long Wide(Id value) { return static_cast<unsigned long long>(value); }
inline Id Number(U seed) {
    Id universe=seed%11;
    Id kind=seed/11%16;
    Id instance=seed/176%4;
    U account=(seed/704)%2?Bits(seed,2):0;
    return (universe<<56)|(kind<<52)|(instance<<32)|account;
}
struct Trial {
    U i;
    U flags() const { return Bits(i,5); }
    U distance() const { return i%4; }
    Id ticket() const { return (Id(Bits(i,8))<<32)|Bits(i,19); }
    Id user() const { return i%5==0?0:0x110000100000000ULL|Bits(i,84); }
    bool enabled() const { return !!(i&1); }
    bool mismatch() const { return !!(i&2); }
    U count() const { return i%10; }
    bool failed() const { return i%13==3; }
    bool lateListener() const { return i%7==1; }
    Id lobby(U index) const {
        if ((index+i)%11==0) return Number(i+index*21);
        return 0x180000000000000ULL | (Id(Bits(i,index%6))<<8) | (index%6);
    }
    U base=0;
    Id at(U index) {
        Check(index<count());
        Id id=lobby(index);
        std::printf(" at%u.%llx",index,Wide(id));
        return id;
    }
    std::string data(Id id,const char* key) const {
        std::string k=key;
        std::printf(" %s",key);
        U n=U(id)+i;
        if (k=="LobbyReady") return base?"1":n%3==0?"0":n%3==1?"1":"10";
        if (k=="name") return !base && n%5==0?"":"MockLobby"+std::to_string(n);
        if (k=="OwnerId") return std::to_string(id+712);
        if (k=="CheatsEnabled" || k=="AllowObservers") return n%3==0?"1":n%3==1?"10":"0";
        if (k=="ScenarioName" || k=="ScenarioFilePath" || k=="Password" ||
            k=="VictoryCondition" || k=="FogOfWar" || k=="PreBuiltUnits" || k=="NoRushOption")
            return k+"_"+std::to_string(n+base);
        if (k=="HasPassword" || k=="PrivateGame" || k=="Ranked" || k=="DLC1Enabled")
            return n%4==0?"01":n%4==1?"0":n%4==2?"2":"1";
        return std::to_string(int(Bits(n+base,U(k.size()))%80000000)-40000000)+".2";
    }
};
struct Listing {
    Id id,owner,source;
    std::string name,scenario,path,victory,fog,prebuilt,rush,code;
    int cap,timeouts;
    unsigned slots,used,mode;
    bool cheats,observers,locked,privateGame,ranked,dlc;
    float minRating,maxRating,rating;
    void Print() const {
        std::printf(" game(%llx,%llx,%llx %s %s %s %s %s %s %s %s %d %d %u %u %u %d%d%d%d%d%d %.f %.f %.f)",
                    Wide(id),Wide(owner),Wide(source),name.c_str(),scenario.c_str(),path.c_str(),
                    victory.c_str(),fog.c_str(),prebuilt.c_str(),rush.c_str(),code.c_str(),
                    cap,timeouts,slots,used,mode,int(cheats),int(observers),int(locked),
                    int(privateGame),int(ranked),int(dlc),double(minRating),double(maxRating),double(rating));
    }
};
inline std::string TextKey(U i) {
    return "copied"+std::string((i%9)*7,'Z')+std::to_string(i);
}
inline std::string TextValue(U i) {
    return std::string((i%8)*9,char('a'+i%26));
}
inline void Done(bool success) { std::printf(" done%d",success); }
inline void RequestData(Id lobby) { std::printf(" request%llx",Wide(lobby)); }
inline void List(Id request,bool active) { std::printf(" list%d.%llx",active,Wide(request)); }
inline void Data(bool active) { std::printf(" data%d",active); }
inline void Filter(const char* key,const char* value,int comparison) {
    std::printf(" filter(%s,%s,%d)",key,value?value:"",comparison);
}
inline void Numeric(const char* key,int value,int comparison) {
    std::printf(" number(%s,%d,%d)",key,value,comparison);
}
inline void Near(const char* key,int value) { std::printf(" near(%s,%d)",key,value); }
inline void Distance(U distance) { std::printf(" distance%u",distance); }
inline void Limit(U max) { std::printf(" limit%u",max); }
inline void State(U status,U active,U count,U pending,Id ticket) {
    std::printf(" state%u.%u.%u.%u.%llx",status,active,count,pending,Wide(ticket));
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Trial t{i};
            Host host(t);
            for (U j=0;j<16;++j) std::printf("%d",int(host.Valid(Number(i*16+j))));
            host.Show();
            host.Terms({"cancelled","pre-existing query terms"});
            host.FilterSet();
            host.Terms({"query",std::to_string(t.flags())+" synthetic term",""});
            if (!t.lateListener()) host.Listen();
            host.Search();
            if (i%19==6) {
                host.Cancel();
                host.Show();
                host.Search();
            }
            host.Pump();
            host.Show();
            host.Listen();
            t.base=1;
            for (U j=0;j<t.count();++j) {
                auto id=t.lobby(j);
                host.Update(id,id+1);
                host.Update(id,id);
                host.Lookup(id);
            }
            host.Show();
            host.Clear();
            host.Show();
            if (i%21==3) {
                host.Search();
                host.Cancel();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gamefinder
