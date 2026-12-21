#include "EmitterEditor.h"
#include "Disk.h"
#include "EffectBlueprint.h"
#include "GameRules.h"
#include "gpg/TextIO.h"
#include "Sim.h"
#include "Unit.h"
#include "gpg/Str.h"
#include <cmath>
#include <cwchar>

namespace Moho {
namespace {
struct EmitterOption { int id; unsigned parameter; };
constexpr EmitterOption options[]{
    {0x2a1,9},{0x2a2,10},{0x2a3,11},{0x2a4,12},{0x2a5,13},
    {0x2a6,15},{0x2a7,17},{0x2ac,23},{0x2ad,24},{0x2ae,25}
};
constexpr EmitterOption lodOptions[]{{0x2a9,20},{0x2aa,21},{0x2ab,22}};
int SliderInt(double value) {
    return value>=-0x1p63 && value<0x1p63?int(std::int64_t(value)):0;
}
double Rounded2(float value) { return std::round(double(value)*100.)/100.; }
double Number(EmitterPreviewHost& host,EmitterPreviewHost::Handle field) {
    auto text=host.GetText(field);
    return std::wcstod(text.c_str(),nullptr);
}
} // namespace

void EmitterPreview::Create(const char* blueprint) {
    if (Unit* unit=mUnit.Get()) {
        int bone=unit->FindBone(mBone.c_str());
        mEffect.Set(mSim.mEffects->CreateAttached(*unit,bone,blueprint,-1,true));
    } else {
        mEffect.Set(mSim.mEffects->CreateAtPosition(mPosition,blueprint,-1,true));
    }
}

void EmitterPreview::ApplyNumber(Handle field,unsigned parameter) {
    float value=float(Number(mHost,field));
    mEffect.Get()->SetParameter(parameter,value);
}

void EmitterPreview::ApplyOption(Handle menu,int id,unsigned parameter) {
    bool value=mHost.MenuChecked(menu,id);
    mEffect.Get()->SetParameter(parameter,value?1.f:0.f);
}

void EmitterPreview::Apply() {
    if (!mRepeatTime || !mSlider || mLoading) return;
    if (!mEffect.Get()) {
        Create(Blueprint());
        mRepeat=-1;
        if (!mEffect.Get()) return;
    }
    mEffect.Get()->SetParameter(7,float(mHost.GetSelection(mBlend)));
    for (auto option:options) ApplyOption(mOptions,option.id,option.parameter);
    for (auto option:lodOptions) ApplyOption(mLOD,option.id,option.parameter);
    double repeat=Number(mHost,mRepeatTime);
    if (repeat!=mRepeat && repeat>.001) {
        mRepeat=repeat;
        for (auto& panel:mPanels) panel->Editor().SetRange(float(mRepeat));
        mEffect.Get()->SetParameter(5,float(mRepeat));
        mHost.SetSliderRange(mSlider,0,SliderInt(mRepeat));
        mHost.SetSlider(mSlider,SliderInt(mEffect.Get()->Parameter(3)));
    }
    ApplyNumber(mLifetime,4);
    ApplyNumber(mFrameCount,8);
    ApplyNumber(mSortOrder,16);
    ApplyNumber(mLODCutoff,19);
    ApplyNumber(mStripCount,14);
    for (unsigned i=0;i<mPanels.size();++i)
        mEffect.Get()->SetCurve(i,mPanels[i]->Editor().mCurve);
    for (unsigned i=0;i<mTextures.size();++i)
        mEffect.Get()->SetTexture(i,gpg::STR_WideToUtf8(mTextures[i].c_str()).c_str());
}

void EmitterPreview::Populate() {
    if (!mEffect.Get()) return;
    mLoading=true;
    for (unsigned i=0;i<mTextures.size();++i) {
        mTextures[i]=gpg::STR_Utf8ToWide(mEffect.Get()->TextureName(i)->c_str());
        mHost.SetLabel(mTextureLabels[i],mTextures[i].c_str());
    }
    auto field=[this](Handle control,float value) {
        wchar_t text[64];
        std::swprintf(text,64,L"%.2f",Rounded2(value));
        mHost.SetText(control,text);
    };
    float range=mEffect.Get()->Parameter(5);
    field(mRepeatTime,range);
    for (unsigned i=0;i<mPanels.size();++i) {
        mPanels[i]->SetCurve(*mEffect.Get()->Curve(i));
        mPanels[i]->Editor().SelectFirst();
    }
    // All panels have selected their first key before the limits change.
    float low=0,high=1;
    for (auto& panel:mPanels) {
        auto& editor=panel->Editor();
        float minimum=0,maximum=1;
        for (const auto& def:EmitterCurves) {
            if (editor.Label()!=def.label) continue;
            minimum=low=def.minimum;
            maximum=high=def.maximum;
            break;
        }
        for (auto& key:editor.mCurve.mKeys) {
            float half=key.z*.5f;
            if (key.y-half<low) low=key.y-half;
            if (key.y+half>high) high=key.y+half;
        }
        if (low!=minimum) low=float(low-std::abs(low*.01));
        if (high!=maximum) high=float(high+std::abs(high*.01));
        editor.SetLimits(low,high);
        editor.SetRange(range);
    }
    mHost.SetSelection(mBlend,SliderInt(mEffect.Get()->Parameter(7)));
    if (auto* bp=mSim.mRules->FindEffect(RResId(mBlueprint.c_str()))) {
        int mask=bp->mHighFidelity*4+bp->mMedFidelity*2+bp->mLowFidelity;
        mHost.SetSelection(mFidelity,mask-1);
    }
    mHost.SetSliderRange(mSlider,0,SliderInt(mEffect.Get()->Parameter(5)));
    mHost.SetSlider(mSlider,SliderInt(mEffect.Get()->Parameter(3)));
    field(mLifetime,mEffect.Get()->Parameter(4));
    field(mFrameCount,mEffect.Get()->Parameter(8));
    field(mStripCount,mEffect.Get()->Parameter(14));
    field(mSortOrder,mEffect.Get()->Parameter(16));
    field(mLODCutoff,mEffect.Get()->Parameter(19));
    for (auto option:options)
        mHost.CheckMenu(mOptions,option.id,mEffect.Get()->Parameter(option.parameter)>0);
    for (auto option:lodOptions)
        mHost.CheckMenu(mLOD,option.id,mEffect.Get()->Parameter(option.parameter)>0);
    mLoading=false;
}

std::unique_ptr<gpg::Stream> EmitterPreviewHost::OpenWrite(const char* path) {
    return DISK_OpenWrite(path);
}

void EmitterPreview::Write(const std::wstring& path,const std::wstring& id) {
    Apply();
    if (!mEffect.Get()) return;
    auto stream=mHost.OpenWrite(gpg::STR_WideToUtf8(path.c_str()).c_str());
    if (!stream) return;
    gpg::TextWriter out(stream.get());
    out.mMode=gpg::TextWriter::kCRLF;
    out.Printf("EmitterBlueprint {\n\tBlueprintId = '%s',\n",gpg::STR_WideToUtf8(id.c_str()).c_str());
    auto get=[this](unsigned i) { return mEffect.Get()->Parameter(i); };
    out.Printf("\tLifetime = %.2f,\n",Rounded2(get(4)));
    out.Printf("\tRepeattime = %.2f,\n",Rounded2(get(5)));
    if (get(8)>1) out.Printf("\tTextureFramecount = %.2f,\n",Rounded2(get(8)));
    out.Printf("\tBlendmode = %.2f,\n",Rounded2(get(7)));
    if (get(9)>0) out.Printf("\tLocalVelocity = true,\n");
    if (get(10)>0) out.Printf("\tLocalAcceleration = true,\n");
    if (get(11)>0) out.Printf("\tGravity = true,\n");
    if (get(12)>0) out.Printf("\tAlignRotation = true,\n");
    if (get(15)>0) out.Printf("\tAlignToBone = true,\n");
    if (get(17)>0) out.Printf("\tFlat = true,\n");
    if (get(19)!=100) out.Printf("\tLODCutoff = %.2f,\n",Rounded2(get(19)));
    if (!(get(20)>0)) out.Printf("\tEmitIfVisible = false,\n");
    if (!(get(21)>0)) out.Printf("\tCatchupEmit = false,\n");
    if (get(22)>0) out.Printf("\tCreateIfVisible = true,\n");
    if (get(23)>0) out.Printf("\tSnapToWaterline = true,\n");
    if (get(24)>0) out.Printf("\tOnlyEmitOnWater = true,\n");
    if (get(25)>0) out.Printf("\tParticleResistance = true,\n");
    if (!(get(13)>0)) out.Printf("\tInterpolateEmission = false,\n");
    if (get(14)>1) out.Printf("\tTextureStripcount = %.2f,\n",Rounded2(get(14)));
    if (get(16)>0 || get(16)<0) out.Printf("\tSortOrder = %.2f,\n",Rounded2(get(16)));
    int mask=mHost.GetSelection(mFidelity)+1;
    if (!(mask&1)) out.Printf("\tLowFidelity = false,\n");
    if (!(mask&2)) out.Printf("\tMedFidelity = false,\n");
    if (!(mask&4)) out.Printf("\tHighFidelity = false,\n");
    out.Printf("\tTexture = [[%s]],\n",gpg::STR_WideToUtf8(mTextures[0].c_str()).c_str());
    out.Printf("\tRampTexture = [[%s]],\n",gpg::STR_WideToUtf8(mTextures[1].c_str()).c_str());
    auto distortion=gpg::STR_WideToUtf8(mTextures[2].c_str());
    if (!distortion.empty()) out.Printf("\tDistortionMapTexture = [[%s]],\n",distortion.c_str());
    for (auto& panel:mPanels) panel->Editor().Write(out);
    out.Printf("}");
    stream->VirtClose(gpg::Stream::ModeBoth);
}

void EmitterPreview::OnChange() {
    for (auto& panel:mPanels) panel->UpdateFields();
    Apply();
}

void EmitterPreview::OnPlay() {
    if (mEffect.Get()) mEffect.Get()->SetParameter(6,mHost.GetCheckBox(mPlaying)?1.f:0.f);
}

void EmitterPreview::OnScroll() {
    if (auto* effect=mEffect.Get()) effect->SetParameter(3,float(mHost.GetSlider(mSlider)));
}

void EmitterPreview::UpdateSlider() {
    if (!mEffect.Get()) return;
    int tick=SliderInt(std::fmod(double(mEffect.Get()->Parameter(3)),mRepeat));
    // At the exact end the slider still shows its maximum. The next tick wraps.
    if (mEffect.Get()->Parameter(3)<=mRepeat) tick=SliderInt(mEffect.Get()->Parameter(3));
    mHost.SetSlider(mSlider,tick);
}
} // namespace Moho
