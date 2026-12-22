#include "anipose.h"
#include "spatialtree.h"
#include "../meshmotion_fixture.h"

namespace meshmotion {
using pose32::Word;
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
    }
    static void Render(const Sample& s,scm32::Resource& source) {
        pose32::Pose pose(source,s.scale);
        Call(0x5ee810,{P(s.root)},{pose.p});
        tree::Original grid;
        grid.Resize(128,128);
        U actor[128]{},parent[128]{},model[16]{},bp[40]{},lod[16]{},level=P(lod);
        lod[0x24/4]=source.mesh;
        lod[0x28/4]=P(source.handle.control);
        model[0x20/4]=P(bp);
        model[0x30/4]=P(&level);
        model[0x34/4]=P(&level)+4;
        U p=P(actor);
        Word(p+0x20)=P(model);
        Word(p+0xc8)=0x100|(s.animated?0x01000000:0);
        std::memcpy(actor+0x38/4,s.scale3,12);
        std::memcpy(actor+0x44/4,s.expand,12);
        if (s.attached) {
            std::memcpy(parent+0xa0/4,s.root,28);
            parent[0xc8/4]=s.skeleton?0x01000000:0;
            parent[0xe0/4]=pose.p;
            Call(0xaab170,{p,P(s.offset)},{P(parent),U(s.Bone(pose32::Count(pose.p))),s.lock});
        }
        Call(0x532710,{p+0x10},{P(grid.db),p,0x800});
        auto set=[&](const float* b) {
            Word(0x18ca560)=s.tick;
            Call(0x9e0a90,{p},{P(s.start),P(b)});
            U box[6]{};
            Check(Call(0x9e1200,{0,0,0,0,0,p},{P(box)})==P(box));
            Check(!std::memcmp(box,reinterpret_cast<void*>(Word(p+0x14)+8),24));
            Words(box,24);
        };
        auto sample=[&](U tick,float fraction) {
            Word(0x18ca560)=tick;
            Word(0x18ca55c)=Bits(fraction);
            Word(p+0x170)=0;
            Call(0x9e0e30,{0,0,0,0,0,p});
            if (!Word(p+0x170)) {
                std::printf("- ");
                return;
            }
            Words(actor+0xa0/4,28);
            Words(actor+0x114/4,60);
            Check(!std::memcmp(actor+0xe8/4,actor+0x114/4,12));
            floats::Print(Word(p+0xf4));
            U expanded[15]{};
            Check(Call(0x9e1340,{p,0,0,0,0,P(expanded)})==P(expanded));
            Words(expanded,60);
        };
        set(s.end);
        sample(s.tick,s.fraction);
        sample(s.tick,.375f);
        sample(s.tick+1,s.fraction);
        sample(s.tick+1,0.f);
        sample(s.tick+2,.75f);
        set(s.end);
        sample(s.tick+3,1.f);
        set(s.root);
        sample(s.tick,.125f);
        sample(s.tick+4,.125f);
        Call(0x5328a0,{p+0x10});
    }
    static void Test(const Sample& s) {
        scm32::Resource source;
        Check(source.Load("model.scm"));
        Render(s,source);
        source.Drop();
    }
};
} // namespace meshmotion

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshmotion::Run<meshmotion::Original>(argc,argv);
}
