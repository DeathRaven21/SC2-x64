#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "sim_unit_map.h"
#include "../unitwarp_fixture.h"

namespace unitwarp {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void __stdcall LayerChanged(U,const char*,const char**,const char**) {}
static void __stdcall TerrainChanged(U,U,U) {}
static void __thiscall AbortMove(U,bool flag) { Abort(flag); }
struct Original {
    aibrain32::Sim holder;
    buildcheck::World world;
    buildcheck::Blueprint bp;
    unitmap32::DB<1> db;
    U data[0xb00/4]{},s=P(data),army[0x200/4]{0x137c9bc},queries=0,bits=0;
    std::vector<U> indexes=std::vector<U>(5*0x28080/4);
    U layers[2]{5,P(indexes.data())},planner=P(layers),stats[16]{Bits(.75f)};
    U decode[7]{},defs[10][5]{},vt[9]{},nav=P(vt);
    category32::Category category[2]{};
    static inline Original* self=nullptr;
    static U __thiscall LookupSet(void*,const char* name) {
        U bit=unitlayer::Category(name);
        self->queries=self->queries*5+1+bit;
        return P(self->category+((self->bits>>bit)&1));
    }
    Original() {
        self=this;
        for (U i=0;i<5;++i) Call(0xb58b20,{0,layers[1]+i*0x28080});
        holder.rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        for (auto& c:category) { c.Init();c.helper=P(&holder.rules); }
        category[1].Add(37);
        Word(s)=0x1381b24;
        Word(s+0x8cc)=P(&holder.rules);
        Word(s+0x930)=P(&planner);
        Word(s+0x9cc)=P(&db);
        Word(s+0x954)=255;Byte(s+0x906)=1;
        bp.data[0x5c/4]=37;
        auto* map=world.terrain.map;
        map[2]=map[3]=0;map[4]=map[5]=dim;
        map[6]=P(defs);
        vt[8]=P(reinterpret_cast<void*>(AbortMove));
        Call(0xb7f3f0,{s+0x58});
        U record=0;
        Call(0x7ee400,{P(decode),0,P(&record)},{s,0,0});
    }
    ~Original() {
        Call(0x7ee440,{},{P(decode)});
        for (auto& c:category) c.Reset();
    }
    void Test(const Input& t) {
        world.Begin(data,bp,t);
        std::memcpy(bp.data+0xec/4,&t.alternate,16);
        Byte(bp.Obj()+0x2d6)=t.fly;
        bp.data[0x350/4]=Bits(4);
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Word(s+0x920)=t.tick;
        bits=t.categories;queries=0;
        unit32::Unit unit;
        U u=unit.Obj(),agent[0xe8/4]{},a=P(agent),motion[0x140/4]{u},m=P(motion);
        Word(u+0x1ac)=s;Word(u+0x19c)=bp.Obj();
        Word(u+0x1b0)=t.army?P(army):0;
        Byte(P(army)+0x195)=t.army==2;
        Byte(u+0x18f)=t.alt;
        Word(u+0x154)=t.layer;
        Word(u+0x318)=t.tag;
        Word(u+0x6c4)=Bits(t.offset);
        Word(u+0xa0)=Word(u+0xbc)=Word(u+0xd8)=Word(u+0x1d4)=Bits(1);
        db.nodes[0].key=Word(u+0x198)=18;
        db.nodes[0].value=unit.Entity();
        Byte(a+0xa0)=1;
        if (t.agent) {
            Word(a+8)=P(stats);
            Call(0xb58af0,{a+0xb4});
            Word(a+0xd0)=a;
            Call(0xb41a00,{Call(0x798950,{t.layer})&255,0,0,0,a},{planner});
        }
        Word(u+0x768)=t.agent?a:0;Word(u+0x858)=t.navigator?P(&nav):0;
        Word(m+0x54)=Bits(t.height);
        Word(u+0x758)=t.mobileUnit?m:0;
        if (t.ferry) {
            // Execute the original ferry task with a live beacon and no active route phase.
            unit32::Unit carrier;
            U task[0x60/4]{0x1369ab0},cmd[0x17c/4]{},q[12]{},entry[2]{P(cmd)+4};
            Word(u+0xb0)=Bits(t.previousX);Word(u+0xb8)=Bits(t.pose[6]);
            Word(carrier.Obj()+0x1ac)=s;Word(carrier.Obj()+0x75c)=P(q);
            q[4]=P(entry);q[5]=P(entry)+8;
            cmd[0x124/4]=2;std::memcpy(cmd+0x130/4,t.pose+4,12);
            task[0x1c/4]=carrier.Obj();task[0x20/4]=s;task[0x24/4]=9;task[0x58/4]=u+4;
            if (Call(0x6de770,{0,P(task)})!=10) std::abort();
            if (t.repeat && Call(0x6de770,{0,P(task)})!=10) std::abort();
            Raw(task+0x3c/4,3);
        } else {
            U message[20]{P(t.packet),P(t.packet+sizeof(t.packet))};
            Call(0x7ee4f0,{0,P(decode)},{P(message)});
            if (t.repeat) Call(0x7ee4f0,{0,P(decode)},{P(message)});
        }
        Raw(&Word(u+0xa0),15);
        Raw(&Word(m+0x18),6);Raw(&Word(m+0x4c),1);
        Raw(&Word(m+0xac),1);Raw(&Word(u+0x318),1);
        std::printf("%u,%d%d,%u,%x,",Word(u+0x154),Byte(m+0x90),
                    Word(u+0x68)!=u+0x68,Byte(u+0x9a8),queries);
        Raw(&Word(a+0xc),3);
        Raw(reinterpret_cast<void*>(a+0x19),1);Raw(&Word(a+0x2c),2);Raw(&Word(a+0x38),1);
        std::printf("%u,%u",Byte(a+0x18),Byte(a+0x56));
        if (Word(a+0xd4)) {
            Plane((Word(a+0xd4)-layers[1])/0x28080);
            Raw(&Word(a+0xbc),1);
            std::printf("B%u",Word(a+0xc0)>>16);
            Call(0xb41a90,{0,0,0,0,a});
        }
    }
};
} // namespace unitwarp
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();buildcheck::Prepare();
    for (unsigned f:{0x1074bb0,0x106c0c0,0x106c0a0}) Call(f);
    HookJump(0x766990,reinterpret_cast<void*>(unitwarp::LayerChanged));
    HookJump(0x7a62f0,reinterpret_cast<void*>(unitwarp::TerrainChanged));
    return unitwarp::Run<unitwarp::Original>(argc,argv);
}
