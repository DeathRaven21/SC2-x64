#pragma once
#include "EngineStats.h"
#include "gpg/Archive.h"
#include "gpg/Str.h"

namespace Moho {
// 0x41e0a0 and 0x82b770 claim a non-null pointer for the tree after the upcast.
template<class T> T* ReadItem(gpg::ReadArchive* a,gpg::RRef* owner) {
    auto* info = a->ReadPointer(owner);
    if (!info->mObj) return nullptr;
    const auto ref = gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<T>());
    info->mState = gpg::kTrackOwned;
    return static_cast<T*>(ref.mObj);
}
template<class T> void WriteItem(gpg::WriteArchive* a,T* item,gpg::RRef* owner) { // 0x41e070, 0x41e480
    a->WritePointer(gpg::REF_MakeDynamic(item),gpg::kTrackOwned,owner);
}

template<class T> struct StatsRType final : gpg::RType {
    using Tree = Stats<T>;
    explicit StatsRType(const char* descriptor) { gpg::RTYPE_Register(&typeid(Tree),this,descriptor); }
    const char* GetName() const override { // 0x41d4c0, 0x826520
        static const std::string name = gpg::STR_Printf("Stats<%s>",gpg::RTYPE_Of<T>()->GetName());
        return name.c_str();
    }
    void Init() override { // 0x41d560, 0x8265c0
        mSize = sizeof(Tree);
        mVersion = 1;
        mSerLoad = Load;
        mSerSave = Save;
        mSerLoadConstruct = LoadConstruct;
        mFuncs[2] = reinterpret_cast<void*>(&Delete);
    }
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) { // 0x41dba0, 0x41e380, 0x8277e0
        auto& tree = *static_cast<Tree*>(p);
        std::unique_lock<gpg::TimedMutex> lock(tree.mMutex);
        gpg::RRef owner;
        auto* root = ReadItem<T>(a,&owner);
        auto* old = tree.mRoot;
        tree.mRoot = root;
        ++tree.mRemovalGeneration;
        delete old;
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) { // 0x41dc60, 0x8278a0
        auto& tree = *static_cast<Tree*>(p);
        std::unique_lock<gpg::TimedMutex> lock(tree.mMutex);
        gpg::RRef owner;
        WriteItem(a,tree.Root(),&owner);
    }
    static void LoadConstruct(gpg::ReadArchive*,int,gpg::RRef*,gpg::SerConstructResult* out) { // 0x41dd20, 0x41e730, 0x827960
        out->SetUnowned(gpg::REF_MakeDynamic(new Tree),0);
    }
    static void Delete(void* p) { // 0x41e110, 0x829f90, exact type, nonvirtual destructor
        if (p) {
            static_cast<Tree*>(p)->Tree::~Tree();
            ::operator delete(p);
        }
    }
};

} // namespace Moho
