#include "prefetch_native.h"
#include "../src/moho/PrefetchReflect.h"
#include "gpg/Archive.h"

namespace prefetchtest {
using Set=Moho::CPrefetchSet;
using Handle=Moho::PrefetchHandleBase;
using U=uint32_t;
static gpg::RType *kinds[3],*resources[2];
static const gpg::RIndexed* indexed;
static Requests host;
static void Setup() {
    Register();
    Moho::RegisterPrefetchReflection();
    Moho::RegisterPrefetchReflection();
    kinds[0]=gpg::RTYPE_Of<Set>();
    kinds[1]=gpg::RTYPE_Of<Set::Handles>();
    kinds[2]=gpg::RTYPE_Of<Handle>();
    resources[0]=gpg::RTYPE_Of<Moho::RD3DTextureResource>();
    resources[1]=gpg::RTYPE_Of<Moho::SBatchTextureData>();
    for (auto* type:kinds) std::printf("%s %d\n",type->GetName(),type->mVersion);
    Check(kinds[1]->mSize==sizeof(Set::Handles) && kinds[2]->mSize==sizeof(Handle));
    indexed=kinds[1]->IsIndexed();
    Check(indexed!=nullptr);
}
static void Finish() {}
struct Value {
    Set set;
    unsigned Size() { return indexed->GetCount(&set.mHandles); }
    void Resize(U count) { indexed->SetCount(&set.mHandles,count); }
    Handle* At(U j) {
        auto ref=indexed->SubscriptIndex(&set.mHandles,j);
        Check(ref.mType==kinds[2] && ref.mObj==&set.mHandles[j]);
        return static_cast<Handle*>(ref.mObj);
    }
    void Fill(U j,U index,const char* path) {
        auto* value=At(j);
        value->mData.reset();
        value->mData=host.Request(path,resources[index]);
    }
    void Describe() {
        std::string text=kinds[1]->GetLexical({&set.mHandles,kinds[1]});
        std::puts(text.substr(text.rfind(", size=")).c_str());
        auto copy=set.mHandles;
        Check(copy.size()==Size());
        for (U j=0;j<Size();++j) Check(copy[j].mData==At(j)->mData);
    }
    void Verify(U j,U index,const char* path) {
        auto* handle=At(j);
        Check(resources[index]==handle->GetType() && !std::strcmp(path,handle->GetName()));
    }
    void* Address(U mode) {
        if (mode==0) return &set;
        if (mode==1) return &set.mHandles;
        return At(0);
    }
};
struct Writer {
    gpg::BinaryWriteArchive out;
    explicit Writer(FILE* file) : out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file)) {}
    void Save(Value& value,U mode,bool raw) {
        auto* type=kinds[mode];
        auto* obj=value.Address(mode);
        if (raw) type->mSerSave(&out,obj,1,nullptr);
        else out.Write(type,obj,nullptr);
    }
};
struct Reader {
    gpg::BinaryReadArchive in;
    explicit Reader(FILE* file) : in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file)) {}
    void Load(Value& value,U mode,bool raw) {
        auto* type=kinds[mode];
        auto* obj=value.Address(mode);
        if (raw) type->mSerLoad(&in,obj,1,nullptr);
        else in.Read(type,obj,nullptr);
    }
};
} // namespace prefetchtest
#include "prefetchser_script.inc"
int main(int argc,char** argv) {
    Moho::PrefetchReadScope scope(prefetchtest::host);
    prefetchtest::Run(argc>1 ? std::atoi(argv[1]) : 512,"prefetchser_port.tmp");
}
