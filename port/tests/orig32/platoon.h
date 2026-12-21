#pragma once
#include "ai_brain_lua.h"
#include "entity_set.h"
#include <cstring>

namespace platoon32 {
using namespace aibrain32;
using UnitSet=entityset32::Set;
inline void Register() { for (U f:{0x107ebf0,0x107ec90}) Call(f); }
inline void Assign(U target,const char* text) {
    Call(0x405770,{0,target},{P(text),U(std::strlen(text))});
}
inline const char* Text(U at) { return reinterpret_cast<stats32::Text*>(at)->c_str(); }

struct World {
    Sim sim;
    U db[8]{};
    U army[0x308/4]{0x137c9bc};
    U list[16]{};
    World() {
        db[6]=db[7]=P(db+6);
        sim.data[0x9cc/4]=P(db);
        army[0x268/4]=P(&sim);
        army[0x2c0/4]=army[0x2c4/4]=P(list);
        army[0x2c8/4]=P(list+16);
    }
    void Add(U p) {
        auto& end=army[0x2c4/4];
        Check(end<P(list+16));
        Word(end)=p;
        end+=4;
    }
    U LinkCount() {
        U head=P(db+6),prev=head,n=0;
        for (auto p=Word(head+4);p!=head;p=Word(p+4)) {
            Check(Word(p)==prev && n<256);
            prev=p;
            ++n;
        }
        Check(Word(head)==prev);
        return n;
    }
    ~World() { Check(!LinkCount()); }
};

struct Platoon {
    U data[0x150/4]{};
    U Obj() { return P(data); }
    U& At(U d) { return data[d/4]; }
    void Init(World& world,const char* name,const char* ai,const char* pattern) {
        Check(Call(0x840e40,{},{Obj()})==Obj());
        Check(At(0)==0x137ec80 && At(0xf4)==7 && !At(0x34) && !At(0x128));
        Check(At(0x38)==Obj()+0x48 && At(0x3c)==At(0x38) && At(0x40)==At(0x38)+32);
        Check(!At(0x110) && !At(0x114) && !At(0x120) && !At(0x12c) && !At(0x130));
        At(0x34)=P(&world.sim);
        At(0x128)=P(world.army);
        Assign(Obj()+0xa0,name);
        Assign(Obj()+0x84,ai);
        Assign(Obj()+0x68,pattern);
        world.Add(Obj());
    }
    U Add(U kind,const char* formation) {
        auto p=Call(0x8424a0,{0,0,0,0,Obj()},{kind,P(formation)});
        Check(p && Word(p+0x58)==At(0x34) && Word(p+0x28)==kind);
        return p;
    }
    U Get(U kind) { return Call(0x842550,{0,Obj(),0,0,kind}); }
    void Attach(script32::State& vm,const char* name) { scripttask32::Attach(vm,Obj(),name); }
    ~Platoon() { if (At(0)) Call(0x840fb0,{0,Obj()},{0}); }
};
} // namespace platoon32
