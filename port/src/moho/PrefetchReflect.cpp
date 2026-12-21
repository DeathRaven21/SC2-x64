#include "PrefetchReflect.h"
#include "ResourceManager.h"
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include <stdexcept>
#include <utility>

namespace Moho {
namespace {
using Handles=CPrefetchSet::Handles;
using Handle=PrefetchHandleBase;
using gpg::RRef;
using gpg::RTYPE_Of;
thread_local ResourceFactoryHost* readHost=nullptr;

struct PrefetchHandleBaseTypeInfo final : gpg::RType {
    PrefetchHandleBaseTypeInfo() {                                             // 0x4d8340
        gpg::RTYPE_Register(&typeid(Handle),this,".?AVPrefetchHandleBase@Moho@@");
    }
    const char* GetName() const override { return "PrefetchHandleBase"; }      // 0x4d83b0
    void Init() override { mSize=sizeof(Handle); Finish(); }                  // 0x4d83a0
};

void ReadHandle(gpg::ReadArchive* in,void* obj,int,RRef*) {                   // 0x4d8470, 0x4db990
    std::string name;
    in->ReadString(&name);
    auto* type=in->ReadTypeHandle().mType;
    auto& handle=*static_cast<Handle*>(obj);
    if (!type) { handle.mData.reset(); return; }
    ResourceFactoryHost& host=readHost ? *readHost : ResourceManager::Get();
    handle.mData=host.Request(name.c_str(),type);
}

void WriteHandle(gpg::WriteArchive* out,void* obj,int,RRef*) {                // 0x4d8480, 0x4dbaa0
    auto& handle=*static_cast<Handle*>(obj);
    if (!handle.mData) throw std::logic_error("cannot serialize an empty prefetch handle");
    out->WriteString(handle.GetName());
    out->WriteTypeHandle(handle.GetType());
}

void Resize(Handles& handles,unsigned n) {                                    // 0x4d2d60
    if (n>0x1fffffffu) throw std::length_error("vector<T> too long");
    // MSVC releases dropped elements in ascending order.
    for (size_t i=n;i<handles.size();++i) handles[i].mData.reset();
    handles.resize(n);
}

struct HandleVectorType final : gpg::RType,gpg::RIndexed {
    HandleVectorType() {                                                       // 0x4d47e0
        gpg::RTYPE_Register(&typeid(Handles),this,
            ".?AV?$vector@VPrefetchHandleBase@Moho@@V?$allocator@VPrefetchHandleBase@Moho@@@std@@@std@@");
    }
    const char* GetName() const override {                                    // 0x4d2190
        static auto name=gpg::STR_Printf("vector<%s>",RTYPE_Of<Handle>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x4d2230
        mSize=sizeof(Handles);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x4d2250
        return gpg::STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),GetCount(ref.mObj));
    }
    const gpg::RIndexed* IsIndexed() const override { return this; }           // 0x4d22e0
    int GetCount(void* obj) const override {                                   // 0x4d22f0
        return int(static_cast<Handles*>(obj)->size());
    }
    void SetCount(void* obj,unsigned n) const override {                       // 0x4d2300
        Resize(*static_cast<Handles*>(obj),n);
    }
    RRef SubscriptIndex(void* obj,int index) const override {                  // 0x4d2330, 0x4d4bb0
        return gpg::REF_MakeDynamic(static_cast<Handles*>(obj)->data()+index);
    }
    static void Load(gpg::ReadArchive* in,void* obj,int,RRef*) {              // 0x4d2910
        unsigned count=0;
        in->ReadUInt(&count);
        if (count>0x1fffffffu) throw std::length_error("vector<T> too long");
        CPrefetchSet temp;
        temp.mHandles.reserve(count);
        for (unsigned i=0;i<count;++i) {
            Handle handle;
            RRef none{};
            in->Read(RTYPE_Of<Handle>(),&handle,&none);
            temp.mHandles.push_back(std::move(handle));
        }
        static_cast<Handles*>(obj)->swap(temp.mHandles);
    }
    static void Save(gpg::WriteArchive* out,void* obj,int,RRef* owner) {       // 0x4d2ae0
        auto& handles=*static_cast<Handles*>(obj);
        out->WriteUInt(unsigned(handles.size()));
        for (auto& handle:handles) out->Write(RTYPE_Of<Handle>(),&handle,owner);
    }
};

void ReadSet(gpg::ReadArchive* in,void* obj,int,RRef*) {                       // 0x4d1ad0
    RRef none{};
    in->Read(RTYPE_Of<Handles>(),&static_cast<CPrefetchSet*>(obj)->mHandles,&none);
}
void WriteSet(gpg::WriteArchive* out,void* obj,int,RRef*) {                   // 0x4d1b20, 0x4d5290
    RRef none{};
    out->Write(RTYPE_Of<Handles>(),&static_cast<CPrefetchSet*>(obj)->mHandles,&none);
}
} // namespace

PrefetchReadScope::PrefetchReadScope(ResourceFactoryHost& host)
    : previous(std::exchange(readHost,&host)) {}
PrefetchReadScope::~PrefetchReadScope() { readHost=previous; }

void RegisterPrefetchReflection() {
    RegisterPrefetchSetType();
    static gpg::SerSaveLoadHelper<CPrefetchSet> set(ReadSet,WriteSet);         // 0x1065510
    static HandleVectorType handles;                                           // 0x10655a0
    static PrefetchHandleBaseTypeInfo handle;                                  // 0x1065790
    static gpg::SerSaveLoadHelper<Handle> serializer(ReadHandle,WriteHandle);  // 0x10657b0
}
} // namespace Moho
