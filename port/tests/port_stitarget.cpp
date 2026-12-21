#include "stitarget_fixture.h"
#include "../src/moho/STITarget.h"
#include "gpg/Archive.h"

namespace stitarget {
using namespace Moho;
using namespace gpg;
struct Native {
    RType *type,*tag;
    Native() {
        STITARGET_RegisterReflection();
        STITARGET_RegisterReflection();
        SER_RunHelpers();
        type=RTYPE_Of<SSTITarget>();
        tag=RTYPE_Of<ESTITargetType>();
        Check(type && type->mSerLoad && type->mSerSave && tag);
        std::printf("%s %u %u\n",type->GetName(),unsigned(type->mSize),unsigned(type->mVersion));
    }
    void Save(FILE* f,const std::vector<Record>& source) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        U i=0;
        for (auto& v:source) {
            SSTITarget target{ESTITargetType(v.type),{v.id},v.position};
            if (i++&1) type->mSerSave(&a,&target,0,nullptr);
            else a.Write(type,&target,nullptr);
            a.Write(tag,&target.mType,nullptr);
            a.WriteInt64(Bits(v));
        }
    }
    void Load(FILE* f,const std::vector<Record>& source) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        U i=0;
        for (auto& v:source) {
            SSTITarget out{ESTITargetType(-1),{0xfedcba98},{33,-88,11}};
            if (i++&1) type->mSerLoad(&a,&out,0,nullptr);
            else a.Read(type,&out,nullptr);
            ESTITargetType repeated{};
            a.Read(tag,&repeated,nullptr);
            long long bits=0;
            a.ReadInt64(&bits);
            Validate(v,{out.mType,out.mEntity.value,out.mPosition},repeated,bits);
        }
    }
};
} // namespace stitarget

int main(int argc,char** argv) { return stitarget::Run<stitarget::Native>(argc,argv,"stitarget64.tmp"); }
