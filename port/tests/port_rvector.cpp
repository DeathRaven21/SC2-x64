#include "gpg/RVectorType.h"
#include "rvector_fixture.h"

namespace rvector {
using Vector=std::vector<std::string>;
static gpg::RType* type;
static const gpg::RIndexed* indexed;
static void Init() {
    gpg::RTYPE_RegisterStringVector();
    type=gpg::RTYPE_Of<Vector>();
    gpg::RTYPE_RegisterStringVector();
    Check(type && type->mSize==sizeof(Vector) && type->mSerSave && type->mSerLoad);
    Check(gpg::RTYPE_FindNamed(type->GetName())==type && !type->IsPointer());
    indexed=type->IsIndexed();
    Check(indexed);
    std::printf("%s %d\n",type->GetName(),type->mVersion);
}
static void Finish() {}
static std::string& Element(Vector& v,U i) {
    auto ref=indexed->SubscriptIndex(&v,i);
    Check(ref.mObj==&v[i] && ref.mType==gpg::RTYPE_Of<std::string>());
    return *static_cast<std::string*>(ref.mObj);
}
static void RoundTrip(FILE* f,U n) {
    Vector data,other;
    std::shared_ptr<FILE> file(std::shared_ptr<FILE>{},f);
    {
        gpg::BinaryWriteArchive out(file);
        for (trial=0;trial<n;++trial) {
            U size=(trial*11)%17;
            indexed->SetCount(&data,size);
            for (U j=0;j<size;++j) Element(data,j)=Sample(trial,j);
            if (trial==1) data.reserve(58);
            if (trial%2) {
                data.swap(other);
                Check(data.empty());
                other.swap(data);
            }
            Check(unsigned(indexed->GetCount(&data))==size);
            Lexical(type->GetLexical({&data,type}),&data,size);
            out.Write(type,&data,nullptr);
        }
    }
    std::rewind(f);
    {
        gpg::BinaryReadArchive in(file);
        for (trial=0;trial<n;++trial) {
            in.Read(type,&data,nullptr);
            U size=(trial*11)%17;
            Check(unsigned(indexed->GetCount(&data))==size);
            for (U j=0;j<size;++j) Check(Element(data,j)==Sample(trial,j));
        }
    }
}
} // namespace rvector

int main(int argc,char** argv) {
    return rvector::Run(argc>1?unsigned(std::atoi(argv[1])):512,"rvector64.tmp");
}
