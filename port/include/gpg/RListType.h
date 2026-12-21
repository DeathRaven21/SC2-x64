#pragma once
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include <list>

namespace gpg {

// 0x566910..0x566c90. Lists have a count and typed elements in archives.
// The reflected interface does not expose an indexed view.
template<class T> struct RListType final : RType {
    using List=std::list<T>;
    explicit RListType(const char* descriptor) {                               // 0x5673a0
        RTYPE_Register(&typeid(List),this,descriptor);
    }
    const char* GetName() const override {
        static const auto name=STR_Printf("list<%s>",RTYPE_Of<T>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x5669b0
        mSize=sizeof(List);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x5669d0
        auto n=static_cast<List*>(ref.mObj)->size();
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(n));
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0x566a70
        auto& list=*static_cast<List*>(p);
        unsigned count=0;
        a->ReadUInt(&count);
        list.clear();
        for (unsigned i=0;i<count;++i) {
            T item{};
            a->Read(RTYPE_Of<T>(),&item,owner);
            list.push_back(item);
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0x566be0
        auto& list=*static_cast<List*>(p);
        a->WriteUInt(unsigned(list.size()));
        for (auto& item:list) a->Write(RTYPE_Of<T>(),&item,owner);
    }
};
template<class T> void RTYPE_RegisterList(const char* descriptor) {
    static RListType<T> type(descriptor);
}
} // namespace gpg
