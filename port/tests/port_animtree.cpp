#include "../src/moho/AnimTreeBlueprint.h"
#include "anim_native.h"
#include "animtree_fixture.h"

namespace animtest {
struct Driver : Fixture {
    Spec rules;
    std::unique_ptr<RAnimTreeBlueprint> tree;
    void Metadata() {
        Enum<EAnimNodeTypes>();
        Fixture::Metadata<RAnimTreeBlueprintNodeData>();
        Fixture::Metadata<RAnimTreeBlueprintTransitions>();
        Fixture::Metadata<RAnimTreeBlueprintState>();
        Fixture::Metadata<RAnimTreeBlueprint>();
        RAnimTreeBlueprintTransitions transition;
        Check(transition.mEventName.empty() && transition.mTargetStateID==-1);
        RAnimTreeBlueprintState state;
        Check(state.mStateName.empty() && state.mStateID==-1 && state.mParentID==-1 && state.mTransitions.empty());
        auto& data=state.mNodeData;
        Check(!data.mLooping && !data.mScaleByMovementSpeed && !data.mPlaybackWithMovementDir &&
              !data.mRandomStartFrame && !data.mStartAtFrame && state.mNodeType==EANT_BasicAnim);
    }
    void Make(const std::string& name) {
        tree=std::make_unique<RAnimTreeBlueprint>(name,&rules);
        Check(tree->mAnimTreeStates.empty() && tree->mStartStateID==-1);
    }
    void Apply() { Load(*tree); }
    void Drop(bool) { tree.reset(); }
};

struct Rules : Spec {
    RAnimTreeBlueprint* tree=nullptr;
    int finds=0;
    std::string lookup;
    RAnimTreeBlueprint* FindAnimTree(const RResId& id) override {
        ++finds;
        lookup=id.mName;
        return tree;
    }
    bool ResolveName(std::string&) override { std::abort(); }
};
struct Ser {
    Rules rules;
    std::vector<RAnimTreeBlueprint*> trees;
    void Helpers() {
        gpg::RTYPE_Register(&typeid(Rules),gpg::RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        auto* t=gpg::RTYPE_Of<RAnimTreeBlueprint>();
        Check(t && t->mSerSaveConstructArgs && t->mSerLoadConstruct && t->mFuncs[2]);
    }
    void Save(FILE* file,int n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        out.PreRegisterOwned(gpg::REF_MakeDynamic<RRuleGameRules>(&rules));
        for (int i=0;i<n;++i) {
            auto* tree=new RAnimTreeBlueprint(ArchiveName(i,false),&rules);
            trees.push_back(tree);
            for (int j=0;j<2;++j)
                out.WritePointer(tree->GetDerivedObjectRef(),gpg::kTrackUnowned,nullptr);
        }
    }
    void Load(FILE* file,int n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        in.PreRegister(gpg::REF_MakeDynamic<RRuleGameRules>(&rules));
        for (int i=0;i<n;++i) {
            rules.tree=i%3 ? trees[i] : nullptr;
            for (int j=0;j<2;++j) {
                auto* info=in.ReadPointer(nullptr);
                Check(info->mObj==rules.tree && info->mType==gpg::RTYPE_Of<RAnimTreeBlueprint>() &&
                      info->mState==gpg::kTrackOwned);
            }
            Check(rules.finds==i+1);
            std::printf("%d %s\n",rules.finds,rules.lookup.c_str());
        }
    }
    void Drop() {
        for (auto* p:trees) gpg::REF_Make(p).Delete();
        Check(!RBlueprint::InstanceCount());
    }
};
} // namespace animtest

int main(int argc,char** argv) {
    Moho::ANIMTREE_RegisterReflection();
    gpg::SER_RunHelpers();
    int result=animtest::Trees<animtest::Driver>(argc,argv);
    if (argc<=1 || std::string(argv[1])!="--input")
        result=animtest::Archives<animtest::Ser>(argc>1 ? std::atoi(argv[1]) : 128,"animtree64.tmp");
    return result;
}
