#include "skirmishenum_fixture.h"
#include "../src/moho/SkirmishEnums.h"
#include "gpg/Archive.h"

namespace skirmishenum {
using namespace Moho;
using namespace gpg;
static RType* types[13];

struct Native {
    static void Setup() {
        SKIRMISH_RegisterEnums();
        SKIRMISH_RegisterEnums();
        RType* all[]{
            RTYPE_Of<ESkirmishConditionType>(),
            RTYPE_Of<ESkirmishBuildRelativeType>(),
            RTYPE_Of<ESkirmishBuildLocationType>(),
            RTYPE_Of<ESkirmishResourceType>(),
            RTYPE_Of<ESkirmishEventType>(),
            RTYPE_Of<ESKirmishEventRepeatType>(),
            RTYPE_Of<ESkirmishResponseType>(),
            RTYPE_Of<ESkirmishResponseScope>(),
            RTYPE_Of<ESkirmishPlatoonTaskType>(),
            RTYPE_Of<ESkirmishOperatorType>(),
            RTYPE_Of<ESkirmishDistressType>(),
            RTYPE_Of<ESkirmishThreatCheckType>(),
            RTYPE_Of<ESkirmishTargPref>()
        };
        for (U i=0;i<13;++i) {
            types[i]=all[i];
            auto* t=static_cast<REnumType*>(types[i]);
            Check(t && t->IsEnumType()==t && !t->mSerLoad && !t->mSerSave);
            Describe(i,t->GetName(),t->mPrefix,t->mSize,t->mVersion);
            for (auto& item:t->mEnums) Token(i,item.mName,item.mValue);
        }
        SER_RunHelpers();
        for (auto* t:types) Check(t->mSerLoad && t->mSerSave);
    }
    static void Finish() {}
    static std::string Task(int i) { return SkirmishTaskName(ESkirmishPlatoonTaskType(i)); }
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
                a.Write(types[i%13],&v,nullptr);
            }
        }
        std::rewind(f);
        BinaryReadArchive a(file);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(types[i%13],&v,nullptr);
            Check(v==values[i]);
        }
    }
};
} // namespace skirmishenum

int main(int argc,char** argv) {
    return skirmishenum::Run<skirmishenum::Native>(argc,argv,"skirmishenum64.tmp");
}
