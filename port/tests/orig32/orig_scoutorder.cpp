#include "orig32.h"
#include "../scoutorder_fixture.h"
#include <cstring>

namespace scoutorder {
struct Original {
    struct Intel { U vtable;Entry entry; };
    static_assert(sizeof(Intel)==28);
    std::vector<Intel> points;
    explicit Original(Trial t) : points(t.Count()+1) {
        for (U j=0;j<t.Count();++j) points[j]={0x138c100,t.At(j)};
    }
    void Sort(Trial t) {
        auto origin=t.Origin();
        U first=P(points.data()),last=P(points.data()+t.Count());
        auto copy=points;
        if (t.Count()==t.Budget()) Call(0x96c2b0,{},{first,last,P(&origin)});
        else Call(0x96e0b0,{},{first,last,t.Budget(),P(&origin)});
        if (!t.Budget() && t.Count()>32) {
            first=P(copy.data());last=P(copy.data()+t.Count());
            Call(0x9739c0,{},{first,last,P(&origin)});
            for (U it=last;it>first;it-=28) Call(0x975580,{},{first,it,P(&origin)});
            if (std::memcmp(copy.data(),points.data(),t.Count()*28)) std::abort();
        }
    }
    Entry At(U j) const {
        if (points[j].vtable!=0x138c100) std::abort();
        return points[j].entry;
    }
};
} // namespace scoutorder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scoutorder::Cases<scoutorder::Original>(argc,argv);
}
