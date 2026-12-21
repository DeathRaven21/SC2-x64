#pragma once
#include "EmitterEditor.h"
#include "ManagedWindows.h"

namespace Moho {
class WEmitterWx;
class UserEntity;

struct EmitterEditorHost : ManagedWindowHost,CurvePanelHost,EmitterPreviewHost {
    using Handle=CurveEditorHost::Handle;
    struct Accelerator { int flags,key,id; };
    struct FileSelection { std::wstring directory,path,name; };
    virtual bool SelectFile(Handle,const wchar_t* title,const std::wstring& directory,
                            const wchar_t* filter,int style,FileSelection&)=0;
    virtual void Message(Handle,const wchar_t* text,const wchar_t* caption,int style)=0;
    virtual void SetTitle(Handle,const wchar_t*)=0;
    virtual void FloatControl(unsigned value,unsigned mask)=0;
    virtual std::string Resolve(const char* name);
    virtual std::string ToVirtual(const char* path);
    virtual Handle FrameWindow(WEmitterWx&)=0;
    virtual Sim& AcquireSim()=0;
    virtual void ReleaseSim()=0;
    virtual Handle CreateMenu(int style)=0;
    virtual void AppendItem(Handle,int id,const wchar_t* label,bool checkable)=0;
    virtual void AppendSeparator(Handle)=0;
    virtual void SetAccelerators(Handle,const std::array<Accelerator,7>&)=0;
    virtual Handle CreateMenuBar()=0;
    virtual void AppendMenu(Handle bar,Handle menu,const wchar_t* name)=0;
    virtual void SetMenuBar(Handle frame,Handle bar)=0;
    virtual void SetText(Handle,const wchar_t*) override=0;
    virtual WindowSize GetSize(Handle)=0;
    virtual void SetSize(Handle,WindowRect,int flags)=0;
    virtual Handle CreateCombo(Handle,int id,const wchar_t* initial,int style,const wchar_t* name)=0;
    virtual void AppendChoice(Handle,const wchar_t*)=0;
    virtual Handle CreateCheckBox(Handle,int id,const wchar_t* text,int style,const wchar_t* name)=0;
    virtual void SetCheckBox(Handle,bool)=0;
    virtual void SetLabelColour(Handle,const wchar_t* colour)=0;
    virtual Handle CreateSlider(Handle,int id,int value,int low,int high,int style,const wchar_t* name)=0;
    virtual Handle CreateNotebook(Handle,int id,int style,const wchar_t* name)=0;
    virtual Handle CreateNotebookSizer(Handle book)=0;
    virtual Handle CreatePage(Handle book,const wchar_t* name)=0;
    virtual void AddPage(Handle book,Handle page,const wchar_t* text,bool select,int image)=0;
};

class WEmitterWx : public WWinManagedFrame {
public:
    using Handle=EmitterEditorHost::Handle;
    enum class Event { Text,Choice,Check,Scroll,Update,Curve,Menu };
    enum class Action { Change,Play,Scroll,Update,Menu };
    struct Binding { int first,last;Event event;Action action; };
    static const std::array<Binding,10>& EventTable();                          // 0x74c750
    WEmitterWx(ManagedWindows&,EmitterEditorHost&,const gpg::Vector3&,UserEntity*,const char* bone); // 0x745450
    ~WEmitterWx() override;                                                    // 0x748d20, 0x74c730
    void OnMenu(int id);                                                       // 0x74ad50
    void Dispatch(Action,int id);
    EmitterPreview& Preview() { return mPreview; }
private:
    EmitterEditorHost& mHost;
    Handle mFrame;
    EmitterPreview mPreview;
    Handle mMenuBar{},mFile{};
    std::wstring mBlueprintDirectory,mTextureDirectory,mPath,mFileName;
    void OpenBlueprint();
    void OpenTexture(unsigned);
    void SaveBlueprint();
    void CreateMenus();
    void CreateControls();
    Handle CreateSlider();                                                     // 0x7427b0
    Handle CreateCombo();                                                      // 0x7428e0
    void NarrowText(Handle);                                                   // 0x745400
};
} // namespace Moho
