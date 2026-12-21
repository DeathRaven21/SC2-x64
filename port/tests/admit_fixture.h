#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace admit {
using U=std::uint32_t;
constexpr U nUnits=3,count=7;
constexpr U Id(U i) { return i+0x123; }
inline void Show(U x) { std::printf("%x,",unsigned(x)); }
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"admit assertion at %d\n",line);std::abort(); }
}
inline U Bits(float v) { U u;std::memcpy(&u,&v,4);return u; }

enum CategoryId : U {
    Factory,Pod,Carrier,EscapePod,Engineer,NeedMobile,Capture,Reclaimable,Beacon,TransportTag,
    AirStaging,Teleporter,Terminus,Pods,PodStaging,nCats
};
inline U Category(const char* name) {
    const char* tags[]{"FACTORY","POD","CARRIER","ESCAPEPOD","ENGINEER","NEEDMOBILEBUILD",
        "CAPTURE","RECLAIMABLE","FERRYBEACON","TRANSPORTATION","AIRSTAGINGPLATFORM",
        "TELEPORTATION","TELEPORTATIONTERMINUS","PODS","PODSTAGINGPLATFORM"};
    for (U i=0;i<nCats;++i) if (!std::strcmp(tags[i],name)) {Show(0xc0+i);return i;}
    std::fprintf(stderr,"unexpected category %s\n",name);std::abort();
}
inline const char* TableName(U i) {
    static const char* names[]{"actor","other","helper"};
    return names[i];
}
inline const char* Script() {
    return "log='' "
           "function make(name) return {name=name, OnTransportReject=function(self) log=log..self.name end} end "
           "actor=make('A') other=make('B') helper=make('C') "
           "function test(self,other) log=log..(self==other and 'X' or 'Y') return self.value end ";
}

struct Data {
    U type,targetType=1,target=1,caps=~0u,flags=0,queueCount=0,oldType=0,selection=3,participants=3;
    U attached=0,transports=7,motions=7,allowed=7,attributes=7,dead=0,busy=0,submerged=0;
    U mode=2,path=5,kill,ally=0,enemy=0,category[nCats]{},buildable[nUnits]{1,1,1};
    float pos[3]{21,4,22},prior[3]{22,0,24},origin[3]{16,3,22},limit=4,bonus=0;
    bool clear=true,repeat=false,tether=false;
    const char *to="next",*base="none",*from="none",*seed="",*actorBase="base",*queued="next";
    bool Bit(U n) const { return (flags>>n)&1; }
    const char* Configure() const {
        switch (kill) {
        case 0: return "actor.CheckCanBeKilled=false";
        case 1: return "actor.CheckCanBeKilled=test actor.value=false";
        case 2: return "actor.CheckCanBeKilled=test actor.value=0";
        case 3: return "actor.CheckCanBeKilled=test actor.value=true";
        case 4: return "actor.CheckCanBeKilled=test actor.value=''";
        case 5: return "actor.CheckCanBeKilled=test";
        default:return "";
        }
    }
    explicit Data(U n) : type(n%46),kill((n/46)%7) {
        U k=n/46;
        U x=0xa3bfdd29+n*104729;
        auto next=[&]{x^=x<<13;x^=x>>17;x^=x<<5;return x;};
        category[Capture]=category[Engineer]=category[TransportTag]=1;
        category[Reclaimable]=category[PodStaging]=2;
        switch (k) {
        case 0: mode=5;break;
        case 1: target=0;break;
        case 2: target=3;break;
        case 3: target=4;break;
        case 4: target=6;targetType=2;break;
        case 5: target=6;targetType=0;break;
        case 6: caps=0;break;
        case 7: flags=1u<<3;break;
        case 8: dead=1;break;
        case 9: busy=1;break;
        case 10: busy=1;category[Factory]=1;break;
        case 11: queueCount=1;oldType=type;repeat=true;break;
        case 12: queueCount=2;oldType=type;repeat=true;break;
        case 13: queueCount=1;oldType=type;repeat=true;participants=1;break;
        case 14: targetType=2;target=6;oldType=type;queueCount=1;repeat=true;break;
        case 15: clear=false;queueCount=1;oldType=2;tether=true;break;
        case 16: queueCount=1;oldType=10;flags=1u<<4;break;
        case 17: queueCount=1;oldType=9;flags=1u<<5;break;
        case 18: allowed=0;selection=7;break;
        case 19: submerged=3;break;
        case 20: motions=0;category[Factory]=3;break;
        case 21: motions=0;category[Factory]=3;buildable[0]=2;break;
        case 22: flags=1u<<2;category[EscapePod]=1;break;
        case 23: attached=1;break;
        case 24: attached=1;category[Pod]=1;break;
        case 25: attached=1;category[Carrier]=2;break;
        case 26: category[Beacon]=2;queueCount=1;oldType=2;break;
        case 27: category[Teleporter]=2;flags=1u<<1;break;
        case 28: ally=2;break;
        case 29: ally=2;flags=1;break;
        case 30: ally=2;flags=1u<<6;break;
        case 31: pos[1]=std::numeric_limits<float>::quiet_NaN();break;
        case 32: flags=1u<<7;break;
        case 33: pos[0]=72;targetType=2;target=6;break;
        case 34: bonus=.5f;break;
        case 35: mode=1;path=1;break;
        case 36: mode=1;path=7;break;
        case 37: mode=1;path=1;limit=5;break;
        default:
            for (auto& c:category) c=next()&next();
            flags=next();clear=next()&1;
            target=next()%7;targetType=next()%3;caps=k%3 ? ~0u : next();
            attached=(next()%5)==0;transports=next()&7;motions=next()&7;
            allowed=next()&7;attributes=next()&7;ally=next()&3;enemy=next()&3;
            dead=next()&6;busy=next()&6;submerged=next()&next()&7;
            mode=next()%11;path=(next()&1)?5:1;
            selection=next()%8;participants=next()%8;
            queueCount=next()%3;oldType=next()&1?type:next()%46;
            for (auto& v:buildable) v=next()&7;
            repeat=next()&1;
            limit=float(next()%12);bonus=float(next()%7)/2;
            pos[0]=float(next()%18)+12.5f;pos[2]=float(next()%12)+18.25f;
            prior[0]=float(next()%18)+12;prior[2]=float(next()%12)+18;
            queued=k%2?"other":"NeXT";
            break;
        }
        // Dock calls HasCategory on its target without a null check.
        if (type==39 && target>4) target=3;
        if (k>2) switch (k%10) {
        case 0: to="";break;
        case 1: seed="AcToR";to="";break;
        case 2: seed="other";break;
        case 3: to="different";from="DiFFerent";break;
        case 4: base="AcTor";break;
        case 5: base="BaSE";break;
        case 6: base="other";break;
        case 7: to="different";break;
        case 8: to="NEXT";base="NONE";break;
        }
    }
};

template<class T> int Cases(int argc,char** argv) {
    T::Init();
    U total=argc>1?U(std::atoi(argv[1])):4600;
    for (U i=0;i<total;++i) {
        Data d(i);
        Show(i);
        T scenario(d);
        scenario.Run();
        std::puts("");
    }
    return 0;
}
} // namespace admit
