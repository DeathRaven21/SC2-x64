#include "fxbase_native.h"
#include "fxtrail_fixture.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/EffectTrailArchive.h"

namespace fxtrail {
using namespace gpg;
using namespace Moho;

struct Native : fxbase::Scene {
    RType* type;
    RTrailBlueprint first,second;
    RTrailBlueprint* blueprints[3]{nullptr,&first,&second};
    Native() {
        Unit::RegisterReflection();
        EFFECT_RegisterTrailArchive();
        EFFECT_RegisterTrailArchive();
        SER_RunHelpers();
        type=bptest::Describe<CEfxTrailEmitter>();
        Check(type->mSerLoad && type->mSerSave);
        bptest::Constructors<CEfxTrailEmitter>();
    }
    void Assign(CEfxTrailEmitter& t,Data d) {
        SetBase(t,d);
        t.mBlueprint=blueprints[d.Blueprint()];
        t.mPending=d.Pending();
        t.mAge=d.Value(0);
        t.mTime=d.Value(1);
        t.mDistance=d.Value(2);
        t.mVisibility.firstTick=d.FirstTick();
        d.Fill(&t.mDirection,3);
        t.mHasDirection=d.Direction();
        t.mVisibility.visible=d.Visible();
    }
    void Verify(CEfxTrailEmitter& t,Data d) {
        CheckBase(t,d);
        Check(t.mBlueprint==blueprints[d.Blueprint()] && t.mPending==d.Pending());
        Check(t.mAge==d.Value(0) && t.mTime==d.Value(1) && t.mDistance==d.Value(2));
        Check(t.mVisibility.firstTick==d.FirstTick());
        d.Verify(&t.mDirection,3);
        Check(t.mHasDirection==d.Direction() && t.mVisibility.visible==d.Visible());
    }
    template<class A> void Transfer(A& a,Data d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Kore::LuaArchive session(a,L);
        Begin(a);
        for (auto* bp:{&first,&second}) {
            if constexpr (read) a.PreRegister(REF_MakeDynamic(bp));
            else a.PreRegisterOwned(REF_MakeDynamic(bp));
        }
        std::unique_ptr<IEffect> effect;
        if (!read || !d.Owned()) {
            effect=std::make_unique<CEfxTrailEmitter>();
            auto& t=static_cast<CEfxTrailEmitter&>(*effect);
            bptest::CheckObject(&t,type);
            Check(!t.mBlueprint && !t.mPending && !t.mAge && !t.mTime && !t.mDistance);
            Check(!t.mVisibility.firstTick && !t.mVisibility.visible && !t.mHasDirection);
            if (d.Scripted()) Attach(t,read?0:d.i);
            Assign(t,read?Data(d.i+13):d);
        }
        if (d.Owned()) archive_fields::TransferOwned(a,effect);
        else if constexpr (read) type->mSerLoad(&a,effect.get(),0,nullptr);
        else type->mSerSave(&a,effect.get(),0,nullptr);
        auto& t=dynamic_cast<CEfxTrailEmitter&>(*effect);
        if (read) Verify(t,d);
        auto* bp=read?blueprints[(d.Blueprint()+1)%3]:t.mBlueprint;
        archive_fields::TransferUnowned(a,bp);
        Check(bp==blueprints[d.Blueprint()] && !lua_gettop(L));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,Data(i));
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,Data(i));
        }
    }
};
} // namespace fxtrail
int main(int argc,char** argv) {
    return anires::Run<fxtrail::Native>(argc>1?std::atoi(argv[1]):512,"fxtrail64.tmp");
}
