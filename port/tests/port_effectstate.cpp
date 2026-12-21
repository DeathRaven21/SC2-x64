#include "ai_brain_lua.h"
#include "effectstate_fixture.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/EffectLua.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/WorldParticles.h"
#include "../src/moho/EffectBlueprint.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"

namespace effectstate {
using namespace aibrain64;

struct Rules final : Catalog {
    REmitterBlueprint emitter;
    RBeamBlueprint beam;
    RTrailBlueprint trail;
    RTrailBlueprint* FindTrail(const std::string& name) override {
        if (name=="missing") return nullptr;
        Must(name=="trail");
        return &trail;
    }
    REmitterBlueprint* FindEmitter(const std::string& name) override {
        Must(name=="e");
        return &emitter;
    }
    RBeamBlueprint* FindBeam(const RResId& name) override {
        Must(name.mName=="beam");
        return &beam;
    }
    void Load(const Trial& t) {
        trail.mLifetime=t.params[3];
        trail.mTrailLength=t.params[4];
        trail.mSize=t.params[5];
        trail.mSortOrder=t.params[1];
        trail.mBlendMode=t.blend;
        trail.mLODCutoff=t.params[2];
        trail.mTextureRepeatRate=t.params[6];
        trail.mRepeatTexture=Name(t.seed);
        trail.mRampTexture=Name(t.seed+1);
        trail.mEmitIfVisible=t.flags[0];
        trail.mCatchupEmit=t.flags[1];
        auto& e=emitter;
        auto& b=beam;
        e.mTextureStripcount=b.mLength=t.params[0];
        e.mSortOrder=b.mUShift=t.params[1];
        e.mLODCutoff=b.mLODCutoff=t.params[2];
        e.mLifetime=b.mLifetime=t.params[3];
        e.mRepeattime=b.mVShift=t.params[4];
        e.mTextureFramecount=b.mThickness=t.params[5];
        b.mRepeatRate=t.params[6];
        e.mBlendmode=b.mBlendmode=t.blend;
        for (U i=0;i<4;++i) {
            b.mStartColor[i]=t.colors[i];
            b.mEndColor[i]=t.colors[4+i];
        }
        bool* values[]{&e.mLocalVelocity,&e.mLocalAcceleration,&e.mGravity,&e.mAlignRotation,
            &e.mAlignToBone,&e.mEmitIfVisible,&e.mCatchupEmit,&e.mCreateIfVisible,
            &e.mParticleResistance,&e.mFlat,&e.mInterpolateEmission,&e.mSnapToWaterline,&e.mOnlyEmitOnWater};
        for (unsigned i=0;i<13;++i) *values[i]=t.flags[i];
        e.mTexture=b.mTextureName=Name(t.seed);
        e.mRampTexture=Name(t.seed+1);
        e.mDistortionMapTexture=Name(t.seed+2);
        REmitterBlueprintCurve* curves[]{
            &e.mSizeCurve,&e.mXDirectionCurve,&e.mYDirectionCurve,&e.mZDirectionCurve,
            &e.mEmitRateCurve,&e.mLifetimeCurve,&e.mVelocityCurve,&e.mXAccelCurve,
            &e.mYAccelCurve,&e.mZAccelCurve,&e.mResistanceCurve,&e.mStartSizeCurve,
            &e.mEndSizeCurve,&e.mInitialRotationCurve,&e.mRotationRateCurve,&e.mFrameRateCurve,
            &e.mTextureSelectionCurve,&e.mXPosCurve,&e.mYPosCurve,&e.mZPosCurve,
            &e.mRampSelectionCurve,&e.mDistMapScaleCurve,&e.mDistMapBeginStrengthCurve,
            &e.mDistMapEndStrengthCurve,&e.mDistMapUShiftRateCurve,&e.mDistMapVShiftRateCurve,
            &e.mDistMapRotationRateCurve
        };
        for (unsigned i=0;i<27;++i) {
            curves[i]->mXRange=5.f;
            const U count=(i==0 || i==5) ? 3:1;
            curves[i]->mKeys.resize(count);
            for (U j=0;j<count;++j) {
                auto& k=curves[i]->mKeys[j];
                k.mX=1.25f*(j+1);k.mY=float(i+t.seed)-j;k.mZ=.125f*j;
            }
        }
    }
};

struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Entity a,b;
    Rules rules;
    CEffectManagerImpl manager{sim};
    CEffectImpl* item=nullptr;
    Native() {
        sim.mLua=L;
        sim.mRules=&rules;
        sim.mEffects=&manager;
        LuaInitGroups groups;
        EffectLuaBindings calls(groups,&sim);
        gpg::SER_RunHelpers();
        for (auto* f=groups.sim.First();f;f=f->Next())
            if (!std::strcmp(f->Category(),"IEffect"))
                std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Play(init);
        Must(a.CScriptObject::Attach(Global(L,"a")) && b.CScriptObject::Attach(Global(L,"b")));
        lua_settop(L,0);
    }
    void Start(const Trial& t) {
        rules.Load(t);
        a.mUnknown1A1=false;
        a.mPendingScale=t.kind==5 ? .5f*(t.seed%4+1):.5f;
        std::memcpy(&a.mVariable.mTransform28,t.poses[0],28);
        std::memcpy(&a.mPendingCoords,t.poses[1],28);
        std::memcpy(&b.mVariable.mTransform28,t.poses[2],28);
        std::memcpy(&b.mPendingCoords,t.poses[3],28);
    }
    void Play(const std::string& s) { Run(vm,s); }
    void Direct(bool isBeam) {
        Play(isBeam ? "assert(fx:SetBeamParam('ENDCOLOR_A',.375)==fx)"
                    : "assert(fx:SetEmitterParam('USE_GRAVITY',.625)==fx)");
        // Out-of-range and wrong-effect inputs can write outside the
        // original backing array or dereference a missing curve.
        Play("assert(select('#',fx:SetEmitterParam('LASTPARAM',.5))==0)");
        if (isBeam) Play("assert(select('#',fx:ResizeEmitterCurve('SIZE_CURVE',5))==0)");
    }
    void CheckCurveChange() {
        auto& emitter=static_cast<CEfxEmitter&>(*item);
        emitter.mPrepared=true;
        Play("assert(fx:ResizeEmitterCurve('EMITRATE_CURVE',6)==fx)");
        Show(emitter.mPrepared);
    }
    void Step(int tick,bool dead) {
        sim.mTick=tick;
        if (dead) a.mUnknown1A1=true;
        if (tick==2) rules.trail.mEmitIfVisible=false;
        manager.Update();
    }
    void Observe(const Trial& t,bool start) {
        if (start) {
            lua_getglobal(L,"fx");
            item=dynamic_cast<CEffectImpl*>(CScriptObject::Find(L,-1));
            lua_pop(L,1);
            Must(item && item->mOwner==&manager);
            Must(item->mParameters.size()==(t.kind==5?6:t.kind==4?21:26));
            Must(item->mTextures.size()==(t.kind>=4?2:3));
            if (t.kind==5) {
                const auto ref=item->GetDerivedObjectRef();
                Must(ref.mObj==item && ref.mType==item->GetClass());
                Texture(ref.mType->GetName());
            }
            Show(item->mArmy);
            Show(item->mAttached);
            Show(item->mSource.mParent.Get()==&a);
            Show(item->mSource.mParentBone);
            Fields(&item->mMatrix,16);
            for (U i=0;i<(t.kind>=4 ? 2u:3u);++i) {
                auto* texture=item->mTextures[i].get();
                Texture(texture?texture->GetName().c_str():"");
            }
        }
        if (t.kind==5) {
            auto& trail=dynamic_cast<CEfxTrailEmitter&>(*item);
            Fields(item->mParameters.begin(),6);
            Show(U(trail.mPending));
            Show(Bits(trail.mAge));Show(Bits(trail.mTime));Show(Bits(trail.mDistance));
            Show(trail.mHasDirection);
            if (trail.mHasDirection) Fields(&trail.mDirection,3);
            auto& list=SIM_Control(sim).mWorldParticles;
            Show(bool(list));
            if (!list) return;
            Show(U(list->trails.size()));
            for (const auto& v:list->trails) {
                Fields(&v,20);
                for (U j=0;j<2;++j) Show(v.textures[j].get()==item->mTextures[j].get());
                Show(U(v.blend));
            }
            return;
        }
        Fields(item->mParameters.begin(),t.kind==4 ? 21:26);
        if (t.kind==4) {
            auto& beam=dynamic_cast<CEfxBeam&>(*item);
            Show(beam.mTarget.mParent.Get()==&b);
            Show(beam.mTarget.mParentBone);
            if (!start) {
                Fields(&beam.mBeam,28);
                if (t.HasEndpoints()) Fields(&beam.mBeam.rate,7);
                Fields(&beam.mBeam.width,9);
                Fields(&beam.mBeam.textureParameters,4);
                if (t.HasEndpoints()) Show(beam.mBeam.separateEnd);
                Show(beam.mRefresh);
            }
        } else {
            auto& e=dynamic_cast<CEfxEmitter&>(*item);
            if (start) for (unsigned i=0;i<27;++i) Show(Bits(e.Curve(i)->mKeys.begin()->y));
            for (U slot:{1,2}) {
                auto* curve=e.Curve(slot);
                if (start || slot==2) Fields(&curve->mMinimum,4);
                Show(U(curve->mKeys.size()));
                Fields(curve->mKeys.begin(),curve->mKeys.size()*3);
            }
            Show(e.mPending);
            Fields(&e.mPosition,3);
        }
    }
    void Clear() {
        manager.Collect();
        SIM_Control(sim).mWorldParticles.reset();
    }
};
} // namespace effectstate

int main(int argc,char** argv) { return effectstate::Cases<effectstate::Native>(argc,argv); }
