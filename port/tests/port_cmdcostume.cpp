#include "../src/moho/CommandCostume.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/CostumeBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "blueprint_types.h"
#include "cmdcostume_fixture.h"
#include <algorithm>

#include "../src/moho/AnimTree.h"
namespace cmdcostume {
using namespace Moho;
using namespace gpg;
using Task=CUnitCostumeTask;
static RType* taskType;

static void Storage() {
    std::set<std::string> tree;
    for (auto key:{"e","a","b","j","k","h","g","d","c","f","i","a","h"})
        Show(tree.insert(key).second);
    Show(U(tree.size()));
    std::vector<U> dst;
    U sample[]{1,2,3,4,5,6};
    for (U n:{0,2,5}) {
        U words[]{1,2,3,4,5,6};
        Check(std::copy_backward(words,words+n,words+n+1)==words+1);
        for (U item:words) Show(item);
    }
    for (U n:{6,2,3}) dst.assign(sample,sample+n);
    dst.push_back(7);dst.insert(dst.begin()+1,8);
    for (U item:dst) Show(item);
    dst.clear();Check(dst.empty());
}
struct RefuseCopy {
    RefuseCopy()=default;
    RefuseCopy(const RefuseCopy&) { throw 1; }
    bool operator<(const RefuseCopy&) const { return false; }
};
struct Native : RRuleGameRules, CommandTaskActions {
    EntityCategory yes,no;
    REntityCostumeBlueprint first{"a",this},second{"b",this};
    REntityCostumeSetBlueprint set{"set",this},empty{"empty",this};
    RUnitBlueprint bp{"owner",this};
    CAnimTree animation;
    Sim sim;
    Unit unit{&sim};
    UnitCostumes manager{unit};
    std::unique_ptr<Task> task;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* s) const override { return Query(s)?yes:no; }
    REntityCostumeBlueprint* FindCostume(const RResId& id) override {
        int v=Costume(id.mName.c_str());
        return !v?nullptr:v==1?&first:&second;
    }
    REntityCostumeSetBlueprint* FindCostumeSet(const RResId& id) override {
        int v=Set(id.mName.c_str());
        return !v?nullptr:v==1?&set:&empty;
    }
    void RefreshCostume(Unit& u) override { Check(&u==&unit);Refresh(); }
    bool CostumeAnimation(CAnimTree& state,const char* name,int a,const char* b,int c) override {
        Check(&state==unit.mUnitAnimation);
        Animation(name,a,b,c);return true;
    }
    void AdjustDestination(Unit&,Vector3&,Rect2f&,bool,bool) override { std::abort(); }
    void SetWeaponTarget(UnitWeapon&,const SCommandTarget&) noexcept override { std::abort(); }
    void FireWeapon(UnitWeapon&) override { std::abort(); }
    static void Init() {
        COMMAND_RegisterCostumeTask();
        Storage();
        SER_RunHelpers();
        taskType=bptest::Describe<Task>();
        auto* layer=bptest::Describe<EUnitCostumeLayer>();
        Check(!layer->mSerSave && !layer->mSerLoad);
        EUnitCostumeLayer value=UCL_Default;
        auto ref=REF_Make(&value);
        Check(ref.mType==layer && layer->SetLexical(ref,"Dynamic") && value==UCL_Dynamic);
        Check(layer->SetLexical(ref,"Default") && value==UCL_Default);
        alignas(Task) unsigned char buf[sizeof(Task)];
        reinterpret_cast<RRef*(*)(RRef*,void*)>(taskType->mFuncs[3])(&ref,buf);
        Check(ref.mObj==buf && ref.mType==taskType);
        reinterpret_cast<void(*)(void*)>(taskType->mFuncs[5])(buf);
    }
    static void Finish() {
        Check(!TaskInstanceCount() && !CommandTaskInstanceCount());
        std::set<RefuseCopy> tree;
        RefuseCopy item;
        try { tree.insert(item);Check(false); }
        catch (int code) { Check(code==1 && tree.empty()); }
        std::vector<REntityCostumeBlueprint*> layer;
        try { layer.reserve(layer.max_size()+1);Check(false); }
        catch (const std::length_error&) { Check(layer.empty()); }
    }
    explicit Native(const Data& d) {
        yes.mSet.Add(37);bp.mBlueprintOrdinal=37;unit.mConstant.mBlueprint=&bp;
        sim.mRules=this;sim.mCommandActions=this;
        unit.mCostumes=d.controller?&manager:nullptr;
        unit.mUnitAnimation=d.animation?&animation:nullptr;
        first.mCostumeCategories={"Head","Shoulder ornament"};
        second.mCostumeCategories={"Cape"};
        if (d.mesh) first.mEntityMesh="mesh";
        second.mEntityMesh="body";
        set.mCostumes={{"Skin\\A",{"UNIT"},{"BLOCK"},{}},
                       {"Mesh_With_A_Long_ID",{"UNIT","ARMOR"},{},{}},
                       {"skin/a",{},{"ARMOR","UNIT"},{}},
                       {"missing",{},{},{}},
                       {"Skin/A",{"BLOCK"},{},{}}};
        manager.Initialize({"SET/test","EmptySet"},{"A","B","A"});
        Check(manager.mDefaultCategories.size()==2);
        manager.mCategories.insert("A");
        manager.Add(set,UCL_Dynamic);
        task.reset(CreateCostumeTask(d.target?&unit:nullptr,d.noVector?nullptr:&d.sets,
                                     EUnitCostumeLayer(d.layer),d.clear,d.refresh));
        Check(task->mSets==d.sets && !task->mUnit && !task->mSim);
        task->mResult=AIRESULT_Unknown;
    }
    U Id(REntityCostumeBlueprint* c) const {
        Check(!c || c==&first || c==&second);
        return c==&first?1:c==&second?2:0;
    }
    void Dump() {
        Show(manager.ActiveLayer());
        Show(Id(manager.MeshSource()));
        for (auto& layer:manager.mLayers) {
            Show(U(layer.size()));
            for (auto* c:layer) Show(Id(c));
        }
    }
    void Run(const Data& d) {
        Show(manager.CanUse(empty));Show(manager.CanUse(set));
        Show(manager.HasCategory("A"));Show(manager.HasCategory("B"));
        Check(task->Execute()==-1);
        Show(Id(manager.FindDefault("Head")));Show(Id(manager.FindDefault("Cape")));
        Dump();
        auto l=EUnitCostumeLayer(d.layer);
        Show(manager.Contains(&second,l));Show(manager.Remove(&second,l));
        manager.Remove(set,l);Dump();
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_Make(&unit));
        if (n%3) taskType->mSerSave(&a,task.get(),0,nullptr);
        else a.Write(taskType,task.get(),nullptr);
    }
    void Load(FILE* f,U n,const Data& d) {
        auto ref=taskType->NewRef();
        auto& t=*static_cast<Task*>(ref.mObj);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_Make(&unit));
        if (n%3) taskType->mSerLoad(&a,&t,0,nullptr);
        else a.Read(taskType,&t,nullptr);
        Check(t.mTarget==task->mTarget && t.mSets==d.sets && t.mLayer==UCL_Default);
        Check(t.mClear==d.clear && t.mRefresh==d.refresh);
        ref.Delete();
    }
};
} // namespace cmdcostume
int main(int argc,char** argv) {
    return cmdcostume::Cases<cmdcostume::Native>(argc,argv,"cmdcostume64.tmp");
}
