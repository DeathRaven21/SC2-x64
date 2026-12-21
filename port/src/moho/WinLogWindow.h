#pragma once
#include "ManagedWindows.h"
#include "ScrGotoDialog.h"
#include "WinLogTarget.h"

namespace Moho {

class CommandLine;
class WWinLogWindow;

struct WinLogWindowHost : ManagedWindowHost,ScrWindowPreferences {
    enum class Control { Group,Check,Filter,Output,Clear };
    enum class Sizer { Main,Options };
    virtual void CreateSizer(Sizer,int orientation)=0;
    virtual void CreateControl(Control,const ScrWindowSpec&)=0;
    virtual void AddControl(Sizer,int id,int proportion,int flags,int border)=0;
    virtual void AddOptions(int proportion,int flags,int border)=0;
    virtual void SetSizer(WWinLogWindow&,bool autoLayout,bool deleteOld)=0;
    virtual void SetSizeHints()=0;
    virtual void Fit()=0;
    virtual void SetRect(WindowRect,int flags)=0;
    virtual bool ReadBool(const std::string&,bool fallback)=0;
    virtual std::string ReadString(const std::string&,const std::string& fallback)=0;
    virtual void WriteBool(const std::string&,bool)=0;
    virtual void WriteString(const std::string&,const std::string&)=0;
    virtual bool Checked(int id) const=0;
    virtual void SetChecked(int id,bool on)=0;
    virtual void SetFilter(const std::wstring&)=0;
    virtual std::wstring Filter() const=0;
    virtual bool DialogShown() const=0;
    virtual void ShowDialog(bool)=0;
    virtual bool OutputShown() const=0;
    virtual void ShowOutput(bool)=0;
    virtual void ClearOutput()=0;
    virtual void TextColor(unsigned red,unsigned green,unsigned blue)=0;
    virtual void Append(const std::wstring&)=0;
    virtual int LastPosition() const=0;
    virtual void Scroll(unsigned message,unsigned argument)=0;
    virtual WindowPoint Position() const=0;
    virtual WindowSize Size() const=0;
    virtual void SizeEvent()=0;
};

class WWinLogWindow final : public WWinManagedDialog, public WinLogDialog {
public:
    WWinLogWindow(ManagedWindows&,WinLogWindowHost&,CWinLogTarget&,const CommandLine&); // 0x5251a0
    ~WWinLogWindow() override;                                                  // 0x5262a0
    bool Shown() const override { return mHost.DialogShown(); }
    void Show(bool on) override { mHost.ShowDialog(on); }
    void OnControl(int id);                                                    // 0x524810
    void OnClear();                                                             // 0x526370
    void OnFilter();                                                            // 0x5264b0
    void OnLogAddition();                                                       // 0x527390
    void OnMove();                                                              // 0x527460
    void OnSize();                                                              // 0x527580
private:
    void Refresh();                                                             // 0x526760
    void Render(const WinLogRecord&);                                           // 0x5269f0
    void Scroll();
    WinLogWindowHost& mHost;
    CWinLogTarget& mTarget;
    const CommandLine& mCommand;
    bool mInitializing=true;
    unsigned mMask=0;
    std::string mFilter;
    std::vector<std::string> mScopes;
    std::size_t mDisplayed=0;
};

} // namespace Moho
