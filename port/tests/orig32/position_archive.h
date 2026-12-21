#pragma once
#include "brain_archive.h"

namespace position32archive {
using namespace bvser32;
using simarmy::Require;
inline U queryType,vectorType,pointType,indexed;
inline void Register() {
    brain32archive::Register();
    for (U f:{0x857910,0x858130}) {
        U p=Call(f);
        Require(p==0x18e47c4 && Word(p+12)==0x857940);
        Call(f==0x857910?0x857990:0x8579c0);
    }
    squad32::CheckHelper(0x18e47d4,0x857b10,0x8594e0,0x857a80,0x858190,0x857ab0,0x857ae0);
    squad32::CheckHelper(0x18e47e8,0x857bd0,0x857be0,0x857bf0,0x8581f0,0x857c20,0x857c50);
    for (U f:{0x107f1c0,0x107f1e0,0x107f210,0x107f250,0x107f290,0xb661b0}) Call(f);
    queryType=Lookup(0x153fb48);
    vectorType=Lookup(0x155bdd0);
    pointType=Lookup(0x152e0f8);
    indexed=Call(Slot(vectorType,6),{0,vectorType});
    Require(queryType && vectorType && indexed && pointType);
}
inline void Finish() {
    for (U f:{0x10b12f0,0x10b1290,0x10b1260,0x10b1230,0x10b11d0}) Call(f);
    brain32archive::Finish();
}
} // namespace position32archive
