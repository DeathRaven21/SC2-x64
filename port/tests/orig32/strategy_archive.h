#pragma once
#include "blueprint_types.h"
#include "../simarmy_fixture.h"

namespace strategy32 {
using namespace bvser32;
using simarmy::Require;
inline void VerifyHelper(U slot,U load,U save,U ctor,U other,U unlink,U second) {
    for (U f:{ctor,other}) {
        U p=Call(f);
        Require(p==slot && Word(p+12)==load && Word(p+16)==save);
        Call(f==ctor ? unlink:second);
        Require(Word(p+4)==p+4 && Word(p+8)==p+4);
    }
}

template<class T> struct Vector {
    U words[4]{};
    U Addr() { return P(words); }
    U Index(U type) { return Call(Slot(type,6),{0,type}); }
    void Resize(U type,U n) {
        auto r=Index(type);
        Call(Slot(r,2),{0,r},{Addr(),n});
        CheckSize(type,n);
    }
    void CheckSize(U type,U n) {
        auto r=Index(type);
        Require(Call(Slot(r,1),{0,r},{Addr()})==n && words[2]-words[1]==sizeof(T)*n);
    }
    T& At(U type,U item,U i) {
        U ref[2]{},r=Index(type);
        Call(Slot(r,0),{0,r},{P(ref),Addr(),i});
        Require(ref[0]==words[1]+i*sizeof(T) && ref[1]==item);
        return *reinterpret_cast<T*>(ref[0]);
    }
};
template<class T> struct List : Vector<T> {
    ~List() { if (this->words[1]) Call(0xbbc8a0,{},{this->words[1]}); }
};

} // namespace strategy32
