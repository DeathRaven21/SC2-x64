#include "weapon_script.h"
#include "unit_runtime.h"
#include "../motionland_fixture.h"

namespace motionland {
static bool __stdcall AnimateUnit(U anim,const char* name,int slot,const char* extra,int value) {
    Check(anim!=0);
    Animation(name,slot,extra,value);
    return true;
}
struct Original {
    script32::State vm;
    unit32::Unit unit;
    U u=unit.Obj(),bp[0x940/4]{},agent[0xe0/4]{},motion[0x168/4]{u},m=P(motion);
    U sim[0xb70/4]{},s=P(sim);
    U heights[3]{0,dim+1,dim+1},map[0x1578/4]{P(heights)};
    U cost[4]{dim|(dim<<16),dim*dim,0,0},ptr=P(cost),outer=P(&ptr);
    U path[5]{0,0,0,P(&outer),P(&outer)+4},manager=P(path);
    Original() {
        Check(!vm.Run(setup));
        Call(0x4fb060,{},{unit.Entity()});
        unit.words[2]=0x1375a6c;
        scripttask32::Attach(vm,unit.Entity(),"owner");
        sim[0x8d0/4]=P(map);
        sim[0x92c/4]=P(&manager);
        sim[0xae8/4]=sim[0xaec/4]=s+0xae8;
        unit.words[0x19c/4]=P(bp);
        unit.words[0x1ac/4]=s;
        unit.words[0x758/4]=m;
        unit.words[0x154/4]=unit.words[0x358/4]=1;
        bp[0xb0/4]=Bits(1.25f);bp[0xb8/4]=Bits(1.75f);
    }
    ~Original() { Call(0x4fb400,{},{unit.Entity()}); }
    void Begin(const Trial& t) {
        heights[0]=P(t.heights);
        cost[3]=P(t.costs);
        unit.words[0x830/4]=t.animation ? P(agent):0;
        unit.words[0x768/4]=t.present ? P(agent):0;
        unit.words[0x18c/4]=U(t.building)|(U(t.dead)<<8);
        std::memcpy(unit.words+0xa0/4,&t.pose,sizeof t.pose);
        agent[0x34/4]=Bits(t.current);
        agent[0x18/4]=t.flags;
        agent[0xc/4]=Bits(t.agent.x);
        agent[0x10/4]=Bits(t.agent.z);
        motion[0x90/4]=t.updating;
        std::memcpy(motion+0x24/4,&t.direction,12);
        std::memcpy(motion+3,&t.normal,12);
        motion[2]=Bits(7);
        motion[0x7c/4]=t.horizontal;
        motion[0x78/4]=t.state;
        motion[0x84/4]=t.turn;
        motion[0x80/4]=t.vertical;
    }
    void Tick(float interval) {
        Pose pose;
        std::memcpy(&pose,unit.words+0xa0/4,sizeof pose);
        Call(0x7bde60,{m,0,0,0,0,P(&pose)});
        Word(Call(0x7b6520,{P(&pose)})&255);
        Call(0x7b3960,{0,0,0,0,0,P(&pose)},{m,Bits(interval)});
        Raw(unit.words+0x1b4/4,7);
        Word(unit.words[0x1d4/4]);
        Word(unit.words[0x68/4]!=u+0x68);
        Call(0x75e9d0,{},{unit.Entity()});
        Raw(unit.words+0xa0/4,14);
        Word(unit.words[0xd8/4]);
        Word(motion[0x90/4]&255);
        Word(motion[0x7c/4]);
    }
    void Move(bool moving) { Call(0x7bd6f0,{m},{U(moving)}); }
    void Turn(U v) { Call(0x7b3830,{0,0,0,0,m,v}); }
    void State(U v) { Call(0x7b38c0,{0,0,0,0,m,v}); }
    void Attach() { Call(0x7b3ad0,{m}); }
    void Animate(const char* name,const char* detail) { Call(0x7a1550,{u},{P(name),P(detail)}); }
    void Trace() {
        Raw(motion+0x78/4,4);
        Check(!vm.Top());
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Check(!vm.Run("result=''"));
    }
};
} // namespace motionland
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    HookJump(0x71e470,reinterpret_cast<void*>(motionland::AnimateUnit));
    int result=motionland::Run<motionland::Original>(argc>1 ? std::atoi(argv[1]):2048);
    weaponvm::Finish();
    return result;
}
