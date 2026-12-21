#pragma once
#include "gpg/Archive.h"
#include <cstddef>
#include <cstring>
#include <type_traits>

namespace Moho::detail {

// All registrations pass static token arrays. Prefix removal occurs when
// the original RType initializes and preserves the supplied token order.
class SerializedEnumInfo final : public gpg::REnumType {
    const char* mName;
    const char* mTokenPrefix;
    const gpg::REnumValue* mTokens;
    std::size_t mCount;
public:
    SerializedEnumInfo(const std::type_info& type,const char* name,const char* descriptor,
                       const char* prefix,const gpg::REnumValue* values,std::size_t count)
        : mName(name),mTokenPrefix(prefix),mTokens(values),mCount(count) {
        gpg::RTYPE_Register(&type,this,descriptor);
    }
    const char* GetName() const override { return mName; }
    void Init() override {
        mSize=sizeof(int);
        mPrefix=mTokenPrefix;
        for (std::size_t i=0;i<mCount;++i) AddEnum(StripPrefix(mTokens[i].mName),mTokens[i].mValue);
        Finish();
    }
};

template<class T>
void RegisterSerializedEnum(const char* name,const char* descriptor,const char* prefix,
                            const gpg::REnumValue* values,std::size_t count) {
    static_assert(std::is_enum_v<T> && sizeof(T)==sizeof(int));
    static SerializedEnumInfo type(typeid(T),name,descriptor,prefix,values,count);
    // The archive stores the full signed word, including unnamed values.
    static gpg::SerSaveLoadHelper<T> helper(
        [](gpg::ReadArchive* a,void* p,int,gpg::RRef*) {
            int value=0;
            a->ReadInt(&value);
            std::memcpy(p,&value,sizeof value);
        },
        [](gpg::WriteArchive* a,void* p,int,gpg::RRef*) {
            int value;
            std::memcpy(&value,p,sizeof value);
            a->WriteInt(value);
        });
}

template<class T>
void RegisterSerializedEnum(const char* name,const char* descriptor) {
    RegisterSerializedEnum<T>(name,descriptor,nullptr,nullptr,0);
}

template<class T,std::size_t N>
void RegisterSerializedEnum(const char* name,const char* descriptor,const char* prefix,
                            const gpg::REnumValue (&values)[N]) {
    RegisterSerializedEnum<T>(name,descriptor,prefix,values,N);
}

} // namespace Moho::detail
