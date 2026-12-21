#include "unit_types.h"
#include "unit_runtime.h"
#include "spatial_entities.h"
#include "build_occupancy.h"
#include "../destination_fixture.h"
namespace destination {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    occupancy::Spatial terrain;
    U sim[0xb00/4]{},s=P(sim),army[0x200/4]{0x137c9bc},bpVT[6]{0,0,0,0,0x5a7620},bp[0x930/4]{P(bpVT)};
    Original() {
        Word(s+0x8d0)=P(terrain.map);
        terrain.map[2]=2;terrain.map[3]=1;terrain.map[4]=13;terrain.map[5]=11;
    }
    void Test(const Trial& t) {
        terrain.Begin(t);
        Word(s+0x920)=t.tick;
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Byte(P(army)+0x194)=t.unrestricted;
        Byte(P(bp)+0x2d6)=t.flying;
        bp[0x350/4]=Bits(t.radius);
        unit32::Unit unit;
        U u=unit.Obj(),motion[0x140/4]{u},m=P(motion),queue[12]{},entry[2]{P(queue),0};
        Word(u+0x75c)=P(queue);queue[4]=P(entry);queue[5]=P(entry)+(t.queued?8:0);
        Word(u+0x1ac)=s;Word(u+0x1b0)=P(army);Word(u+0x19c)=P(bp);
        std::memcpy(&Word(u+0xb0),&t.old,12);
        Word(u+0x154)=t.layer;Word(u+0x318)=t.tag;Word(u+0x758)=m;
        Word(m+0x74)=8;Word(m+0x24)=Bits(1);Word(m+0x28)=Bits(-2);Word(m+0x2c)=Bits(3);
        Byte(m+0x8c)=1;Word(m+0xac)=U(-17);Word(m+0x4c)=Bits(-35);
        if (t.warp) {
            U pose[]{Bits(1),0,0,0,Bits(t.point.x),Bits(t.point.y),Bits(t.point.z)};
            Call(0x7b3a10,{P(pose),m});
        } else {
            if (t.shortcut) Call(0x7b30c0,{0,P(&t.point),0,0,m});
            else Call(0x7b2e00,{0,0,0,0,m},{P(&t.point),P(&t.direction),t.requested});
            Call(0x7b2c10,{P(&t.point)},{m});
        }
        Raw(&Word(m+0x18),6);Raw(&Word(m+0x4c),1);
        Raw(&Word(m+0x74),1);Raw(&Word(m+0xac),1);Raw(&Word(u+0x318),1);
        std::printf("%d%d%d,",Byte(m+0x8c),Byte(m+0x90),Word(u+0x68)!=u+0x68);
        if (t.warp) Raw(&Word(u+0xa0),14);
        U agent[32]{};
        Word(u+0x768)=P(agent);
        Call(0x7b2db0,{0,0,0,0,P(&t.point),m});
        Raw(agent+0x38/4,1);Raw(agent+0x58/4,2);
        Byte(u+0x9af)=t.flying;
        Call(0x7b2ca0,{0,0,0,0,m,t.unrestricted ? P(&t.point):0});
        Raw(&Word(m+0x18),3);Raw(&Word(m+0x74),1);
        std::printf("%d,",Byte(m+0x8c));
    }
};
} // namespace destination
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    unit32::Register();
    Call(0x1069950);Call(0x1069ef0);
    auto* type=reinterpret_cast<reftest::Type*>(bvser32::Lookup(0x1539c60));
    bool found=false;
    for (auto* s=type->first;s!=type->end;++s) if (!std::strcmp(s->name,"Air"))
        for (auto* f=s->type->first;f!=s->type->end;++f)
            if (s->offset+f->offset==0x350) {
                found=!std::strcmp(f->name,"StartTurnDistance");
                if (!found) std::fprintf(stderr,"unexpected +350 %s",f->name);
            }
    destination::Check(found);
    Call(0xb661b0);
    bvser32::Redirect();spatial32::Prepare();
    for (unsigned init:{0x10671e0,0x106c0c0,0x106c0a0}) Call(init);
    return destination::Run<destination::Original>(argc,argv);
}
