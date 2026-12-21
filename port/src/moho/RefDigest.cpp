#include "RefDigest.h"
#include "gpg/Str.h"
#include <ostream>
#include <stdexcept>

namespace Moho {
namespace {
bool Scalar(gpg::RType* type) {
    // 0x4d1380..0x4d1460. The second group of integer checks in the
    // executable repeats the first four descriptors. Only unsigned char
    // from the unsigned integer family falls into the scalar branch.
    using gpg::RTYPE_Of;
    return type==RTYPE_Of<char>() || type==RTYPE_Of<short>() ||
           type==RTYPE_Of<int>() || type==RTYPE_Of<long>() ||
           type==RTYPE_Of<signed char>() || type==RTYPE_Of<unsigned char>() ||
           type==RTYPE_Of<float>() || type==RTYPE_Of<bool>() || type->IsEnumType();
}

void UpdateText(gpg::MD5Context& digest,const std::string& text) {             // 0x4d14e0
    digest.Update(text.c_str(),unsigned(text.size()+1));
}

int Count(gpg::MD5Context& digest,const gpg::RIndexed& index,void* object) {
    // Both array sizes and pointer presence are four bytes. Never hash
    // an in-memory native pointer or the host's size_t representation.
    int32_t count=index.GetCount(object);
    digest.Update(&count,sizeof count);
    return count;
}
} // namespace

void REF_UpdateDigest(gpg::MD5Context& digest,const gpg::RRef& ref,std::ostream* trace,
                      unsigned depth) {
    auto type=ref.mType;
    if (!type) throw std::invalid_argument("missing reflected type");
    auto line=[&](const char* text) {
        *trace<<std::string(size_t(depth)*2,' ')<<text<<'\n';
    };
    if (Scalar(type)) {
        if (trace) line(REF_GetLexical(ref).c_str());
        digest.Update(ref.mObj,unsigned(type->mSize));
        return;
    }
    if (type==gpg::RTYPE_Of<std::string>()) {
        if (trace) line(REF_GetLexical(ref).c_str());
        UpdateText(digest,*static_cast<const std::string*>(ref.mObj));
        return;
    }
    for (unsigned i=0;i<type->mFields.size();++i) {
        if (trace) line(gpg::STR_Printf("%s:",type->mFields[i].mName).c_str());
        REF_UpdateDigest(digest,REF_GetField(ref,i),trace,depth+1);
    }
    if (auto pointer=type->IsPointer()) {
        if (Count(digest,*pointer,ref.mObj))
            REF_UpdateDigest(digest,pointer->SubscriptIndex(ref.mObj,0),trace,depth);
        else if (trace) line("<NULL>");
    } else if (auto index=type->IsIndexed()) {
        auto n=Count(digest,*index,ref.mObj);
        for (int i=0;i<n;++i) {
            if (trace) line(gpg::STR_Printf("[%d]:",i).c_str());
            REF_UpdateDigest(digest,index->SubscriptIndex(ref.mObj,i),trace,depth+1);
        }
    }
}

} // namespace Moho
