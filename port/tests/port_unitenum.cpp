#include "../src/moho/UnitEnums.h"
#include "gpg/Archive.h"
#include "unitenum_fixture.h"

namespace unitenum {
using namespace Moho;
static gpg::RType* types[count];
static void Init() {
    UNIT_RegisterEnums();
    types[0]=gpg::RTYPE_Of<ERuleBPUnitCommandCaps>();
    types[1]=gpg::RTYPE_Of<EUnitState>();
    types[2]=gpg::RTYPE_Of<ERuleBPUnitMovementType>();
    types[3]=gpg::RTYPE_Of<ERuleBPUnitToggleCaps>();
    types[4]=gpg::RTYPE_Of<EFireState>();
    types[5]=gpg::RTYPE_Of<ERuleBPUnitBuildRestriction>();
    types[6]=gpg::RTYPE_Of<ERuleBPUnitExperienceType>();
    types[7]=gpg::RTYPE_Of<ERuleBPUnitCostFieldSize>();
    types[8]=gpg::RTYPE_Of<ERuleBPUnitUpgradeType>();
    for (U k=0;k<count;++k) {
        auto* type=static_cast<gpg::REnumType*>(types[k]);
        Check(type && type->IsEnumType()==type && !type->mSerLoad && !type->mSerSave);
        Type(k,type->GetName(),type->mPrefix,type->mSize,type->mVersion);
        for (auto& item:type->mEnums) Token(k,item.mValue,item.mName);
    }
    gpg::SER_RunHelpers();
    for (U k=0;k<count;++k) {
        Check(bool(types[k]->mSerLoad)==(k<stored));
        Check(bool(types[k]->mSerSave)==(k<stored));
    }
}
static void Finish() {}
static std::string Lexical(U k,int value) { return types[k]->GetLexical({&value,types[k]}); }
static bool Parse(U k,const std::string& text,int& out) {
    return types[k]->SetLexical({&out,types[k]},text.c_str());
}
static void Serialize(FILE* file,const std::vector<int>& sequence) {
    auto shared=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
    {
        gpg::BinaryWriteArchive a(shared);
        for (U i=0;i<sequence.size();++i) {
            int value=sequence[i];
            a.Write(types[i%stored],&value,nullptr);
        }
    }
    std::rewind(file);
    gpg::BinaryReadArchive a(shared);
    for (U i=0;i<sequence.size();++i) {
        int value=0;
        a.Read(types[i%stored],&value,nullptr);
        Check(value==sequence[i]);
    }
}
} // namespace unitenum

int main(int argc,char** argv) {
    return unitenum::Run(argc>1?unsigned(std::atoi(argv[1])):8192,"unitenum64.tmp");
}
