#include "spatial_entities.h"
#include "../attackslots_fixture.h"

namespace attackslots {
struct Original {
    using Slot=U;
    double Angle(U value,U duplicate) {
        return CallF(duplicate ? 0x6a07a0:0x6a0780,{},{value});
    }
    void Copy(U* slots,U from,U to,U count,U value) {
        U first=P(slots+from),last=first+count*4,destination=P(slots+to);
        U end=destination+count*4;
        Require(Call(0x6a0130,{last,0,destination,0,0,first})==end);
        U cursor=destination;
        Require(Call(0x6a02e0,{P(&cursor)})==destination);
        Call(0x6a0310,{P(&cursor)});
        Require(Call(0x6a0300,{P(&cursor)})==destination+4);
        U saved[16]{};
        Require(Call(0x6a0160,{},{destination,end,P(saved)})==P(saved)+count*4);
        Call(0x6a00b0,{count,0,P(&value)},{destination});
        Call(0x6a0100);
        Call(0x6a01c0);
        for (U j=0;j<count;++j) Require(slots[to+j]==value);
        Require(Call(0x6a01d0,{first},{P(saved),P(saved)+count*4})==last);
        Require(Call(0x6a0230,{destination},{P(saved),P(saved)+count*4})==end);
        Require(Call(0x6a0200,{count,first},{destination,end})==end);
        Call(0x6a04c0,{count,0,P(&value)},{first});
        for (U j=0;j<count;++j) Require(slots[from+j]==value);
    }
};
} // namespace attackslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    spatial32::Prepare();
    return attackslots::Run<attackslots::Original>(argc,argv);
}