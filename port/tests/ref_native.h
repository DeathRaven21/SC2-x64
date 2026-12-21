#pragma once
#include "gpg/Archive.h"
#include "gpg/RType.h"
#include <cstdlib>

namespace reftest {
using Ref=gpg::RRef;
using Type=gpg::RType;
using Text=std::string;
using Token=gpg::ArchiveToken;
inline Type* types[13];
inline void Register() {
    using gpg::RTYPE_Of;
    types[0]=RTYPE_Of<char>();
    types[1]=RTYPE_Of<short>();
    types[2]=RTYPE_Of<int>();
    types[3]=RTYPE_Of<long>();
    types[4]=RTYPE_Of<signed char>();
    types[5]=RTYPE_Of<unsigned char>();
    types[6]=RTYPE_Of<unsigned short>();
    types[7]=RTYPE_Of<unsigned>();
    types[8]=RTYPE_Of<unsigned long>();
    types[9]=RTYPE_Of<bool>();
    types[10]=RTYPE_Of<float>();
    types[11]=RTYPE_Of<Text>();
    types[12]=RTYPE_Of<Token>();
    if (types[12]->IsEnumType()!=types[12]) std::abort();
}
struct Shape final : Type,gpg::RIndexed {
    unsigned kind;
    explicit Shape(unsigned k) : kind(k) {}
    void Add(const char* name,Type* type,int offset,int flags,const char* desc) {
        mFields.push_back({name,type,offset,flags,desc});
    }
    const char* GetName() const override { return kind==1 ? "array" : kind==2 ? "pointer" : "record"; }
    std::string GetLexical(const Ref&) const override { return GetName(); }
    const gpg::RIndexed* IsIndexed() const override { return kind ? this : nullptr; }
    const gpg::RIndexed* IsPointer() const override { return kind==2 ? this : nullptr; }
    int GetCount(void* object) const override { return int(static_cast<std::vector<Ref>*>(object)->size()); }
    Ref SubscriptIndex(void* object,int i) const override {
        return static_cast<std::vector<Ref>*>(object)->at(i);
    }
};
inline const char* Data(const Text& s) { return s.c_str(); }
} // namespace reftest
