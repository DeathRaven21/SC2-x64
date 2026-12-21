#pragma once
#include "entity_set.h"
#include "taskcounts.h"

namespace transport32 {
using namespace bvser32;
inline void SetupRecords() {
    Redirect();
    taskcounts32::Prepare();
    unit32::RegisterUnits();
    entityset32::Register();
    for (U f:{0x1067060,0x10670c0,0x1067330,0x1067e70,0x1067e90}) Call(f);
}
inline void RegisterRecords() {
    for (U f:{0x106ff90,0x106ffb0,0x106fff0,0x1070010,0x1070050,0x1070070}) Call(f);
}
inline void FinishRecords() {
    for (U f:{0x10a7930,0x10a78d0,0x10a78a0,0x10a7840,0x10a7810,0x10a77b0}) Call(f);
    entityset32::Release();
}
template<unsigned N> struct Actors {
    unit32::Unit actors[N];
    U Actor(U index) const { return index?actors[index-1].Obj():0; }
    void Bind(U a,bool reading) {
        for (auto& actor:actors) {
            U ref[]{actor.Obj(),Lookup(0x1541984)};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void CheckLinks() const {
        for (auto& actor:actors) bptest::Check(!Word(actor.Obj()+4));
    }
};
} // namespace transport32
