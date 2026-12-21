#pragma once
#include "gpg/MD5.h"
#include "gpg/RType.h"
#include <iosfwd>

namespace Moho {

inline gpg::RRef REF_Subscript(const gpg::RRef& ref,int i) {                    // 0x4d0df0
    return ref.mType->IsIndexed()->SubscriptIndex(ref.mObj,i);
}
inline int REF_GetCount(const gpg::RRef& ref) {                               // 0x4d0e10
    auto index=ref.mType->IsIndexed();
    return index ? index->GetCount(ref.mObj) : 0;
}
inline std::string REF_GetLexical(const gpg::RRef& ref) {                      // 0x4d0e40
    return ref.mType->GetLexical(ref);
}
inline gpg::RRef REF_GetField(const gpg::RRef& ref,unsigned i) {               // 0x4d14a0
    const auto& field=ref.mType->mFields[i];
    return {static_cast<char*>(ref.mObj)+field.mOffset,field.mType};
}

// Append the reflected values in traversal order to an initialized context.
// The caller supplies a finite object tree. Field names and indentation are
// used by the optional diagnostic trace only.
void REF_UpdateDigest(gpg::MD5Context&,const gpg::RRef&,std::ostream* trace=nullptr,
                      unsigned depth=0);                                      // 0x4d0ea0

} // namespace Moho
