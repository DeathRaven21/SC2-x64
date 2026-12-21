#pragma once
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include <map>
#include <type_traits>

namespace gpg {

// String and integer keys use raw archive values, including graph names
// (0x916200, 0x916520) and marker categories (0x916c20). Other keys use
// typed fields. Each pair is read in full even for repeated keys.
// The first value for a key survives insertion (0x633b80, 0x6355d0).
template<class K,class V,class Less=std::less<K>>
struct RMapType final : RType {
    using Map=std::map<K,V,Less>;
    // The influence map's location index uses two raw words per node
    // (0x832a00, 0x832aa0). Its entry map still writes the typed record.
    // Skirmish counters and flags use raw strings and scalar values
    // (0x9227a0, 0x9228e0, 0x969a40, 0x969b80).
    static constexpr bool rawStringKey=std::is_same_v<K,std::string>;
    static constexpr bool rawIntValue=(std::is_same_v<K,unsigned> || rawStringKey) && std::is_same_v<V,int>;
    static constexpr bool rawBoolValue=rawStringKey && std::is_same_v<V,bool>;

    explicit RMapType(const char* originalName) {
        RTYPE_Register(&typeid(Map),this,originalName);
    }
    const char* GetName() const override {                                    // 0x631de0
        static const auto name=STR_Printf("map<%s,%s>",RTYPE_Of<K>()->GetName(),RTYPE_Of<V>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x631ea0
        mSize=sizeof(Map);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x631ec0
        auto& m=*static_cast<const Map*>(ref.mObj);
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(m.size()));
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {
        auto& m=*static_cast<Map*>(p);
        unsigned n=0;
        a->ReadUInt(&n);
        m.clear();
        for (unsigned i=0;i<n;++i) {
            K key{};
            V value{};
            if constexpr (std::is_same_v<K,unsigned>) a->ReadUInt(&key);
            else if constexpr (std::is_same_v<K,int>) a->ReadInt(&key);
            else if constexpr (rawStringKey) a->ReadString(&key);
            else a->Read(RTYPE_Of<K>(),&key,owner);
            if constexpr (rawIntValue) a->ReadInt(&value);
            else if constexpr (rawBoolValue) a->ReadBool(&value);
            else a->Read(RTYPE_Of<V>(),&value,owner);
            m.emplace(key,value);
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {               // 0x633df0
        auto& m=*static_cast<Map*>(p);
        a->WriteUInt(unsigned(m.size()));
        for (auto& e:m) {
            if constexpr (std::is_same_v<K,unsigned>) a->WriteUInt(e.first);
            else if constexpr (std::is_same_v<K,int>) a->WriteInt(e.first);
            else if constexpr (rawStringKey) a->WriteString(e.first);
            else a->Write(RTYPE_Of<K>(),const_cast<K*>(&e.first),owner);
            if constexpr (rawIntValue) a->WriteInt(e.second);
            else if constexpr (rawBoolValue) a->WriteBool(e.second);
            else a->Write(RTYPE_Of<V>(),&e.second,owner);
        }
    }
};
} // namespace gpg
