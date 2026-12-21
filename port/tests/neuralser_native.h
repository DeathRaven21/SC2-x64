#pragma once
#include "neuralser_fixture.h"
#include "neural_native.h"
#include "../src/moho/NeuralNetworkArchive.h"
#include "../src/moho/ArchiveFields.h"

namespace neuralser {
using namespace Moho;
using namespace gpg;

template<class T> void Pointer(T* p) {
    using Ptr=RPointerType<T>;
    auto* t=Ptr::Get();
    auto ref=Ptr::MakeRef(&p);
    Require(ref.mObj==&p && ref.mType==t && Ptr::FromRef(ref)==&p);
    auto s=t->GetLexical(ref);
    Require(p ? s.front()=='[' && s.back()==']':s=="NULL");
    auto* idx=t->IsPointer();
    Require(idx && idx==t->IsIndexed() && idx->GetCount(&p)==int(!!p));
    auto target=idx->SubscriptIndex(&p,0);
    Require(target.mObj==p && target.mType==RTYPE_Of<T>());
    T* slot=nullptr;
    TrackedPointerInfo info;
    info.mObj=p;
    info.mType=target.mType;
    idx->AssignPointer(&slot,&info);
    Require(slot==p);
    info.mType=RTYPE_Of<unsigned>();
    idx->AssignPointer(&slot,&info);
    Require(!slot);
    auto temp=t->NewRef();
    Require(temp.mObj && temp.mType==t);
    temp.Delete();
    auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(t->mFuncs[1]);
    auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
    auto copyPlace=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(t->mFuncs[4]);
    copy(&temp,&ref);
    Require(*Ptr::FromRef(temp)==p);
    temp.Delete();
    T other;
    slot=&other;
    place(&temp,&slot);
    Require(Ptr::FromRef(temp)==&slot && slot==&other);
    copyPlace(&temp,&slot,&ref);
    Require(Ptr::FromRef(temp)==&slot && slot==p);
}
inline void DumpRestored(const NeuralNetwork& net) {
    neural::Print(net.mTrainingCount);
    for (auto* l:{&net.mInput,&net.mHidden,&net.mOutput}) {
        Require(!l->mParent && !l->mChild);
        neural::Print(l->mNodes);
        neural::Print(l->mChildNodes);
        neural::Print(l->mParentNodes);
        neural::Print(l->mMomentum);
        neural::Print(unsigned(l->mLinear)+256u*l->mUseMomentum);
        for (auto* matrix:{&l->mWeights,&l->mChanges})
            for (const auto& r:*matrix) neural::DumpFloats(r);
        for (auto* r:{&l->mOutput,&l->mDesired,&l->mErrors,&l->mMeanErrors,&l->mBiasWeights,&l->mBias})
            neural::DumpFloats(*r);
    }
}
} // namespace neuralser