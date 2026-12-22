#include "sti_unit_constant.h"
#include "blueprint_types.h"
#include "../src/moho/AiConstructionMaps.h"
#include "../src/moho/BlueprintPointer.h"
#include "blueprintvec_fixture.h"
#include <algorithm>

namespace blueprintvec {
using namespace Moho;
using namespace gpg;
using Vector=std::vector<RBlueprint*>;
struct Native : unit64::Setup {
    unit64::AttributesSetup attrs{*this};
    RType* type;
    const RIndexed* index;
    Native() {
        CONSTRUCTION_RegisterMaps();
        CONSTRUCTION_RegisterMaps();
        SER_RunHelpers();
        type=bptest::Describe<Vector>();
        index=type->IsIndexed();
        Check(index!=nullptr);
        Vector data{&attrs.unit};
        bool rejected=false;
        try { index->SetCount(&data,0x40000000); }
        catch (const std::length_error& e) { rejected=std::string(e.what())=="vector<T> too long"; }
        Check(rejected && data.size()==1 && data.front()==&attrs.unit);
    }
    void Resize(Vector& v,U n) {
        index->SetCount(&v,n);
        Check(index->GetCount(&v)==int(n));
    }
    RBlueprint*& At(Vector& v,U j) {
        auto r=index->SubscriptIndex(&v,int(j));
        Check(r.mObj==&v[j] && r.mType==BlueprintPointerType());
        return *static_cast<RBlueprint**>(r.mObj);
    }
    void Trace(Vector& v) {
        std::putchar('[');
        for (U j=0;j<v.size();++j) {
            auto* p=At(v,j);
            Check(!p || p==&attrs.unit);
            Slot(p!=nullptr);
        }
        std::putchar(']');
    }
    void Exercise(Vector& src,Trial d) {
        Vector copied(src),assigned;
        Trace(copied);
        if (d.i%3==1) assigned.reserve(d.Count()+3);
        Resize(assigned,d.Existing());
        assigned=src;
        auto& same=assigned;
        assigned=same;
        Trace(assigned);
        copied.reserve(d.Count()+8);
        copied.reserve(1);
        U n=d.Count();
        if (n) {
            Vector tmp(n,&attrs.unit);
            std::fill(tmp.begin(),tmp.begin()+n/2,nullptr);
            for (U j=(n+1)/2;j<n;j+=2) tmp[j]=nullptr;
            std::copy(tmp.begin(),tmp.end(),copied.begin());
            Trace(copied);
            std::copy_backward(copied.begin(),copied.end()-1,copied.end());
            Trace(copied);
            auto it=copied.erase(copied.begin()+n/3,copied.begin()+n/2);
            Check(it==copied.begin()+n/3);
        }
        Trace(copied);
        Resize(copied,n/2);
        assigned.swap(copied);
        Trace(assigned);
        copied.clear();
        Check(copied.empty());
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            Trial d{anires::sequence=i};
            Vector v;
            Resize(v,d.Count());
            for (U j=0;j<v.size();++j) {
                Check(!At(v,j));
                if (d.Present(j)) At(v,j)=&attrs.unit;
            }
            Exercise(v,d);
            if (i%2==0) a.Write(type,&v,nullptr);
            else type->mSerSave(&a,&v,1,nullptr);
            RBlueprint* extra=d.Extra() ? &attrs.unit:nullptr;
            a.Write(BlueprintPointerType(),&extra,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        attrs.Bind(a);
        Vector v;
        for (U i=0;i<n;++i) {
            Trial d{anires::sequence=i};
            if (i%2==0) a.Read(type,&v,nullptr);
            else type->mSerLoad(&a,&v,1,nullptr);
            Check(v.size()==d.Count());
            bptest::Lexical(type,&v);
            Trace(v);
            RBlueprint* extra=&attrs.unit;
            RRef owner{};
            a.Read(BlueprintPointerType(),&extra,&owner);
            Check(extra==(d.Extra() ? &attrs.unit:nullptr));
            Slot(extra!=nullptr);
        }
        std::printf("lookups %d\n",attrs.catalog.lookups);
    }
};
} // namespace blueprintvec

int main(int argc,char** argv) {
    return anires::Run<blueprintvec::Native>(argc>1 ? std::atoi(argv[1]):512,"blueprintvec64.tmp");
}
