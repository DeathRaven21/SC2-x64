#include "orig32.h"
#include "../defensesort_fixture.h"

namespace defensesort {
struct Original {
    struct Entry { U vt; Position p; };
    static const Position* __thiscall GetPosition(Entry* e) { return &e->p; }
    U slots[7]{0,0,0,0,0,0,P(reinterpret_cast<void*>(GetPosition))};
    Sample s;
    Position origin;
    U point[3];
    std::vector<Entry> entries;
    std::vector<U> order;
    explicit Original(Sample d) : s(d),origin(d.Origin()),entries(s.Count()+1),order(s.Count()+1) {
        std::memcpy(point,&origin,sizeof(point));
        for (U i=0;i<s.Count();++i) {
            entries[i]={P(slots),s.At(i)};
            order[i]=P(&entries[i]);
        }
    }
    U At(U k) const { return (order[k]-P(entries.data()))/sizeof(Entry); }
    U Before(U a,U b) {
        constexpr U f[]{0x8e5dd0,0x8ee340,0x8f6c90};
        return Call(f[s.Mode()],{0,order[a],0,0,P(&origin),order[b]});
    }
    void Sort() {
        constexpr U f[]{0x8ea180,0x8f3190,0x8faa40};
        Call(f[s.Mode()],{},{P(order.data()),P(order.data()+s.Count()),s.Budget(),point[0],point[1],point[2]});
    }
    void Pop() {
        constexpr U f[]{0x8ebf40,0x8f4c60,0x8fc330};
        Call(f[s.Mode()],{P(order.data()+s.Count()),P(order.data())},{point[0],point[1],point[2]});
    }
};
} // namespace defensesort
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return defensesort::Cases<defensesort::Original>(argc,argv);
}
