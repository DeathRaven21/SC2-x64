#include "../src/moho/AbilityEnums.h"
#include "gpg/RType.h"
#include "abilityenum_fixture.h"

namespace abilityenum {
using namespace Moho;
static gpg::RType* types[4];
static void Init() {
    ABILITY_RegisterEnums();
    types[0]=gpg::RTYPE_Of<EAbilityCommandType>();
    types[1]=gpg::RTYPE_Of<EAbilityActivateConditionType>();
    types[2]=gpg::RTYPE_Of<EAbilityUICommandTargetType>();
    types[3]=gpg::RTYPE_Of<EAbilityWeaponToggleType>();
    for (unsigned k=0;k<4;++k) {
        auto* type=static_cast<gpg::REnumType*>(types[k]);
        Check(type && type->IsEnumType()==type && !type->mPrefix);
        std::printf("%s %d %d",type->GetName(),type->mSize,type->mVersion);
        for (auto& item:type->mEnums) {
            std::printf(" %d=%s",item.mValue,item.mName);
            tokens[k].push_back({item.mValue,item.mName});
        }
        std::putchar('\n');
    }
}
static void Finish() {}
static std::string Lexical(unsigned k,int value) {
    return types[k]->GetLexical({&value,types[k]});
}
static bool Parse(unsigned k,const std::string& text,int& value) {
    return types[k]->SetLexical({&value,types[k]},text.c_str());
}
} // namespace abilityenum

int main(int argc,char** argv) {
    return abilityenum::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
