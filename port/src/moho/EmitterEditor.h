#pragma once
#include "AbilityEffects.h"
#include "CurveEditor.h"
#include <memory>
#include <vector>

namespace Moho {

// Values read from the emitter frame's controls. The host supplies the
// platform widgets and the preview owns the simulated effect weak link.
struct EmitterPreviewHost {
    using Handle=CurveEditorHost::Handle;
    virtual ~EmitterPreviewHost()=default;
    virtual std::wstring GetText(Handle)=0;
    virtual int GetSelection(Handle)=0;
    virtual bool MenuChecked(Handle menu,int id)=0;
    virtual bool GetCheckBox(Handle)=0;
    virtual int GetSlider(Handle)=0;
    virtual void SetSlider(Handle,int)=0;
    virtual void SetSliderRange(Handle,int minimum,int maximum)=0;
};

class EmitterPreview {
public:
    using Handle=EmitterPreviewHost::Handle;
    EmitterPreview(EmitterPreviewHost& host,Sim& sim) : mHost(host),mSim(sim) {}
    const char* Blueprint() const { return mBlueprint.empty()?nullptr:mBlueprint.c_str(); } // 0x748fc0
    void Create(const char* blueprint);
    void Apply();                                                              // 0x749120
    void OnChange();                                                           // 0x74a350
    void OnPlay();                                                             // 0x74a3b0
    void OnScroll();                                                           // 0x74a420
    void UpdateSlider();                                                       // 0x74a470

    EmitterPreviewHost& mHost;
    Sim& mSim;
    gpg::Vector3 mPosition{};
    Handle mLifetime=0,mRepeatTime=0,mFrameCount=0,mStripCount=0,mSortOrder=0,mLODCutoff=0;
    Handle mPlaying=0,mSlider=0,mBlend=0,mFidelity=0;
    std::array<Handle,3> mTextureLabels{};
    std::array<std::wstring,3> mTextures;
    double mRepeat=1;
    bool mLoading=false;
    std::vector<std::unique_ptr<WCurveEditorPanel>> mPanels;
    ScopedWeakPtr<IEffect> mEffect;
    ScopedWeakPtr<Unit> mUnit;
    std::string mBone,mBlueprint;
    Handle mOptions=0,mLOD=0;
private:
    void ApplyNumber(Handle,unsigned parameter);                                // 0x749020
    void ApplyOption(Handle,int id,unsigned parameter);                         // 0x7490c0
};
} // namespace Moho
