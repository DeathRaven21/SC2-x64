#pragma once
#include "EmitterCurve.h"
#include "WindowHost.h"
#include <array>
#include <memory>
#include <string>

namespace gpg { class TextWriter; }
namespace Moho {
class WCurveEditor;
class WCurveEditorPanel;

struct EmitterCurveDescription {
    const wchar_t *name,*group,*label;
    float minimum,maximum,value,spread;
    bool alwaysWrite;
};
extern const std::array<EmitterCurveDescription,27> EmitterCurves;             // 0x133e7c8

// The paint handler obtains its size and draws on the DC. It asks the
// control for text extents even after changing the DC's system font.
struct CurveEditorDC {
    enum class Pen { Red,Cyan };
    virtual ~CurveEditorDC()=default;
    virtual WindowSize Size()=0;
    virtual void SetPen(Pen)=0;
    virtual void Polygon(const std::array<WindowPoint,6>& points,int fillRule)=0;
    virtual void Line(WindowPoint,WindowPoint)=0;
    virtual void Rectangle(WindowRect)=0;
    virtual void SetSystemFont(int id)=0;
    virtual WindowSize ControlTextExtent(const wchar_t* text)=0;
    virtual void Text(const wchar_t*,WindowPoint)=0;
};

struct CurveEditorHost {
    using Handle=std::uintptr_t;
    virtual ~CurveEditorHost()=default;
    virtual void CreateCurve(WCurveEditor&,Handle parent,int id,const wchar_t* name)=0;
    virtual void ShowCurve(WCurveEditor&)=0;
    virtual void CaptureCurveMouse(WCurveEditor&,bool capture)=0;
    virtual void CurveChanged(WCurveEditor&,int id)=0;
    virtual void RefreshCurve(WCurveEditor&)=0;
    virtual void DestroyCurve(WCurveEditor&)=0;
};

class WCurveEditor {
    friend class WCurveEditorPanel;
public:
    using Point=draw::Point2;
    using Key=gpg::Vector3;
    enum class Drag { None,Position,Time,Value,Spread };
    enum class Input { LeftDown,MiddleDown,RightDown,LeftUp,MiddleUp,RightUp,Leave,Motion,Wheel };
    enum class Line { Upper,Center,Lower };
    struct MouseEvent {
        Input input;
        WindowPoint position;
        bool control=false,alt=false;
        int rotation=0;
    };
    WCurveEditor(CurveEditorHost&,CurveEditorHost::Handle parent,int id,float range,
                 float minimum,float maximum,float value,float spread);         // 0x742ca0
    WCurveEditor(const WCurveEditor&)=delete;
    WCurveEditor& operator=(const WCurveEditor&)=delete;
    ~WCurveEditor();                                                           // 0x744100, 0x744120

    void SetLabel(const std::wstring& label) { mLabel=label; }                 // 0x743190
    void SetName(const std::wstring& name) { mName=name; }
    const std::wstring& Label() const { return mLabel; }
    const std::wstring& Name() const { return mName; }
    void SetRange(float);                                                      // 0x7431c0
    void SetLimits(float minimum,float maximum);                               // 0x743210
    void SetSelected(Key);                                                     // 0x742e70
    Key Selected() const;
    void SelectFirst();                                                        // 0x742f10
    void Write(gpg::TextWriter&) const;                                        // 0x742f40

    void SetClientSize(WindowSize);                                            // 0x742ad0
    WindowPoint ToClient(Key,Line) const;                                      // 0x742c00
    void OnMouse(const MouseEvent&);                                           // 0x7441e0

    void OnPaint(CurveEditorDC&);                                             // 0x743d40

    SEfxCurve mCurve;                                                          // +0x138
    unsigned mSelection=0;
    Point mScale{},mMinimum{},mMaximum{};
    WindowSize mSize{};
    WindowPoint mLast{0,0};
    Drag mDrag=Drag::None;
    bool mCaptured=false;
private:
    CurveEditorHost& mHost;
    int mId;
    std::wstring mLabel,mName;
    Point ToCurve(WindowPoint) const;
    void DrawSegment(CurveEditorDC&,unsigned) const;                           // 0x7436e0
    void DrawKey(CurveEditorDC&,unsigned) const;                               // 0x743cc0
    void Changed();                                                            // 0x742a60
    void Begin(const MouseEvent&);                                             // 0x7432d0
    void Edit(const MouseEvent&);                                              // 0x743600
    void Motion(WindowPoint);                                                  // 0x743430
    void Release();                                                            // 0x7435c0
    void Zoom(int rotation);                                                   // 0x743250
};

struct CurvePanelHost : CurveEditorHost {
    virtual Handle CreateCurvePanel(WCurveEditorPanel&,Handle parent,const wchar_t* name)=0;
    virtual void DestroyCurvePanel(Handle)=0;
    virtual Handle CurveWindow(WCurveEditor&)=0;
    virtual Handle CreateLabel(Handle parent,int id,const wchar_t* text,int style,const wchar_t* name)=0;
    virtual Handle CreateText(Handle parent,int id,const wchar_t* text,int style,const wchar_t* name)=0;
    virtual void SetText(Handle,const wchar_t*)=0;
    virtual Handle CreateBoxSizer(int orientation)=0;
    virtual void AddSizer(Handle sizer,Handle child,int proportion,int flags,int border)=0;
    virtual void AddWindow(Handle sizer,Handle child,int proportion,int flags,int border)=0;
    virtual void AddSpacer(Handle sizer,WindowSize size,int proportion,int flags,int border)=0;
    virtual void SetSizer(Handle window,Handle sizer,bool deleteOld)=0;
    virtual void SetAutoLayout(Handle,bool)=0;
};

class WCurveEditorPanel {
public:
    using Handle=CurvePanelHost::Handle;
    WCurveEditorPanel(CurvePanelHost&,Handle parent,int id,float range,float minimum,float maximum,
                      float value,float spread);                               // 0x744200
    ~WCurveEditorPanel();                                                      // 0x7453c0
    Handle Window() const { return mWindow; }
    WCurveEditor& Editor() const { return *mEditor; }                          // 0x7441f0
    void UpdateFields();                                                       // 0x744f50
    void OnText(int id,const std::wstring& text,bool& skip);                   // 0x7451a0, 0x7453f0
    void SetCurve(const SEfxCurve&);                                           // 0x74c760
private:
    CurvePanelHost& mHost;
    bool mReady=false;
    Handle mWindow;
    std::unique_ptr<WCurveEditor> mEditor;
    std::array<Handle,5> mFields{};
    float Value(unsigned field) const;
};
} // namespace Moho
