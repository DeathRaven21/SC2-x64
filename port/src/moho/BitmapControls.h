#pragma once
#include "WindowHost.h"
#include <memory>

namespace Moho {

struct WindowBitmapData {
    int width,height;
    std::uintptr_t handle;
};

// Bitmap copies keep the platform data alive. A host can supply a custom
// shared_ptr deleter for its bitmap handle.
struct WindowBitmap {
    std::shared_ptr<const WindowBitmapData> data;
    bool IsOk() const { return data && data->handle; }                        // 0x52ce40
    int Width() const { return data?data->width:0; }                          // 0x52ce60
    int Height() const { return data?data->height:0; }                        // 0x52ce70
};

struct BitmapDC {
    virtual ~BitmapDC()=default;
    virtual void DrawBitmap(const WindowBitmap&,int x,int y,bool useMask)=0;
};

void TileBitmap(BitmapDC&,const WindowBitmap&,WindowRect);                     // 0x52d2b0

class WBitmapPanel;
class WBitmapCheckBox;

struct BitmapControlHost {
    using Handle=std::uintptr_t;
    virtual ~BitmapControlHost()=default;
    // Bind the panel's erase-background event or the button's command event
    // to the supplied object. Use the default validator for bitmap buttons.
    virtual void CreatePanel(WBitmapPanel&,Handle parent,int id,WindowPoint,WindowSize,
                             unsigned style,const wchar_t* name)=0;
    virtual void CreateButton(WBitmapCheckBox&,Handle parent,int id,const WindowBitmap&,
                              WindowPoint,WindowSize,unsigned style,const wchar_t* name)=0;
    virtual WindowSize ClientSize(WBitmapPanel&)=0;
    virtual void UpdateBitmaps(WBitmapCheckBox&)=0;
    virtual void Refresh(WBitmapCheckBox&,bool erase,const WindowRect* rect)=0;
    virtual void DestroyPanel(WBitmapPanel&)=0;
    virtual void DestroyButton(WBitmapCheckBox&)=0;
};

class WBitmapPanel {
public:
    // The caller retains ownership of the bitmap object for the panel lifetime.
    WBitmapPanel(BitmapControlHost&,BitmapControlHost::Handle parent,const WindowBitmap*);
    ~WBitmapPanel();
    WBitmapPanel(const WBitmapPanel&)=delete;
    WBitmapPanel& operator=(const WBitmapPanel&)=delete;
    void OnEraseBackground(BitmapDC&,bool& skip);                              // 0x52d430
private:
    BitmapControlHost& mHost;
    const WindowBitmap* mBitmap;
};

class WBitmapCheckBox {
public:
    WBitmapCheckBox(BitmapControlHost&,BitmapControlHost::Handle parent,int id,
                    const WindowBitmap& bitmap);
    ~WBitmapCheckBox();
    WBitmapCheckBox(const WBitmapCheckBox&)=delete;
    WBitmapCheckBox& operator=(const WBitmapCheckBox&)=delete;
    void SetNormalBitmap(const WindowBitmap&);
    void SetSelectedBitmap(const WindowBitmap&);
    const WindowBitmap& NormalBitmap() const { return mNormal; }
    const WindowBitmap& SelectedBitmap() const { return mSelected; }
    bool Checked() const { return mChecked; }
    void SetChecked(bool value);                                              // 0x52d5b0
    void OnButton(bool& skip);                                                // 0x52d6a0
private:
    BitmapControlHost& mHost;
    WindowBitmap mNormal,mSelected;
    bool mChecked=false;
};

} // namespace Moho
