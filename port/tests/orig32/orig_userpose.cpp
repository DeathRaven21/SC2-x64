#include "anipose.h"
#include "spatialtree.h"
#include "../usermesh_fixture.h"

namespace userpose {
using namespace usermesh;
using pose32::Word;
struct Original {
    static inline U nextActor;
    static void __thiscall Release(U* e) {
        Check(e[0x2c/4]==nextActor);
        e[0x2c/4]=0;
    }
    static void __thiscall Recreate(U* e,U animated) {
        Check(!e[0x2c/4] && animated==1);
        e[0x2c/4]=nextActor;
        Word(nextActor+0xc8)=0x01000100;
    }
    static void Setup() {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
    }
    static void Finish() {}
    static void Render(const Sample& s,scm32::Resource& file) {
        pose32::Pose pose(file,s.scale),out(pose);
        Call(0x5ee810,{P(s.end)},{pose.p});
        for (U i=0;i<pose32::Count(pose.p);++i) {
            auto b=pose32::Bone(pose.p,i);
            Word(b+0x60)=s.Offset(i,trial%2,reinterpret_cast<float*>(b+0x38));
        }
        U table[24]{},e[128]{},actor[128]{},model[16]{},bp[40]{},lod[16]{},level=P(lod);
        table[0x50/4]=P(reinterpret_cast<void*>(Recreate));
        table[0x54/4]=P(reinterpret_cast<void*>(Release));
        e[0]=P(table);
        std::memcpy(e+0x8c/4,s.start,28);
        std::memcpy(e+0x70/4,s.end,28);
        Word(0x18ca560)=s.tick;
        Word(0x18ca55c)=Bits(s.fraction);
        lod[0x24/4]=file.mesh;
        lod[0x28/4]=P(file.handle.control);
        model[0x20/4]=P(bp);
        model[0x30/4]=P(&level);
        model[0x34/4]=P(&level)+4;
        actor[0x20/4]=P(model);
        actor[0xc8/4]=trial&1?0x01000100:0x100;
        actor[0xe0/4]=out.p;
        for (U j=0;j<3;++j) {
            actor[0x38/4+j]=Bits(s.scale);
            actor[0x44/4+j]=Bits(1.f);
        }
        tree::Original grid;
        grid.Resize(128,128);
        Call(0x532710,{P(actor+4)},{P(grid.db),P(actor),0x800});
        U counts[3]{0,1,1},control[]{pose.p,P(counts)};
        // An entity without a render object ignores the incoming reference.
        Call(0xaab7d0,{P(e)},{P(control)});
        Check(counts[1]==1);
        e[0x2c/4]=nextActor=P(actor);
        Call(0xaab7d0,{P(e)},{P(control)});
        Check(counts[1]==5 && e[0x1c/4]==pose.p && e[0x24/4]==pose.p);
        Check(actor[0xd0/4]==pose.p && actor[0xd8/4]==pose.p);
        Word(0x18ca560)=s.tick+1;
        Call(0x9e0e30,{0,0,0,0,0,P(actor)});
        Words(actor+0xa0/4,28);
        e[0xa8/4]=Bits((int(trial%8)-2)*.5f);
        for (unsigned mode=0;mode<4;++mode) {
            e[0x24/4]=mode&1 ? pose.p : 0;
            e[0x2c/4]=mode&2 ? P(actor) : 0;
            for (auto name:{"joint_0","joint_1","joint_4","JOINT_2","absent"})
                std::printf("%d ",int(Call(0xaab9e0,{P(e)},{P(name)})));
            for (int i=-2;i<=int(pose32::Count(pose.p));++i) {
                U world[7]{};
                Check(Call(0xaab920,{P(e),U(i),0,0,0,P(world)})==P(world));
                Words(world,28);
            }
            U sphere[4]{};
            Check(Call(0xaac9c0,{P(e),P(sphere)})==P(sphere));
            Words(sphere,16);
            e[0x1a0/4]=Bits(-1.f);
            for (float f:{s.fraction,.5f,1.f}) {
                U box[15]{};
                Check(Call(0xaacac0,{P(e)},{P(box),Bits(f)})==P(box));
                Words(box,60);
            }
        }
        pose32::Pose other(pose);
        U nextCounts[3]{0,1,1},replace[]{other.p,P(nextCounts)};
        Call(0xaab7d0,{P(e)},{P(replace)});
        Check(counts[1]==1 && nextCounts[1]==5);
        for (auto* h:{e+0x1c/4,e+0x24/4,actor+0xd0/4,actor+0xd8/4}) Call(0x5d9c40,{P(h)});
        Check(nextCounts[1]==1);
        Call(0x5328a0,{P(actor+4)});
    }
    static void Test(const Sample& s) {
        s.GenerateLevel(0);
        scm32::Resource file;
        Check(file.Load("pose.scm"));
        Render(s,file);
        file.Drop();
    }
};
} // namespace userpose

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return usermesh::Run<userpose::Original>(argc,argv);
}
