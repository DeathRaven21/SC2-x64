#include "blueprint_types.h"
#include "fxcurves_fixture.h"
#include "../src/moho/EmitterCurve.h"
#include "gpg/Archive.h"
#include "gpg/managed_fastvector.h"

namespace fxcurves {
using namespace Moho;
using namespace gpg;
using Curves=managed_fastvector<SEfxCurve>;
static RType* type;

struct List {
    managed_fastvector_n<SEfxCurve,2> storage;
    Curves* p=&storage;
    U Count() const { return U(type->IsIndexed()->GetCount(p)); }
    void Resize(U n) {
        type->IsIndexed()->SetCount(p,n);
        Check(Count()==n);
    }
    SEfxCurve& At(U i) const {
        auto ref=type->IsIndexed()->SubscriptIndex(p,int(i));
        Check(ref.mType==RTYPE_Of<SEfxCurve>() && ref.mObj==&(*p)[i]);
        return *static_cast<SEfxCurve*>(ref.mObj);
    }
    void Fill(U n) {
        Resize(fxcurves::Count(n));
        for (U j=0;j<Count();++j) {
            auto& c=At(j);
            U k=n+j;
            c.mMinimum={Number(k,0),Number(k,1)};
            c.mMaximum={Number(k,2),Number(k,3)};
            c.mKeys.resize(Keys(k),{});
            for (U i=0;i<Keys(k);++i)
                c.mKeys[i]={Number(k,4+i*3),Number(k,5+i*3),Number(k,6+i*3)};
        }
    }
    void Change(U n) {
        if (n%2) {
            List extra;
            extra.Fill(n+3);
            U old=Count();
            storage.GrowInsert(old+extra.Count()+7,storage.begin()+old/2,
                               extra.storage.begin(),extra.storage.end());
            Check(Count()==old+extra.Count());
        }
        if (n%3==1 && Count()>2) {
            U old=Count();
            storage.EraseRange(storage.begin()+1,storage.begin()+2);
            Check(Count()==old-1);
        }
        if (n%4==1) {
            List fill;
            fill.Fill(7);
            storage.resize(Count()+3,fill.At(1));
        }
        storage.reserve(n%13);
    }
    void Dump() const {
        std::printf("%u ",Count());
        for (U j=0;j<Count();++j) {
            auto& c=At(j);
            Emit(c.mMinimum.x);Emit(c.mMinimum.y);
            Emit(c.mMaximum.x);Emit(c.mMaximum.y);
            for (auto& v:c.mKeys) { Emit(v.x);Emit(v.y);Emit(v.z); }
            std::putchar('.');
        }
    }
};
struct Native {
    static void Init() {
        EFX_RegisterCurveReflection();
        SER_RunHelpers();
        type=bptest::Describe<Curves>();
    }
    static void Finish() {}
    void Save(FILE* file,U n) {
        List v;
        v.Fill(n);v.Change(n);
        bptest::Lexical(type,v.p);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        if (n%3) type->mSerSave(&a,v.p,0,nullptr);
        else a.Write(type,v.p,nullptr);
    }
    void Load(FILE* file,U n) {
        List v;
        v.Fill(n+13);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        if (n%3) type->mSerLoad(&a,v.p,0,nullptr);
        else a.Read(type,v.p,nullptr);
        v.Dump();
    }
};
} // namespace fxcurves
int main(int argc,char** argv) { return fxcurves::Cases<fxcurves::Native>(argc,argv,"fxcurves64.tmp"); }
