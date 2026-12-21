#pragma once
#include "gpg/RType.h"
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <string>

namespace bptest {
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class T> gpg::RType* Describe() {
    auto* t=gpg::RTYPE_Of<T>();
    Check(t && t->mSize==int(sizeof(T)) && t->GetName()==t->GetName());
    Check(gpg::RTYPE_FindNamed(t->GetName())==t);
    std::printf("%s %d %d%d%d ",t->GetName(),t->mVersion,bool(t->IsIndexed()),bool(t->mSerLoad),bool(t->mSerSave));
    for (auto* fn:t->mFuncs) std::printf("%d",bool(fn));
    for (auto& b:t->mBases) std::printf(" +%s",b.mType->GetName());
    for (auto& f:t->mFields)
        std::printf(" %s.%s.%d.%s",f.mName,f.mType->GetName(),f.mV,f.mDesc ? f.mDesc : "-");
    std::puts("");
    return t;
}
inline void CheckObject(gpg::RObject* obj,gpg::RType* type) {
    auto ref=obj->GetDerivedObjectRef();
    Check(ref.mObj==obj && ref.mType==type && obj->GetClass()==type);
}
template<class T> void Constructors() {
    auto* t=gpg::RTYPE_Of<T>();
    using Place=gpg::RRef*(*)(gpg::RRef*,void*);
    using Destroy=void(*)(void*);
    gpg::RRef ref{};
    alignas(T) unsigned char buffer[sizeof(T)];
    reinterpret_cast<Place>(t->mFuncs[3])(&ref,buffer);
    Check(ref.mObj==buffer && ref.mType==t);
    CheckObject(static_cast<T*>(ref.mObj),t);
    reinterpret_cast<Destroy>(t->mFuncs[5])(buffer);
    ref=t->NewRef();
    Check(ref.mObj && ref.mType==t);
    CheckObject(static_cast<T*>(ref.mObj),t);
    ref.Delete();
}
inline void Lexical(gpg::RType* type,void* p) {
    const std::string text=type->GetLexical({p,type});
    std::printf("%s ",text.substr(text.rfind(", size=")).c_str());
}
} // namespace bptest
