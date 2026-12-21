#include "abilityinfo_fixture.h"
#include "../src/moho/AbilityInfo.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/GameRules.h"

namespace abilityinfo {
using namespace Moho;
using namespace gpg;
static RType* type;
struct Rules : RRuleGameRules {
    int finds=0;
    RAbilityBlueprint* reply=nullptr;
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RAbilityBlueprint* FindAbility(const RResId& key) override {
        Check(key.mName=="ability/test");
        ++finds;
        return reply;
    }
    bool ResolveName(std::string&) override { std::abort(); }
};

static void TraceInfo(const STIAbilityInfo& p) {
    Show(p.mBlueprint!=nullptr,p.mActivationTick,p.mCooldownTick,p.mState,p.mEnabled,p.mActivated,p.mName);
}
struct Native {
    Rules rules;
    RAbilityBlueprint bp{"test",&rules};
    STIAbilityInfo source;
    RRef Root(U i) {
        return i&1 ? REF_MakeDynamic(&bp):RRef{&rules,RTYPE_Of<RRuleGameRules>()};
    }
    static void Setup() {
        ABILITYINFO_RegisterReflection();
        SER_RunHelpers();
        type=RTYPE_Of<STIAbilityInfo>();
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        Check(type && type->mSize==sizeof(STIAbilityInfo) && type->mSerLoad && type->mSerSave);
        for (auto* fn:type->mFuncs) Check(fn);
        std::printf("%s %d\n",type->GetName(),type->mVersion);
        STIAbilityInfo tmp;
        Check(!tmp.CanActivate(1));
        TraceInfo(tmp);
        struct Override : STIAbilityInfo {
            int seen=0;
            void SetState(EAbilityStateType s) override {
                Check(s==EAST_InCooldown && mCooldownTick==12);
                ++seen;
            }
        } special;
        special.StartCooldown(12);
        Check(special.seen==1);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!RBlueprint::InstanceCount()); }
    Native(const std::string& name,int command,float retrigger,float cooldown,bool enabled) {
        bp.mRules=&rules;
        bp.mResourceId.mName="ability/test";
        bp.mCommandType=EAbilityCommandType(command);
        bp.mActivationRetriggerDelay=retrigger;
        bp.mCooldown=cooldown;
        bp.mInitiallyEnabled=enabled;
        source=STIAbilityInfo(bp,name);
    }
    void Apply(U slot,U arg) {
        switch (slot) {
        case 0: source.SetEnabled(bool(arg)); break;
        case 1: source.SetState(EAbilityStateType(arg)); break;
        case 2: source.Activate(int(arg)); break;
        case 3: source.ResetTimers(); break;
        case 4: source.SetActivationTick(int(arg)); break;
        case 5: source.StartCooldown(int(arg)); break;
        }
    }
    bool CanActivate(int tick) { return source.CanActivate(tick); }
    void Trace() { TraceInfo(source); }
    void Copies() {
        auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(type->mFuncs[1]);
        auto construct=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
        auto constructCopy=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(type->mFuncs[4]);
        auto destroy=reinterpret_cast<void(*)(void*)>(type->mFuncs[5]);
        RRef ref=REF_MakeDynamic(&source);
        for (int mode=0;mode<4;++mode) {
            alignas(STIAbilityInfo) unsigned char place[sizeof(STIAbilityInfo)];
            RRef out;
            switch (mode) {
            case 0: out=type->NewRef(); break;
            case 1: Check(copy(&out,&ref)==&out); break;
            case 2: Check(construct(&out,place)==&out); break;
            case 3: Check(constructCopy(&out,place,&ref)==&out); break;
            }
            Check(out.mObj && out.mType==type && (mode<2 || out.mObj==place));
            auto* p=static_cast<STIAbilityInfo*>(out.mObj);
            if (mode&1) {
                Check(p->mBlueprint==&bp);
                TraceInfo(*p);
            } else Check(p->mActivationTick==-1 && p->mCooldownTick==-1 && !p->mState &&
                         !p->mEnabled && !p->mActivated && p->mName.empty() && !p->mBlueprint);
            if (mode<2) out.Delete();
            else destroy(p);
        }
        RRef out;
        construct(&out,nullptr);
        Check(!out.mObj && out.mType==type);
        constructCopy(&out,nullptr,&ref);
        Check(!out.mObj && out.mType==type);
    }
    void Save(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(Root(i));
        for (int j=0;j<3;++j) a.WritePointer(REF_MakeDynamic(i%5?&bp:nullptr),kTrackUnowned,nullptr);
        for (int j=0;j<2;++j) a.Write(RTYPE_Of<EAbilityStateType>(),&source.mState,nullptr);
        a.Write(type,&source,nullptr);
        for (int j=0;j<2;++j) type->mSerSave(&a,&source,0,nullptr);
    }
    void Load(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(Root(i));
        rules.reply=i%11?&bp:nullptr;
        for (int j=0;j<3;++j) Check(a.ReadPointer(nullptr)->mObj==(i%5?(i&1?&bp:rules.reply):nullptr));
        for (int j=0;j<2;++j) {
            EAbilityStateType state{};
            a.Read(RTYPE_Of<EAbilityStateType>(),&state,nullptr);
            Check(state==source.mState);
        }
        STIAbilityInfo object;
        a.Read(type,&object,nullptr);
        TraceInfo(object);
        for (int j=0;j<2;++j) type->mSerLoad(&a,&object,0,nullptr);
        TraceInfo(object);
        std::printf("%d ",rules.finds);
    }
};
} // namespace abilityinfo

int main(int argc,char** argv) {
    return abilityinfo::Run<abilityinfo::Native>(argc,argv,"abilityinfo64.tmp");
}
