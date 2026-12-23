#include "KoreArchiveInternal.h"
#include <limits>

namespace Moho::Kore::detail {
namespace {
unsigned Count(size_t n) {
    if (n>std::numeric_limits<unsigned>::max()) throw std::length_error("oversize Lua method");
    return unsigned(n);
}

void SaveClosure(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) { // 0x4df0b0
    auto& fn=*static_cast<KoreClosure*>(p);
    if (!fn.method || fn.upvalues.size()!=fn.method->nups)
        throw std::runtime_error("Lua closure upvalue mismatch");
    a->WriteUChar(fn.method->nups);
    out->mState=kTrackOwned;
}
void LoadClosure(ReadArchive* a,int,RRef* owner,SerConstructResult* out) {         // 0x4df1f0
    unsigned char count=0;
    a->ReadUChar(&count);
    auto* fn=Context(owner).NewFunction();
    fn->upvalues.resize(count);
    out->SetOwned(REF_Make(fn),0);
}
void SaveFunction(WriteArchive* a,void* p,int,RRef* owner) {                       // 0x4e16b0
    auto& fn=*static_cast<KoreClosure*>(p);
    WritePtr(*a,fn.method,owner);
    WriteValue(*a,fn.environment,owner);
    a->WriteUChar(fn.flags);
    for (auto* value:fn.upvalues) WritePtr(*a,value,owner);
}
void LoadFunction(ReadArchive* a,void* p,int,RRef* owner) {                        // 0x4e1600
    auto& fn=*static_cast<KoreClosure*>(p);
    fn.method=ReadPtr<Method>(*a,owner);
    if (!fn.method || fn.method->nups!=fn.upvalues.size())
        throw std::runtime_error("invalid Lua closure size");
    CompleteAfterRead(fn,[&] {
        fn.environment=ReadValue(*a,owner);
        a->ReadUChar(&fn.flags);
        for (auto& value:fn.upvalues) value=ReadPtr<UpValue>(*a,owner);
    });
    // Parameter count, vararg flag, maxstack, constants and code are
    // already held by Method. The native VM reads them from that object.
}

void SaveOwned(WriteArchive*,void*,int,RRef*,SerSaveConstructResult* out) {       // 0x4df4e0, 0x4df8f0
    out->mState=kTrackOwned;
}
void NewUpValue(ReadArchive*,int,RRef* owner,SerConstructResult* out) {            // 0x4df5f0
    out->SetOwned(REF_Make(Context(owner).NewUpValue()),0);
}
void LoadUpValue(ReadArchive* a,void* p,int,RRef* owner) {                         // 0x4df680
    auto& cell=*static_cast<UpValue*>(p);
    CompleteAfterRead(cell,[&] { cell.value=ReadValue(*a,owner); });
}
void SaveUpValue(WriteArchive* a,void* p,int,RRef* owner) {                        // 0x4df6c0
    WriteValue(*a,static_cast<UpValue*>(p)->value,owner);
}

void NewMethod(ReadArchive*,int,RRef* owner,SerConstructResult* out) {             // 0x4dfa00
    out->SetOwned(REF_Make(Context(owner).NewMethod()),0);
}
void SaveMethod(WriteArchive* a,void* p,int,RRef* owner) {                        // 0x4e1e60
    auto& m=*static_cast<Method*>(p);
    a->WriteUChar(m.nups);
    a->WriteUInt(Count(m.constants.size()));
    a->WriteUInt(Count(m.code.size()));
    a->WriteUInt(Count(m.lines.size()));
    a->WriteUInt(Count(m.methods.size()));
    a->WriteUInt(Count(m.locals.size()));
    a->WriteUInt(m.firstLine);
    a->WriteUInt(m.lastLine);
    a->WriteUInt(Count(m.upvalueNames.size()));
    a->WriteUChar(m.parameters);
    a->WriteUChar(m.vararg);
    a->WriteUChar(m.maxStack);
    for (auto& k:m.constants) WriteValue(*a,k,owner);
    if (!m.code.empty()) a->WriteBytes(reinterpret_cast<const char*>(m.code.data()),Count(m.code.size()*4));
    for (auto* fn:m.methods) WritePtr(*a,fn,owner);
    for (auto line:m.lines) a->WriteUInt(line);
    for (auto& local:m.locals) {
        WritePtr(*a,local.name,owner);
        a->WriteInt(local.first);
        a->WriteInt(local.last);
    }
    for (auto* name:m.upvalueNames) WritePtr(*a,name,owner);
    WritePtr(*a,m.source,owner);
}
void LoadMethod(ReadArchive* a,void* p,int,RRef* owner) {                         // 0x4e1840
    auto& m=*static_cast<Method*>(p);
    unsigned k=0,c=0,l=0,children=0,locals=0,names=0;
    a->ReadUChar(&m.nups);
    a->ReadUInt(&k);
    a->ReadUInt(&c);
    a->ReadUInt(&l);
    a->ReadUInt(&children);
    a->ReadUInt(&locals);
    a->ReadUInt(&m.firstLine);
    a->ReadUInt(&m.lastLine);
    a->ReadUInt(&names);
    a->ReadUChar(&m.parameters);
    a->ReadUChar(&m.vararg);
    a->ReadUChar(&m.maxStack);
    // Grow fields only as data is consumed. Check all sizes before
    // converting the number of code words to a byte count.
    if (k>1u<<18 || c>1u<<22 || l>1u<<22 || children>1u<<18 || locals>1u<<18 || names>255)
        throw std::runtime_error("Lua method exceeds archive limit");
    for (unsigned i=0;i<k;++i) m.constants.push_back(ReadValue(*a,owner));
    if (c) {
        m.code.resize(c);
        a->ReadBytes(reinterpret_cast<char*>(m.code.data()),c*4);
    }
    for (unsigned i=0;i<children;++i) m.methods.push_back(ReadPtr<Method>(*a,owner));
    for (unsigned i=0;i<l;++i) a->ReadUInt(&m.lines.emplace_back());
    for (unsigned i=0;i<locals;++i) {
        auto& v=m.locals.emplace_back();
        v.name=ReadPtr<InternString>(*a,owner);
        a->ReadInt(&v.first);
        a->ReadInt(&v.last);
    }
    for (unsigned i=0;i<names;++i) m.upvalueNames.push_back(ReadPtr<InternString>(*a,owner));
    m.source=ReadPtr<InternString>(*a,owner);
}
} // namespace

void RegisterFunctions() {
    Define<KoreClosure>("KoreClosure",".?AUKoreClosure@@");
    Define<UpValue>("UpValue",".?AVUpValue@@");
    Define<Method>("Method",".?AUMethod@@");
    Construct<KoreClosure>(LoadClosure,SaveClosure);
    Fields<KoreClosure>(LoadFunction,SaveFunction);
    Construct<UpValue>(NewUpValue,SaveOwned);
    Fields<UpValue>(LoadUpValue,SaveUpValue);
    Construct<Method>(NewMethod,SaveOwned);
    Fields<Method>(LoadMethod,SaveMethod);
}
} // namespace Moho::Kore::detail
