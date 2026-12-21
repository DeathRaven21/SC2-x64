#include "BitmapControls.h"

namespace Moho {

void TileBitmap(BitmapDC& dc,const WindowBitmap& bitmap,WindowRect rect) {
    const int dx=bitmap.Width(),dy=bitmap.Height();
    // A malformed bitmap must not stall the window thread. The original
    // advances unconditionally by these dimensions, even on the last tile.
    if (dx<=0 || dy<=0) return;
    const int right=static_cast<int>(unsigned(rect.x)+unsigned(rect.width));
    const int bottom=static_cast<int>(unsigned(rect.y)+unsigned(rect.height));
    for (std::int64_t x=rect.x;x<right;x+=dx)
        for (std::int64_t y=rect.y;y<bottom;y+=dy)
            dc.DrawBitmap(bitmap,int(x),int(y),false);
}

// 0x52d350..0x52d430
WBitmapPanel::WBitmapPanel(BitmapControlHost& host,BitmapControlHost::Handle parent,
                           const WindowBitmap* bitmap)
    : mHost(host),mBitmap(bitmap) {
    mHost.CreatePanel(*this,parent,-1,{},{},0x280000,L"panel");
}
WBitmapPanel::~WBitmapPanel() { mHost.DestroyPanel(*this); }

void WBitmapPanel::OnEraseBackground(BitmapDC& dc,bool& skip) {
    if (!mBitmap || !mBitmap->IsOk()) {
        skip=true;
        return;
    }
    const auto size=mHost.ClientSize(*this);
    TileBitmap(dc,*mBitmap,{0,0,size.width,size.height});
}

// 0x52d4b0..0x52d570
WBitmapCheckBox::WBitmapCheckBox(BitmapControlHost& host,BitmapControlHost::Handle parent,
                                 int id,const WindowBitmap& bitmap)
    : mHost(host),mNormal(bitmap) {
    mHost.CreateButton(*this,parent,id,mNormal,{},{},0,L"button");
}
WBitmapCheckBox::~WBitmapCheckBox() {
    mSelected={};
    mNormal={};
    mHost.DestroyButton(*this);
}

void WBitmapCheckBox::SetNormalBitmap(const WindowBitmap& bitmap) {
    mNormal=bitmap;
    mHost.UpdateBitmaps(*this);
}
void WBitmapCheckBox::SetSelectedBitmap(const WindowBitmap& bitmap) {
    mSelected=bitmap;
    mHost.UpdateBitmaps(*this);
}
void WBitmapCheckBox::SetChecked(bool value) {
    if (value==mChecked) return;
    // Each assignment triggers an update. Both updates and the refresh see
    // the old check state, including when the two bitmaps are aliases.
    const auto selected=mSelected;
    const auto normal=mNormal;
    SetNormalBitmap(selected);
    SetSelectedBitmap(normal);
    mHost.Refresh(*this,true,nullptr);
    mChecked=value;
}
void WBitmapCheckBox::OnButton(bool& skip) {
    SetChecked(!mChecked);
    skip=true;
}

} // namespace Moho
