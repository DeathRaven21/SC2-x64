#pragma once
#include "WindowHost.h"
#include "gpg/RType.h"
#include <array>
#include <memory>
#include <string>

namespace Moho {

// Values crossing the wxWidgets boundary. The dialog borrows the host and
// the reflected object. The tree owns its item data until DestroyDialog.
using RefItemId = std::uintptr_t;
struct CRefTreeItemData {
    CRefTreeItemData(gpg::RRef object,bool canEdit,const std::string& label)
        : ref(object),editable(canEdit),name(label) {}                         // 0x4d0240
    gpg::RRef ref;
    bool editable;
    std::string name;
    bool populated = false;
};

struct RefTreeColumn {
    RefTreeColumn(const wchar_t* text,int image,int width,bool shown,bool main,int align)
        : shown(shown),main(main),align(align),text(text),image(image),width(width) {}
    bool shown,main;
    int align;
    std::wstring text;
    int image,selectedImage = -1,width;
};

struct RefDialogHost {
    virtual ~RefDialogHost() = default;
    virtual void CreateDialog(int id,const char* title,WindowPoint,WindowSize,
                              std::int32_t style,const wchar_t* name) = 0;
    virtual void CreateTree(int id,WindowPoint,WindowSize,std::int32_t style,
                            const wchar_t* name) = 0;
    virtual void AddColumn(const RefTreeColumn&) = 0;
    virtual RefItemId AddRoot(const char* label) = 0;
    virtual RefItemId Append(RefItemId parent,const char* label) = 0;
    virtual void SetData(RefItemId,std::unique_ptr<CRefTreeItemData>) = 0;
    virtual CRefTreeItemData& GetData(RefItemId) = 0;
    virtual void SetHasChildren(RefItemId,bool) = 0;
    virtual void SetText(RefItemId,int column,const char*) = 0;
    virtual void Expand(RefItemId) = 0;
    virtual void EditLabel(RefItemId,int column) = 0;
    virtual void LayoutTree(int orientation,int proportion,int flags,int border) = 0;
    virtual void Show(bool) = 0;
    virtual void Close() = 0;
    virtual void DestroyDialog() = 0;
};

struct RefDialogEvent {
    RefItemId item = 0;
    const wchar_t* label = nullptr;
    bool allowed = true,cancelled = false;
};

class WRefEditDialog {
public:
    WRefEditDialog(RefDialogHost&,const gpg::RRef&,const char* title);
    ~WRefEditDialog();
    WRefEditDialog(const WRefEditDialog&) = delete;
    WRefEditDialog& operator=(const WRefEditDialog&) = delete;

    enum class Event { Close, Expand, Activate, BeginEdit, EndEdit };
    using Handler = void (WRefEditDialog::*)(RefDialogEvent&);
    struct Entry { Event event; Handler handler; };
    static const std::array<Entry,5>& GetEventTable();
    RefItemId AddItem(RefItemId parent,const gpg::RRef&,bool editable,const std::string& name);
    void Populate(RefItemId parent,const gpg::RRef&);
    void OnClose(RefDialogEvent&);
    void OnExpand(RefDialogEvent&);
    void OnActivate(RefDialogEvent&);
    void OnBeginEdit(RefDialogEvent&);
    void OnEndEdit(RefDialogEvent&);
    void SetValue(const wchar_t*);
    RefItemId current = 0;                                                    // x86 +0x174
private:
    RefDialogHost& host;
    void AddColumn(const wchar_t*,int width,bool main);
};

std::unique_ptr<WRefEditDialog> REF_Edit(RefDialogHost&,const gpg::RRef&,const char* title);

} // namespace Moho
