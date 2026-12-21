#include "simenum_fixture.h"
#include "../src/moho/SimulationEnums.h"
#include "gpg/Archive.h"

namespace simenum {
using namespace Moho;
using namespace gpg;
static RType* types[10];

struct Native {
    static void Setup() {
        SIM_RegisterEnums();
        SIM_RegisterEnums();
        RType* all[]{
            RTYPE_Of<EAlliance>(),
            RTYPE_Of<EImpactType>(),
            RTYPE_Of<ECollisionTestType>(),
            RTYPE_Of<EVisibilityMode>(),
            RTYPE_Of<ESiloType>(),
            RTYPE_Of<EIntel>(),
            RTYPE_Of<EThreatType>(),
            RTYPE_Of<EPathMoveType>(),
            RTYPE_Of<EAbilityStateType>(),
            RTYPE_Of<ELayer>()
        };
        for (U i=0;i<10;++i) {
            types[i]=all[i];
            auto* t=static_cast<REnumType*>(types[i]);
            Check(t && t->IsEnumType()==t && !t->mSerLoad && !t->mSerSave);
            Describe(i,t->GetName(),t->mPrefix,t->mSize,t->mVersion);
            for (auto& item:t->mEnums) Token(i,item.mName,item.mValue);
        }
        SER_RunHelpers();
        for (auto* t:types) Check(t->mSerLoad && t->mSerSave);
        Check(!*LayerName(LAYER_All) && !*LayerName(ELayer(-1)));
    }
    static void Finish() {}
    static const char* Move(int type) { return PathMoveTypeName(EPathMoveType(type)); }
    static const char* Layer(int layer) { return LayerName(ELayer(layer)); }
    static int ParseLayer(const char* name) { return Moho::ParseLayer(name); }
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
                a.Write(types[i%10],&v,nullptr);
            }
        }
        std::rewind(f);
        BinaryReadArchive a(file);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(types[i%10],&v,nullptr);
            Check(v==values[i]);
        }
    }
};
} // namespace simenum

int main(int argc,char** argv) {
    return simenum::Run<simenum::Native>(argc,argv,"simenum64.tmp");
}
