#include "prefetch_wire.h"
#include "../src/moho/ResourceId.h"
#include "gpg/Archive.h"

namespace prefetchtest {
using Id=Moho::RResId;
static gpg::RType* type;
static void Register() {
    Moho::RegisterResourceId();
    Moho::RegisterResourceId();
    type=gpg::RTYPE_Of<Id>();
    Check(type && type->mSize==sizeof(Id) && !type->mSerSave && !type->mSerLoad);
    std::printf("%s %d\n",type->GetName(),type->mVersion);
}
static void Finish() {}
static void Set(Id& id,const std::string& s,unsigned route) {
    if (!route) id.Assign(s.c_str());
    else if (route==1) Check(type->SetLexical({&id,type},s.c_str()));
    else id.mName=s;
}
static std::string Get(Id& id) { return type->GetLexical({&id,type}); }
struct Writer {
    gpg::BinaryWriteArchive out;
    explicit Writer(FILE* f) : out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f)) {}
    void Save(Id& id,bool raw) {
        if (raw) type->mSerSave(&out,&id,1,nullptr);
        else out.Write(type,&id,nullptr);
    }
};
struct Reader {
    gpg::BinaryReadArchive in;
    explicit Reader(FILE* f) : in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f)) {}
    void Load(Id& id,bool raw) {
        if (raw) type->mSerLoad(&in,&id,1,nullptr);
        else in.Read(type,&id,nullptr);
    }
};
} // namespace prefetchtest
#include "resourceid_script.inc"
int main(int argc,char** argv) {
    prefetchtest::Run(argc>1 ? std::atoi(argv[1]) : 512,"resourceid_port.tmp");
}
