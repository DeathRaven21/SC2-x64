#include "orig32.h"
#include "../sessionstorage_fixture.h"

namespace sessionstorage {
// PI references here cross instruction boundaries. Call the padded
// entries directly. No caller identity is inferred from a raw match.
struct Original {
    void Reset(U a,U b,U which,U count) {
        constexpr U reset[]{0xa6e760,0xa6e790,0xa6e7c0,0xa6e7f0,0xa6e820,0xa6e850,0xa6e8c0};
        U p=count?Call(0xefe00e,{},{4*count}):0;
        Check(!count || p);
        U storage[]{a,p,p+4*(count/2),p+4*count,b};
        for (int j=0;j<2;++j) {
            U result=Call(reset[which],{0,0,0,0,P(storage)});
            if (which==4 || which==5) Check(result==P(storage));
            Check(storage[0]==a && storage[4]==b);
            std::printf("V%u%u%u",storage[1]!=0,storage[2]!=0,storage[3]!=0);
        }
    }
    void Empty(U a,U b) {
        Check(Call(0xa6e900,{a,b})==a);
        U value=Call(0xa6e930,{a,b});
        Check((value>>8)==(a>>8));
        std::printf("B%u",value&255);
    }
    void Owner(bool present,bool alternate) {
        U marker=0xe24d35a8,slot[]{0,0x5a01b346};
        U p=present?P(&marker):0;
        Check(Call(alternate?0xa80940:0xa80950,{P(slot),p})==P(slot));
        U get=Call(0xa80500,{P(slot)});
        Check(get==p && slot[0]==p);
        U take=alternate?0xa804f0:0xa80510;
        U first=Call(take,{0,P(slot)}),second=Call(take,{0,P(slot)});
        Check(first==p && !slot[0] && slot[1]==0x5a01b346 && marker==0xe24d35a8);
        std::printf("O%d%d%d",!!get,!!first,!!second);
    }
};
} // namespace sessionstorage

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return sessionstorage::Run<sessionstorage::Original>(argc,argv);
}
