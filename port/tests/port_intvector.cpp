#include "abilityvec_fixture.h"
#include "gpg/RVectorType.h"

namespace abilityvec {
using Vector=std::vector<int>;
struct Integers {
    gpg::RType* type=nullptr;
    const gpg::RIndexed* index=nullptr;
    Vector v;
    Integers() {
        gpg::RTYPE_RegisterIntVector();
        type=gpg::RTYPE_Of<Vector>();
        Check(type && type->mSize==sizeof(Vector) && type->mSerLoad && type->mSerSave);
        Check(gpg::RTYPE_FindNamed(type->GetName())==type && !type->IsPointer());
        index=type->IsIndexed();
        Check(index);
        std::printf("%s %d\n",type->GetName(),type->mVersion);
    }
    void Verify(bool fill) {
        Check(unsigned(index->GetCount(&v))==Count());
        for (U i=0;i<Count();++i) {
            auto ref=index->SubscriptIndex(&v,int(i));
            Check(ref.mObj==&v[i] && ref.mType==gpg::RTYPE_Of<int>());
            int value=i==0 ? -1 : i==1 ? INT32_MIN : i==2 ? INT32_MAX : int(Code(i)*0x9e3779b9u);
            if (fill) v[i]=value;
            Check(v[i]==value);
        }
    }
    void Save(FILE* file,U n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (trial=0;trial<n;++trial) {
            index->SetCount(&v,Count());
            Verify(true);
            if (trial==1) v.reserve(42);
            if (trial%2) {
                Vector other;
                v.swap(other);
                Check(v.empty());
                v.swap(other);
                Verify(false);
            }
            Lexical(type->GetName(),type->GetLexical({&v,type}),&v);
            out.Write(type,&v,nullptr);
        }
    }
    void Load(FILE* file,U n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (trial=0;trial<n;++trial) {
            in.Read(type,&v,nullptr);
            Verify(false);
        }
    }
};
} // namespace abilityvec
int main(int argc,char** argv) {
    using namespace abilityvec;
    Cases<Integers,1>(argc>1 ? U(std::atoi(argv[1])) : 256,"intvector64.tmp",0);
}
