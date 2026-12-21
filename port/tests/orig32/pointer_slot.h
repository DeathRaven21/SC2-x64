#pragma once
#include "blueprint_types.h"

namespace bptest {
// The index check requires an array of at least three records.
template<class T> void TestPointerSlot(U ptr,U type,T* records,U init,U copy,U upcast) {
    U allocated[2]{},ref[2]{},placed[2]{},val=P(records+1),indexed[2]{},info[]{P(records),type,0,0,1};
    U idx=Call(Slot(ptr,7),{0,ptr});
    Check(idx && idx==Call(Slot(ptr,6),{0,ptr}));
    Call(init,{ptr}); Call(copy,{ptr});
    Call(Word(ptr+0x48),{},{P(allocated)});
    U slot=Call(upcast,{},{P(allocated)});
    Check(slot && allocated[0]==slot && allocated[1]==ptr);
    Word(slot)=0;
    Check(!Call(Slot(idx,1),{0,idx},{slot}));
    {
        reftest::Text s;
        Call(Slot(ptr,4),{0,ptr},{P(&s),P(allocated)});
        Check(std::string(reftest::Data(s))=="NULL");
    }
    Call(Slot(idx,3),{0,idx},{slot,P(info)});
    Check(Call(Slot(idx,1),{0,idx},{slot})==1);
    Call(Slot(idx,0),{0,idx},{P(indexed),slot,2});
    Check(indexed[0]==P(records+2) && indexed[1]==type);
    {
        reftest::Text s;
        Call(Slot(ptr,4),{0,ptr},{P(&s),P(allocated)});
        Check(s.size && reftest::Data(s)[0]=='[' && reftest::Data(s)[s.size-1]==']');
    }
    Call(Word(ptr+0x4c),{},{P(ref),P(allocated)});
    Check(Word(ref[0])==P(records));
    Call(Word(ptr+0x54),{},{P(placed),P(&val)});
    Check(placed[0]==P(&val) && val==P(records+1));
    Call(Word(ptr+0x58),{},{P(placed),P(&val),P(ref)});
    Check(val==P(records) && placed[1]==ptr);
    Call(Word(ptr+0x50),{},{ref[0]});
    Call(Word(ptr+0x50),{},{allocated[0]});
}
} // namespace bptest
