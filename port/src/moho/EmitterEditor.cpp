#include "EmitterEditor.h"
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
