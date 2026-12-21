#include "unit_runtime.h"
#include "spatial_entities.h"
#include "../entitycommit_fixture.h"

namespace entitycommit {
using bvser32::Word;
struct Original {
    spatial32::Space space{128,128};
    unit32::Unit unit;
    unit32::Entity plain;
    U bp[0x800/4]{},sim[0xb00/4]{},shape[19]{},intel[12]{},sensor[3][10]{};
    History h;
    U e,head=P(sim)+0xae8;
    Original(const Input& v) : e(v.unit ? unit.Entity():plain.Obj()) {
        std::memcpy(bp+0xb0/4,v.size,12);
        std::memcpy(bp+0x784/4,v.skirt,16);
        Word(e+0x194)=P(bp);
        Word(e+0x1a4)=P(sim);
        Word(e+0x98)=Word(e+0x1cc)=floats::Bits(1);
        std::memcpy(reinterpret_cast<void*>(e+0x1ac),v.pose,28);
        Word(P(sim)+0x920)=v.tick;
        Word(head)=Word(head+4)=head;
        space.Add(e,1);
        if (v.history) {
            h.index=v.index;
            Word(e+0x1c8)=P(&h);
        }
        if (v.shape==1) {
            gpg::Sphere sphere{{},2.25f};
            Call(0x531110,{0,P(&sphere),P(&v.offset)},{P(shape)});
        }
        if (v.shape==2) Call(0x531320,{P(&v.box),0,0,0,P(shape),P(&v.offset)});
        if (v.shape) Word(e+0x1d4)=P(shape);
        if (v.intel) {
            Word(e+0x234)=P(intel);
            unsigned j=0;
            for (int i:{0,1,8}) {
                auto* p=sensor[j++];
                intel[i]=P(p);
                *p=0x1382fd8;
                p[4]=i==1 ? 12:320; p[5]=v.tick; p[6]=i!=0;
            }
        }
    }
    ~Original() { space.Remove(e); }
    void Pending(Pose p,float scale) { Call(0x75e950,{P(&p),e,0,0,0,0,floats::Bits(scale)}); }
    void Set(Pose p) {
        U w[7]; std::memcpy(w,&p,28);
        Call(0x75ecb0,{0,e},{w[0],w[1],w[2],w[3],w[4],w[5],w[6]});
    }
    void Advance(U t) { Word(P(sim)+0x920)+=t; }
    void Refresh() { Call(0x75ec20,{0,0,0,0,e}); }
    void Apply() { Call(0x75e9d0,{},{e}); }
    void Place() { Call(0x75ebc0,{e}); }
    void Unlink() {
        Word(e+0x60)=Word(e+0x64)=e+0x60;
        Word(head)=Word(head+4)=head;
    }
    void Trace() {
        Raw(&Word(e+0x98),60);
        Raw(&Word(e+0x1ac),28); Raw(Word(e+0x1cc));
        Raw(&Word(e+0x4c),8); Raw(&Word(e+0x24c),24);
        Check(Word(head)==e+0x60 && Word(head+4)==e+0x60);
        Check(Word(e+0x60)==head && Word(e+0x64)==head);
        if (*shape) Raw(shape+1,*shape==0x134c560 ? 16:60);
        for (auto p:intel) if (p) { Raw(&Word(p+4),12); Raw(Word(p+0x14)); }
    }
    void Past(int sample) {
        U p=Call(0x75eff0,{e},{U(sample)});
        Check(p>=P(&h) && p<P(&h.index) && (p-P(&h))%sizeof(Pose)==0);
        Print(U((p-P(&h))/sizeof(Pose)));
    }
    void HistoryState() { if (Word(e+0x1c8)) Raw(h); }
};
} // namespace entitycommit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    spatial32::Prepare();
    return entitycommit::Run<entitycommit::Original>(argc,argv);
}
