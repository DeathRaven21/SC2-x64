#pragma once
#include "ai_brain_lua.h"
#include "ai_marker.h"
#include "catalog_tree.h"
#include "skirm_resource.h"

namespace bases32 {
using namespace aibrain32;
inline void Register() {
    Setup();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (auto f:{0x106be30,0x1084240,0x1084260,0xb661b0}) Call(f);
    Check(Call(0x925190)==0x1577e04);
}
struct World {
    static inline World* current=nullptr;
    script32::State vm;
    Sim sim;
    Brain brain;
    marker32::Utility markers{P(&sim)};
    rulecatalog::Tree bases;
    U db[10]{},army[0x320/4]{0x137c9bc},strategy[0xfc/4]{},stage[5]{};
    U resources[4]{},vtable[6]{},service=P(vtable),grids[4]{},ptr=P(grids);
    category32::Category category{};
    static U __thiscall Get(void*) { return P(current->resources); }
    static U __thiscall Lookup(void*,const char* name) {
        Check(!std::strcmp(name,"MASSEXTRACTION"));
        return P(&current->category);
    }
    static const char* Text(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }

    World() {
        current=this;
        Word(0x18ca52c)=P(&sim);
        army[0x268/4]=P(&sim);
        Call(0x408d00,{P(stage)});
        brain.At(0x34)=P(army);
        brain.At(0xcc)=P(&sim);
        brain.At(0xd4)=P(strategy);
        brain.At(0xec)=P(stage);
        db[6]=db[7]=P(db+6);
        sim.data[0x9cc/4]=P(db);
        sim.data[0x8dc/4]=P(vm.wrapper);
        sim.data[0x8d4/4]=P(&service);
        sim.data[0x8f4/4]=markers.obj;
        sim.data[0x92c/4]=P(&ptr);
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        vtable[3]=P(reinterpret_cast<void*>(Get));
        category.Init();
        category.helper=P(&sim.rules);
        strategy[0x4c/4]=P(&brain);
        bases.Finish(P(strategy)+0x54);
    }
    U Base(const char* name) { return Call(0x960bd0,{0,0,P(name),0,0,P(strategy)}); }
    void ReleaseNodes(rulecatalog::Node* node) {
        if (node==&bases.head) return;
        ReleaseNodes(node->left);
        ReleaseNodes(node->right);
        Call(0x91d530,{0,P(node->value)},{1});
        Call(0x4034a0,{0,P(&node->name)});
        Call(0xbbc8a0,{},{P(node)});
    }
    ~World() {
        ReleaseNodes(bases.head.parent);
        Call(0x408d40,{},{P(stage)});
        brain.At(0xec)=brain.At(0xd4)=0;
        category.Reset();
        Word(0x18ca52c)=0;
        current=nullptr;
    }
};
} // namespace bases32
