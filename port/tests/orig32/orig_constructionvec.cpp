#include "sti_strings.h"
#include "taskcounts.h"
#include "../constructionvec_fixture.h"

namespace constructionvec {
namespace raw=sti32::strings;
using bvser32::Word;
using Map=raw::RawMap;
static Strings Read(const Map& m) {
    Strings result;
    U head=m.head;
    for (U p=Word(head);p!=head;Call(0x60bfc0,{0,0,0,0,P(&p)})) {
        Check(result.size()<m.count);
        Check(result.emplace(raw::Text(p+12),raw::Text(p+40)).second);
    }
    Check(result.size()==m.count);
    return result;
}
struct Vector {
    U proxy=0,first=0,last=0,limit=0;
    U Ptr() { return P(this); }
    U Count() const { return (last-first)/12; }
    explicit Vector(U n) {
        if (n) Check(Call(0x90d240,{0,0,0,0,n,Ptr()})&255);
        Check(first==last && limit==first+12*n);
    }
    Vector(Vector& src) { Check(Call(0x910240,{},{Ptr(),src.Ptr()})==Ptr()); }
    ~Vector() {
        Call(0x90d290,{0,0,0,0,Ptr()});
        Check(!first && !last && !limit);
    }
    void Add(const Strings& row,U seed) {
        Check(last<limit);
        auto& m=*reinterpret_cast<Map*>(last);
        raw::Init(m,seed);
        for (auto& item:row) raw::Insert(m,item,true);
        last+=12;
    }
    void Trace() const {
        std::printf("[");
        for (U p=first;p<last;p+=12) Digest(Read(*reinterpret_cast<Map*>(p)));
        std::printf("]");
    }
    void Assign(Vector& src) {
        Check(Call(0x9102f0,{Ptr()},{src.Ptr()})==Ptr());
        Check(Count()==src.Count());
    }
};
struct Original {
    static void Exercise(Trial d) {
        auto n=d.Count();
        Vector src(n),assigned(d.Reserve());
        for (U j=0;j<n;++j) src.Add(d.Entry(j),j);
        for (U j=0;j<d.Existing();++j) assigned.Add(d.Entry(j+41),j);
        Vector copy(src);
        assigned.Assign(src);
        assigned.Assign(assigned);
        assigned.Trace();
        if (n) {
            U at=src.first+12*d.Selected();
            Map single{};
            Call(d.i%2 ? 0x910cc0:0x9112f0,{0,at},{P(&single)});
            Check(single.head!=Word(at+4));
            Digest(Read(single));
            Call(0x9108f0,{copy.first},{copy.last,P(&single)});
            copy.Trace();
            Call(0x910d10,{P(&single)});
            Check(!single.head && !single.count);

            // Copy forward, exchange the end rows and rotate the last
            // row to the front with an overlapping backward swap.
            Check(Call(0x910ab0,{copy.first},{src.first,src.last})==copy.last);
            Call(d.i%2 ? 0x9116f0:0x911190,{0,copy.first,copy.last-12});
            if (d.i%3==1) Call(0x90faa0,{},{copy.first,copy.last-12,copy.last});
            else Call(0x910950,{0,copy.last-12},{copy.first,copy.last});
            copy.Trace();

            Vector range(n);
            if (d.i%2==0) range.last=Call(0x910bd0,{0,0,range.first},{copy.first,copy.last});
            else range.last=Call(0x910c00,{0,0,range.first},{copy.first,copy.last});
            Check(range.last==range.limit);
            range.Trace();

            Vector filled(n);
            Call(0x90f8b0,{0,0,at},{filled.first,n});
            filled.last=filled.limit;
            filled.Trace();

            // The EH funclets use the same one-map release on the
            // completed prefix. Retire the remainder via the range helper.
            U mid=filled.first+12*(d.i%(n+1));
            for (U p=filled.first;p<mid;p+=12) {
                Call(0x910d10,{p});
                Check(!Word(p+4) && !Word(p+8));
            }
            Call(0x90e020,{0,filled.last},{mid});
            filled.last=filled.first;
        }
        Vector moved(n);
        if (d.i%2) moved.last=Call(0x910f80,{},{assigned.first,assigned.last,moved.first});
        else moved.last=Call(0x90fa60,{0,0,moved.first},{assigned.first,assigned.last});
        Check(moved.last==moved.limit);
        moved.Trace();
        assigned.Trace();
        Call(0x910560,{copy.Ptr()});
        Check(copy.first==copy.last);
        src.Trace();
    }
};
} // namespace constructionvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    taskcounts32::Prepare();
    bvser32::Redirect();
    return constructionvec::Run<constructionvec::Original>(argc,argv);
}
