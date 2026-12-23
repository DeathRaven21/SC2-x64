#pragma once
#include "KoreArchive.h"
#include <stdexcept>

namespace Moho::Kore::detail {

using namespace gpg;
void RegisterFunctions();
void RegisterThreads();
void RegisterUserData();
RRef NativeClosureRef(void*);                                                   // 0x4e3930
void WriteNativeClosure(WriteArchive&,void*,RRef*);                            // 0x4e2aa0
inline State& Context(RRef* ref) {                                            // 0x4e0fd0
    if (!ref || ref->mType!=RTYPE_Of<State>() || !ref->mObj)
        throw std::runtime_error("Lua archive needs a state");
    return *static_cast<State*>(ref->mObj);
}
// A nested reflected payload can materialize a Lua object before this
// archive read has set all of its fields. Complete the object once, after
// the read succeeds. Do not leave a stack callback installed on failure.
template<class T,class F> void CompleteAfterRead(T& value,F read) {
    std::function<void()> complete;
    {
        struct Reading {
            T& value;
            ~Reading() { value.onRead=nullptr; }
        } reading{value};
        value.onRead=&complete;
        read();
    }
    if (complete) complete();
}

template<class T> struct TypeInfo final : RType {
    const char* name;
    TypeInfo(const char* n,const char* descriptor) : name(n) {
        RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    void Init() override { mSize=sizeof(T); Finish(); }
};
template<class T> void Define(const char* name,const char* descriptor) {
    static TypeInfo<T> info(name,descriptor);
}
template<class T> void Fields(typename SerSaveLoadHelper<T>::LoadFn load,
                              typename SerSaveLoadHelper<T>::SaveFn save) {
    static SerSaveLoadHelper<T> fields(load,save);
}
template<class T> void Construct(typename SerConstructHelper<T>::ConstructFn load,
                                 typename SerSaveConstructHelper<T>::SaveFn save) {
    // Values constructed by these handlers are owned by the VM graph.
    static SerSaveConstructHelper<T> writer(save);
    static SerConstructHelper<T> reader(load,nullptr);
}
template<class T> T* ReadPtr(ReadArchive& a,RRef* owner) {
    auto* p=a.ReadPointer(owner);
    if (!p->mObj) return nullptr;
    if (p->mType!=RTYPE_Of<T>()) throw std::runtime_error("Lua archive pointer type mismatch");
    return static_cast<T*>(p->mObj);
}
template<class T> void WritePtr(WriteArchive& a,T* p,RRef* owner) {
    a.WritePointer(REF_Make(p),kTrackUnowned,owner);
}
} // namespace Moho::Kore::detail
