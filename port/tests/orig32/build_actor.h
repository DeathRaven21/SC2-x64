#pragma once
#include "build_progress.h"
#include "commandtask.h"
#include <vector>

namespace buildprogress {
struct Navigator {
    U* vt;
    U prev=P(&prev),next=P(&prev);
    U methods[18]{};
    static void __thiscall Abort(Navigator*,bool flag) { Show(0x950+flag); }
    static void __thiscall SetMoving(Navigator*,bool flag) { Show(0x960+flag); }
    Navigator():vt(methods) {
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[17]=P(reinterpret_cast<void*>(SetMoving));
    }
};
struct Arm {
    U* vt;
    U methods[23]{};
    bool ready=true;
    struct Vector { float x,y,z; };
    static void __thiscall SetBuildPosition(Arm*,Vector v) {
        Show(0x971);Show(Bits(v.x));Show(Bits(v.y));Show(Bits(v.z));
    }
    static bool __thiscall IsReady(Arm* a) { return a->ready; }
    Arm():vt(methods) {
        methods[16]=P(reinterpret_cast<void*>(SetBuildPosition));
        methods[19]=P(reinterpret_cast<void*>(IsReady));
    }
};
struct OriginalBuild : Original {
    Navigator nav;
    Arm arm;
    command32::Task parent{};
    scripttask32::Stage stage;
    U thread,task=0;
    U motion[0x200/4]{b},self[0x120/4]{},other[0x120/4]{};
    U map[0x1578/4]{0,0,8,8,24,24};
    unsigned char cells[32*32]{};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33};
    std::vector<U> db=std::vector<U>(0x50178/4);
    U grid=P(db.data())+0x50160;
    explicit OriginalBuild(const Sample& q):Original(q) {
        parent.Init();parent.unit=b;parent.sim=s;
        thread=Call(0x408e30,{0,0,0,0,P(&parent),P(stage.data)},{0});
        for (U i=0;i<3;++i) Call(0xb5a790,{grid-i*20,32},{32});
        db[0]=s;Word(s+0x928)=P(db.data());Word(s+0x8d0)=P(map);
        map[0]=P(heights);map[0x1428/4]=P(cells);
        map[0x142c/4]=map[0x1430/4]=32;
        army.methods[47]=0x80b870;Byte(P(&army)+0x194)=bool(n&16);
        Word(b+0xa0)=Bits(1);Word(b+0xb0)=Bits(16);Word(b+0xb4)=Bits(2);Word(b+0xb8)=Bits(16);
        Word(b+0x768)=P(self);
        if (n&2) Word(b+0x758)=P(motion);
        if (n&4) Word(b+0x85c)=P(&arm);
        if (n&8) Word(b+0x858)=P(&nav);
        bp[0][0xdc/4]=0x10101;
        bp[0][0xb4/4]=Bits(4);bp[1][0xb4/4]=Bits(6);
        Word(b+0x1b4)=Bits(1);Word(b+0x1c4)=Bits(16);Word(b+0x1c8)=Bits(2);Word(b+0x1cc)=Bits(16);
        Word(t+0x1b4)=Bits(1);Word(t+0x1c4)=Bits(17);Word(t+0x1cc)=Bits(19);
        Word(P(command)+0x34)=Word(P(command)+0x38)=P(command)+0x34;
    }
    ~OriginalBuild() {
        stage.Destroy();parent.Drop();
        for (U i=0;i<3;++i) Call(0xb5a800,{0,grid-i*20});
    }
    void MoveChild() {
        U move=Word(thread+0x10);
        if (move==task) return;
        Check(Word(move)==0x1369d9c && Word(move+0x54)==task);
        Show(0x981);Show(Word(move+0x58));Show(Word(move+0x5c));Show(Word(move+0x70));
        Check(Call(0x4087a0,{thread})&255);
        Check(Word(thread+0x10)==task);
    }
    void ChildState() {
        Show(self[0x38/4]);Show(self[0x58/4]);Show(self[0x5c/4]);
        Show(Byte(thread+0x18));Show(Word(thread+0x14));
        State();
    }
};
} // namespace buildprogress
