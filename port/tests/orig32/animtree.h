#pragma once
#include "anim.h"

namespace tree32 {
using namespace anim32;
inline void RegisterTree() {
    RegisterBase();
    for (U a:{0x10686d0u,0x10686f0u,0x1068710u,0x1068730u,0x1068750u,0x1068780u,
              0x10687c0u,0x10687e0u,0x1075ad0u}) Call(a);
    Call(0xb661b0);
}

struct Data { unsigned char flags[4]; int start; };
struct Transition { stats32::Text name; int target; };
struct State {
    stats32::Text name;
    int id,parent;
    stats32::Vector<Transition> transitions;
    U node;
    Data data;
};
struct Tree {
    Blueprint bp;
    stats32::Vector<State> states;
    int start;
    void Make(Spec& spec,const std::string& name) { Init(P(this),spec,name,0x556b50,0x1535eec,0x559150); }
};
static_assert(sizeof(Data)==8 && sizeof(Transition)==32 && sizeof(State)==64 && sizeof(Tree)==116);
} // namespace tree32
