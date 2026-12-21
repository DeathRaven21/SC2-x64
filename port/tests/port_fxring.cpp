#include "fxbase_native.h"
#include "fxring_fixture.h"
#include "../src/moho/EffectBeamArchive.h"
#include "../src/moho/EffectEmitterArchive.h"
#include "../src/moho/EffectTrailArchive.h"
#include "../src/moho/Sim.h"

namespace fxring {
using namespace Moho;
using namespace gpg;

struct Native : fxbase::Scene {
    Sim sim;
    Native() {
        Unit::RegisterReflection();
        EFFECT_RegisterBeamArchive();
        EFFECT_RegisterEmitterArchive();
        EFFECT_RegisterTrailArchive();
        SER_RunHelpers();
    }
    void Insert(CEffectManagerImpl& m,CEffectInstance& end,Record r,U j,CParticleTexture*& texture) {
        auto data=r.Row(j);
        if (!texture) texture=new CParticleTexture(r.Name().c_str());
        std::unique_ptr<CEffectImpl> item;
        switch (r.Type(j)) {
        case Beam: {
            auto b=std::make_unique<CEfxBeam>();
            SetLink(b->mTarget,{data.i+3});
            data.Fill(&b->mBeam,44);
            b->mBeam.textures[0].reset(texture);
            item=std::move(b);
            break;
        }
        case Trail: {
            auto t=std::make_unique<CEfxTrailEmitter>();
            t->mPending=int(data.i);
            data.Fill(&t->mDirection,3);
            t->mHasDirection=true;
            item=std::move(t);
            break;
        }
        case Emitter: {
            auto e=std::make_unique<CEfxEmitter>();
            for (auto& curve:e->mCurves) data.Fill(&curve,4);
            e->mPending=int(data.i);
            data.Fill(&e->mParticle,28);
            e->mParticle.textures[2].reset(texture);
            data.Fill(&e->mPosition,3);
            item=std::move(e);
            break;
        }
        }
        item->mOwner=&m;
        item->mArmy=data.Army();
        SetLink(item->mSource,data);
        item->mAttached=data.Attached();
        data.Fill(&item->mMatrix,16);
        item->mTextures.resize(1);
        item->mTextures[0].reset(texture);
        item->MoveToTailOf(&end);
        if (r.Expired(j)) m.Destroy(*item);
        item.release();
    }
    void Verify(CEffectManagerImpl& m,Record r) {
        Check(&m.GetSim()==&sim);
        CParticleTexture* textures[2]{};
        U j=0;
        m.ForEachEffect([&](CEffectInstance& effect) {
            while (j<r.Count() && r.Expired(j)) ++j;
            Check(j<r.Count());
            auto data=r.Row(j);
            auto& base=dynamic_cast<CEffectImpl&>(effect);
            Check(base.mOwner==&m && base.mArmy==data.Army() && base.mTextures.size()==1);
            CheckLink(base.mSource,data);
            auto* tex=base.mTextures[0].get();
            auto group=r.Group(j);
            if (!textures[group]) textures[group]=tex;
            Check(tex && textures[group]==tex && tex->GetName()==r.Name());
            Check(tex->mRefCount==int(r.Uses(group)));
            switch (r.Type(j)) {
            case Beam: {
                auto& b=dynamic_cast<CEfxBeam&>(effect);
                Check(b.mBeam.textures[0].get()==tex);
                CheckLink(b.mTarget,{data.i+3});
                break;
            }
            case Trail: {
                auto& t=dynamic_cast<CEfxTrailEmitter&>(effect);
                Check(t.mPending==int(data.i) && t.mHasDirection);
                data.Verify(&t.mDirection,3);
                break;
            }
            case Emitter: {
                auto& e=dynamic_cast<CEfxEmitter&>(effect);
                Check(e.mPending==int(data.i) && e.mParticle.textures[2].get()==tex);
                data.Verify(&e.mPosition,3);
                break;
            }
            }
            ++j;
        });
        for (;j<r.Count();++j) Check(r.Expired(j));
        Check(!textures[0] || textures[0]!=textures[1]);
    }
    template<class A> void Transfer(A& a,Record r) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Kore::LuaArchive session(a,L);
        Begin(a);
        auto count=CScriptObject::InstanceCount();
        std::unique_ptr<IEffectManager> m;
        if constexpr (read) a.PreRegister(REF_MakeDynamic(&sim));
        else {
            a.PreRegisterOwned(REF_MakeDynamic(&sim));
            auto source=std::make_unique<CEffectManagerImpl>(sim);
            // Use a temporary beam as the insertion point for detached
            // archive objects. Unlink it before the manager is written.
            std::unique_ptr<CEffectInstance> end(source->CreateBeam(nullptr,-1));
            CParticleTexture* textures[2]{};
            for (U j=0;j<r.Count();++j) Insert(*source,*end,r,j,textures[r.Group(j)]);
            m=std::move(source);
        }
        archive_fields::TransferOwned(a,m);
        if (read) Verify(dynamic_cast<CEffectManagerImpl&>(*m),r);
        m.reset();
        Check(CScriptObject::InstanceCount()==count);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
        }
    }
};
} // namespace fxring
int main(int argc,char** argv) {
    return anires::Run<fxring::Native>(argc>1?std::atoi(argv[1]):512,"fxring64.tmp");
}
