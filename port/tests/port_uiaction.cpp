#include "blueprint_types.h"
#include "gpg/Archive.h"
#include "uiaction_fixture.h"
#include "../src/moho/UIAction.h"

namespace uiaction {
using namespace Moho;
using namespace gpg;
struct Native {
    inline static REnumType* type=nullptr;
    static void Setup() {
        UI_RegisterActionType();
        UI_RegisterActionType();
        SER_RunHelpers();
        type=static_cast<REnumType*>(bptest::Describe<EUIActionType>());
        Check(type==type->IsEnumType() && !type->mSerSave && !type->mSerLoad);
        prefix=type->mPrefix;
        for (auto& e:type->mEnums) Token(e.mValue,e.mName);
    }
    static bool Lookup(const std::string& text,int& result) {
        return type->GetEnumValue(text.c_str(),&result);
    }
    static std::string Lexical(int value) { return type->GetLexical({&value,type}); }
    static Point Round(float x,float y) {
        auto p=RoundUIPoint({x,y});
        return {p.x,p.y};
    }
    static void Finish() {}
};
} // namespace uiaction
int main(int argc,char** argv) { return uiaction::Run<uiaction::Native>(argc,argv); }
