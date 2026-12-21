#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace cmdroutes {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Show(U value) { std::printf(" %x",value); }
inline U Bits(float value) { U out;std::memcpy(&out,&value,4);return out; }
inline void Point(float x,float y,float z) { Show(Bits(x));Show(Bits(y));Show(Bits(z)); }
inline void BuildAssist(const char* msg) {
    Check(!std::strcmp(msg,"UNITCOMMAND_BuildAssist not implemented"));Show(0xb7d2b0);
}
inline const char* categories[]={"CARRIER","AIRSTAGINGPLATFORM","TELEPORTATION","TELEPORTATIONTERMINUS",
    "FERRYBEACON","FACTORY","POD","PODSTAGINGPLATFORM","MOBILE","LAND","TRANSPORTATION"};
constexpr U nCats=sizeof(categories)/sizeof(categories[0]);
inline U Category(const char* name) {
    for (U i=0;i<nCats;++i) if (!std::strcmp(name,categories[i])) return i;
    std::abort();
}

struct Data {
    U type,m,mask[nCats]{},target=2;
    bool group,queued,caps,silo,agent,nav,transport,carrier,cargo,byGoal,teleporter,terminus;
    bool blocked=false,attached=false;
    U count=1;
    const char *to="",*from="",*seed="";
    float point[3]{13.75f,-2,19.5f},second[3]{69.0f,0.0f,-9.25f};
    U Ammo() const { return m%3; }
    unsigned Layer() const { return m&1?4:8; }
    const char* Script() const {
        return type==43?"data={Layer='Default',CostumeSets={'alpha','beta'},Apply=false}":
            "data={AbilityId='one'}";
    }
    explicit Data(U i):type(i%46),m(i/46),group(m%4==1 || m%4==2),queued(m%4==2),
        caps(m!=1),silo(m!=2),agent(m!=3),nav(m!=4),transport(m!=5),carrier(m%5==2),
        cargo(m%6!=0),byGoal(m%3==1),teleporter(m%7==0 || m%7==1),terminus(m%7==1) {
        // 0 and 1 are unit indices, 2 means ground, 3 a blip, 4 a missing reference.
        if (type==17 || type==22 || type==34 || type==39 || type==41 || type==42 || type==44)
            target=m%5==0?4:m%5==1?3:1;
        if (type==24 || type==25) {
            count=3;target=m<6?0:m<16?1:m<22?0:m%5==0?4:m%2?3:1;
            if (target==0 && type==24) {
                if (m%3==1) mask[0]|=1;
                if (m%3==2) mask[1]|=1;
                attached=m%2;
            } else {
                switch (m%10) {
                case 0: mask[0]|=2;break;
                case 1: mask[1]|=2;break;
                case 2: mask[2]|=2;break;
                case 3: mask[4]|=2;break;
                case 4: mask[4]|=2;mask[3]|=2;break;
                case 5: mask[5]|=2;break;
                case 6: mask[5]|=2;mask[1]|=2;break;
                case 7: mask[5]|=2;mask[2]|=2;break;
                default: break;
                }
                if (type==25 && target==0 && m==3) count=1;
                if (type==25 && target!=0 && carrier) mask[0]|=1;
            }
        }
        if ((type==26 || type==27) && carrier) mask[0]|=1;
        if (type==38) {
            count=3;
            mask[10]=m%3==0?0:m%3==1?1:2;
            mask[8]=mask[9]=7;
        }
        if (type==39) {
            if (m%3!=1) mask[6]=1;
            if (m%3!=2) mask[7]=2;
        }
        blocked=type==22 && m%3==1;
        switch (m%5) {
        case 0: to="NEXT";break;
        case 1: from="aCtor";break;
        case 2: seed="ACTOR";break;
        case 3: seed="wrong";to="next";break;
        default: break;
        }
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver::Init();
    int n=argc>1?std::atoi(argv[1]):1472;
    for (int i=0;i<n;++i) {
        Data d(i);std::printf("%d",i);
        Driver trial(d);trial.Run();
        std::puts("");
    }
    return 0;
}
} // namespace cmdroutes
