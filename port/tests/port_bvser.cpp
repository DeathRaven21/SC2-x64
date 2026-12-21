#include "bvser_fixture.h"
#include "../src/moho/BVIntSet.h"
#include "gpg/Archive.h"
#include <algorithm>
#include <optional>
using Set=Moho::BVIntSet;
using Words=gpg::fastvector<U>;
static gpg::RType *setType,*vecType;
static const gpg::RIndexed* indexed;

struct Helper final : gpg::SerHelperBase {
    U id;
    explicit Helper(U value): id(value) {}
    void Init() override { helpers=helpers*10+id; }
};
static void Register() {
    Helper first(1);
    std::optional<Helper> removed(std::in_place,2u);
    Helper last(3);
    removed.reset();
    gpg::SER_RunHelpers();
    gpg::SER_RunHelpers();
    Moho::BVINTSET_RegisterReflection();
    Moho::BVINTSET_RegisterReflection();
    setType=gpg::RTYPE_Of<Set>();
    vecType=gpg::RTYPE_Of<Words>();
    Check(setType->mSize==sizeof(Set) && vecType->mSize==sizeof(Words));
    indexed=vecType->IsIndexed();
    Check(indexed && !vecType->IsPointer() && !setType->IsIndexed());
    Check(gpg::REF_MakeDynamic(static_cast<U*>(nullptr)).mType==gpg::RTYPE_Of<U>());
    Check(!gpg::RTypeCacheEntry{}.mInfo);
    auto* type=gpg::RTYPE_Of<gpg::RType>();
    Check(type && setType->GetClass()==type && vecType->GetClass()==type);
}
static void Finish() {}
static void Metadata(bool initialized) {
    Check(bool(setType->mSerSave)==initialized && bool(setType->mSerLoad)==initialized);
    for (auto* type : {setType,vecType}) {
        Check(type->GetName()==type->GetName());
        Check(gpg::RTYPE_FindNamed(type->GetName())==type);
        Type(type->GetName(),type->mInitStarted && type->mInitFinished,type->mVersion,
             type->IsIndexed(),type->mSerLoad,type->mSerSave);
    }
}
static bool Different(Set& a,Set& b) { return !a.Equals(b); }
static U Min(U a,U b) { return std::min(a,b); }
static U Max(U a,U b) { return std::max(a,b); }
static void Fill(U* start,U* end,U value) { std::fill(start,end,value); }
static U& First(Set& s) { return s.mFirstWord; }
static U& Pad(Set& s) { return s.mUnused04; }
static Words* Vector(Set& s) { return &s.mWords; }
static U Size(Set& s) { return U(indexed->GetCount(Vector(s))); }
static U Capacity(Set& s) { return U(s.mWords.capacity()); }
static void Resize(Set& s,U n) { indexed->SetCount(Vector(s),n); }
static U* Element(Set& s,U i) {
    auto ref=indexed->SubscriptIndex(Vector(s),int(i));
    Check(ref.mObj==s.mWords.begin()+i && ref.mType==gpg::RTYPE_Of<U>());
    return static_cast<U*>(ref.mObj);
}
static void Inspect(Set& s) {
    U n=Size(s);
    indexed->gpg::RIndexed::SetCount(Vector(s),n+10);
    indexed->AssignPointer(Vector(s),nullptr);
    Check(Size(s)==n);
    Lexical(vecType->GetLexical({Vector(s),vecType}),Vector(s),n);
}
struct Writer {
    gpg::BinaryWriteArchive out;
    explicit Writer(FILE* f): out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f)) {}
    void Write(Set& s,U route) {
        if (route==0) return out.Write(setType,&s,nullptr);
        if (route<4) return setType->mSerSave(&out,&s,20,nullptr);
        out.WriteUInt(First(s));
        out.Write(vecType,Vector(s),nullptr);
    }
};
struct Reader {
    gpg::BinaryReadArchive in;
    explicit Reader(FILE* f): in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f)) {}
    void Read(Set& s,U route) {
        if (route==0) return in.Read(setType,&s,nullptr);
        if (route<4) return setType->mSerLoad(&in,&s,20,nullptr);
        in.ReadUInt(&First(s));
        in.Read(vecType,Vector(s),nullptr);
    }
};
#include "bvser_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 1000,"bvser_port.tmp"); }
