#include "ref_view.h"
#include <cwchar>
#include "../ref_fixture.h"
#include "../refedit_trace.h"

namespace reftest {
// wxString is only a borrowed value in this fixture. A permanent refcount
// lets the real column and dialog wrappers execute their release paths.
struct Label {
    int refs=-1;
    U size=0,capacity=0;
    union { char bytes[192]; wchar_t wide[96]; };
};
struct WidgetString {
    union { const char* bytes; const wchar_t* wide; };
};
struct ColumnInfo {
    U vptr,data;
    bool shown,main;
    int align;
    WidgetString text;
    int image,selected,width;
};
struct ItemData {
    U vptr,id;
    Ref ref;
    bool editable;
    Text name;
    bool populated;
};
static_assert(sizeof(ItemData)==0x34 && sizeof(ColumnInfo)==0x20);
struct View : Trace {
    static inline View* active=nullptr;
    U *dialog=nullptr,*tree=nullptr,*sizer=nullptr;
    int orientation=0;
    unsigned next=0;
    Label labels[96];
    ItemData* items[32]{};
    const U* table=nullptr;
    View(const Ref& root,const char* title) {
        active=this;
        Call(0x4d0d50,{},{P(&root),P(title)});
        Check(dialog && dialog[0]==0x1345efc && dialog[0x170/4]==P(tree) && !dialog[0x174/4]);
        auto eventTable=reinterpret_cast<U*>(Call(0x4d0330,{0,P(dialog)}));
        Check(eventTable[0]==0x12ed360);
        table=reinterpret_cast<U*>(eventTable[1]);
    }
    ~View() {
        Call(0x4d0660,{0,P(dialog)},{1});
        active=nullptr;
    }
    static Label& NewLabel() {
        Check(active->next<96);
        return active->labels[active->next++];
    }
    static WidgetString* __thiscall WideLabel(WidgetString* s,const wchar_t* p,U conv,int len) {
        auto& label=NewLabel();
        Check(!conv && len==-101 && std::wcslen(p)<96);
        std::wcscpy(label.wide,p);
        s->wide=label.wide;
        return s;
    }
    static WidgetString* __thiscall ByteLabel(WidgetString* s,const char* p,U conv,int len) {
        auto& label=NewLabel();
        Check(conv==0x14fe5f8 && len==-101 && std::strlen(p)<192);
        std::strcpy(label.bytes,p);
        s->bytes=label.bytes;
        return s;
    }
    static WidgetString* __thiscall CopyLabel(WidgetString* s,WidgetString* src) {
        *s=*src;
        return s;
    }
    static void* __thiscall Begin(void* p) { return p; }
    static bool __thiscall Create(U* self,U parent,int id,WidgetString* title,int* p,int* s,
                                  int style,WidgetString* name) {
        Check(!parent && *self==0x12ed5ac);
        active->dialog=self;
        Window(id,title->bytes,p[0],p[1],s[0],s[1],style,name->wide);
        return true;
    }
    static bool __thiscall Tree(U* self,U* parent,int id,int* p,int* s,
                                int style,U validator,WidgetString* name) {
        Check(parent==active->dialog && *self==0x12ed85c && validator==0x15783d4);
        active->tree=self;
        Window(id,"",p[0],p[1],s[0],s[1],style,name->wide);
        return true;
    }
    static void __thiscall AddColumn(U* self,ColumnInfo* col) {
        Check(self==active->tree && col->vptr==0x12ed844 && !col->data);
        Column(col->text.wide,col->image,col->selected,col->width,col->shown,col->main,col->align);
    }
    static U* __thiscall Append(U* self,U* out,U* parent,WidgetString* label,int image,int sel,U data) {
        Check(self==active->tree && image==-1 && sel==-1 && !data);
        *out=active->Item(*parent,label->bytes);
        return out;
    }
    static U* __thiscall AddRoot(U* self,U* out,WidgetString* label,int image,int sel,U data) {
        U parent=0;
        return Append(self,out,&parent,label,image,sel,data);
    }
    static void __thiscall SetData(U* self,U* id,ItemData* d) {
        Check(self==active->tree && *id && *id<32 && !active->items[*id] && d->vptr==0x1345ef4 && !d->id);
        Data(*id,d->editable,reftest::Data(d->name),d->populated);
        active->items[*id]=d;
    }
    static ItemData* __thiscall GetData(U* self,U* id) {
        Check(self==active->tree && *id && *id<32 && active->items[*id]);
        Lookup(*id);
        return active->items[*id];
    }
    static void __thiscall HasChildren(U*,U* id,bool b) { Children(*id,b); }
    static void __thiscall SetText(U*,U* id,int col,WidgetString* text) { TextAt(*id,col,text->bytes); }
    static void __thiscall Expand(U*,U* id) { ExpandItem(*id); }
    static void __thiscall EditLabel(U*,U* id,int col) { Edit(*id,col); }
    static void __thiscall Add(U* self,U* tree,int prop,int flags,int border,U data) {
        Check(self==active->sizer && tree==active->tree && !data);
        Layout(active->orientation,prop,flags,border);
    }
    static U* __thiscall Sizer(U* self,int dir) {
        static U slots[7]={0,0,0,0,0,0,P(reinterpret_cast<void*>(Add))};
        *self=P(slots);
        active->orientation=dir;
        return active->sizer=self;
    }
    static void __thiscall SetSizer(U* self,U* sizer,bool fit) {
        Check(self==active->dialog && sizer==active->sizer && fit);
    }
    static bool __thiscall Show(U* self,bool b) { Check(self==active->dialog); Visible(b); return true; }
    static bool __thiscall Close(U* self) { Check(self==active->dialog); Finish(); return true; }
    static void __thiscall End(U* self) {
        Check(self==active->dialog);
        for (auto item:active->items) if (item) Call(0x4d02c0,{0,P(item)},{1});
        Call(0x4d0210,{0,P(active->tree)},{1});
        std::free(active->sizer);
        Destroy();
    }
    bool Event(int index,unsigned id,const wchar_t* text=L"",bool allowed=true,bool cancelled=false) {
        U event[36]{};
        event[0x34/4]=allowed;
        event[0x74/4]=id;
        event[0x84/4]=P(text);
        event[0x88/4]=cancelled;
        auto entry=table+5*index;
        Check(entry[0]==U(-1) && entry[1]==U(-1) && !entry[3]);
        Call(entry[2],{0,P(dialog)},{P(event)});
        return event[0x34/4]!=0;
    }
    void Set(unsigned id,const wchar_t* text) {
        dialog[0x174/4]=id;
        Call(0x4d0b40,{},{P(dialog),P(&text)});
    }
    void Extra(unsigned parent,const Ref& ref,bool edit,const char* label) {
        Text name;
        name.assign(label,std::strlen(label));
        unsigned out=0;
        Call(0x4d0690,{0,P(&parent),0,0,0,P(&out)},{P(dialog),P(&ref),U(edit),P(&name)});
        Check(out==count);
    }
    static void Redirect() {
        auto hook=[](U address,auto target) { HookJump(address,reinterpret_cast<void*>(target)); };
        hook(0xcbef10,WideLabel);
        hook(0xcbefa0,ByteLabel);
        hook(0xcbf280,CopyLabel);
        for (U addr:{0xcdee50,0xcdf380,0xce0870,0xce0640,0xce00e0,0xcc1150,0xccf760})
            hook(addr,Begin);
        hook(0xce1b80,Create);
        hook(0xceb340,Tree);
        hook(0xceb5c0,AddColumn);
        hook(0xce4ee0,AddRoot);
        hook(0xce9920,Append);
        hook(0xce4c70,SetData);
        hook(0xce4c50,GetData);
        hook(0xce97a0,HasChildren);
        hook(0xce9790,SetText);
        hook(0xceb520,Expand);
        hook(0xce9a30,EditLabel);
        hook(0xcef750,Sizer);
        hook(0xccea50,SetSizer);
        hook(0xce21f0,Show);
        hook(0xcdebb0,Close);
        hook(0xce2520,End);
        hook(0xf21edc,std::vsnprintf);
    }
};
} // namespace reftest
#include "../refedit_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    reftest::View::Redirect();
    reftest::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
