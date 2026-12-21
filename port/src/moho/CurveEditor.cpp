#include "CurveEditor.h"
#include "gpg/Str.h"
#include "gpg/TextIO.h"
#include <climits>
#include <cwchar>

namespace Moho {
const std::array<EmitterCurveDescription,27> EmitterCurves{{
    {L"EmitRateCurve",L"Emission and Spawn",L"Particle Emit Rate",-0.5f,30,1,0,true},
    {L"LifetimeCurve",nullptr,L"Particle Lifetime",0,30,10,0,true},
    {L"SizeCurve",nullptr,L"Emitter Size",0,5,0,0,false},
    {L"XPosCurve",nullptr,L"X Spawn Position",-5,5,0,0,false},
    {L"YPosCurve",nullptr,L"Y Spawn Position",-5,5,0,0,false},
    {L"ZPosCurve",nullptr,L"Z Spawn Position",-5,5,0,0,false},
    {L"VelocityCurve",L"Forces",L"Initial Velocity",0,5,0,0,false},
    {L"XDirectionCurve",nullptr,L"Initial X Direction",-1,1,0,0,false},
    {L"YDirectionCurve",nullptr,L"Initial Y Direction",-1,1,0,0,false},
    {L"ZDirectionCurve",nullptr,L"Initial Z Direction",-1,1,0,0,false},
    {L"XAccelCurve",nullptr,L"X Acceleration",-0.5f,0.5f,0,0,false},
    {L"YAccelCurve",nullptr,L"Y Acceleration",-0.5f,0.5f,0,0,false},
    {L"ZAccelCurve",nullptr,L"Z Acceleration",-0.5f,0.5f,0,0,false},
    {L"ResistanceCurve",nullptr,L"Resistance",0,1,0,0,false},
    {L"StartSizeCurve",L"Scale and Texturing",L"Particle Start Scale",0,2,1,0,true},
    {L"EndSizeCurve",nullptr,L"Particle End Scale",0,2,1,0,true},
    {L"InitialRotationCurve",nullptr,L"Initial Particle Rotation",0,360,180,360,true},
    {L"RotationRateCurve",nullptr,L"Particle Rotation Rate",-90,90,0,0,false},
    {L"FrameRateCurve",nullptr,L"SubUV Horizontal Animation Frame Rate",0,5,0,0,false},
    {L"TextureSelectionCurve",nullptr,L"SubUV Vertical Strip Selection",0,5,0,0,false},
    {L"RampSelectionCurve",nullptr,L"Color/Alpha Ramp Selection",0,1,0,0,false},
    {L"DistMapScaleCurve",L"Distortion Mapping",L"Texure Scaling",0,2,0,0,false},
    {L"DistMapBeginStrengthCurve",nullptr,L"Begin Strength",0,0.2f,0,0,false},
    {L"DistMapEndStrengthCurve",nullptr,L"End Strength",0,0.2f,0,0,false},
    {L"DistMapUShiftRateCurve",nullptr,L"U Shift Rate",-0.1f,0.1f,0,0,false},
    {L"DistMapVShiftRateCurve",nullptr,L"V Shift Rate",-0.1f,0.1f,0,0,false},
    {L"DistMapRotationRateCurve",nullptr,L"Rotation Rate",-0.1f,0.1f,0,0,false},
}};

namespace {
// The original CRT rounds ties away from zero. Scaling the input float
// in double preserves the exact product for up to six decimal places.
double Rounded4(float value) { return std::round(double(value)*10000.)/10000.; }
std::wstring CurveEditorText(float value,int places) {
    wchar_t text[64];
    double scale=places==1?10.:places==4?10000.:1000000.;
    std::swprintf(text,64,L"%.*f",places,std::round(double(value)*scale)/scale);
    return text;
}

int Truncate(float x) { return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN; }
float Clamp(float x,float lo,float hi) {
    if (!(x<hi)) x=hi;
    return x<lo?lo:x;
}
} // namespace

WCurveEditor::WCurveEditor(CurveEditorHost& host,CurveEditorHost::Handle parent,int id,
        float range,float minimum,float maximum,float value,float spread)
    : mMinimum{0,minimum},mMaximum{range,maximum},mHost(host),mId(id) {
    host.CreateCurve(*this,parent,id,L"control");
    mCurve.SetRange(0,range);
    mCurve.Insert({range*.5f,value,spread});
    host.ShowCurve(*this);
}

WCurveEditor::~WCurveEditor() { mHost.DestroyCurve(*this); }

void WCurveEditor::Changed() { mHost.CurveChanged(*this,mId); }

WCurveEditor::Key WCurveEditor::Selected() const {
    return mSelection<mCurve.mKeys.size()?mCurve.mKeys[mSelection]:Key{};
}

void WCurveEditor::SetSelected(Key key) {
    if (mSelection>=mCurve.mKeys.size()) return;
    key.x=Clamp(key.x,mMinimum.x,mMaximum.x);
    key.y=Clamp(key.y,mMinimum.y,mMaximum.y);
    mCurve.Replace(mSelection,key);
    Changed();
    mHost.RefreshCurve(*this);
}

void WCurveEditor::SelectFirst() {
    mSelection=0;
    Changed();
    mHost.RefreshCurve(*this);
}

void WCurveEditor::SetRange(float range) {
    mMinimum.x=0;
    mMaximum.x=range;
    mCurve.SetRange(0,range);
    mHost.RefreshCurve(*this);
}

void WCurveEditor::SetLimits(float minimum,float maximum) {
    if (maximum-minimum<.001f) return;
    mMinimum.y=minimum;
    mMaximum.y=maximum;
    mHost.RefreshCurve(*this);
}

void WCurveEditor::SetClientSize(WindowSize size) {
    mSize=size;
    auto span=mMaximum-mMinimum;
    mScale={float(size.width)/span.x,float(size.height)/span.y};
}

WindowPoint WCurveEditor::ToClient(Key k,Line line) const {
    if (line==Line::Upper) k.y+=k.z*.5f;
    if (line==Line::Lower) k.y-=k.z*.5f;
    return {Truncate(mScale.x*(k.x-mMinimum.x)),Truncate(float(mSize.height)-mScale.y*(k.y-mMinimum.y))};
}

WCurveEditor::Point WCurveEditor::ToCurve(WindowPoint p) const {
    return {mMinimum.x+float(p.x)/mScale.x,mMinimum.y+float(mSize.height-p.y)/mScale.y};
}

void WCurveEditor::OnMouse(const MouseEvent& event) {
    switch (event.input) {
    case Input::LeftDown:
    case Input::MiddleDown: Begin(event); break;
    case Input::RightDown: Edit(event); break;
    case Input::LeftUp:
    case Input::MiddleUp:
    case Input::RightUp:
    case Input::Leave: Release(); break;
    case Input::Motion: Motion(event.position); break;
    case Input::Wheel: Zoom(event.rotation); break;
    }
}

void WCurveEditor::Begin(const MouseEvent& event) {
    mLast=event.position;
    auto point=ToCurve(mLast);
    auto nearest=[&] { return unsigned(mCurve.Nearest(point)-mCurve.mKeys.begin()); };
    mSelection=nearest();
    if (event.input==Input::LeftDown) {
        if (event.control) {
            mCurve.Insert({point.x,point.y,Selected().z});
            mSelection=nearest();
            Changed();
        } else if (event.alt) {
            mDrag=Drag::Value;
            Changed();
        }
    } else {
        mDrag=Drag::Spread;
        Changed();
    }
    if (!mCaptured) {
        mHost.CaptureCurveMouse(*this,true);
        mCaptured=true;
    }
    mHost.RefreshCurve(*this);
}

void WCurveEditor::Edit(const MouseEvent& event) {
    if (event.control) {
        if (mCurve.mKeys.size()>1) {
            auto* nearest=mCurve.Nearest(ToCurve(event.position));
            mCurve.Erase(unsigned(nearest-mCurve.mKeys.begin()));
            mSelection=0;
        }
    } else {
        mDrag=event.alt?Drag::Time:Drag::Position;
    }
    Changed();
    mHost.RefreshCurve(*this);
}

void WCurveEditor::Motion(WindowPoint p) {
    if (mDrag!=Drag::None && mSelection<mCurve.mKeys.size()) {
        auto& selected=mCurve.mKeys[mSelection];
        // The drag path multiplies by the reciprocal, unlike the pick path.
        float inverse=1.f/mScale.y;
        float dy=float(mLast.y-p.y)*inverse;
        if (mDrag==Drag::Position || mDrag==Drag::Time) {
            float x=mMinimum.x+float(p.x)/mScale.x;
            float y=mDrag==Drag::Time?selected.y:mMinimum.y+float(mSize.height-p.y)*inverse;
            SetSelected({x,y,selected.z});
        } else {
            float& v=mDrag==Drag::Value?selected.y:selected.z;
            v+=dy;
            if (v<0) v=0;
            // Relative drags write the key directly, leaving cached bounds intact.
            Changed();
            mHost.RefreshCurve(*this);
        }
    }
    mLast=p;
}

void WCurveEditor::Release() {
    mDrag=Drag::None;
    if (mCaptured) {
        mHost.CaptureCurveMouse(*this,false);
        mCaptured=false;
        Changed();
    }
    mHost.RefreshCurve(*this);
}

void WCurveEditor::Zoom(int rotation) {
    float d=float(rotation)/(mScale.y*5.f)*.5f;
    SetLimits(mMinimum.y+d,mMaximum.y-d);
}

void WCurveEditor::DrawSegment(CurveEditorDC& dc,unsigned i) const {
    const auto& keys=mCurve.mKeys;
    auto left=keys[i?i-1:0],right=keys[i<keys.size()?i:i-1];
    if (i==0) left.x=mMinimum.x;
    if (i==keys.size()) right.x=mMaximum.x;
    dc.SetPen(CurveEditorDC::Pen::Red);
    std::array<WindowPoint,6> outline{
        ToClient(left,Line::Upper),ToClient(right,Line::Upper),ToClient(right,Line::Center),
        ToClient(right,Line::Lower),ToClient(left,Line::Lower),ToClient(left,Line::Center)
    };
    dc.Polygon(outline,2);
    // Only the leading extension draws the center line from left to right.
    if (i==0) dc.Line(outline[5],outline[2]);
    else dc.Line(outline[2],outline[5]);
}

void WCurveEditor::DrawKey(CurveEditorDC& dc,unsigned i) const {
    dc.SetPen(i==mSelection?CurveEditorDC::Pen::Cyan:CurveEditorDC::Pen::Red);
    auto point=ToClient(mCurve.mKeys[i],Line::Center);
    dc.Rectangle({point.x,point.y,5,5});
}

void WCurveEditor::OnPaint(CurveEditorDC& dc) {
    SetClientSize(dc.Size());
    unsigned count=unsigned(mCurve.mKeys.size());
    if (count) for (unsigned i=0;i<=count;++i) DrawSegment(dc,i);
    for (unsigned i=0;i<count;++i) DrawKey(dc,i);
    dc.SetSystemFont(17);
    auto label=[&](float value,bool vertical,bool maximum) {
        auto text=CurveEditorText(value,1);
        auto size=dc.ControlTextExtent(text.c_str());
        WindowPoint point;
        if (vertical) {
            point.x=mSize.width/2-size.width/2;
            point.y=maximum?0:mSize.height-size.height;
        } else {
            point.x=maximum?mSize.width-size.width:0;
            point.y=mSize.height/2-size.height/2;
        }
        dc.Text(text.c_str(),point);
    };
    label(mMinimum.x,false,false);
    label(mMaximum.x,false,true);
    label(mMinimum.y,true,false);
    label(mMaximum.y,true,true);
    dc.Text(mLabel.c_str(),{0,0});
}

void WCurveEditor::Write(gpg::TextWriter& writer) const {
    if (mCurve.mKeys.size()==1) {
        const auto& key=mCurve.mKeys[0];
        for (auto& def:EmitterCurves) {
            if (mName!=def.name) continue;
            if (!def.alwaysWrite && key.y==def.value && key.z==def.spread &&
                key.x==mCurve.mMaximum.x*.5f) return;
            break;
        }
    }
    writer.Printf("\t%s = {\n\t\tXRange = %.4f,\n\t\tKeys = {\n",
                  gpg::STR_WideToUtf8(mName.c_str()).c_str(),Rounded4(mCurve.mMaximum.x));
    for (auto key:mCurve.mKeys)
        writer.Printf("\t\t\t{ x=%.4f,y=%.4f,z=%.4f },\n",Rounded4(key.x),Rounded4(key.y),Rounded4(key.z));
    writer.Printf("\t\t},\n\t},\n");
}

namespace {
constexpr int firstCurveField=0x26e;
constexpr const wchar_t* curveFields[]{L"Tick",L"Value",L"Range",L"Window Min:",L"Max:"};
} // namespace

WCurveEditorPanel::WCurveEditorPanel(CurvePanelHost& host,Handle parent,int id,float range,
        float minimum,float maximum,float value,float spread)
    : mHost(host),mWindow(host.CreateCurvePanel(*this,parent,L"panel")),
      mEditor(std::make_unique<WCurveEditor>(host,mWindow,id,range,minimum,maximum,value,spread)) {
    auto layout=host.CreateBoxSizer(8);
    auto row=host.CreateBoxSizer(4);
    host.AddSizer(layout,row,0,0x20f0,1);
    for (unsigned i=0;i<mFields.size();++i) {
        if (i==3) host.AddSpacer(row,{20,5},1,0x20f0,0);
        auto label=host.CreateLabel(mWindow,-1,curveFields[i],0x110,L"message");
        host.AddWindow(row,label,0,0xf0,3);
        // The initial Range field uses %f. Updates use %.4f for all five.
        auto text=CurveEditorText(Value(i),i==2?6:4);
        mFields[i]=host.CreateText(mWindow,firstCurveField+int(i),text.c_str(),0x400,L"text");
        host.AddWindow(row,mFields[i],0,0xf0,1);
    }
    host.AddWindow(layout,host.CurveWindow(*mEditor),1,0x20f0,1);
    host.SetSizer(mWindow,layout,true);
    host.SetAutoLayout(mWindow,true);
    mReady=true;
}

WCurveEditorPanel::~WCurveEditorPanel() {
    mReady=false;
    mEditor.reset();
    mHost.DestroyCurvePanel(mWindow);
}

float WCurveEditorPanel::Value(unsigned field) const {
    switch (field) {
    case 0: return mEditor->Selected().x;
    case 1: return mEditor->Selected().y;
    case 2: return mEditor->Selected().z;
    case 3: return mEditor->mMinimum.y;
    default: return mEditor->mMaximum.y;
    }
}

void WCurveEditorPanel::UpdateFields() {
    for (unsigned i=0;i<mFields.size();++i)
        mHost.SetText(mFields[i],CurveEditorText(Value(i),4).c_str());
}

void WCurveEditorPanel::OnText(int id,const std::wstring& text,bool& skip) {
    if (mReady) {
        auto edit=[&](int field,double& value) {
            if (id==firstCurveField+field) {
                // wxString::ToDouble stores the parsed prefix even on failure.
                value=std::wcstod(text.c_str(),nullptr);
                mHost.SetText(mFields[field],text.c_str());
            }
        };
        auto key=mEditor->Selected();
        double x=key.x,y=key.y,z=key.z;
        edit(0,x);edit(1,y);edit(2,z);
        mEditor->SetSelected({float(x),float(y),float(z)});
        double low=mEditor->mMinimum.y,high=mEditor->mMaximum.y;
        edit(3,low);edit(4,high);
        if (!(high-low<double(.001f))) {
            mEditor->mMinimum.y=float(low);
            mEditor->mMaximum.y=float(high);
            mHost.RefreshCurve(*mEditor);
        }
    }
    skip=true;
}

void WCurveEditorPanel::SetCurve(const SEfxCurve& curve) {
    mEditor->mCurve=curve;
    mEditor->mSelection=unsigned(curve.mKeys.size());
    mHost.RefreshCurve(*mEditor);
    mEditor->Changed();
    UpdateFields();
}
} // namespace Moho
