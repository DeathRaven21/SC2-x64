#include "customaienum_fixture.h"
#include "../src/moho/CustomAIEnums.h"
#include "gpg/RType.h"

namespace customaienum {
using namespace Moho;
using namespace gpg;
static RType* types[2];

struct Native {
    static void Setup() {
        UICustomAI::RegisterEnums();
        UICustomAI::RegisterEnums();
        types[0]=RTYPE_Of<ECustomAIType>();
        types[1]=RTYPE_Of<ECustomAIDiff>();
        for (U i=0;i<2;++i) {
            auto* t=static_cast<REnumType*>(types[i]);
            Check(t && t->IsEnumType()==t && !t->mSerLoad && !t->mSerSave);
            Describe(i,t->GetName(),t->mPrefix,t->mSize,t->mVersion);
            for (const auto& item:t->mEnums) Token(i,item.mName,item.mValue);
        }
    }
    static void Finish() {}
    static void Reference(U i) {
        auto value=ECustomAIType(i);
        auto* p=i%3?&value:nullptr;
        RRef ref=REF_Make(p);
        Check(ref.mType==types[0] && ref.mObj==p);
    }
    static std::string Difficulty(int i) { return UICustomAI::DifficultyName(ECustomAIDiff(i)); }
    static bool Parse(U k,const std::string& text,int& result) {
        return types[k]->SetLexical({&result,types[k]},text.c_str());
    }
    static std::string Lexical(U k,int value) {
        return types[k]->GetLexical({&value,types[k]});
    }
};
} // namespace customaienum

int main(int argc,char** argv) { return customaienum::Run<customaienum::Native>(argc,argv); }