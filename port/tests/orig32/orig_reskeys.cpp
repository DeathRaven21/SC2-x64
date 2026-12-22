#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../reskeys_fixture.h"

namespace reskeys {
using bvser32::Word;
struct Original {
    U tree[3]{},keys[4]{},pending[8]{};
    Original() {
        Check(Call(0x956cb0,{0,0,0,0,P(tree)})==P(tree));
        Check(Call(0x958b40,{0,0,0,0,P(pending)})==P(pending));
    }
    ~Original() {
        Call(0x956d50,{P(tree)});
        Call(0x957850,{0,0,0,0,P(keys)});
        Check(!keys[1] && !keys[2] && !keys[3]);
        Call(0x9550e0,{P(pending)});
        Check(!pending[4] && !pending[5] && !pending[7]);
    }
    void Set(U k,float value) {
        U result[2]{},pair[]{k,floats::Bits(value)};
        Call(0x958e40,{P(tree)},{P(result),P(pair)});
        Check(result[1]==1);
    }
    void Insert(U pos,U k) {
        Call(0x959c40,{0,P(keys)},{keys[1]+4*pos,P(&k)});
        Emit((keys[3]-keys[1])/4);
    }
    void Sort(U depth) {
        Call(0x95c220,{},{keys[1],keys[2],depth,P(tree)});
        for (U p=keys[1];p<keys[2];p+=4) Emit(Word(p));
    }
    void Append(U id) { Call(0x958bf0,{P(pending)},{P(&id)}); }
    void Pop() {
        U first=Call(0x9579c0,{P(pending)});
        Check(first==Call(0x958b90,{P(pending)}));
        U it[]{pending[0],pending[6]};
        Check(first==Call(0x95b2e0,{0,0,P(it)}));
        Emit(Word(first));
        Call(0x958bb0,{P(pending)});
    }
    void Drain() { while (pending[7]) Pop(); }
    static void Limits() {
        Check(Call(0x959b00,{0x12345678})==0x12345678);
        Check(Word(0x959c83)==0x3fffffffu && Word(0x959fb8)==0x0fffffffu);
        vector32::Cleanup(0x959c40,{0x959d8e,0x959d9a});
        vector32::CheckLengthError(0x959e50);
        vector32::CheckLengthError(0x95b1e0);
    }
};
} // namespace reskeys

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return reskeys::Cases<reskeys::Original>(argc,argv);
}
