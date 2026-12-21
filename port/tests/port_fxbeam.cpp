#include "fxbase_native.h"
#include "fxbeam_fixture.h"
#include "../src/moho/EffectBeamArchive.h"

namespace fxbeam {
using namespace gpg;
using namespace Moho;

struct Native : fxbase::Scene {
    RType* type;
    Native() {
        Unit::RegisterReflection();
        EFFECT_RegisterBeamArchive();
        EFFECT_RegisterBeamArchive();
        SER_RunHelpers();
        type=bptest::Describe<CEfxBeam>();
        Check(type->mSerLoad && type->mSerSave);
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        RRef ref{};
        alignas(CEfxBeam) unsigned char buffer[sizeof(CEfxBeam)];
        reinterpret_cast<Place>(type->mFuncs[3])(&ref,buffer);
        Check(ref.mObj==buffer && ref.mType==type);
        Defaults(*static_cast<CEfxBeam*>(ref.mObj));
        reinterpret_cast<Destroy>(type->mFuncs[5])(buffer);
        ref=type->NewRef();
        Check(ref.mObj && ref.mType==type);
        Defaults(*static_cast<CEfxBeam*>(ref.mObj));
        ref.Delete();
    }
    static void Defaults(CEfxBeam& b) {
        // The beam keeps IEffect's script identity but has its own RTTI and fields.
        bptest::CheckObject(&b,RTYPE_Of<IEffect>());
        Check(REF_MakeDynamic<IEffect>(&b).mType==RTYPE_Of<CEfxBeam>());
        Check(!b.mBlend && !b.mVisibility.firstTick && !b.mVisibility.visible && b.mRefresh);
        Check(!b.mTarget.mParent.Get() && b.mTarget.mParentBone==-1 && b.mTarget.mBone==-1);
        for (const auto& poses:{b.mBeam.start,b.mBeam.end}) {
            for (U i=0;i<2;++i) {
                const float identity[]{1,0,0,0,0,0,0};
                Check(!std::memcmp(&poses[i],identity,sizeof(identity)));
            }
        }
    }
    void Assign(CEfxBeam& b,Data d) {
        SetBase(b,d);
        b.mBlend=d.Blend();
        b.mVisibility.firstTick=d.FirstTick();
        SetLink(b.mTarget,{d.i+1});
        d.Fill(&b.mBeam,44);
        if (d.Textured()) {
            b.mBeam.textures[0].reset(new CParticleTexture(d.Name().c_str()));
            b.mBeam.textures[1]=b.mBeam.textures[0];
        }
        d.Fill(b.mBeam.textureParameters,2);
        b.mBeam.textureRepeat=10;
        b.mBeam.blend=SWorldBeam::BlendMode(d.WorldBlend());
        b.mBeam.separateEnd=d.Separate();
        b.mVisibility.visible=d.Visible();
        b.mRefresh=d.Refresh();
    }
    void Verify(CEfxBeam& b,Data d) {
        CheckBase(b,d);
        Check(b.mBlend==d.Blend() && b.mVisibility.firstTick==d.FirstTick());
        CheckLink(b.mTarget,{d.i+1});
        d.Verify(&b.mBeam,44);
        auto* tex=b.mBeam.textures[0].get();
        Check(bool(tex)==d.Textured() && tex==b.mBeam.textures[1].get());
        if (tex) Check(tex->mRefCount==2 && tex->GetName()==d.Name());
        d.Verify(b.mBeam.textureParameters,2);
        Check(b.mBeam.textureRepeat==(d.Owned()?0:-10));
        Check(int(b.mBeam.blend)==d.WorldBlend() && b.mBeam.separateEnd==d.Separate());
        Check(b.mVisibility.visible==d.Visible() && b.mRefresh==d.Refresh());
    }
    template<class A> void Transfer(A& a,Data d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Kore::LuaArchive session(a,L);
        Begin(a);
        std::unique_ptr<IEffect> effect;
        if (!read || !d.Owned()) {
            effect=std::make_unique<CEfxBeam>();
            auto& b=static_cast<CEfxBeam&>(*effect);
            Defaults(b);
            if (d.Scripted()) Attach(b,read?0:d.i);
            if (read) {
                if (d.i%4) SetBase(b,{d.i+13});
                SetLink(b.mTarget,{d.i+2});
                b.mBeam.textureRepeat=-10;
            } else Assign(b,d);
        }
        if (d.Owned()) archive_fields::TransferOwned(a,effect);
        else if constexpr (read) type->mSerLoad(&a,effect.get(),0,nullptr);
        else type->mSerSave(&a,effect.get(),0,nullptr);
        auto& b=dynamic_cast<CEfxBeam&>(*effect);
        if (read) Verify(b,d);
        archive_fields::Field(a,static_cast<CEffectImpl&>(b));
        archive_fields::Field(a,b.mTarget);
        archive_fields::Field(a,b.mBeam);
        if (read) Verify(b,d);
        Check(!lua_gettop(L));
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
} // namespace fxbeam
int main(int argc,char** argv) {
    return anires::Run<fxbeam::Native>(argc>1?std::atoi(argv[1]):512,"fxbeam64.tmp");
}
