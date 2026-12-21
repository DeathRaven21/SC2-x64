#pragma once
#include "transport_records.h"

namespace transport32 {
inline void RegisterCollections() {
    Call(0xb5ea60);
    RegisterRecords();
    for (U f:{0x1070220,0x1070240,0x1070260}) Call(f);
}
inline void FinishCollections() {
    for (U f:{0x10a7ab0,0x10a7ae0,0x10a7b10,0x10a7bd0,0x10a7c30,0x10a7c90}) Call(f);
    FinishRecords();
}
inline U Index(U t) { return Call(Slot(t,6),{0,t}); }
inline U Element(U t,U object,U i,U expected) {
    U ref[2]{};
    U idx=Index(t);
    Call(Slot(idx,0),{0,idx},{P(ref),object,i});
    bptest::Check(ref[1]==expected);
    return ref[0];
}
inline U Size(U t,U v) {
    U idx=Index(t);
    return Call(Slot(idx,1),{0,idx},{v});
}
inline void Resize(U t,U v,U n) {
    U idx=Index(t);
    Call(Slot(idx,2),{0,idx},{v,n});
}
inline void Clear(U t,U v) {
    Resize(t,v,0);
    if (Word(v+4)) Call(0xbbc8a0,{},{Word(v+4)});
    Word(v+4)=Word(v+8)=Word(v+12)=0;
}
inline void SeedKey(FILE* file,const std::string& key) {
    U n=U(key.size());
    std::fwrite(&n,4,1,file);
    std::fwrite(key.data(),1,n,file);
}
} // namespace transport32
