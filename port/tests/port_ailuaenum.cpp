#include "ailuaenum_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiLuaEnums.h"
#include "../src/moho/AiNavigatorEnums.h"
#include "gpg/Archive.h"

namespace aienum {
using namespace Moho;
using namespace gpg;
struct Native {
    inline static RType* type[count]{};
    template<class T> static void Describe(U i) {
        auto* t=static_cast<REnumType*>(bptest::Describe<T>());
        type[i]=t;
        Check(t->IsEnumType()==t && (t->mSerSave!=nullptr)==(i!=4));
        T value{};
        auto ref=REF_MakeDynamic(&value);
        Check(ref.mObj==&value && ref.mType==t);
        ref=REF_MakeDynamic<T>(nullptr);
        Check(!ref.mObj && ref.mType==t);
        Prefix(i,t->mPrefix);
        for (auto& e:t->mEnums) Token(i,e.mValue,e.mName);
    }
    static void Setup() {
        AI_LUA_RegisterEnums();
        AI_LUA_RegisterEnums();
        NAVIGATOR_RegisterEnums();
        NAVIGATOR_RegisterEnums();
        SER_RunHelpers();
        Describe<ETriggerOperator>(0);
        Describe<EEconResource>(1);
        Describe<ESquadClass>(2);
        Describe<EAlliance>(3);
        Describe<ECompareType>(4);
        Describe<ESkirmishTargPref>(5);
        Describe<ESkirmishResourceType>(6);
        Describe<EThreatType>(7);
        Describe<EAiNavigatorStatus>(8);
        Describe<EAiNavigatorEvent>(9);
    }
    static void Finish() {}
    static bool Parse(U k,const std::string& text,int& value) {
        return type[k]->SetLexical({&value,type[k]},text.c_str());
    }
    static std::string Lexical(U k,int value) {
        return type[k]->GetLexical({&value,type[k]});
    }
    static void Archives(FILE* file,std::vector<int>& values) {
        auto f=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        {
            BinaryWriteArchive a(f);
            for (U i=0;i<values.size();++i) a.Write(type[SlotFor(i)],&values[i],nullptr);
        }
        std::rewind(file);
        BinaryReadArchive a(f);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(type[SlotFor(i)],&v,nullptr);
            Check(v==values[i]);
        }
    }
};
}
int main(int argc,char** argv) {
    return aienum::Run<aienum::Native>(argc,argv,"ailuaenum64.tmp");
}
