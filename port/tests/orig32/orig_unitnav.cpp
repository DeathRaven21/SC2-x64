#include "unit_runtime.h"
#include <initializer_list>
#include "../unitnav_fixture.h"

namespace unitnav {
using bvser32::Word;
static B& Byte(U p) { return *reinterpret_cast<B*>(p); }
struct Original {
    unit32::Unit unit;
    struct Grid {
        std::uint16_t width=Input::width,height=Input::height;
        U count=width*height,origin=0;
        const B* bytes=nullptr;
    } grids[13];
    U refs[13][2]{},handles[12]{},db[5]{},manager=P(db);
    U desc[16]{},agent[0xd8/4]{},bp[0x900/4]{},u=unit.Obj(),a=P(agent);
    U sim[0x934/4]{},map[0x1578/4]{};
    unsigned short samples[17*17]{};
    U heights[3]{P(samples),17,17};
    explicit Original(const Input& d) {
        for(U i=0;i<13;++i) {
            grids[i].bytes=d.cells;
            refs[i][0]=P(grids+i);
            refs[i][1]=100;
            if(i<12) handles[i]=P(refs[i]);
        }
        grids[12].count=grids[12].width=0;
        db[1]=P(handles);db[2]=P(handles+d.grids);
        db[3]=P(handles+6);db[4]=P(handles+6+d.grids);
        sim[0x92c/4]=P(&manager);
        sim[0x8d0/4]=P(map);
        map[0]=P(heights);
        map[0x1534/4]=d.wet;
        map[0x1538/4]=Bits(1.f);
        Word(0x18ca52c)=P(sim);
        Word(0x18ca514)=d.grids-1;
        Byte(0x18ca50d)=d.water;
        Word(u+0x1ac)=P(sim);Word(u+0x19c)=P(bp);
        bp[0x874/4]=Bits(d.radius);
        bp[0x880/4]=d.category;
        bp[0x884/4]=d.sizeX;
        bp[0xdc/4]=d.footprint;bp[0xec/4]=d.alt;
        Byte(u+0x18f)=d.alternate;
        Word(u+0x768)=d.agent?a:0;
        Word(u+0x35c)=d.start;
        Word(a+8)=P(desc);
        Byte(P(desc)+0x35)=6;
        Word(a+0x19)=d.from;
        Word(a+0x1d)=d.to;
        Word(a+0x0c)=Bits(2.25f);Word(a+0x10)=Bits(6.75f);Word(a+0x14)=Bits(13.f);
        Byte(a+0xa0)=d.start&1;
        if (d.kind) {
            Word(a+0xac)=P(refs[d.kind==1?12:6]);
            Word(a+0xb0)=P(refs[d.kind==1?12:0]);
        }
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Map(const Input& d) {
        U type=7;
        Show(Call(0x83bd70,{P(&type),d.size},{d.movement})&255);Show(type);
        type=3;
        Show(Call(0x83be40,{},{P(&type),d.from,d.to})&255);Show(type);
    }
    U Key(U ref) {
        if (!ref) return 0;
        if (ref<P(refs) || ref>=P(refs)+sizeof(refs)) std::abort();
        return 1+(ref-P(refs))/8;
    }
    void Spawn(const Input& d,const Placement& p) {
        U world=0,army[3]{0,0,p.army},b=P(bp);
        Call(0xb428a0,{0,0,0,0,P(&world)});
        Word(P(sim)+0x930)=P(&world);
        Word(u+0x1b0)=P(army);Word(u+0x154)=p.layer;
        std::memcpy(reinterpret_cast<void*>(u+0xa0),p.pose,28);
        U motion[0xa0/4]{};
        for (U i=0;i<6;++i) motion[0x30/4+i]=Bits(p.velocity[i]);
        Word(u+0x758)=d.agent?P(motion):0;Word(u+0x768)=0;Word(u+0x358)=d.movement;
        Byte(u+0x9af)=p.flying;
        Word(b+0x760)=Bits(p.speed);Word(b+0x79c)=Bits(p.turn);
        Word(b+0x754)=Bits(p.accel);Word(b+0x758)=Bits(p.brake);
        Word(b+0x7b8)=p.priority;Byte(b+0x7bc)=p.pushable;
        Byte(b+0x7bd)=p.soft;Byte(b+0x7c0)=p.rotate;
        Word(b+0x334)=Bits(p.airSpeed);Word(b+0x360)=Bits(p.airTurn);
        Word(b+0x878)=Bits(p.range);Word(b+0x870)=Bits(p.force);
        Word(b+0x86c)=Bits(p.friction);Byte(b+0x887)=p.ignore;
        Byte(u+0x18d)=p.killed;Byte(u+0x1a9)=p.killed;
        Byte(b+0x886)=p.disableOnKilled;
        Call(0x7989f0,{u});
        Show(bool(Word(Word(world+0x10)+4)));
        if (U obj=Word(u+0x768)) {
            U s=Word(obj+8);
            for (U i=0;i<6;++i) Show(motion[0x30/4+i]);
            Show(Word(obj));Show(Word(u+0x35c));Show(Byte(s+0x35));
            Show(Key(Word(obj+0xac)));Show(Key(Word(obj+0xb0)));
            for (U k:{12,16,20,0x2c,0x30,0x34,0x38,0x3c,0xa4}) Show(Word(obj+k));
            for (U k:{0x88,0x8c,0x90,0x94}) Show(Word(obj+k));
            Show(Word(obj+0x19));Show(Word(obj+0x1d));
            Show(Byte(obj+0x21)&1);Show(Byte(obj+0x4d)&1);Show(Byte(obj+0x80)&1);Show(Byte(obj+0xa0)&7);
            Show(Word(obj+0xcc));Show(Byte(obj+0xd8)&1);Show(Word(obj+0xc0)&0xffff);Show(Word(obj+0xc0)>>16);
            for (U k:{0,8,12,16,20,24,28,32,36,44,48}) Show(Word(s+k));
            Show(Byte(s+4));Show(Byte(s+5)&3);Show(Byte(s+0x28));
        }
        Call(0xb42900,{0,0,0,0,0,P(&world)});
    }
    void Change(U movement) {
        Call(0x79a640,{movement,0,0,0,0,u});
        Show(Word(u+0x358));Show(Word(u+0x35c));Show(Byte(P(desc)+0x35));
        Show(Key(Word(a+0xac)));Show(Key(Word(a+0xb0)));
        Show(Key(Word(Call(0xb377c0,{a}))));Show(Key(Word(Call(0xb37810,{a}))));
        Show(Word(a+0x19));Show(Word(a+0x1d));Show(Byte(a+0x18));
        Show(Word(a+12));Show(Word(a+16));Show(Word(a+20));
    }
};
} // namespace unitnav
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Word(0x18f8b20)=bvser32::Word(0x18f95e8)=bvser32::Word(0x18f95ec)=1;
    return unitnav::Run<unitnav::Original>(argc,argv);
}
