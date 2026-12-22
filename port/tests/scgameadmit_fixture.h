#pragma once
#include "gsmhost_fixture.h"
#include "gsmadmit_fixture.h"

namespace scgameadmit {
using admission::Check;
using admission::Byte;
using admission::U;
struct Trial {
    U i;
    Byte Count() const { return Byte(i%13); }
    Byte Limit() const { return (i%29==4)?255:Byte((i/5)%12); }
    Byte Starts() const { return Byte((i/7)%11); }
    Byte Humans() const {
        Byte n=0;
        for (U j=0;j<Count();++j) if (Human(j)) ++n;
        return n;
    }
    U Mode() const { return (i/2)%3; }
    bool Launching() const { return i%11==5; }
    bool Finalized() const { return i%7==4; }
    bool Gate() const { return i%4==1; }
    bool Allow() const { return i&8; }
    bool FullPalette() const { return i%13>=10 && i%2; }
    U Id(U j) const { return i*19+10+(i%23==4?j/2:j); }
    int Team(U j) const { return (i%7==3)?int(j+1):int((j+i/3)%7)-2; }
    int ArmyColor(U j) const { return int(FullPalette()?j%10:(i+j)%4); }
    Byte Slot(U j) const { return Byte(i%19==9?j/2:j); }
    Byte Start(U j) const { return Byte(j%4); }
    bool Human(U j) const { return j%4!=2; }
    bool Observer(U j) const { return !FullPalette() && ((j+i)%5==2); }
    U Candidate() const { return i%17==2?Id(0):Id(15); }
    U Local() const { return Id(i%2); }
    U Target() const { return i%4==1?Candidate():i%4==2?Id(17):Id(0); }
    bool ByRequest() const { return Mode()!=1 && i%7==6; }
};
inline void Display(U id,int team,int army,int color,Byte start,bool human,bool observer) {
    std::printf(" %u.%d.%d.%d.%u.%u%u",id,team,army,color,start,human,observer);
}
inline void Mode(bool active,int state,Byte slots,Byte starts) {
    std::printf(" state%u.%d.%u.%u",active,state,slots,starts);
}
inline bool Inspect(U id,int team,int color,U& reason) {
    std::printf(" gate%u.%d.%d",id,team,color);
    if (id%5==1) { reason|=0x8000;return false; }
    return true;
}
inline void Team(int value) { std::printf(" team%d",value); }
inline void Result(bool ok,U reason) { std::printf(" ->%u.%x",ok,reason); }
} // namespace scgameadmit
