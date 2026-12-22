#include "vector_length.h"
#include "../armyslots_fixture.h"

namespace armyslots {
struct Original {
    U armies[4]{};
    void Fill(U count,U initial,bool defaultFill) {
        U slots[4]{},value=initial?P(armies+initial-1):0;
        if (defaultFill) Check(Call(0xa8ff50,{0,0,0,0,P(slots)},{count})==P(slots));
        else Call(0xa90ef0,{count,P(slots)},{P(&value)});
        U first=0,last=0;
        Call(0xa47880,{P(&first),P(slots)});
        Call(0xa47890,{P(&last),P(slots)});
        Check(first==slots[1] && last==slots[2] && (last-first)/4==count);
        std::printf("%u/%u",(last-first)/4,(slots[3]-first)/4);
        for (U p=first;p!=last;p+=4) {
            U item=*reinterpret_cast<U*>(p);
            Check(item==value);
            std::putchar(item?'1'+(item-P(armies))/4:'0');
        }
        std::putchar('\n');
        Call(0xa47900,{0,0,0,0,P(slots)});
        Check(!slots[1] && !slots[2] && !slots[3]);
    }
    void Limit() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa48010);
        Check(vector32::captured);
    }
};
} // namespace armyslots
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return armyslots::Run<armyslots::Original>(argc,argv);
}
