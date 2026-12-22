#include "bvser.h"
#include "statvalues.h"
#include "../framemaps_fixture.h"

namespace framemaps {
using bvser32::Word;
struct Original {
    static void Scores(const Trial& q) {
        U map[3]{};
        Call(0x892100,{0,0,0,0,P(map)});
        for (U j=0;j<q.ScoreCount();++j) {
            U key=q.Key(j);
            U dest=Call(0x87f980,{0,P(map)},{P(&key)});
            stats32::Text label{};
            stats32::Init(label,q.Name(j).c_str());
            Word(Call(0x513ee0,{0,P(&label)},{dest}))=0x3f800000;
            stats32::Take(label);
            U pair[]{key,0u,0u,0u};
            Check(Call(0x8241b0,{dest,0,0,0,P(pair+1)})==P(pair+1));
            Show(pair[3]);
            Call(0x8711c0,{P(pair)});
            Check(!pair[2] && !pair[3] && key==pair[0]);
        }
        Show(map[2]);
        if (map[2]) {
            U root=Word(map[1]+4);
            Show(Word(Call(0x8715b0,{root})+12));
            Show(Word(Call(0x8710e0,{root})+12));
        }
        Call(q.i&1 ? 0x871800:0x871830,{P(map)});
        Check(!map[1] && !map[2]);
    }
    static void Research(const Trial& q) {
        U n=q.ArmyCount(),space=n+(q.i&1);
        U first=space ? Call(0xefe00e,{},{space*12}):0;
        U storage[]{0,first,first+n*12,first+space*12};
        for (U j=0;j<n;++j) {
            U map=first+12*j,h=Call(0x885270);
            Word(map)=Word(map+8)=0;
            Word(map+4)=h;
            *reinterpret_cast<unsigned char*>(h+0x31)=1;
            Word(h)=Word(h+4)=Word(h+8)=h;
            for (U k=0;k<q.Technologies(j);++k) {
                U pair[9]{q.Key(k)},result[2]{};
                stats32::Init(*reinterpret_cast<stats32::Text*>(pair+1),q.Name(k).c_str());
                pair[8]=j+k;
                Call(0x8114b0,{map},{P(result),P(pair)});
                Check(Word(result[0]+12)==pair[0]);
                stats32::Take(*reinterpret_cast<stats32::Text*>(pair+1));
            }
            Show(Word(map+8));
        }
        U a=q.First(),b=q.End();
        Call(0x872800,{0,first+b*12},{first+a*12});
        for (U j=0;j<n;++j) {
            U map=first+12*j;
            if (j<a || j>=b) {
                Show(Word(map+8));
                constexpr U funcs[]{0x872670,0x8726d0,0x872760};
                if (j<a) Call(funcs[(j+q.i)%3],{map});
            }
            if (j<b) Check(!Word(map+4) && !Word(map+8));
        }
        // The surviving suffix is moved down to release it with the array.
        if (b) std::memmove(reinterpret_cast<void*>(first),reinterpret_cast<void*>(first+b*12),12*(n-b));
        storage[2]-=12*b;
        Call(0x872870,{0,0,0,0,P(storage)});
        Check(!storage[1] && !storage[2] && !storage[3]);
    }
};
} // namespace framemaps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return framemaps::Cases<framemaps::Original>(argc,argv);
}
