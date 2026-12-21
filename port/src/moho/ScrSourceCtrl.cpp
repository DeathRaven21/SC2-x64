#include "ScrSourceCtrl.h"
#include "Path.h"
#include "gpg/Str.h"

namespace Moho {

ScrSourceCtrl::ScrSourceCtrl(ScrSourceHost& host,CVirtualFileSystem& fs,ScrBreakpoints& points)
    : mHost(host),mFileSystem(fs),mBreakpoints(points) {
    host.CreateBook(202,{},{},0,L"ScrSourceCtrl");
}
ScrSourceCtrl::~ScrSourceCtrl() {
    mPages.clear();
    mHost.DestroyBook();
}

ScrFileCtrl* ScrSourceCtrl::At(int index) const {
    if (index<0 || index>=Count()) return nullptr;
    return mPages[index]->file.get();
}
ScrFileCtrl* ScrSourceCtrl::Active() const { return At(mHost.Selection()); }
int ScrSourceCtrl::Lookup(const std::string& path) const {
    for (int i=0;i<Count();++i)
        if (mPages[i]->file->Source()==path) return i;
    return -1;
}

bool ScrSourceCtrl::Open(const std::string& path) {
    int index=Lookup(path);
    if (index>=0) {
        mHost.SelectPage(index);
        return true;
    }
    auto page=std::make_unique<Page>();
    page->host=mHost.NewFile();
    if (!page->host) return false;
    page->file=std::make_unique<ScrFileCtrl>(*page->host,mFileSystem,mBreakpoints);
    if (!page->file->Load(path)) return false;
    mPages.push_back(std::move(page));
    auto title=gpg::STR_Utf8ToWide(PATH_FileName(path.c_str(),false).c_str());
    mHost.AddPage(*mPages.back()->host,title,true,-1);
    return true;
}
void ScrSourceCtrl::Remove(int index) {
    if (!At(index)) return;
    mHost.RemovePage(index);
    mPages.erase(mPages.begin()+index);
}
void ScrSourceCtrl::Close(const std::string& path) { Remove(Lookup(path)); }
void ScrSourceCtrl::CloseActive() { Remove(mHost.Selection()); }
void ScrSourceCtrl::Reload() {
    for (auto& page:mPages) page->file->Load(page->file->Source());
}
std::string ScrSourceCtrl::SelectedName() const {
    auto* file=Active();
    return file?file->Source():std::string();
}
void ScrSourceCtrl::Find(const std::string& text) {
    if (auto* file=Active()) file->Find(text);
}
void ScrSourceCtrl::FindNext(const std::string& text) {
    if (auto* file=Active()) file->FindNext(text);
}
void ScrSourceCtrl::FindPrevious(const std::string& text) {
    if (auto* file=Active()) file->FindPrevious(text);
}
void ScrSourceCtrl::Goto(int line) {
    if (auto* file=Active()) file->Goto(line);
}
void ScrSourceCtrl::EnableBreakpoints(bool enabled) {
    for (auto& page:mPages) page->file->EnableBreakpoints(enabled);
}
void ScrSourceCtrl::RemoveBreakpoint(const std::string& path,int line) {
    if (auto* file=At(Lookup(path))) file->RemoveBreakpoint(line);
}
void ScrSourceCtrl::ClearBreakpoints() {
    for (auto& page:mPages) page->file->ClearBreakpoints();
}
bool ScrSourceCtrl::SetCurrent(const std::string& source,int line) {
    ClearCurrent();
    // Only this path folds the lookup argument. Open records exact names.
    const int index=Lookup(gpg::STR_ToLower(source.c_str()));
    auto* file=At(index);
    if (!file) return false;
    mHost.SelectPage(index);
    return file->SetCurrent(line);
}
void ScrSourceCtrl::ClearCurrent() {
    for (auto& page:mPages) page->file->ClearCurrent();
}

} // namespace Moho
