#include "../src/moho/RefEditDialog.h"
#include "ref_native.h"
#include "ref_fixture.h"
#include "refedit_trace.h"

namespace reftest {
using namespace Moho;
struct View : Trace, RefDialogHost {
    std::unique_ptr<CRefTreeItemData> items[32];
    std::unique_ptr<WRefEditDialog> dialog;

    View(const Ref& root,const char* title) : dialog(REF_Edit(*this,root,title)) {
        Check(dialog->current==0);
    }
    ~View() override { dialog.reset(); }
    void CreateDialog(int id,const char* title,WindowPoint p,WindowSize s,int style,
                      const wchar_t* name) override {
        Window(id,title,p.x,p.y,s.width,s.height,style,name);
    }
    void CreateTree(int id,WindowPoint p,WindowSize s,int style,const wchar_t* name) override {
        Window(id,"",p.x,p.y,s.width,s.height,style,name);
    }
    void AddColumn(const RefTreeColumn& c) override {
        Column(c.text.c_str(),c.image,c.selectedImage,c.width,c.shown,c.main,c.align);
    }
    RefItemId AddRoot(const char* s) override { return Item(0,s); }
    RefItemId Append(RefItemId parent,const char* s) override { return Item(unsigned(parent),s); }
    void SetData(RefItemId id,std::unique_ptr<CRefTreeItemData> d) override {
        Check(id && id<32 && !items[id]);
        Data(unsigned(id),d->editable,d->name.c_str(),d->populated);
        items[id]=std::move(d);
    }
    CRefTreeItemData& GetData(RefItemId id) override {
        Check(id && id<32 && items[id]);
        Lookup(unsigned(id));
        return *items[id];
    }
    void SetHasChildren(RefItemId id,bool v) override { Children(unsigned(id),v); }
    void SetText(RefItemId id,int col,const char* text) override { TextAt(unsigned(id),col,text); }
    void Expand(RefItemId id) override { ExpandItem(unsigned(id)); }
    void EditLabel(RefItemId id,int col) override { Edit(unsigned(id),col); }
    void LayoutTree(int dir,int prop,int flags,int border) override { Layout(dir,prop,flags,border); }
    void Show(bool b) override { Visible(b); }
    void Close() override { Finish(); }
    void DestroyDialog() override {
        for (auto& item:items) item.reset();
        Destroy();
    }
    bool Event(int index,unsigned id,const wchar_t* text=L"",bool allowed=true,bool cancelled=false) {
        auto entry=WRefEditDialog::GetEventTable().at(index);
        Check(int(entry.event)==index);
        RefDialogEvent event{id,text,allowed,cancelled};
        ((*dialog).*entry.handler)(event);
        return event.allowed;
    }
    void Set(unsigned id,const wchar_t* text) {
        dialog->current=id;
        dialog->SetValue(text);
    }
    void Extra(unsigned parent,const Ref& ref,bool edit,const char* label) {
        auto id=dialog->AddItem(parent,ref,edit,label);
        Check(id==count);
    }
};
} // namespace reftest
#include "refedit_script.inc"
int main(int argc,char** argv) { reftest::Run(argc>1 ? std::atoi(argv[1]) : 512); }
