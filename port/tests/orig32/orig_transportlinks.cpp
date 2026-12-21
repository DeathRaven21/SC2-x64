#include "bvser.h"
#include "vector_unwind.h"
#include "../transportlinks_fixture.h"

namespace transportlinks {
using bvser32::Word;
struct Slots {
    U unused=0,first=0,end=0,limit=0;
    U Count() const { return (end-first)/16; }
    void Allocate(U n) {
        Check(Call(0x6a9640,{n,0,0,0,0,P(this)})&255);
        Check(first==end && limit-first==16*n);
        U it=0;
        Call(0x6a80e0,{P(&it),P(this)});
        Check(it==first);
    }
    void Clear(U fn) {
        Call(fn,{0,0,0,0,0,P(this)});
        Check(!first && !end && !limit);
    }
    void Print() const {
        for (U p=first;p!=end;p+=16) Pair(Word(p),Word(p+4));
    }
    U Find(U link,U offset) const {
        if (link>=first && link<end) {
            Check((link-first)%16==8);
            return (link-first)/16+offset;
        }
        return ~0u;
    }
};

struct Original {
    U heads[4]{},value[4]{};
    static void Setup() {
        vector32::Cleanup(0x6a96e0,{0x6a9859,0x6a990d});
        vector32::Cleanup(0x6aa3e0,{0x6aa4c6});
        vector32::Cleanup(0x6ad620,{0x6ad6a0});
        vector32::LengthError(0x6aa660);
    }
    void Init(U dst,const Sample& d,U j) {
        U key=d.Owner(j);
        U entry[]{d.id+j,0x6040+j,key<4 ? P(heads+key):0,0};
        Call(0x6aa250,{dst,P(entry)});
    }
    void Dump(const Slots& a,const Slots& b={}) const {
        a.Print();
        b.Print();
        for (auto& head:heads) {
            std::putchar('/');
            U count=0;
            for (U link=head;link;link=Word(link+4)) {
                Check(Word(link)==P(&head) && ++count<=27);
                U i=a.Find(link,0);
                if (i==~0u) i=b.Find(link,a.Count());
                if (link==P(value+2)) i=31;
                Member(i);
            }
        }
    }
    void Exercise(const Sample& d) {
        Slots a,b;
        a.Allocate(d.capacity);
        for (U j=0;j<d.size;++j) {
            Init(a.end,d,j);
            a.end+=16;
        }
        Init(P(value),d,11);
        U source=d.index!=~0u ? a.first+d.index*16:P(value);
        Call(0x6a96e0,{},{P(&a),a.first+16*d.at,d.n,source});
        Check(a.Count()==d.size+d.n);
        Dump(a);
        Check(Call(0x6ad620,{0,P(&a)},{P(&b)})==P(&b));
        Dump(a,b);
        if (b.Count()) {
            Call(0x6aea40,{b.first,P(value)});
            Call(0x6aea40,{b.end-16,a.end-16});
        }
        if (d.id&2) Check(Call(0x6ac530,{0,0,0,0,0,a.end},{a.first,b.first})==b.end);
        Call(0x6ac6a0,{P(&a),0,P(&b)});
        Dump(a,b);
        b.Clear(0x6a8090);
        Call(0x6aa3e0,{0,P(&a)},{37});
        Check(a.limit==a.first+37*16);
        b.Allocate(a.Count());
        b.end=Call(0x6aea10,{0,0,a.end},{a.first,b.first});
        Check(b.end==b.limit);
        Dump(a,b);
        b.Clear(0x6a96a0);
        a.Clear(0x6a8090);
        Call(0x6a6cb0,{0,P(value)});
        for (U head:heads) Check(!head);
    }
};
} // namespace transportlinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return transportlinks::Run<transportlinks::Original>(argc,argv);
}