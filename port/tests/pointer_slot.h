#pragma once
#include "blueprint_types.h"
#include "gpg/RPointerType.h"

namespace bptest {
// The index check requires an array of at least three records.
template<class T> void TestPointerSlot(gpg::RType* ptr,T* records) {
    using namespace gpg;
    using Ops=RPointerType<T>;
    auto allocated=ptr->NewRef();
    auto* slot=Ops::FromRef(allocated);
    *slot=nullptr;
    auto* idx=ptr->IsPointer();
    Check(idx && idx==ptr->IsIndexed() && !idx->GetCount(slot));
    Check(ptr->GetLexical(allocated)=="NULL");
    TrackedPointerInfo info{};
    info.mObj=records;
    info.mType=RTYPE_Of<T>();
    idx->AssignPointer(slot,&info);
    Check(idx->GetCount(slot)==1 && idx->SubscriptIndex(slot,2).mObj==records+2);
    Check(ptr->GetLexical(allocated).front()=='[' && ptr->GetLexical(allocated).back()==']');
    RRef ref{};
    reinterpret_cast<RRef*(*)(RRef*,RRef*)>(ptr->mFuncs[1])(&ref,&allocated);
    Check(*Ops::FromRef(ref)==records);
    T* out=records+1;
    RRef placed{};
    reinterpret_cast<RRef*(*)(RRef*,void*)>(ptr->mFuncs[3])(&placed,&out);
    Check(placed.mObj==&out && out==records+1);
    reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(ptr->mFuncs[4])(&placed,&out,&ref);
    Check(out==records && placed.mType==ptr);
    ref.Delete(); allocated.Delete();
}
} // namespace bptest
