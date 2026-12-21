#include "stistates_fixture.h"
#include "../src/moho/STIStates.h"
#include "gpg/Archive.h"

namespace stistates {
using namespace Moho;
using namespace gpg;
static RType* types[5];
static RType* id;

struct Native {
    static void Setup() {
        STI_RegisterStates();
        STI_RegisterStates();
        id=RTYPE_Of<EntId>();
        Check(id && id->mSize==4 && !id->mSerLoad && !id->mSerSave);
        Describe(0,id->GetName(),nullptr,4,id->mVersion);
        RType* all[]{
            RTYPE_Of<EEntityState>(),RTYPE_Of<ESTITargetType>(),
            RTYPE_Of<EJobType>(),RTYPE_Of<EFireState>(),RTYPE_Of<EUnitState>()
        };
        for (U i=0;i<5;++i) {
            types[i]=all[i];
            auto* t=static_cast<REnumType*>(types[i]);
            Check(t && t->IsEnumType()==t && !t->mSerLoad && !t->mSerSave);
            Describe(i,t->GetName(),t->mPrefix,t->mSize,t->mVersion);
            for (auto& item:t->mEnums) Token(i,item.mName,item.mValue);
        }
        SER_RunHelpers();
        Check(id->mSerLoad && id->mSerSave);
        for (auto* t:types) Check(t->mSerLoad && t->mSerSave);
    }
    static void Finish() {}
    static bool Parse(U k,const std::string& text,int& result) {
        return types[k]->SetLexical({&result,types[k]},text.c_str());
    }
    static std::string Lexical(U k,int value) {
        return types[k]->GetLexical({&value,types[k]});
    }
    static void Serialize(FILE* f,const std::vector<int>& values) {
        auto file=std::shared_ptr<FILE>(f,[](FILE*){});
        {
            BinaryWriteArchive a(file);
            for (U i=0;i<values.size();++i) {
                int v=values[i];
                a.Write(types[i%5],&v,nullptr);
                EntId value{~U(v)};
                a.Write(id,&value,nullptr);
            }
        }
        std::rewind(f);
        BinaryReadArchive a(file);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(types[i%5],&v,nullptr);
            EntId value{};
            a.Read(id,&value,nullptr);
            Check(value.value==~U(v));
            Check(v==values[i]);
        }
    }
};
} // namespace stistates

int main(int argc,char** argv) {
    return stistates::Run<stistates::Native>(argc,argv,"stistates64.tmp");
}
