#pragma once
#include "fxbase_fixture.h"
#include "fxinstance_native.h"
#include "fxvectors_native.h"
#include "../src/moho/EffectBaseArchive.h"
#include "../src/moho/Unit.h"

namespace fxbase {
using namespace gpg;
using namespace Moho;

struct Scene : fxinstance::Script {
    Unit unit;
    Entity plain;
    Entity* Parent(U id) { return id==1?&unit:id==2?&plain:nullptr; }
    void Begin(BinaryReadArchive& a) {
        Bind(a);
        a.PreRegister(REF_MakeDynamic(&unit));
        a.PreRegister(REF_MakeDynamic(&plain));
    }
    void Begin(BinaryWriteArchive& a) {
        Bind(a);
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        a.PreRegisterOwned(REF_MakeDynamic(&plain));
    }
    void SetLink(SEntAttachInfo& info,Record d) {
        info.mParent.Set(Parent(d.Parent()));
        info.mParentBone=d.ParentBone();
        info.mBone=d.Bone();
        d.Fill(&info.mOffset,7);
    }
    void CheckLink(const SEntAttachInfo& info,Record d) {
        Check(info.mParent.Get()==Parent(d.Parent()));
        Check(info.mParentBone==d.ParentBone() && info.mBone==d.Bone());
        d.Verify(&info.mOffset,7);
    }
    void SetBase(CEffectImpl& effect,Record d) {
        effect.mOwner=d.Managed()?&manager:nullptr;
        effect.mArmy=d.Army();
        fxvectors::Assign(effect.mParameters,effect.mTextures,{d.i});
        SetLink(effect.mSource,d);
        effect.mAttached=d.Attached();
        d.Fill(&effect.mMatrix,16);
    }
    void CheckBase(CEffectImpl& effect,Record d) {
        CheckTable(effect,d.i,d.Scripted());
        Check(effect.mOwner==(d.Managed()?&manager:nullptr) && effect.mArmy==d.Army());
        fxvectors::Verify(effect.mParameters,effect.mTextures,{d.i});
        CheckLink(effect.mSource,d);
        Check(effect.mAttached==d.Attached());
        d.Verify(&effect.mMatrix,16);
    }
};
} // namespace fxbase
