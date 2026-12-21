#include "blueprint_types.h"
#include "ruledigest_fixture.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "gpg/MD5.h"
#include <sstream>

namespace ruledigest {
using namespace Moho;
using bptest::Check;
struct Driver {
    ScriptState vm;
    RRuleGameRulesImpl rules{vm.Get()};
    static void Setup() {
        RULES_RegisterReflection();
        RULES_RegisterReflection();
        MESH_RegisterReflection();
        gpg::SER_RunHelpers();
        bptest::Describe<RRuleGameRulesImpl>();
        Check(!RRuleGameRules::InstanceCount());
    }
    Driver() {
        Check(RRuleGameRules::InstanceCount()==1);
        auto* base=static_cast<RRuleGameRules*>(&rules);
        auto ref=gpg::REF_MakeDynamic(base);
        Check(ref.mObj==&rules && ref.mType==gpg::RTYPE_Of<RRuleGameRulesImpl>());
        Check(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RRuleGameRules>()).mObj==base);
    }
    void Add(const Record& data) {
        auto bp=std::make_unique<RMeshBlueprint>(data.name,&rules);
        bp->mIconFadeInZoom=data.zoom;
        bp->mUniformScale=data.scale;
        bp->mSortOrder=data.sort;
        bp->mCastShadow=data.shadow;
        Check(bp->GetClass()==gpg::RTYPE_Of<RMeshBlueprint>());
        rules.mBlueprints.push_back(std::move(bp));
    }
    void Populate(unsigned map,unsigned n) {
        for (unsigned i=0;i<n;++i) {
            auto key=std::to_string(i);
            if (!map) rules.mUnits[key]=nullptr;
            else if (map==1) rules.mProjectiles[key]=nullptr;
            else if (map==2) rules.mProps[key]=nullptr;
            else rules.mMeshes[key]=nullptr;
        }
    }
    void Footprints(int n) {
        while (n--) rules.mFootprints.mFootprints.emplace_back();
    }
    std::string Checksum(std::string* text) {
        std::ostringstream out;
        gpg::MD5Context context;
        gpg::MD5Digest digest;
        context.Init();
        rules.UpdateDigest(context,text ? &out : nullptr);
        context.Final(digest.data());
        if (text) *text=out.str();
        return gpg::MD5Context::Hex(digest.data());
    }
    static void Finish() { Check(!RRuleGameRules::InstanceCount() && !RBlueprint::InstanceCount()); }
};
}
int main(int argc,char** argv) {
    return ruledigest::Run<ruledigest::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
