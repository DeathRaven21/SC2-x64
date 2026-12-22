#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>

namespace viewgestures {
using U=std::uint32_t;
using S=std::int16_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Plan {
    U n;
    bool Bit(unsigned i) const { return (n>>i)&1; }
    S Axis(unsigned index) const { return S((n*113+19327*index+97)^(n<<(index+1))); }
};

inline void Dump(S x,S y,S turnX,S turnY,S rightY,S zoom,bool waitLeft,bool waitRight,
                 bool drag,bool forming,int anchor,bool enabled,bool visible,bool active,
                 bool area,int mode,int held) {
    std::printf(" %d %d %d %d %d %d %d%d%d%d%d%d%d%d%d%d%d",x,y,turnX,turnY,rightY,zoom,
                waitLeft,waitRight,drag,forming,anchor,enabled,visible,active,area,mode,held);
}

template<class Probe>
void Run(Probe& d,unsigned count) {
    for (U i=0;i<count;++i) {
        Plan p{i};
        d.Begin(p);
        d.Pause(p.Bit(8));
        d.Trace();
        if (p.Bit(9)) d.Cancel();
        if (p.Bit(10)) d.Start();
        d.Trace();
        d.Hide();
        d.Hide();
        d.Trace();
        d.Start();
        d.Trace();
        d.Cancel();
        d.Toggle(p.Bit(11));
        d.Active(!p.Bit(3));
        d.Active(p.Bit(3));
        d.Toggle(!p.Bit(11));
        d.Trace();
        d.End();
        std::puts("");
    }
}
} // namespace viewgestures
