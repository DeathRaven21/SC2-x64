#include "anipose.h"
#include "spatialtree.h"
#include "../ornaments_fixture.h"

namespace ornaments {
using pose32::Word;
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
        Word(0x193560c)=1;
    }
    static void Render(const Sample& s,scm32::Resource& source) {
        tree::Original grid;
        grid.Resize(128,128);
        U context[320]{},player[64]{},parent[128]{},local[Sample::Max][2]{},info[Sample::Max][13]{};
        U models[Sample::Max][128]{},model[16]{},bp[40]{},lod[16]{},level=P(lod);
        pose32::Pose pose(source,s.scale);
        Word(0x18ca63c)=P(context);
        context[0x474/4]=P(grid.db);
        lod[0x24/4]=source.mesh;
        lod[0x28/4]=P(source.handle.control);
        model[0x20/4]=P(bp);
        model[0x30/4]=P(&level);
        model[0x34/4]=P(&level)+4;
        player[0x24/4]=s.HasMesh()?source.mesh:0;
        player[0x2c/4]=P(parent);
        U (*slots)[2]=nullptr;
        if (trial&2) {
            player[0x34/4]=player[0x38/4]=P(local);
            player[0x3c/4]=P(local+Sample::Max);
        }
        std::memcpy(player+0x70/4,s.end,28);
        player[0xd4/4]=P(&info[0]);
        parent[0xc8/4]=0x01000000;
        parent[0xe0/4]=pose.p;
        auto detach=[&](unsigned i) {
            if (!models[i][4]) return;
            Word(slots[i][0]+0x20)=0;
            Call(0x5328a0,{P(models[i]+4)});
            std::memset(models[i],0,sizeof models[i]);
        };
        for (unsigned phase=0;phase<3;++phase) {
            U tick=s.tick+2*phase;
            Word(0x18ca560)=tick;
            Word(0x18ca55c)=Bits(s.fraction);
            auto* root=parent+0xa0/4;
            std::memcpy(root,s.root,28);
            if (phase) root[4]=Bits(s.root[4]+3);
            Call(0x5ee810,{P(root)},{pose.p});
            parent[0x9c/4]=s.Hidden(phase);
            player[0xd8/4]=P(info+s.Count(phase));
            if (phase==2) {
                // Release the inert draw objects for the two affected slots.
                detach(0);
                detach(s.Count(phase));
            }
            for (unsigned i=0;i<s.Count(phase);++i) {
                auto* d=info[i];
                d[0]=s.Missing(i)?0:P(bp);
                s.Offset(phase,i,reinterpret_cast<float*>(d+1));
                d[8]=s.Id(phase,i);
                d[9]=U(s.Bone(pose32::Count(pose.p),phase,i));
                d[10]=Bits(s.Scale(phase,i));
                d[11]=Bits(s.Effect(phase,i));
                d[12]=s.Shown(phase,i)|(U(s.Lock(phase,i))<<8);
            }
            // Let the original own slot insertion, replacement and release.
            // A blueprint with no active LOD avoids opening the renderer.
            Call(0xaac5a0,{},{P(player)});
            slots=reinterpret_cast<U (*)[2]>(player[0x34/4]);
            Check(player[0x38/4]==P(slots+s.Count(phase)));
            bool added=false;
            for (unsigned i=0;i<s.Count(phase);++i) {
                auto* obj=models[i];
                auto slot=slots[i][0];
                Check(slot && Word(slot+0x1c)==info[i][0]);
                if (obj[4] || !info[i][0]) continue;
                // Supply the ordinary already-loaded SCM actor for the second
                // pass. All transform and spatial entry updates run unchanged.
                Check(!Word(slot+0x20));
                obj[0x20/4]=P(model);
                for (U j=0;j<3;++j) {
                    obj[0x38/4+j]=Word(slot+0x30);
                    obj[0x44/4+j]=Bits(1.f);
                }
                obj[0xc4/4]=Bits(-1.f);
                obj[0xc8/4]=0x100;
                Call(0x532710,{P(obj+4)},{P(grid.db),P(obj),0x800});
                Word(slot+0x20)=P(obj);
                added=true;
            }
            if (added) Call(0xaac5a0,{},{P(player)});
            Word(0x18ca560)=tick+1;
            for (unsigned i=0;i<s.Count(phase);++i) {
                auto slot=slots[i][0];
                std::printf("%u %d %d ",Word(slot+0x24),int(Word(slot+0x28)),int(Word(slot+0x34)&255));
                Words(reinterpret_cast<void*>(slot),28);
                floats::Print(Word(slot+0x30));
                if (!Word(slot+0x20)) continue;
                auto* obj=models[i];
                Check(obj[0x17c/4]==P(parent));
                bool visible=!obj[0x9c/4];
                std::printf("%d ",int(visible));
                floats::Print(obj[0x5c/4]);
                Words(obj+0x150/4,24);
                if (!visible) continue;
                Call(0x9e0e30,{0,0,0,0,0,P(obj)});
                Words(obj+0xa0/4,28);
            }
        }
        for (unsigned i=0;i<Sample::Max;++i) detach(i);
        if (trial&1) player[0xd8/4]=P(&info[0]);
        else player[0x2c/4]=0;
        Call(0xaac5a0,{},{P(player)});
        Check(player[0x34/4]==player[0x38/4]);
        if (!(trial&2)) {
            Call(0xaad000,{0,0,0,0,P(player+0x30/4)});
            Check(!player[0x34/4] && !player[0x3c/4]);
        }
        Word(0x18ca63c)=0;
    }
    static void Test(const Sample& s) {
        scm32::Resource source;
        Check(source.Load("model.scm"));
        Render(s,source);
        source.Drop();
    }
};
} // namespace ornaments

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return ornaments::Run<ornaments::Original>(argc,argv);
}
