#include "unit_runtime.h"
#include "../cmdmotion_fixture.h"
#include <vector>

namespace motiontest {
using bvser32::Word;
static U expected;
static void __stdcall Event(U entity,const char* method,const char** next,const char** old) {
    Check(entity==expected && !std::strcmp(method,"OnMotionVertEventChange"));
    TraceEvent(*next,*old);
}
struct Transport {
    U* table;
    bool reply;
    static bool __thiscall Teleport(Transport* t,Point v) {
        TracePoint(v);
        return t->reply;
    }
    explicit Transport(bool answer) : reply(answer) {
        static U methods[46]{};
        methods[45]=P(reinterpret_cast<void*>(Teleport));
        table=methods;
    }
};
struct Original {
    unit32::Unit unit;
    U u=unit.Obj();
    U motion[0x94/4]{u},agent[0x60/4]{},sim[0x92c/4]{},bp[0x668/4]{},task[12]{};
    Transport transport;
    std::vector<U> db=std::vector<U>(0x50174/4);
    U grid=P(db.data())+0x50160;
    explicit Original(const Data& d) : transport(d.reply) {
        expected=unit.Entity();
        Call(0xb5a790,{grid,width},{height});
        sim[0x928/4]=P(db.data());
        sim[0x920/4]=d.now;
        Word(u+0x1ac)=P(sim);
        Word(u+0x19c)=P(bp);
        Word(u+0x758)=P(motion);
        Word(u+0x768)=d.withAgent?P(agent):0;
        Word(u+0x864)=P(&transport);
        Word(u+0x154)=d.layer;
        Word(u+0x318)=d.bits;
        Word(u+0x30c)=d.previous;
        bp[0x664/4]=Bits(d.cooldown);
        motion[0x80/4]=d.motion;
        agent[0x58/4]=Bits(-1.5f);agent[0x5c/4]=Bits(4.5f);
        task[7]=u;
    }
    ~Original() { Call(0xb5a800,{0,grid}); }
    void Heading(Point p) {
        Call(0x7b2d20,{P(&p),P(motion)});
        Show(agent[0x38/4]);Show(agent[0x58/4]);Show(agent[0x5c/4]);
    }
    void Layer(int to) {
        U goal[9]{};
        goal[8]=to;
        Check(!Call(0x6d6b00,{P(task),0,P(goal)}));
        Show(Word(u+0x318));
        Show(motion[0x74/4]);Show(motion[0x80/4]);Show(motion[0x90/4]);
    }
    void Teleport(const Data& d) {
        U target[8]{2};
        std::memcpy(target+3,&d.point,12);
        Check(!Call(0x6d6b20,{P(task)},{P(target)}));
        Show(Word(u+0x30c));
    }
    void Grid() {
        for (int i=0;i<4;++i) Show(Word(u+0x8b4+i*4));
        Show(*reinterpret_cast<unsigned char*>(u+0x9b3));
        for (U i=0;i<2*height;++i) Show(Word(Word(grid)+i*4));
    }
    void Reserve(Rect r,bool flag) { Call(0x79eec0,{P(&r),0,0,0,u},{U(flag)});Grid(); }
    void Release() { Call(0x79ef40,{u});Grid(); }
};
} // namespace motiontest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0x766990,reinterpret_cast<void*>(motiontest::Event));
    return motiontest::Cases<motiontest::Original>(argc,argv);
}
