#include "deposits_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/DebugDraw.h"
#include "gpg/Archive.h"

namespace deposits {
using namespace gpg;
using namespace Moho;
static RType *resources,*deposit;
static const RIndexed* indexed;
struct Native {
    RRef ref;
    alignas(CSimResources) unsigned char storage[sizeof(CSimResources)];
    using Place=RRef*(*)(RRef*,void*);
    static void Init() {
        SIMRESOURCES_RegisterReflection();
        SER_RunHelpers();
        auto e=bptest::Describe<EResourceType>()->IsEnumType();
        auto t=static_cast<const REnumType*>(e);
        std::printf("%s",t->mPrefix);
        for (auto& token:t->mEnums) std::printf(" %u=%s",unsigned(token.mValue),token.mName);
        std::puts("");
        deposit=bptest::Describe<ResourceDeposit>();
        bptest::Describe<IResources>();
        bptest::Describe<ISimResources>();
        resources=bptest::Describe<CSimResources>();
        indexed=bptest::Describe<IResources::List>()->IsIndexed();
        RRef absent;
        reinterpret_cast<Place>(resources->mFuncs[3])(&absent,nullptr);
        Check(!absent.mObj && absent.mType==resources);
    }
    IResources& Obj() { return *static_cast<CSimResources*>(ref.mObj); }
    IResources::List* Vector() { return &Obj().Deposits(); }
    Native() {
        if (trial&1) ref=resources->NewRef();
        else reinterpret_cast<Place>(resources->mFuncs[3])(&ref,storage);
        Check(ref.mType==resources && Vector()==&static_cast<const IResources&>(Obj()).Deposits());
    }
    ~Native() {
        if (trial&1) ref.Delete();
        else reinterpret_cast<void(*)(void*)>(resources->mFuncs[5])(ref.mObj);
    }
    void Add(int t,Rect2i r) { Obj().Add(EResourceType(t),r); }
    void Add(int t,Vector3 p,Point size) { Obj().Add(EResourceType(t),p,{size.x,size.y}); }
    U Checks(int t,Vector3 p,Point s,Rect2i r,Rect2f f) {
        auto type=EResourceType(t);
        Vector2i size{s.x,s.y};
        auto& a=Obj();
        return a.Overlaps(r,type) | (a.Overlaps(p,size,type)<<1) | (a.Fits(type,r)<<2) |
               (a.Fits(type,p,size)<<3) | (a.Overlaps(type,f)<<4);
    }
    void MeasureDistances(Point a,Point b) {
        Vector2i v{a.x,a.y};
        Measure(v.Length());
        Measure(v.DistanceTo({b.x,b.y}));
    }
    void Nearest(Point p,float radius,int t) {
        Vector2i out{123,-123};
        auto ok=Obj().Nearest({p.x,p.y},out,radius,EResourceType(t));
        Result(ok,{out.x,out.y});
    }
    void Visible(const View& v,Field h,int filter) {
        draw::Frustum f;
        f.planes.InsertRange(f.planes.begin(),v.planes,v.planes+v.count);
        f.Rebuild();
        fastvector_n<ResourceDeposit,4> dst;
        dst.resize(1,{{1,2,3,4},EResourceType(-1)});
        Obj().AppendVisible(f,{h.samples,h.w,h.h},dst,EResourceType(filter));
        std::printf(" [%u/%u]",U(dst.size()),U(dst.capacity()));
        for (auto& d:dst) Emit({d.area,d.type});
        ResourceDeposit extras[2]{{{-1,4,7,8},RESTYPE_Hydrocarbon},{{5,6,7,8},RESTYPE_Mass}};
        for (int i=0;i<4;++i) dst.InsertRange(i%2 ? dst.end()-1 : dst.begin(),extras,extras+2);
        for (auto& d:dst) Emit({d.area,d.type});
    }
    U Count() { return indexed->GetCount(Vector()); }
    void Resize(U n) { indexed->SetCount(Vector(),n); }
    Entry At(U i) {
        auto item=indexed->SubscriptIndex(Vector(),i);
        Check(item.mType==deposit && item.mObj==&(*Vector())[i]);
        auto d=static_cast<ResourceDeposit*>(item.mObj);
        return {d->area,d->type};
    }
    void Dump() {
        U n=Count();
        bptest::Lexical(RTYPE_Of<IResources::List>(),Vector());
        auto copy=*Vector();
        Check(copy.size()==n);
        if (n) {
            Check(copy.data()!=Vector()->data());
            Check(!std::memcmp(copy.data(),Vector()->data(),20*n));
        }
        std::printf(" [%u]",n);
        for (U i=0;i<n;++i) Emit(At(i));
    }
    void Save(FILE* file) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        if (trial%4) a.Write(RTYPE_Of<IResources::List>(),Vector(),nullptr);
        else a.Write(resources,ref.mObj,nullptr);
    }
    void Load(FILE* file) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        if (trial%4) resources->mSerLoad(&a,ref.mObj,0,nullptr);
        else a.Read(resources,ref.mObj,nullptr);
    }
};
} // namespace deposits

int main(int argc,char** argv) {
    return deposits::Run<deposits::Native>(argc,argv,"deposits64.tmp");
}
