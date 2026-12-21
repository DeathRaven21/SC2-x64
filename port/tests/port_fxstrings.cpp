#include "fxstrings_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/EffectVectors.h"
#include "gpg/Archive.h"

namespace fxstrings {
using namespace gpg;
using Strings=managed_fastvector<std::string>;
struct Native {
    RType* type;
    const RIndexed* index;
    Native() {
        Moho::EFFECT_RegisterVectors();
        Moho::EFFECT_RegisterVectors();
        SER_RunHelpers();
        type=bptest::Describe<Strings>();
        index=type->IsIndexed();
        Check(index && type->mSerLoad && type->mSerSave);
    }
    template<class A> void Transfer(A& archive,Data d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        managed_fastvector_n<std::string,3> storage;
        Strings& v=storage;
        U n=read ? d.Prior():d.Count();
        index->SetCount(&v,n);
        for (U j=0;j<n;++j) {
            Check(v[j].empty());
            v[j]=Text((read?110:0)+d.i+j);
        }
        if (!read) {
            if (d.Fill()) v.resize(v.size()+2,Text(d.i+5));
            if (d.Insert()) v.GrowInsert(v.size()+4,v.begin()+1,v.begin(),v.begin()+2);
            if (d.Erase()) v.EraseRange(v.begin()+1,v.begin()+3);
        }
        if constexpr (read) {
            if (d.i%2) archive.Read(type,&v,nullptr);
            else type->mSerLoad(&archive,&v,0,nullptr);
        } else {
            if (d.i%2) archive.Write(type,&v,nullptr);
            else type->mSerSave(&archive,&v,0,nullptr);
        }
        auto expected=d.Expected();
        Check(index->GetCount(&v)==int(v.size()) && v.size()==expected.size());
        for (U j=0;j<v.size();++j) {
            auto ref=index->SubscriptIndex(&v,j);
            Check(ref.mObj==&v[j] && ref.mType==RTYPE_Of<std::string>());
            Check(v[j]==expected[j]);
        }
        if (d.i<6) bptest::Lexical(type,&v);
        Storage(U(v.size()),U(v.capacity()),v.IsInline());
        index->SetCount(&v,0);
        Check(v.empty());
        v.ResetStorage();
        Check(v.IsInline() && v.capacity()==3);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive archive(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(archive,{i});
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive archive(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(archive,{i});
        }
    }
};
} // namespace fxstrings
int main(int argc,char** argv) {
    return anires::Run<fxstrings::Native>(argc>1?std::atoi(argv[1]):512,"fxstrings64.tmp");
}
