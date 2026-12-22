#pragma once
#include "gsmadmit_fixture.h"

namespace gsmslots {
using namespace admission;
struct Input {
    U i;
    U Mode() const { return i%7; }
    Byte Count() const { return Byte((i/7)%8); }
    Byte Starts() const { return Byte((i/56)%10); }
    Byte LastSlot() const { return Byte((i/13)%6); }
    bool Guest() const { return i%11==2; }
    U Local() const { return Count()?Entry(0).id:~0u; }
    Byte Slot() const {
        const Byte slots[]={0,1,2,3,5,6,7,8,31,32,33,59,128,255};
        return slots[(i/17)%14];
    }
    U Mask() const {
        const U masks[]={0,1,2,0x7f,0x80000000u,~0u,0x23450100};
        return masks[(i/23)%7];
    }
    Player Entry(U j) const {
        auto slot=Byte(i%5==2?j/2:(i%5==3?j*2:j));
        return {i*64+j,int(j&3),slot,Byte((i+j)%5),j==0 || j%3==2,
                j!=0 && (i+j)%7==0};
    }
    Player Candidate() const {
        if (Mode()==3 && Count() && i%13!=0) return Entry((i/9)%Count());
        return {i*64+17,3,Slot(),99,bool(i&1),bool(i&4)};
    }
    Byte Humans() const {
        Byte n=0;
        for (U j=0;j<Count();++j) n+=Entry(j).human;
        return n;
    }
};
template<class Client> int RunAll(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        Input input{i};
        std::printf("%u",i);
        Client client(input);
        U reason=0x4003u;
        bool ok=client.Do(input,reason);
        std::printf(" %u.%x",ok,reason);
        client.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmslots
