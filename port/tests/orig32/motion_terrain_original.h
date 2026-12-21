#pragma once
#include "unit_runtime.h"
#include "../motionterrain_fixture.h"

namespace motionterrain {
struct Original {
    unit32::Unit unit,platform;
    U sim[0xb00/4]{},bp[0x900/4]{},agent[0xe0/4]{},motion[0x168/4]{};
    U heights[3]{0,dim+1,dim+1},map[0x1578/4]{P(heights)};
    U cost[4]{dim|(dim<<16),dim*dim,0,0},ptr=P(cost),outer=P(&ptr);
    U path[5]{0,0,0,P(&outer),P(&outer)+4},manager=P(path);
    Pose pose;
    Original() {
        sim[0x8d0/4]=P(map);
        sim[0x92c/4]=P(&manager);
        unit.words[0x1ac/4]=P(sim);
        unit.words[0x19c/4]=platform.words[0x19c/4]=P(bp);
        platform.words[0xb0/4]=platform.words[0xb8/4]=Bits(8);
        motion[0]=unit.Obj();
    }
    void Begin(const Data& d) {
        heights[0]=P(d.heights);
        map[0x1534/4]=d.active;
        map[0x1538/4]=Bits(d.water);
        cost[3]=P(d.costs);
        unit.words[0x768/4]=d.agent ? P(agent):0;
        agent[0xa8/4]=d.skip;
        unit.words[0x358/4]=d.movement;
        unit.words[0x6c4/4]=Bits(d.offset);
        bp[0xb0/4]=Bits(d.sx);bp[0xb8/4]=Bits(d.sz);
        bp[0x7d8/4]=P(d.platform);bp[0x7dc/4]=P(d.platform+12);
        bp[0x7c0/4]=(U(d.upright)<<16)|(U(d.sink)<<8);
        *reinterpret_cast<B*>(platform.Obj()+0x18d)=d.dead;
        platform.words[1]=d.linked ? P(motion)+0x120:0;
        motion[0x120/4]=d.linked ? platform.Obj()+4:0;
        motion[0x124/4]=0;
        motion[2]=Bits(d.height);
        std::memcpy(motion+3,&d.normal,12);
        std::memcpy(motion+0xc0/4,&d.first,12);
        std::memcpy(motion+0xd8/4,&d.second,12);
        motion[0x90/4]=d.request;
        pose=d.pose;
    }
    void Tick(bool again) {
        if (again) pose.position.x+=.25f;
        Pose prior=pose;
        Call(0x7bc260,{},{P(motion),P(&pose),again ? P(&pose):P(&prior)});
        Vector3 normal;
        float height;
        std::memcpy(&normal,motion+3,12);
        std::memcpy(&height,motion+2,4);
        Check((motion[0x120/4]!=0)==(platform.words[1]!=0));
        Show(pose,height,normal,motion[0x90/4]&255,motion[0x120/4]!=0);
    }
};
} // namespace motionterrain
