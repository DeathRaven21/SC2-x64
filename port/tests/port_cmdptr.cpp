#include "dispatch_map.h"

namespace dispatchmap {
using namespace dispatch64;
template<class T> static void Slots(T& object,U n) {
    using Ptr=RPointerType<T>;
    auto* t=Ptr::Get();
    Check(t && t==bptest::Describe<T*>());
    Check(t->mUnk60 && !t->mFuncs[5]);
    auto* idx=t->IsPointer();
    Check(idx && idx==t->IsIndexed());
    constexpr bool task=std::is_same_v<T,CCommandTask>;
    auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(t->mFuncs[1]);
    auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
    auto copyPlace=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(t->mFuncs[4]);
    for (U i=0;i<n;++i) {
        T* p=i%3 ? &object:nullptr;
        auto ref=Ptr::MakeRef(&p);
        Check(ref.mObj==&p && ref.mType==t && Ptr::FromRef(ref)==&p);
        Pointer(t->GetLexical(ref),p,task);
        Check(idx->GetCount(&p)==int(p!=nullptr));
        auto target=idx->SubscriptIndex(&p,0);
        Check(target.mObj==p && target.mType==RTYPE_Of<T>());
        TrackedPointerInfo source;
        source.mObj=target.mObj;
        source.mType=target.mType;
        T* slot=&object;
        idx->AssignPointer(&slot,&source);
        Check(slot==p);
        source.mType=task ? RTYPE_Of<CUnitCommand>() : RTYPE_Of<CCommandTask>();
        idx->AssignPointer(&slot,&source);
        Check(!slot);
        RRef out=t->NewRef();
        Check(out.mObj && out.mType==t);
        out.Delete();
        Check(copy(&out,&ref)==&out && out.mType==t && *static_cast<T**>(out.mObj)==p);
        out.Delete();
        slot=&object;
        Check(place(&out,&slot)==&out && out.mObj==&slot && out.mType==t && slot==&object);
        Check(copyPlace(&out,&slot,&ref)==&out && out.mObj==&slot && out.mType==t && slot==p);
        Check(copyPlace(&out,nullptr,&ref)==&out && !out.mObj && out.mType==t);
        std::putchar(10);
    }
}
} // namespace dispatchmap

int main(int argc,char** argv) {
    dispatch64::InitMap();
    dispatch64::Task task;
    Moho::CUnitCommand command;
    auto n=argc>1?std::atoi(argv[1]):256;
    dispatchmap::Slots<Moho::CCommandTask>(task,n);
    dispatchmap::Slots(command,n);
}
