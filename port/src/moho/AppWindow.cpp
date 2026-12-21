#include "AppWindow.h"
#include "gpg/Str.h"
#include <cwchar>

namespace Moho {
namespace {
constexpr unsigned UnicodeText=13;
struct Close {
    AppWindowHost& host;
    ~Close() { host.CloseClipboardForApp(); }
};
struct Block {
    AppWindowHost& host;
    AppWindowHost::Handle handle;
    ~Block() { if (handle) host.Release(handle); }
};
struct Unlock {
    AppWindowHost& host;
    AppWindowHost::Handle handle;
    ~Unlock() { host.Unlock(handle); }
};
}

std::string AppWindowServices::ClipboardText() const {
    const auto owner=Owner();
    if (!mHost.FormatAvailable(UnicodeText) || !mHost.OpenClipboardFor(owner)) return {};
    Close close{mHost};
    auto handle=mHost.GetData(UnicodeText);
    if (!handle) return {};
    auto* data=mHost.Lock(handle);
    if (!data) return {};
    Unlock unlock{mHost,handle};
    return gpg::STR_WideToUtf8(data);
}

bool AppWindowServices::SetClipboardText(const wchar_t* text) {
    if (!text) return false;
    const auto length=std::wcslen(text);
    Block block{mHost,mHost.Allocate(0x2042,(length+1)*sizeof(wchar_t))};
    // 0x5237c6 sets AL before testing the allocation.
    if (!block.handle) return true;
    auto* data=mHost.Lock(block.handle);
    if (!data) return false; // avoid the original's null destination write
    std::wmemcpy(data,text,length+1);
    mHost.Unlock(block.handle);
    if (!mHost.OpenClipboardFor(Owner())) return false;
    Close close{mHost};
    if (!mHost.ClearClipboard() || !mHost.PublishData(UnicodeText,block.handle)) return false;
    block.handle=0;
    return true;
}

int AppWindowServices::Dialog(const char* title,const char* text,unsigned flags) const {
    const auto owner=Owner();
    const auto caption=gpg::STR_Utf8ToWide(title);
    const auto body=gpg::STR_Utf8ToWide(text);
    return mHost.Dialog(owner,body.c_str(),caption.c_str(),flags);
}
void AppWindowServices::Message(const char* title,const char* text) const {
    Dialog(title,text,0x40000);
}
bool AppWindowServices::Confirm(const char* title,const char* text) const {
    return Dialog(title,text,0x40004)==6;
}

} // namespace Moho
