#pragma once
#include "gpg/Archive.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/Str.h"
#include <map>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace gpg {

template<class T> inline constexpr bool IsSharedVectorElement=false;
template<class T> inline constexpr bool IsSharedVectorElement<std::shared_ptr<T>> = true;

// Object vectors use typed archive records. String (0x560210), byte (0x59a450),
// float (0x59a960), signed int (0x6a8cc0), unsigned int (0x94a270)
// and bool (0x71aa40) vectors store values directly.
template<class T> struct RVectorType final : RType,RIndexed {
    using Vector=std::vector<T>;
    explicit RVectorType(const char* originalName) {
        RTYPE_Register(&typeid(Vector),this,originalName);
    }
    const char* GetName() const override {
        static const auto name=STR_Printf("vector<%s>",RTYPE_Of<T>()->GetName());
        return name.c_str();
    }
    void Init() override {
        mSize=sizeof(Vector);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),GetCount(ref.mObj));
    }
    const RIndexed* IsIndexed() const override { return this; }
    RRef SubscriptIndex(void* p,int index) const override {
        auto& v=*static_cast<Vector*>(p);
        if constexpr (std::is_same_v<T,bool>) {
            // 0x71a890 reflects the bit proxy. Keep the
            // borrowed proxy alive until this thread's next bit lookup.
            static thread_local std::optional<typename Vector::reference> slot;
            return REF_Make(&slot.emplace(v[index]));
        } else return REF_Make(&v[index]);
    }
    int GetCount(void* p) const override { return int(static_cast<Vector*>(p)->size()); }
    // Preserve the original four-byte blueprint pointer slots and
    // twelve-byte construction maps (0x90ecb0, 0x90e390).
    static unsigned CheckCount(unsigned n) {
        if constexpr (std::is_pointer_v<T>) {
            if (n>0x3fffffffu) throw std::length_error("vector<T> too long");
        } else if constexpr (std::is_same_v<T,std::map<std::string,std::string>>) {
            if (n>0x15555555u) throw std::length_error("vector<T> too long");
        }
        return n;
    }
    void SetCount(void* p,unsigned n) const override {
        static_cast<Vector*>(p)->resize(CheckCount(n));
    }

    static void Load(ReadArchive* a,void* p,int,RRef*) {
        Vector data;
        unsigned n=0;
        a->ReadUInt(&n);
        data.reserve(CheckCount(n));
        for (unsigned i=0;i<n;++i) {
            T item{};
            if constexpr (std::is_same_v<T,std::string>) a->ReadString(&item);
            else if constexpr (std::is_same_v<T,unsigned char>) a->ReadUChar(&item);
            else if constexpr (std::is_same_v<T,float>) a->ReadFloat(&item);
            else if constexpr (std::is_same_v<T,int>) a->ReadInt(&item);
            else if constexpr (std::is_same_v<T,unsigned>) a->ReadUInt(&item);
            else if constexpr (std::is_same_v<T,bool>) a->ReadBool(&item);
            else {
                RRef owner{};
                if constexpr (IsSharedVectorElement<T>) SER_ReadShared(*a,item,&owner); // 0x5f3e00
                else a->Read(RTYPE_Of<T>(),&item,&owner);
            }
            data.push_back(std::move(item));
        }
        data.swap(*static_cast<Vector*>(p));
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {
        auto& data=*static_cast<Vector*>(p);
        a->WriteUInt(static_cast<unsigned>(data.size()));
        for (auto&& item:data) {
            if constexpr (std::is_same_v<T,std::string>) a->WriteString(item);
            else if constexpr (std::is_same_v<T,unsigned char>) a->WriteUChar(item);
            else if constexpr (std::is_same_v<T,float>) a->WriteFloat(item);
            else if constexpr (std::is_same_v<T,int>) a->WriteInt(item);
            else if constexpr (std::is_same_v<T,unsigned>) a->WriteUInt(item);
            else if constexpr (std::is_same_v<T,bool>) a->WriteBool(item);
            else if constexpr (IsSharedVectorElement<T>) SER_WriteShared(*a,item,owner); // 0x5f3f70
            else a->Write(RTYPE_Of<T>(),&item,owner);
        }
    }
};

template<class T> void RTYPE_RegisterVector(const char* originalName) {
    static RVectorType<T> type(originalName);
}

inline void RTYPE_RegisterBoolVector() {                                      // 0x71b1e0
    RTYPE_RegisterVector<bool>(".?AV?$vector@_NV?$allocator@_N@std@@@std@@");
}

inline void RTYPE_RegisterIntVector() {                                       // 0x6acf10
    RTYPE_RegisterVector<int>(".?AV?$vector@HV?$allocator@H@std@@@std@@");
}

inline void RTYPE_RegisterStringVector() {                                    // 0x560910
    RTYPE_RegisterVector<std::string>(
        ".?AV?$vector@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
        "V?$allocator@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@@std@@");
}

} // namespace gpg
