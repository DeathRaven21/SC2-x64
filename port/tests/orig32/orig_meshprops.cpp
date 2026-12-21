#include "anipose.h"
#include "spatialtree.h"
#include "../meshprops_fixture.h"

namespace meshprops {
using pose32::Word;
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
    }
    static void Finish() {}
    static void Test(const Sample& s) {
        s.GenerateLevel(0);
        scm32::Resource r;
        Check(r.Load("prop.scm"));
        Props v(s);
        U manager[128]{},*head=manager+0x80/4,*db=manager+0xfc/4;
        head[0]=head[1]=P(head);
        Check(Call(0x532a30,{},{P(db)})==P(db));
        Call(0x532bf0,{0,128,0,0,P(db)},{128});
        for (U i=db[1];i!=db[2];i+=4) if (Word(i)) tree::Original::InitMasks(tree::Ptr(Word(i)));
        U model[16]{},bp[40]{},lod[16]{},level=P(lod);
        lod[0x24/4]=r.mesh;
        lod[0x28/4]=P(r.handle.control);
        lod[2]=Bits(1000.f);
        bp[0x7c/4]=(trial&2)?0x100:0;
        model[0x20/4]=P(bp);
        model[0x30/4]=P(&level);
        model[0x34/4]=P(&level)+4;
        float initial[]={1,1,1};
        U p=Call(0x9e1b10,{0,P(manager)},{0,~0u,~0u,P(initial),0,P(model),0});
        Check(p && head[0]==p+8 && head[1]==p+8 && !Call(0x9e08b0,{p}));
        Check(Word(p+0xe0) && !Word(Word(p+0xe0)) && !pose32::Count(Word(p+0xe0)));
        Call(0x9e0850,{p});
        Call(0x9e0a50,{p,(Call(0x9e0a60,{p})&1)&trial});
        Call(0x9e0840,{p,1});
        Check(Word(p+0x9c)&255);
        Call(0x9e0840,{p,0});
        Call(0x9e0a20,{P(v.axes),p});
        U first=P(v.uv.data()),last=first+U(v.uv.size())*28,uv[]{first,last,last,first};
        Call(0x9e0a70,{P(uv),p});
        Word(0x18c98b0)=Bits(s.fraction);
        Word(0x18ca560)=s.tick-1;
        Call(0x9e0a90,{p},{P(v.start),P(v.end)});
        Call(0x9e0820);
        Check(Word(0x18ca560)==s.tick && Word(0x18ca55c)==Bits(s.fraction));
        Call(0x9e0e30,{0,0,0,0,0,p});
        Words(reinterpret_cast<void*>(p+0x38),12);
        Words(reinterpret_cast<void*>(p+0xa0),28);
        std::printf("%u ",Call(0x9e0a60,{p})&255);
        std::printf("%u ",(Word(p+0x1ac)-Word(p+0x1a8))/28);
        Words(reinterpret_cast<void*>(Word(p+0x1a8)),Word(p+0x1ac)-Word(p+0x1a8));
        U actor=p,list[]={P(&actor),P(&actor)+4},entry[10]{},group[2]{};
        manager[0xb0/4]=manager[0xb4/4]=P(entry);
        manager[0xb8/4]=P(entry+10);
        manager[0xe0/4]=manager[0xe4/4]=P(group);
        manager[0xe8/4]=P(group+2);
        Word(0x152695c)=~0u;
        float plane[4]{};
        Call(0x9e1d60,{0,P(list)},{P(manager),P(plane),1,0});
        Check(manager[0x94/4]==1 && entry[9]==p && !(entry[1]&255));
        std::printf("%d",int(entry[8]));
        Call(0x9e21a0,{},{P(manager),1});
        U entity[0x1c4/4]{},geometry[0x140/4]{},context[0x480/4]{},initialBox[6]{};
        entity[0xc/4]=P(context);
        entity[0x2c/4]=p;
        std::memcpy(entity+0x70/4,v.end,28);
        std::memcpy(entity+0x8c/4,v.start,28);
        entity[0xa8/4]=Bits(1);
        entity[0x1a0/4]=Bits(-1);
        for (U i=0;i<3;++i) entity[0x168/4+i]=Bits(1);
        if (Selection(s,0).active) {
            Call(0x532830,{0x100,P(entity),0,0,P(entity+4)},{P(db),P(initialBox)});
            entity[0x1b8/4]=1u<<16;
        }
        for (U phase=0;phase<8;++phase) {
            Selection t(s,phase);
            context[0x47c/4]=Bits(t.fraction);
            entity[0x1ac/4]=t.present ? P(geometry) : 0;
            std::memcpy(geometry+0x128/4,t.values,24);
            Call(0xaac310,{P(entity)});
            Words(entity+0x168/4,12);
            Words(entity+0x174/4,12);
            if (t.active) Words(reinterpret_cast<void*>(entity[5]+8),24);
            std::printf(" %08x",entity[0x1a0/4]);
        }
        Call(0x5328a0,{P(entity+4)});
        Call(0x9e1c30,{0,p});
        Check(head[0]==P(head) && head[1]==P(head));
        Call(0x532ae0,{},{P(db)});
        r.Drop();
    }
};
} // namespace meshprops

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return usermesh::Run<meshprops::Original>(argc,argv);
}
