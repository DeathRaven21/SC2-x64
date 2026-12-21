#include "RefEditDialog.h"
#include "RefDigest.h"
#include "gpg/Str.h"

namespace Moho {

const std::array<WRefEditDialog::Entry,5>& WRefEditDialog::GetEventTable() {    // 0x4d0330
    static const std::array<Entry,5> table{{
        {Event::Close,&WRefEditDialog::OnClose},
        {Event::Expand,&WRefEditDialog::OnExpand},
        {Event::Activate,&WRefEditDialog::OnActivate},
        {Event::BeginEdit,&WRefEditDialog::OnBeginEdit},
        {Event::EndEdit,&WRefEditDialog::OnEndEdit}
    }};
    return table;
}

void WRefEditDialog::AddColumn(const wchar_t* text,int width,bool main) {       // 0x4d0170
    host.AddColumn(RefTreeColumn(text,-1,width,true,main,0));
}

WRefEditDialog::WRefEditDialog(RefDialogHost& h,const gpg::RRef& ref,const char* title)
    : host(h) {                                                               // 0x4d0340
    host.CreateDialog(-1,title,{},{640,480},0x20000840,L"dialog");
    try {
        host.CreateTree(-1,{},{},0x2e09,L"treelistctrl");
        AddColumn(L"Property",200,true);
        AddColumn(L"Value",200,false);
        AddColumn(L"Description",600,false);
        host.Expand(AddItem(0,ref,true,""));
        host.LayoutTree(8,1,0x20f0,0);
    } catch (...) {
        host.DestroyDialog();
        throw;
    }
}

WRefEditDialog::~WRefEditDialog() { host.DestroyDialog(); }                   // 0x4d0660

RefItemId WRefEditDialog::AddItem(RefItemId parent,const gpg::RRef& ref,
                                   bool editable,const std::string& name) {    // 0x4d0690
    auto id=parent ? host.Append(parent,name.c_str()) : host.AddRoot(name.c_str());
    host.SetData(id,std::make_unique<CRefTreeItemData>(ref,editable,name));
    auto index=ref.mType->IsIndexed();
    if (!ref.mType->mFields.empty() || (index && index->GetCount(ref.mObj)!=0))
        host.SetHasChildren(id,true);
    return id;
}

void WRefEditDialog::Populate(RefItemId parent,const gpg::RRef& ref) {         // 0x4d07e0
    auto count=ref.mType->mFields.size();
    for (unsigned i=0;i<count;++i) {
        const auto& field=ref.mType->mFields[i];
        auto child=REF_GetField(ref,i);
        auto id=AddItem(parent,child,(field.mV&3)==3,field.mName);
        host.SetText(id,1,REF_GetLexical(child).c_str());
        host.SetText(id,2,field.mDesc);
    }
    if (ref.mType->IsIndexed()) {
        auto& data=host.GetData(parent);
        int n=REF_GetCount(ref);
        for (int i=0;i<n;++i) {
            auto name=gpg::STR_Printf("[%d] = ",i);
            AddItem(parent,REF_Subscript(ref,i),data.editable,name);
        }
    }
}

void WRefEditDialog::OnClose(RefDialogEvent&) { host.Close(); }              // 0x4d0ab0

void WRefEditDialog::OnExpand(RefDialogEvent& event) {                         // 0x4d0ac0
    auto& data=host.GetData(event.item);
    if (!data.populated) {
        data.populated=true;
        Populate(event.item,data.ref);
    }
}

void WRefEditDialog::OnActivate(RefDialogEvent& event) {                       // 0x4d0b00
    if (host.GetData(event.item).editable) host.EditLabel(event.item,1);
}

// Independent of the tree's end-edit callback. This path refreshes the
// displayed value even if the type refused the new lexical representation.
void WRefEditDialog::SetValue(const wchar_t* text) {                           // 0x4d0b40
    auto& ref=host.GetData(current).ref;
    ref.mType->SetLexical(ref,gpg::STR_WideToUtf8(text).c_str());
    host.SetText(current,1,REF_GetLexical(ref).c_str());
}

void WRefEditDialog::OnBeginEdit(RefDialogEvent& event) {                      // 0x4d0c70
    if (!host.GetData(event.item).editable) event.allowed=false;
}

void WRefEditDialog::OnEndEdit(RefDialogEvent& event) {                        // 0x4d0ca0
    auto& ref=host.GetData(event.item).ref;
    if (!event.cancelled) ref.mType->SetLexical(ref,gpg::STR_WideToUtf8(event.label).c_str());
}

std::unique_ptr<WRefEditDialog> REF_Edit(RefDialogHost& host,const gpg::RRef& ref,
                                        const char* title) {              // 0x4d0d50
    auto dialog=std::make_unique<WRefEditDialog>(host,ref,title);
    host.Show(true);
    return dialog;
}
} // namespace Moho
