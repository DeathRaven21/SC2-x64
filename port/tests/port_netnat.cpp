#include "../src/moho/NetNAT.h"
#include "gpg/RWeakPointerType.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using Provider=Moho::INetNATTraversalProvider;
using Weak=std::weak_ptr<Provider>;
using WeakType=gpg::RWeakPointerType<Provider>;
using Ref=gpg::RRef;
using Type=gpg::RType;

struct Offset { virtual ~Offset()=default; };
struct Probe : Offset, Provider {
    void Register(uint16_t,const std::weak_ptr<Moho::INetNATTraversalHandler>&) override {}
    void OnDatagram(uint16_t,uint32_t,uint16_t,const char*,unsigned) override {}
};

struct ProbeType final : Type {
    ProbeType() { gpg::RTYPE_Register(&typeid(Probe),this); }
    const char* GetName() const override { return "Probe"; }
    void Init() override {
        Probe p;
        auto* object=reinterpret_cast<char*>(&p);
        auto* base=reinterpret_cast<char*>(static_cast<Provider*>(&p));
        if (object==base) std::abort();
        AddBase({nullptr,gpg::RTYPE_Of<Provider>(),int(base-object)});
        mSize=sizeof(Probe);
        Finish();
    }
};

Type* weakType;
template<class F> F Slot(unsigned slot) { return reinterpret_cast<F>(weakType->mFuncs[slot]); }
using CopyNew=Ref* (*)(Ref*,Ref*);
using Construct=Ref* (*)(Ref*,void*);
using CopyConstruct=Ref* (*)(Ref*,void*,Ref*);
using Cleanup=void (*)(void*);

#include "netnat_script.inc"

void Setup() {
    Moho::NET_RegisterNATReflection();
    Moho::NET_RegisterNATReflection();
    auto* provider=gpg::RTYPE_Of<Provider>();
    weakType=gpg::RTYPE_Of<Weak>();
    static ProbeType dynamic;
    for (auto* t:{provider,weakType}) {
        unsigned mask=0;
        for (int i=0;i<6;++i) if (t->mFuncs[i]) mask|=1u<<i;
        std::printf("%s %zu %d %x %d %d %d\n",t->GetName(),size_t(t->mSize)/sizeof(void*),
                    t->mVersion,mask,t->IsIndexed()!=nullptr,t->IsPointer()!=nullptr,
                    gpg::RTYPE_FindNamed(t->GetName())==t);
    }
    auto ref=WeakType::ObjectRef(nullptr);
    if (ref.mObj || ref.mType!=provider) std::abort();
    struct NativeOnly final : Probe {} unknown;
    ref=WeakType::ObjectRef(&unknown);
    if (ref.mObj!=static_cast<Provider*>(&unknown) || ref.mType!=provider) std::abort();
    Ref empty{nullptr,weakType},out;
    try { Slot<CopyNew>(1)(&out,&empty); std::abort(); } catch (const gpg::BadRefCast&) {}
    if (weakType->GetLexical(empty)!="NULL" || WeakType::FromRef({&unknown,nullptr})) std::abort();
    Slot<Cleanup>(2)(nullptr);
    Slot<Construct>(3)(&out,nullptr);
    if (out.mObj || out.mType!=weakType) std::abort();
    Slot<CopyConstruct>(4)(&out,nullptr,&empty);
    if (out.mObj || out.mType!=weakType) std::abort();
}

void Exercise(unsigned mode,bool dropEarly,bool releaseHeapFirst) {
    unsigned disposed=0;
    std::shared_ptr<Provider> owner;
    uintptr_t address=0;
    if (mode) {
        auto* p=new Probe;
        owner=std::shared_ptr<Probe>(p,[&](Probe* ptr) { ++disposed; delete ptr; });
        if (mode==2) owner=std::shared_ptr<Provider>(owner,nullptr);
        else if (mode==3) address=uintptr_t(p);
        if (mode==3) {
            auto r=WeakType::ObjectRef(owner.get());
            if (r.mObj!=p || r.mType!=gpg::RTYPE_Of<Probe>()) std::abort();
        }
    }
    Weak weak=owner;
    if (mode==1) owner.reset();
    Ref src=WeakType::MakeRef(&weak);
    if (WeakType::FromRef(src)!=&weak || src.mType!=weakType) std::abort();
    auto lock=weak.lock();
    std::printf("%u %d %ld ",mode,!!lock,lock.use_count());
    lock.reset();
    CheckLexical(weakType->GetLexical(src),address);

    auto fresh=weakType->NewRef();
    CheckLexical(weakType->GetLexical(fresh),0);
    fresh.Delete();
    alignas(Weak) unsigned char storage[sizeof(Weak)];
    Ref local,heap;
    Slot<Construct>(3)(&local,storage);
    if (local.mObj!=storage || local.mType!=weakType) std::abort();
    CheckLexical(weakType->GetLexical(local),0);
    Slot<Cleanup>(5)(storage);
    Slot<CopyConstruct>(4)(&local,storage,&src);
    Slot<CopyNew>(1)(&heap,&src);
    if (!heap.mObj || local.mObj!=storage || heap.mType!=weakType || local.mType!=weakType)
        std::abort();
    if (dropEarly) { owner.reset(); address=0; }
    CheckLexical(weakType->GetLexical(local),address);
    CheckLexical(weakType->GetLexical(heap),address);
    if (releaseHeapFirst) heap.Delete();
    Slot<Cleanup>(5)(storage);
    if (!releaseHeapFirst) heap.Delete();
    std::printf("%ld %u ",weak.use_count(),disposed);
    owner.reset();
    CheckLexical(weakType->GetLexical(src),0);
    weak.reset();
    std::printf("%u\n",disposed);
}
}

int main(int argc,char** argv) {
    RunNAT(argc>1?std::atoi(argv[1]):256);
}
