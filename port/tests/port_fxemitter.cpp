#include "fxbase_native.h"
#include "fxemitter_fixture.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/EffectEmitterArchive.h"

namespace fxemitter {
using namespace gpg;
using namespace Moho;

struct Native : fxbase::Scene {
    RType* type;
    REmitterBlueprint first,second;
    REmitterBlueprint* blueprints[3]{nullptr,&first,&second};
    Native() {
        Unit::RegisterReflection();
        EFFECT_RegisterEmitterArchive();
        EFFECT_RegisterEmitterArchive();
        SER_RunHelpers();
        auto* kind=bptest::Describe<EmitterType>();
        Check(kind->IsEnumType() && kind->mSerLoad && kind->mSerSave);
        type=bptest::Describe<CEfxEmitter>();
        Check(type->mSerLoad && type->mSerSave);
        bptest::Constructors<CEfxEmitter>();
    }
    void Assign(CEfxEmitter& e,Data d) {
        SetBase(e,d);
        e.mType=EmitterType(d.Type());
        for (U j=0;j<e.mCurves.size();++j) {
            auto& curve=e.mCurves[j];
            d.Bounds(j).Fill(&curve,4);
            curve.mKeys.resize(d.Count(j),Vector3{});
            d.Keys(j).Fill(curve.mKeys.begin(),3*d.Count(j));
        }
        e.mBlueprint=blueprints[d.Blueprint()];
        e.mEmission=d.Value(0);
        e.mPending=d.Pending();
        auto& particle=e.mParticle;
        d.Fill(&particle,28);
        if (d.Textured()) {
            particle.textures[0].reset(new CParticleTexture(d.Name().c_str()));
            particle.textures[2]=particle.textures[0];
        }
        particle.first=d.First();
        particle.second=d.Second();
        particle.blend=SWorldParticle::BlendMode(d.Blend());
        particle.z=SWorldParticle::ZMode(d.Z());
        particle.flags[0]=d.Flag0();
        particle.flags[1]=d.Flag1();
        e.mCurveMask=d.Mask();
        e.mHistoryLimit=d.Limit();
        e.mVisibility.firstTick=d.FirstTick();
        d.Fill(&e.mPosition,3);
        e.mPrepared=d.Prepared();
        e.mVisibility.visible=d.Visible();
    }
    void Verify(CEfxEmitter& e,Data d) {
        CheckBase(e,d);
        Check(int(e.mType)==d.Type());
        for (U j=0;j<e.mCurves.size();++j) {
            auto& curve=e.mCurves[j];
            d.Bounds(j).Verify(&curve,4);
            Check(curve.mKeys.size()==d.Count(j));
            d.Keys(j).Verify(curve.mKeys.begin(),3*d.Count(j));
        }
        Check(e.mBlueprint==blueprints[d.Blueprint()] && e.mPending==d.Pending());
        Check(e.mEmission==d.Value(0));
        const auto& particle=e.mParticle;
        d.Verify(&particle,28);
        auto* texture=particle.textures[0].get();
        Check(!particle.textures[1] && particle.textures[2].get()==texture && bool(texture)==d.Textured());
        if (texture) Check(texture->mRefCount==2 && texture->GetName()==d.Name());
        Check(particle.first==d.First() && particle.second==d.Second());
        Check(int(particle.blend)==d.Blend() && int(particle.z)==d.Z());
        Check(particle.flags[0]==d.Flag0() && particle.flags[1]==d.Flag1());
        Check(e.mCurveMask==d.Mask() && e.mHistoryLimit==d.Limit() && e.mVisibility.firstTick==d.FirstTick());
        d.Verify(&e.mPosition,3);
        Check(e.mPrepared==d.Prepared() && e.mVisibility.visible==d.Visible());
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
            effect=std::make_unique<CEfxEmitter>();
            auto& t=static_cast<CEfxEmitter&>(*effect);
            bptest::CheckObject(&t,type);
            Check(!t.mBlueprint && !t.mPending && !t.mEmission && !t.mCurveMask && !t.mHistoryLimit);
            Check(!t.mVisibility.firstTick && !t.mVisibility.visible && !t.mPrepared && int(t.mType)==0);
            Check(t.mParticle.scale==.07f && t.mParticle.second==-1 && int(t.mParticle.blend)==3);
            Check(t.mParticle.parameters[5]==1 && t.mParticle.parameters[6]==1);
            if (d.Scripted()) Attach(t,read?0:d.i);
            Assign(t,read?Data(d.i+13):d);
        }
        if (d.Owned()) archive_fields::TransferOwned(a,effect);
        else if constexpr (read) type->mSerLoad(&a,effect.get(),0,nullptr);
        else type->mSerSave(&a,effect.get(),0,nullptr);
        auto& t=dynamic_cast<CEfxEmitter&>(*effect);
        if (read) Verify(t,d);
        archive_fields::Field(a,t.mType);
        archive_fields::Field(a,t.mParticle);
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
} // namespace fxemitter
int main(int argc,char** argv) {
    return anires::Run<fxemitter::Native>(argc>1?std::atoi(argv[1]):512,"fxemitter64.tmp");
}
