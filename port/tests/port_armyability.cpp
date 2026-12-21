#include "../src/moho/ArmyAbilityInfo.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "gpg/RFastVectorType.h"
#include "blueprint_types.h"
#include "armyability_fixture.h"
extern "C" {
#include <lua.h>
}

namespace armyability {
using namespace Moho;
using namespace gpg;
using Abilities=managed_fastvector<ArmyAbilityInfo>;
using List=managed_fastvector_n<ArmyAbilityInfo,1>;
static RType *infoType,*vectorType;
static const RIndexed* indexed;
static void Trace(const ArmyAbilityInfo& a) {
    Show(a.mEnabled,a.mActivated,a.mState,a.mActivationTick,a.mCooldownTick,a.mRemainingUses,a.mMaxUses,a.mName.c_str());
}
static void CheckDefaults(const ArmyAbilityInfo& a) {
    Check(!a.mBlueprint && a.mActivationTick==-1 && a.mCooldownTick==-1 && !a.mState && !a.mActivated &&
          !a.mEnabled && a.mName.empty() && a.mRemainingUses==-1 && a.mMaxUses==-1);
}

struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RAbilityBlueprint bp{"test",this};
    ArmyAbilityInfo source;
    List items;
    static void Init() {
        ARMY_RegisterAbilityInfo();
        SER_RunHelpers();
        infoType=bptest::Describe<ArmyAbilityInfo>();
        vectorType=bptest::Describe<Abilities>();
        indexed=vectorType->IsIndexed();
        Check(indexed);
        auto construct=reinterpret_cast<RRef*(*)(RRef*,void*)>(infoType->mFuncs[3]);
        auto destroy=reinterpret_cast<void(*)(void*)>(infoType->mFuncs[5]);
        for (unsigned poison:{0xab,0x35}) {
            alignas(ArmyAbilityInfo) unsigned char tmp[sizeof(ArmyAbilityInfo)];
            std::memset(tmp,int(poison),sizeof tmp);
            RRef ref{};
            construct(&ref,tmp);
            Check(ref.mObj==tmp && ref.mType==infoType);
            CheckDefaults(*static_cast<ArmyAbilityInfo*>(ref.mObj));
            destroy(ref.mObj);
            construct(&ref,nullptr);
            Check(!ref.mObj && ref.mType==infoType);
            ref=infoType->NewRef();
            Check(ref.mObj && ref.mType==infoType);
            CheckDefaults(*static_cast<ArmyAbilityInfo*>(ref.mObj));
            ref.Delete();
            reinterpret_cast<void(*)(void*)>(infoType->mFuncs[2])(nullptr);
        }
    }
    static void Finish() { Check(!RBlueprint::InstanceCount()); }
    explicit Native(const Sample& s) {
        bp.mCommandType=EAbilityCommandType(s.i%3);
        bp.mActivationRetriggerDelay=s.i&1?0.f:.5f;
        bp.mCooldown=s.i&2?.25f:0.f;
        bp.mInitiallyEnabled=s.i&1;
        ScriptState vm;
        Check(!vm.Run(s.script,"@armyability"));
        lua_getglobal(vm.Get(),"x");
        LuaObject settings(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        source=ArmyAbilityInfo(bp,s.name,settings);
        Check(!lua_gettop(vm.Get()) && source.mBlueprint==&bp);
        auto r=REF_MakeDynamic(&source);
        Check(r.mObj==&source && r.mType==infoType);
    }
    void Timers(int tick) {
        STIAbilityInfo& a=source;
        for (int k=0;k<4;++k) {
            Trace(source);
            for (int dt:{-1,0,1,3,5,11}) std::printf("%d",a.CanActivate(tick+dt));
            if (k==1) a.StartCooldown(tick);
            else a.Activate(tick);
        }
    }
    void Dump(Abilities& v) {
        Check(indexed->GetCount(&v)==int(v.size()));
        std::printf("(%u %u %d)",unsigned(v.size()),unsigned(v.capacity()),v.IsInline());
        for (U i=0;i<v.size();++i) {
            auto ref=indexed->SubscriptIndex(&v,i);
            Check(ref.mObj==&v[i] && ref.mType==infoType && v[i].mBlueprint==&bp);
            Trace(v[i]);
        }
    }
    void Arrays(U trial) {
        indexed->SetCount(&items,trial%5);
        for (U k=0;k<items.size();++k) {
            CheckDefaults(items[k]);
            items[k]=source;
            items[k].mMaxUses=int(k);
        }
        List copy(items),other;
        other=items;
        indexed->SetCount(&other,unsigned(items.size())+6);
        other=copy;
        Dump(other);
        const U pos=trial%2 && !items.empty()?1:0;
        other.InsertRange(other.begin()+pos,&source,&source+1);
        Dump(other);
        other.InsertRange(other.end()-1,items.begin(),items.end());
        Dump(other);
        copy.InsertRange(copy.begin(),other.begin(),other.end());
        Dump(copy);
        items=copy;
        indexed->SetCount(&items,std::min(trial%7,unsigned(items.size())));
        Dump(items);
        bptest::Lexical(vectorType,&items);
        other.ResetStorage();
        Dump(other);
    }
    void Save(FILE* f) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        w.PreRegisterOwned(REF_MakeDynamic(&bp));
        w.Write(infoType,&source,nullptr);
        w.Write(vectorType,&items,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        r.PreRegister(REF_MakeDynamic(&bp));
        ArmyAbilityInfo dest;
        r.Read(infoType,&dest,nullptr);
        Check(dest.mBlueprint==&bp);
        Trace(dest);
        List loaded;
        indexed->SetCount(&loaded,3);
        r.Read(vectorType,&loaded,nullptr);
        Dump(loaded);
    }
};
} // namespace armyability

int main(int argc,char** argv) {
    return armyability::Cases<armyability::Native>(argc>1?std::atoi(argv[1]):242,"armyability64.tmp");
}
