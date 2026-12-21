#pragma once
#include "commandtask.h"
#include "blueprint_types.h"
#include "../dispatchmap_fixture.h"

namespace dispatch32 {
using namespace bvser32;
using dispatchmap::Check;
inline U taskType,commandType,mapType;

inline void InitMap() {
    taskType=command32::Register();
    for (U f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,
              0x7f2c80,0x7f7dd0,0x7f2da0,0x106d650,0xb661b0}) Call(f);
    commandType=Lookup(0x1541ee4);
    Check(commandType==0x18e2298 && Word(commandType+8)==0x180);
    mapType=Lookup(0x1541f48);
    Check(mapType==0x1939120 && Word(mapType+8)==12);
}

inline void EndMap() {
    for (U f:{0x10a54f0,0x10a55e0,0x10a5610,0x10a5520,0x10a5580,0x10a5640}) Call(f);
    command32::Finish();
}

struct Tree {
    U unused,head,count;
    Tree() { Check(Call(0x653780,{0,0,0,0,P(this)})==P(this)); }
    Tree(const Tree&)=delete;
    ~Tree() { Call(0x653820,{P(this)}); }
    U First() const { return Word(head); }
    static U Next(U p) { Call(0x654620,{0,0,P(&p)}); return p; }
    U At(U i) const {
        auto p=First();
        while (i-- && p!=head) p=Next(p);
        return p;
    }
    bool Add(U task,U cmd) {
        U pair[]{task,cmd},out[2]{};
        Check(Call(0x653870,{P(this)},{P(out),P(pair)})==P(out));
        Check(Word(out[0]+12)==task);
        return (out[1]&255)!=0;
    }
    void Set(U key,U value) {
        U slot=Call(0x6537b0,{P(this),P(&key)});
        Check(Word(slot-4)==key);
        Word(slot)=value;
    }
    void Erase(U i,U j) {
        U end=At(j),out=0;
        Check(Call(0x654a40,{0,0,0,0,P(this),P(&out)},{At(i),end})==P(&out));
        Check(out==end);
    }
};
static_assert(sizeof(Tree)==12);
} // namespace dispatch32
