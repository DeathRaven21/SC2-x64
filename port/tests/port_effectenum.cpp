#include "blueprint_types.h"
#include "gpg/Archive.h"
#include "effectenum_fixture.h"
#include "../src/moho/EffectEnums.h"
#include <windows.h>

namespace effectenum {
using namespace Moho;
using namespace gpg;
struct Native {
    inline static REnumType* types[4]{};
    template<class T> static void Describe(U k) {
        auto* t=types[k]=static_cast<REnumType*>(bptest::Describe<T>());
        Check(t==t->IsEnumType() && !t->mSerSave && !t->mSerLoad);
        Prefix(k,t->mPrefix);
        for (auto& e:t->mEnums) Token(k,e.mValue,e.mName);
    }
    static void Setup() {
        EFFECT_RegisterEnums();
        EFFECT_RegisterEnums();
        SER_RunHelpers();
        Describe<EEmitterCurve>(0);
        Describe<EEmitterParam>(1);
        Describe<EBeamParam>(2);
        Describe<ETrailParam>(3);
    }
    static bool Lookup(U k,const std::string& text,int& result) {
        return types[k]->GetEnumValue(text.c_str(),&result);
    }
    static std::string Lexical(U k,int value) {
        return types[k]->GetLexical({&value,types[k]});
    }
    static void Finish() {}
};
}
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return effectenum::Cases<effectenum::Native>(argc,argv);
}
