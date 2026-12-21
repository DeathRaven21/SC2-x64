#include "ScrFileCtrl.h"
#include "Disk.h"
#include "gpg/Str.h"
#include <fstream>
#include <sstream>

namespace Moho {

ScrFileLine::ScrFileLine(int line,const std::string& source) : mSource(source) {
    std::ostringstream number;
    number<<line;
    mNumber=number.str();
    // The original searches the narrow string. A UTF-8 character may
    // advance more than one column when calculating a tab stop.
    for (auto i=mSource.find('\t');i!=std::string::npos;i=mSource.find('\t',i))
        mSource.replace(i,1,4-(i&3),' ');
}

std::unique_ptr<std::istream> ScrFileHost::OpenText(const std::string& resolved) {
    return std::make_unique<std::ifstream>(resolved);
}

ScrFileCtrl::ScrFileCtrl(ScrFileHost& host,CVirtualFileSystem& fs,ScrBreakpoints& points)
    : mHost(host),mFileSystem(fs),mBreakpoints(points) {
    int id=host.CreateList(*this,-1,{},{},0x2a20,L"wxListCtrl");
    host.CreateImages(24,12,true,5);
    for (const auto* icon:{"/coderes/engine/dbg_cursor.bmp",
                           "/coderes/engine/dbg_cursor_enabled.bmp",
                           "/coderes/engine/dbg_cursor_disabled.bmp",
                           "/coderes/engine/dbg_break_enabled.bmp",
                           "/coderes/engine/dbg_break_disabled.bmp"}) {
        host.AddImage(gpg::STR_Utf8ToWide(fs.Resolve(icon).c_str()),1);
    }
    host.SetImages(1);
    host.InsertColumn(0,L"image",0,32);
    host.InsertColumn(1,L"line",0,64);
    host.InsertColumn(2,L"source",0,-1);
    host.BindBreakpointToggle(id);
}

ScrFileCtrl::~ScrFileCtrl() {
    mLines.clear();
    mHost.DestroyList();
}

bool ScrFileCtrl::Load(const std::string& source) {
    Clear();
    if (source.empty()) return false;
    auto resolved=mFileSystem.Resolve(source.c_str());
    if (resolved.empty()) return false;
    auto input=mHost.OpenText(resolved);
    if (!input || !*input) return false;
    char buffer[1024];
    for (;;) {
        input->getline(buffer,sizeof buffer);
        // Even a non-empty last line is omitted if no delimiter was read.
        if (input->bad() || input->eof()) break;
        if (input->gcount()==0) break;
        mLines.emplace_back(Count()+1,buffer);
        // The original loop checks badbit and eofbit only. Stop on a
        // truncated line instead of retrying a stream stuck in failbit.
        if (input->fail()) break;
    }
    mSource=source;
    ApplyBreakpoints();
    mHost.SetItemCount(Count());
    return true;
}

void ScrFileCtrl::Select(int row) {
    mHost.SetItemState(row,6,6);
    mHost.EnsureVisible(row);
}
void ScrFileCtrl::Goto(int line) {
    if (line>0 && line<=Count()) Select(line-1);
}
void ScrFileCtrl::Search(const std::string& text,int first,int direction) {
    for (int i=first;i>=0 && i<Count();i+=direction) {
        if (mLines[i].mSource.find(text)!=std::string::npos) {
            Select(i);
            break;
        }
    }
}
void ScrFileCtrl::Find(const std::string& text) { Search(text,0,1); }
void ScrFileCtrl::FindNext(const std::string& text) {
    int row=mHost.NextItem(-1,1,4);
    if (row>=0 && row<Count()) Search(text,row+1,1);
}
void ScrFileCtrl::FindPrevious(const std::string& text) {
    int row=mHost.NextItem(-1,1,4);
    if (row>=0 && row<Count()) Search(text,row-1,-1);
}

void ScrFileCtrl::EnableBreakpoints(bool enabled) {
    for (int i=0;i<Count();++i) {
        auto& image=mLines[i].mImage;
        if (image==ScrFileLine::CursorEnabled || image==ScrFileLine::CursorDisabled)
            image=enabled?ScrFileLine::CursorEnabled:ScrFileLine::CursorDisabled;
        else if (image==ScrFileLine::Enabled || image==ScrFileLine::Disabled)
            image=enabled?ScrFileLine::Enabled:ScrFileLine::Disabled;
        mHost.Refresh(i);
    }
}
void ScrFileCtrl::RemoveBreakpoint(int line) {
    if (line<1 || line>Count()) return;
    auto& image=mLines[line-1].mImage;
    if (image==ScrFileLine::CursorEnabled || image==ScrFileLine::CursorDisabled)
        image=ScrFileLine::Cursor;
    else if (image==ScrFileLine::Enabled || image==ScrFileLine::Disabled)
        image=ScrFileLine::None;
    mHost.Refresh(line-1);
}
void ScrFileCtrl::ClearBreakpoints() {
    for (int i=0;i<Count();++i) RemoveBreakpoint(i+1);
}
void ScrFileCtrl::Clear() {
    mLines.clear();
    mHost.SetItemCount(0);
    mCurrent=0;
}
bool ScrFileCtrl::SetCurrent(int line) {
    if (line<1 || line>Count()) return false;
    mCurrent=line;
    auto& image=mLines[line-1].mImage;
    if (image==ScrFileLine::None) image=ScrFileLine::Cursor;
    else if (image==ScrFileLine::Enabled) image=ScrFileLine::CursorEnabled;
    else if (image==ScrFileLine::Disabled) image=ScrFileLine::CursorDisabled;
    mHost.Refresh(line-1);
    mHost.EnsureVisible(line-1);
    return true;
}
void ScrFileCtrl::ClearCurrent() {
    if (mCurrent<1) return;
    int row=mCurrent-1;
    mCurrent=0;
    auto& image=mLines[row].mImage;
    if (image==ScrFileLine::Cursor) image=ScrFileLine::None;
    else if (image==ScrFileLine::CursorEnabled) image=ScrFileLine::Enabled;
    else if (image==ScrFileLine::CursorDisabled) image=ScrFileLine::Disabled;
    mHost.Refresh(row);
}
int ScrFileCtrl::Image(int row) const {
    return row>=0 && row<Count()?mLines[row].mImage:ScrFileLine::None;
}
std::wstring ScrFileCtrl::Text(int row,int column) const {
    if (row<0 || row>=Count()) return {};
    const auto& item=mLines[row];
    if (column==1) return gpg::STR_Utf8ToWide(item.mNumber.c_str());
    if (column==2) return gpg::STR_Utf8ToWide(item.mSource.c_str());
    return {};
}
ScrRowStyle ScrFileCtrl::Style(int row) const {
    return {0,row%2?0xf7f7ffu:0xfefeffu,10,70,90,90,false,L"Courier New",0};
}
void ScrFileCtrl::Toggle(int row) {
    if (row<0 || row>=Count()) return;
    auto& image=mLines[row].mImage;
    const bool add=image==ScrFileLine::None || image==ScrFileLine::Cursor;
    if (add) {
        image=image==ScrFileLine::None?ScrFileLine::Enabled:ScrFileLine::CursorEnabled;
        mBreakpoints.Add(ScrBreakpoint(mSource,row+1));
    } else {
        image=image==ScrFileLine::Enabled || image==ScrFileLine::Disabled?
            ScrFileLine::None:ScrFileLine::Cursor;
        mBreakpoints.Remove(ScrBreakpoint(mSource,row+1));
    }
    mHost.Refresh(row);
}
void ScrFileCtrl::OnSize(WindowSize size) {
    mHost.SetColumnWidth(2,int(std::uint32_t(size.width)-100u));
}
void ScrFileCtrl::ApplyBreakpoints() {
    std::vector<ScrBreakpoint> points;
    mBreakpoints.ForSource(mSource,points);
    for (const auto& p:points) {
        if (p.mLine>=1 && p.mLine<=Count())
            mLines[p.mLine-1].mImage=p.mEnabled?ScrFileLine::Enabled:ScrFileLine::Disabled;
    }
}

} // namespace Moho
