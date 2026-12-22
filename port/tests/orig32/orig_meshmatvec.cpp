#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../meshmatvec_fixture.h"

namespace meshmatvec {
struct Ref { U id,control; };
using Set=stats32::Vector<Ref>;
using Sets=stats32::Vector<Set>;
template<class V> U SizeOf(const V& v) { return v.begin?U(v.end-v.begin):0; }
template<class V> U CapacityOf(const V& v) { return v.begin?U(v.cap-v.begin):0; }
struct Original {
    Ref values[Count]{};
    U controls[Count][3]{};
    Sets sets{};
    static void Setup() {
        bvser32::Redirect();
        // The trivial two-word copy helper takes overlapping ranges. These
        // two adjacent tag helpers have no defined output value.
        Ref slots[5]{{0,0},{1,11},{2,22},{3,33},{4,44}};
        Check(Call(0x9e8d00,{0,P(slots+4),P(slots)},{P(slots+5)})==P(slots+1));
        for (U i=1;i<=4;++i) Check(slots[i].id==i-1 && slots[i].control==11*(i-1));
        Call(0x9e8990);
        Call(0x9e8bf0);
        vector32::Cleanup(0x9e5180,{0x9e52f3,0x9e539e});
        vector32::Cleanup(0x9e60e0,{0x9e623f,0x9e62f1});
        vector32::Cleanup(0x9e69b0,{0x9e6a59});
        vector32::Cleanup(0x9e8750,{0x9e87a8});
        vector32::Cleanup(0x9e9b00,{0x9e9b9c});
    }
    static void Finish() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (U f:{0x9e5430u,0x9e6380u}) {
            vector32::captured=false;
            Call(f);
            Check(vector32::captured);
        }
    }
    Original() {
        for (U i=1;i<Count;++i) {
            controls[i][1]=controls[i][2]=1;
            values[i]={i,P(controls[i])};
        }
    }
    ~Original() {
        if (trial&1) {
            Call(0x9e3d50,{0,0,0,0,P(&sets)});
            Check(sets.begin==sets.end);
        }
        Call(0x9e3c90,{0,0,0,0,P(&sets)});
        Check(!sets.begin && !sets.end && !sets.cap);
        for (U i=1;i<Count;++i) Check(controls[i][1]==1 && controls[i][2]==1);
    }
    void InsertSet(U index,int source) {
        Set blank{};
        Set* value=source<0?&blank:&sets.begin[source];
        if (index==SizeOf(sets) && (trial&2))
            Call(0x9e3cf0,{0,0,P(value),0,0,P(&sets)});
        else Call(0x9e5180,{},{P(&sets),P(sets.begin)+index*16,P(value)});
    }
    U Size(U row) {
        Check(Call(0x9e3cd0,{0,P(&sets)})==SizeOf(sets));
        Check(Call(0x9e3ce0,{row,P(&sets)})==P(sets.begin+row));
        return SizeOf(sets.begin[row]);
    }
    void Insert(U row,U slot,int source,U value) {
        auto& set=sets.begin[row];
        Ref* p=source<0?&values[value]:&set.begin[source];
        if (slot==SizeOf(set) && (trial&4)) Call(0x9e44e0,{0,P(p)},{P(&set)});
        else Call(0x9e60e0,{0,P(p)},{P(&set),P(set.begin)+slot*8});
    }
    void Assign(U source,U dest) {
        U src=P(sets.begin+source),dst=P(sets.begin+dest);
        if (trial&1) Check(Call(0x9e90f0,{dst},{src})==dst);
        else Check(Call(0x9e71d0,{src,dst},{src+16})==dst+16);
    }
    void Swap(U source,U dest) {
        U funcs[]{0x9e9c00,0x9eacb0,0x9eae30};
        Call(funcs[trial%3],{P(sets.begin+dest),0,P(sets.begin+source)});
    }
    void Copies(U i) {
        auto& src=sets.begin[i];
        for (U f:{0x9e8fe0u,0x9e9ef0u}) {
            Set copy{};
            Call(f,{0,P(&src)},{P(&copy)});
            Check(SizeOf(copy)==SizeOf(src) && CapacityOf(copy)==SizeOf(src));
            if (copy.begin) {
                Check(!std::memcmp(copy.begin,src.begin,SizeOf(src)*8));
                Call(0x9e60c0,{0,P(copy.end)},{P(copy.begin)});
                copy.end=copy.begin;
            }
            Call(0x9e4fc0,{0,0,0,0,P(&copy)});
        }
        Set rows[2]{};
        for (auto& row:rows) Call(0x9e69b0,{},{P(&row),P(&src)});
        Call(0x9e5160,{0,P(rows+2)},{P(rows)});
        Check(!rows[0].begin && !rows[1].begin);
        Call(0x9e69b0,{},{P(rows),P(&src)});
        Call(0x9e9030,{0,0,0,0,P(rows)});
        Set empty{};
        Call(0x9e69b0,{},{P(rows+1),P(&src)});
        Call(0x9e90f0,{P(rows+1)},{P(&empty)});
        Check(!SizeOf(rows[1]));
        Call(0x9e4460,{0,0,0,0,P(rows+1)});
    }
    void Trace() {
        Digest d;
        d.Add(CapacityOf(sets));
        for (auto* set=sets.begin;set!=sets.end;++set) {
            d.Add(SizeOf(*set));
            d.Add(CapacityOf(*set));
            for (auto* p=set->begin;p!=set->end;++p) {
                Check(p->id<Count && values[p->id].control==p->control);
                d.Add(p->id);
            }
        }
        for (auto& c:controls) d.Add(c[1]);
        std::printf(" %08x",d.bits);
    }
};
} // namespace meshmatvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshmatvec::Run<meshmatvec::Original>(argc,argv);
}
