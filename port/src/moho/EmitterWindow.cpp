#include "EmitterWindow.h"
#include "EntityDB.h"
#include "Disk.h"
#include "Path.h"
#include "EffectBlueprint.h"
#include "GameRules.h"
#include "RuntimeEffect.h"
#include "gpg/Str.h"
#include "Unit.h"
#include "UserEntity.h"

namespace Moho {
const std::array<WEmitterWx::Binding,10>& WEmitterWx::EventTable() {
    static constexpr std::array<Binding,10> entries{{
        {0x22c,-1,Event::Text,Action::Change},
        {0x22d,-1,Event::Text,Action::Change},
        {0x22f,-1,Event::Text,Action::Change},
        {0x22e,-1,Event::Choice,Action::Change},
        {0x231,-1,Event::Check,Action::Play},
        {0x232,-1,Event::Scroll,Action::Scroll},
        {0x232,-1,Event::Update,Action::Update},
        {0x235,-1,Event::Text,Action::Change},
        {0x25d,0x278,Event::Curve,Action::Change},
        {0x29a,0x2ac,Event::Menu,Action::Menu}
    }};
    return entries;
}

WEmitterWx::WEmitterWx(ManagedWindows& windows,EmitterEditorHost& host,const gpg::Vector3& position,
                       UserEntity* selected,const char* bone)
    : WWinManagedFrame(windows,host,L"Emitter Editor",{800,960},L"MohoFrame"),
      mHost(host),mFrame(host.FrameWindow(*this)),mPreview(host,host.AcquireSim()) {
    if (selected) {
        auto* entity=mPreview.mSim.mEntities->Find(selected->mId);
        mPreview.mUnit.Set(entity?entity->AsUnit():nullptr);
    }
    if (bone) mPreview.mBone=bone;
    mPreview.mTextures={L"/textures/particles/smoke.dds",L"/textures/particles/testramp.dds",L""};
    CreateMenus();
    mPreview.mPosition=position;
    mPreview.Create(nullptr);
    CreateControls();
    mPreview.Apply();
}

WEmitterWx::~WEmitterWx() {
    for (auto& panel:mPreview.mPanels) panel.reset();
    if (auto* effect=mPreview.mEffect.Get()) mPreview.mSim.mEffects->Destroy(*effect);
    mHost.ReleaseSim();
}

void WEmitterWx::CreateMenus() {
    mFile=mHost.CreateMenu(0);
    mHost.AppendItem(mFile,0x29b,L"&New  ( Ctrl+N ) ",false);
    mHost.AppendItem(mFile,0x29c,L"&Open Blueprint  ( Ctrl+O )",false);
    mHost.AppendItem(mFile,0x29d,L"&Save Blueprint  ( Ctrl+S )",false);
    mHost.AppendItem(mFile,0x2a8,L"&Save &Blueprint As..  ( Alt+S )",false);
    mHost.AppendSeparator(mFile);
    mHost.AppendItem(mFile,0x29e,L"Open &Texture  ( Ctrl+T )",false);
    mHost.AppendItem(mFile,0x29f,L"Open &Ramp  ( Ctrl+R )",false);
    mHost.AppendItem(mFile,0x2a0,L"Open &DistortionMap  ( Ctrl+D )",false);
    mPreview.mOptions=mHost.CreateMenu(0);
    mHost.AppendItem(mPreview.mOptions,0x2a1,L"Use Local &Velocity",true);
    mHost.AppendItem(mPreview.mOptions,0x2a2,L"Use Local &Acceleration",true);
    mHost.AppendItem(mPreview.mOptions,0x2a3,L"&Gravity",true);
    mHost.AppendItem(mPreview.mOptions,0x2a4,L"Lock &Particles to Velocity",true);
    mHost.AppendItem(mPreview.mOptions,0x2a5,L"Interpolate &Emitter Position",true);
    mHost.AppendItem(mPreview.mOptions,0x2a6,L"Align Initial Rotation To &Bone",true);
    mHost.AppendItem(mPreview.mOptions,0x2a7,L"Particles are &flat in world space",true);
    mHost.CheckMenu(mPreview.mOptions,0x2a5,true);
    mHost.AppendItem(mPreview.mOptions,0x2ac,L"&Snap To Waterline",true);
    mHost.AppendItem(mPreview.mOptions,0x2ad,L"&Only Emit On Water",true);
    mHost.AppendItem(mPreview.mOptions,0x2ae,L"&Enable Particle Resistance",true);
    mPreview.mLOD=mHost.CreateMenu(0);
    mHost.AppendItem(mPreview.mLOD,0x2a9,L"&Only Emit If Visible",true);
    mHost.CheckMenu(mPreview.mLOD,0x2a9,true);
    mHost.AppendItem(mPreview.mLOD,0x2aa,L"&Catch up when Visible",true);
    mHost.CheckMenu(mPreview.mLOD,0x2aa,true);
    mHost.AppendItem(mPreview.mLOD,0x2ab,L"&Only Create if Visible",true);
    mHost.SetAccelerators(mFrame,{{{2,'N',0x29b},{2,'S',0x29d},{1,'S',0x2a8},
        {2,'O',0x29c},{2,'T',0x29e},{2,'R',0x29f},{2,'D',0x2a0}}});
    mMenuBar=mHost.CreateMenuBar();
    mHost.AppendMenu(mMenuBar,mFile,L"&File");
    mHost.AppendMenu(mMenuBar,mPreview.mOptions,L"&Options");
    mHost.AppendMenu(mMenuBar,mPreview.mLOD,L"&LOD");
    mHost.SetMenuBar(mFrame,mMenuBar);
}

WEmitterWx::Handle WEmitterWx::CreateSlider() {
    // The control starts with reversed bounds. Apply replaces them with the repeat time.
    return mHost.CreateSlider(mFrame,0x232,0,100,0,0x34,L"slider");
}
WEmitterWx::Handle WEmitterWx::CreateCombo() {
    return mHost.CreateCombo(mFrame,0x22e,L"",0x10,L"comboBox");
}
void WEmitterWx::NarrowText(Handle field) {
    auto size=mHost.GetSize(field);
    mHost.SetSize(field,{-1,-1,size.width/3,size.height},0);
}

void WEmitterWx::CreateControls() {
    Handle root=mHost.CreateBoxSizer(8);
    Handle rows[3];
    for (auto& row:rows) {
        row=mHost.CreateBoxSizer(4);
        mHost.AddSizer(root,row,0,0x20f0,2);
    }
    auto add=[&](unsigned row,Handle item) { mHost.AddWindow(rows[row],item,0,0xf0,3); };
    auto label=[&](unsigned row,const wchar_t* text) {
        add(row,mHost.CreateLabel(mFrame,-1,text,0x110,L"message"));
    };
    auto field=[&](unsigned row,const wchar_t* name,int id,const wchar_t* text) {
        label(row,name);
        Handle item=mHost.CreateText(mFrame,id,text,0,L"text");
        NarrowText(item);
        add(row,item);
        return item;
    };

    auto& p=mPreview;
    p.mLifetime=field(0,L"Life Time",0x22c,L"-1");
    p.mRepeatTime=field(0,L"Repeat Time",0x22d,L"50.0");
    label(0,L"Blend Mode");
    p.mBlend=CreateCombo();
    for (auto* s:{L"Alpha Blend",L"Modulate Inverse",L"Modulate2X Inverse",
                  L"Add",L"Premodulated Alpha",L"Refract"}) mHost.AppendChoice(p.mBlend,s);
    mHost.SetSelection(p.mBlend,3);
    add(0,p.mBlend);
    label(0,L"Fidelity");
    p.mFidelity=CreateCombo();
    for (auto* s:{L"Low",L"Medium",L"Medium/Low",L"High",L"High/Low",
                  L"High/Medium",L"High/Medium/Low"}) mHost.AppendChoice(p.mFidelity,s);
    mHost.SetSelection(p.mFidelity,6);
    add(0,p.mFidelity);

    p.mFrameCount=field(1,L"Frame Count",0x22f,L"1");
    p.mStripCount=field(1,L"Strip Count",0x230,L"1");
    p.mSortOrder=field(1,L"Sort Order",0x233,L"0");
    p.mLODCutoff=field(1,L"LOD Cutoff Distance",0x235,L"100");
    p.mPlaying=mHost.CreateCheckBox(mFrame,0x231,L"Playing",0,L"check");
    mHost.SetCheckBox(p.mPlaying,true);
    add(1,p.mPlaying);
    const wchar_t* textures[]{L"Diffuse:",L"Ramp:",L"Distortion:"};
    for (unsigned i=0;i<p.mTextures.size();++i) {
        label(2,textures[i]);
        auto& item=p.mTextureLabels[i];
        item=mHost.CreateLabel(mFrame,-1,p.mTextures[i].c_str(),0x110,L"message");
        mHost.SetLabelColour(item,L"LIGHT GREY");
        add(2,item);
    }
    auto slider=mHost.CreateBoxSizer(4);
    mHost.AddSizer(root,slider,0,0x20f0,5);
    p.mSlider=CreateSlider();
    mHost.AddWindow(slider,p.mSlider,1,0xf0,0);

    auto book=mHost.CreateNotebook(mFrame,-1,0,L"notebook");
    mHost.AddSizer(root,mHost.CreateNotebookSizer(book),1,0x20f0,5);
    Handle page=0,group=0;
    for (unsigned i=0;i<EmitterCurves.size();++i) {
        auto& def=EmitterCurves[i];
        if (def.group) {
            page=mHost.CreatePage(book,L"panel");
            group=mHost.CreateBoxSizer(8);
            mHost.SetAutoLayout(page,true);
            mHost.SetSizer(page,group,true);
            mHost.AddPage(book,page,def.group,false,-1);
        }
        auto panel=std::make_unique<WCurveEditorPanel>(mHost,page,0x25d+i,float(p.mRepeat),
                                                       def.minimum,def.maximum,def.value,def.spread);
        panel->Editor().SetLabel(def.label);
        panel->Editor().SetName(def.name);
        p.mPanels.push_back(std::move(panel));
        mHost.AddWindow(group,p.mPanels.back()->Window(),1,0x20f0,5);
    }
    mHost.SetSizer(mFrame,root,true);
    mHost.SetAutoLayout(mFrame,true);
}

std::string EmitterEditorHost::Resolve(const char* name) {
    return DISK_GetFileSystem()->Resolve(name);
}

std::string EmitterEditorHost::ToVirtual(const char* path) {
    return DISK_GetFileSystem()->ToVirtual(path);
}

void WEmitterWx::Dispatch(Action action,int id) {
    switch (action) {
    case Action::Change: mPreview.OnChange();break;
    case Action::Play: mPreview.OnPlay();break;
    case Action::Scroll: mPreview.OnScroll();break;
    case Action::Update: mPreview.UpdateSlider();break;
    case Action::Menu: OnMenu(id);break;
    }
}

namespace {
bool BlueprintFile(const std::wstring& name) {
    // wxString::Matches(L"*.bp") compares case sensitively.
    return name.size()>=3 && name.compare(name.size()-3,3,L".bp")==0;
}
}

void WEmitterWx::OpenBlueprint() {
    mBlueprintDirectory=gpg::STR_Utf8ToWide(mHost.Resolve("/effects/Emitters").c_str());
    EmitterEditorHost::FileSelection choice;
    if (!mHost.SelectFile(mFrame,L"Select Blueprint",mBlueprintDirectory,L"*.bp",0x41,choice)) return;
    mBlueprintDirectory=choice.directory;
    mFileName=choice.name;
    if (!BlueprintFile(mFileName)) {
        mHost.Message(mFrame,L"You didn't open a valid blueprint",L"Bad name!",4);
        return;
    }
    mPath=choice.path;
    auto& p=mPreview;
    auto* previous=p.mEffect.Get();
    p.mEffect.Set(nullptr);
    p.mBlueprint=mHost.ToVirtual(gpg::STR_WideToUtf8(mPath.c_str()).c_str());
    auto* bp=p.mSim.mRules->FindEffect(RResId(p.mBlueprint.c_str()));
    if (bp) {
        if (p.mUnit.Get()) {
            if (!bp->AsBeam() && !bp->AsTrail() && bp->AsEmitter()) p.Create(p.Blueprint());
        } else if (bp->AsEmitter()) {
            p.Create(p.Blueprint());
        } else if (!bp->AsBeam()) {
            bp->AsTrail();
        }
    }
    if (!p.mEffect.Get()) {
        // The original restores only the effect. The selected path and
        // virtual resource ID already refer to the newly chosen file.
        p.mEffect.Set(previous);
        p.Apply();
        return;
    }
    if (previous) {
        auto* runtime=dynamic_cast<CEffectImpl*>(previous);
        (runtime?runtime->mOwner:p.mSim.mEffects)->Destroy(*previous);
    }
    p.Populate();
    mHost.SetTitle(mFrame,mPath.c_str());
}

void WEmitterWx::OpenTexture(unsigned slot) {
    const wchar_t* titles[]{L"Select Particle Texture",L"Select Ramp Texture",L"Select Distortion Map Texture"};
    const char* root=slot==2?"/textures/particles/displacement":"/textures/particles";
    mTextureDirectory=gpg::STR_Utf8ToWide(mHost.Resolve(root).c_str());
    EmitterEditorHost::FileSelection choice;
    if (!mHost.SelectFile(mFrame,titles[slot],mTextureDirectory,L"*.dds",1,choice)) return;
    if (slot==2) mHost.FloatControl(0x20000,0x30000);
    mTextureDirectory=choice.directory;
    auto file=gpg::STR_WideToUtf8(choice.path.c_str());
    auto directory=PATH_Directory(mHost.ToVirtual(file.c_str()).c_str(),true);
    auto base=PATH_FileName(file.c_str(),true);
    auto texture=directory+PATH_ChangeExtension(base.c_str(),PATH_Extension(file.c_str()));
    auto& label=mPreview.mTextures[slot];
    label=gpg::STR_Utf8ToWide(texture.c_str());
    mHost.SetLabel(mPreview.mTextureLabels[slot],label.c_str());
    mPreview.Apply();
}

void WEmitterWx::SaveBlueprint() {
    if (mFileName.empty()) {
        mBlueprintDirectory=gpg::STR_Utf8ToWide(mHost.Resolve("/effects/Emitters").c_str());
        EmitterEditorHost::FileSelection choice;
        if (!mHost.SelectFile(mFrame,L"Choose a file to save as.",mBlueprintDirectory,L"*.bp",2,choice)) return;
        mBlueprintDirectory=choice.directory;
        mFileName=choice.name;
        mPath=choice.path;
        if (!BlueprintFile(mFileName)) {
            mFileName.clear();
            mPath.clear();
            mHost.Message(mFrame,L"Since this is a blueprint you must save as *.bp",L"Bad name!",4);
        }
    }
    auto split=mFileName.rfind(L'_');
    mPreview.Write(mPath,split==std::wstring::npos?L"":mFileName.substr(0,split));
    mHost.SetTitle(mFrame,mPath.c_str());
}

void WEmitterWx::OnMenu(int id) {
    switch (id) {
    case 0x29c: OpenBlueprint();break;
    case 0x29d: SaveBlueprint();break;
    case 0x29e: case 0x29f: case 0x2a0: OpenTexture(unsigned(id-0x29e));break;
    case 0x2a8:
        mPath.clear();
        mFileName.clear();
        SaveBlueprint();
        break;
    default:
        if (id>=0x2a1 && id<=0x2ad) mPreview.Apply();
        break;
    }
}
} // namespace Moho
