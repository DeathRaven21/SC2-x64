#include "statvalues.h"
#include "bvser.h"
#include "vector_length.h"
#include "../boardresults_fixture.h"

namespace boardresults {
struct Entry { stats32::Text text; U extra[7]; };
static_assert(sizeof(Entry)==0x38);
struct Original {
    U list[4]{};
    U trial=0;
    void Fill(U seed,U count) {
        trial=seed;
        Call(0xc57f70,{P(list)});
        if (!count) return;
        auto* entries=static_cast<Entry*>(std::calloc(count,sizeof(Entry)));
        Check(entries!=nullptr);
        for (U i=0;i<count;++i) stats32::Init(entries[i].text,Name(seed+i).c_str());
        list[1]=P(entries);
        list[2]=list[3]=P(entries+count);
    }
    void Shrink(U first) {
        auto end=list[1]+first*sizeof(Entry);
        if (end!=list[2]) {
            list[2]-=sizeof(Entry);
            auto* last=reinterpret_cast<Entry*>(list[2]);
            switch (trial%4) {
            case 0: Call(0xc58230,{list[2]});break;
            case 1: Call(0xc58240,{list[2]});break;
            case 2: Check(Call(0xc58250,{0,0,0,0,list[2]})==list[2]);break;
            case 3: Call(0xc58260,{},{list[2]});break;
            }
            Check(!last->text.size && last->text.capacity==15);
        }
        if (trial%3) Call(trial%3==1?0xc58080:0xc58150,{0,end,0,0,0,list[2]});
        else Call(0xc581c0,{0,0,0,0,0,list[2]},{end,0});
        list[2]=end;
    }
    void Release() {
        Call(trial%2?0xc57f80:0xc58000,{0,0,0,0,P(list)});
        Check(!list[1] && !list[2] && !list[3]);
    }
    U Count() const { return (list[2]-list[1])/sizeof(Entry); }
    const char* At(U i) const { return reinterpret_cast<Entry*>(list[1])[i].text.c_str(); }
    static void Limits() {
        Check(Call(0xc58070)==0x4924924 && Call(0xc58140)==0x4924924);
        U marker=0x34563456;
        Call(0xc58100,{0,P(&marker)},{P(&marker)});
        Check(marker==0x34563456);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xc58090);
        Check(vector32::captured);
    }
};
} // namespace boardresults
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return boardresults::Run<boardresults::Original>(argc,argv);
}