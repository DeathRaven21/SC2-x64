#include "spatial_entities.h"
#include "bvser.h"
#include "../orderpointers_fixture.h"

namespace orderpointers {
using namespace bvser32;
struct Original {
    U values[slots]{},list[4]{};
    static void Errors() {
        // The standalone runner does not unwind MSVC exceptions. Check
        // each original size guard's throw type and the vector diagnostic.
        auto message=[](U operand) { return reinterpret_cast<const char*>(Word(operand)); };
        auto type=[](U operand) {
            U types=Word(Word(operand)+12);
            return reinterpret_cast<const char*>(Word(Word(types+4)+4)+8);
        };
        Check(!std::strcmp(message(0x805e3b),"vector<T> too long"));
        Check(!std::strcmp(type(0x805e74),".?AVlength_error@std@@"));
        Check(!std::strcmp(type(0x806245),".?AVbad_alloc@std@@"));
    }
    void Insert(U at,U index,bool append) {
        U command=index<slots?P(values+index):0;
        U source=index>slots?list[1]+4*(index-slots-1):P(&command);
        if (append) Call(0x8056f0,{source,0,0,0,P(list)});
        else Call(0x805c60,{source},{P(list),list[1]+4*at});
    }
    void Trace() {
        U it=0,end=0;
        Check(Call(0x8056b0,{P(&it),P(list)})==P(&it));
        Check(Call(0x8056c0,{P(&end),P(list)})==P(&end));
        U count=Call(0x8056d0,{0,P(list)});
        std::printf(" %u/%u",count,(list[3]-list[1])/4);
        U i=0;
        while (Call(0x805750,{P(&it),0,P(&end)})) {
            Check(i<count && it==Call(0x8056e0,{P(list),0,i}));
            U value=Word(Call(0x805730,{P(&it)}));
            std::printf(" %u",value?(value-P(values))/4:slots);
            Call(0x805740,{P(&it)});
            ++i;
        }
        Check(i==count);
    }
    void Reset() {
        Call(0x805680,{0,0,0,0,P(list)});
        Check(!list[1] && !list[2] && !list[3]);
    }
};
} // namespace orderpointers

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    spatial32::Prepare();
    return orderpointers::Cases<orderpointers::Original>(argc,argv);
}
