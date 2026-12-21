#pragma once
#include "bvser.h"

namespace armyconsole32 {
using bvser32::U;
using bvser32::Word;
// Back the already allocated variable slots used by 0x87a370. Index, name
// and type registration are tested independently by simconsole.
struct Slots {
    struct Entry {
        U* table;
        int value=0;
        static int* __thiscall Value(Entry* self) { return &self->value; }
    } entries[8]{};
    U list[8]{};
    explicit Slots(U sim) {
        static U table[]{0,0,P(reinterpret_cast<void*>(Entry::Value))};
        for (U i=0;i<8;++i) {
            entries[i].table=table;
            list[i]=P(entries+i);
            Word(0x18d53c0+60*i+12)=i;
        }
        entries[1].value=-1;
        Word(sim+0x9fc)=P(list);
        Word(sim+0xa00)=Word(sim+0xa04)=P(list+8);
    }
    int& operator[](U i) { return entries[i].value; }
};

inline void FreeCanvas(U sim) {
    auto count=Word(sim+0x9c0);
    if (!count) return;
    if (!--Word(count+4)) {
        Call(bvser32::Slot(count,1),{0,count});
        if (!--Word(count+8)) Call(bvser32::Slot(count,2),{0,count});
    }
    Word(sim+0x9bc)=Word(sim+0x9c0)=0;
}
} // namespace armyconsole32
