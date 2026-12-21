#include "boolvector_fixture.h"
#include "gpg/RVectorType.h"

namespace boolvector {
using Vector=std::vector<bool>;
struct Native {
    gpg::RType* type;
    const gpg::RIndexed* indexed;
    Vector v;
    Native() {
        gpg::RTYPE_RegisterBoolVector();
        gpg::RTYPE_RegisterBoolVector();
        type=gpg::RTYPE_Of<Vector>();
        Check(type && type->mSize==sizeof(Vector) && type->mSerLoad && type->mSerSave);
        Check(gpg::RTYPE_FindNamed(type->GetName())==type && !type->IsPointer());
        indexed=type->IsIndexed();
        Check(indexed && !gpg::RTYPE_Of<Vector::reference>());
        std::printf("%s %d\n",type->GetName(),type->mVersion);
    }
    void Verify(bool fill) {
        Check(U(indexed->GetCount(&v))==Length());
        for (U i=0;i<Length();++i) {
            auto ref=indexed->SubscriptIndex(&v,int(i));
            Check(ref.mObj && !ref.mType);
            auto& bit=*static_cast<Vector::reference*>(ref.mObj);
            if (fill) bit=Bit(i);
            Check(bit==Bit(i) && v[i]==Bit(i));
        }
    }
    void Save(FILE* file,U n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (trial=0;trial<n;++trial) {
            v.reserve(Length()+5);
            indexed->SetCount(&v,Length());
            Verify(true);
            Text(type->GetLexical({&v,type}),&v);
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
} // namespace boolvector

int main(int argc,char** argv) {
    abilityvec::Cases<boolvector::Native,1>(argc>1 ? std::atoi(argv[1]):512,"boolvector64.tmp",0);
}
