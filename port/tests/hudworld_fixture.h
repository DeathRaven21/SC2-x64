#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace hudworld {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Switch(U panel,U state) { std::printf(" %u:%u",panel,state); }
inline void Tip(bool result,U index,const char* key,float elapsed) {
    std::printf(" %u:%u:%s:%g",result,index,key,elapsed);
}
struct Trial {
    U n;
    int Reason() const { return (n&1)?4:int(n/2%13); }
    bool CampaignSummary() const { return n&2; }
    bool MultiplayerSummary() const { return n&4; }
    bool Changed() const { return n&8; }
    U Phase() const { return n/16%15; }
    bool Pending() const { return n&512; }
    bool Loaded() const { return n&1024; }
    U Current() const { return n/4%4; }
    bool Attached() const { return n&1; }
    bool HasScene() const { return n&2; }
    U Count() const { return n/16%4; }
    std::string Key(U index) const {
        return std::string((n/4+index*11)%32,char('a'+index));
    }
};
template<class Host> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):2048;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        Host trial{Trial{U(i)}};
        trial.CheckExit();
        trial.Start();
        trial.Scenes();
        for (U j=0;j<6;++j) {
            U mask=U(i)+j;
            trial.Show(j%3,mask&1,mask&2,mask&4);
        }
        std::puts("");
    }
    return 0;
}
} // namespace hudworld
