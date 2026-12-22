#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct Area {
    U i;
    bool Active() const { return i%11!=8; }
    U Id(U j) const { return j==2?20:12+j; }
    U Data(U j) const { return (i+123u*j)*0x6b439daf; }
    U Mode(U j) const { return U(1)<<((Data(j)>>8)%3); }
    bool Model(U j) const { return Data(j)%7!=2; }
    bool Enabled(U j) const { return Data(j)&1; }
    bool Shown(U j) const { return Data(j)&2; }
    bool Frozen(U j) const { return Data(j)&4; }
    U Flags(U j) const { return Data(j)&24; }
    U Motion(U j) const { return (Data(j)>>7)%12; }
    bool Previous() const { return Data(2)&32; }
    void Script(char* out) const {
        if (!Active()) std::strcpy(out,"SyncPlayableRect(nil)");
        else if (i%17==5) std::strcpy(out,"SyncPlayableRect({x0=0/0,y0=-1/0,x1=144.4,y1=33.6})");
        else if (i%17==7) std::strcpy(out,"SyncPlayableRect({x1=170.5,y1=210.5})");
        else std::sprintf(out,"SyncPlayableRect({x0=%d.5,y0=%d.5,x1=%d.5,y1=%d.5})",
            int(Data(0)%171)-30,int(Data(1)%170)-26,
            int((Data(1)>>6)%176)-15,int((Data(2)>>9)%178)-18);
    }
    void Report(int x0,int y0,int x1,int y1,U visible,U frozen,bool other) const {
        std::printf("%d %d %d %d %u %u %d",x0,y0,x1,y1,visible,frozen,int(other));
    }
};
} // namespace userlist
