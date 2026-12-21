#pragma once
#include "blueprint_types.h"
#include "unit_runtime.h"

namespace dbarchive32 {
using namespace bvser32;
inline void RegisterCollections() {
    for (U f:{0x403660,0x403a30,0x764310,0x1078390,0x10783b0}) Call(f);
}
inline void FinishCollections() {
    for (U f:{0x10acde0,0x10ace10,0x10ace40,0x10acea0}) Call(f);
}
struct Database {
    U raw[20]{};
    Database() { Call(0x76cb10,{},{P(raw)}); }
    ~Database() { Call(0x76cc90,{},{P(raw)}); }
    U Pools() const { return P(raw)+12; }
    U Pool(U key) { return Call(0x76e1a0,{0,Pools()},{P(&key)}); }
    U Deferred() const { return P(raw)+32; }
    void Append(U entity) {
        U head=raw[9];
        U node=Call(0x7652b0,{},{head,Word(head+4),P(&entity)});
        Call(0x7652f0,{0,Deferred()});
        Word(head+4)=node;
        Word(Word(node+4))=node;
    }
    void Clear() { Call(0x770020,{0,0,0,0,Deferred()}); }
};
} // namespace dbarchive32
