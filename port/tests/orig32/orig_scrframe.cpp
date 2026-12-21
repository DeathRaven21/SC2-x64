#include "scr_source.h"
#include "scr_break.h"
#include "script_state.h"
#include "../scr_frame_fixture.h"

namespace scr { inline void Print(const std::string& s) { std::puts(s.c_str()); } }

namespace scrframe {
using namespace scrwx;
using Text=stats32::Text;
static U frame,prefs[29]{},table[15]{},bar,barSlots[132],tool,toolSlots[172],book,bookSlots[150];
static U dialog,input,sizers[7];
static U split[2]{},directory,tree[12],stack,dirHandler,events,running[9]{},pending;
static std::vector<U> owned;
static std::unique_ptr<script32::State> script;
static U KeepChild(U handle) { owned.push_back(handle);return handle; }
static U __stdcall Thread() { return pauseActive?902:901; }
static int __thiscall GetInt(U p,Text* key,int n) { Check(p==P(prefs));return ReadInt(Read(*key),n); }
static void __thiscall PutInt(U p,Text* key,int n) { Check(p==P(prefs));WriteInt(Read(*key),n); }
static U __thiscall GetList(U p,U out,Text* key,U fallback) {
    Check(p==P(prefs) && !W(fallback+8));
    Call(0x4ea3c0,{0,0,0,0,out});
    for (auto& item:ReadList(Read(*key))) {
        scr::Temp text(item);
        Call(0x4ea420,{P(&text)},{out});
    }
    return out;
}
static void __thiscall PutList(U p,Text* key,U list) {
    Check(p==P(prefs));
    Strings items;
    U head=W(list+4);
    for (U node=W(head);node!=head;node=W(node))
        items.push_back(Read(*reinterpret_cast<Text*>(node+8)));
    Check(items.size()==W(list+8));
    WriteList(Read(*key),items);
}
static void __cdecl SavePrefs() { Save(); }
static Text* __thiscall ToVirtual(U,Text* out,const char* name) {
    stats32::Init(*out,name);
    return out;
}
static void Control(char kind,int id,const wchar_t* label,Point* p,scrwx::Size* s,U style,String* name) {
    Widget(kind,id,label,p->x,p->y,s->width,s->height,style,name->text);
}
static U __thiscall NewFrame(U self,U parent,int id,String* title,Point* p,scrwx::Size* s,U style,String* name) {
    Check(!parent);
    frame=self;
    W(frame+0xb4)=0;
    Control('F',id,title->text,p,s,style,name);
    return 1;
}
static U __thiscall Show(U self,U on) {
    Check(self==frame && on && W(0x18ca4bc)==frame);
    std::putchar('!');
    return 1;
}
static U __thiscall NewBar(U self) {
    W(self)=P(barSlots);
    return bar=KeepChild(self);
}
struct Entry { int id;std::wstring label,help; };
static std::vector<Entry> menus[3];
static unsigned menuCount;
static void __thiscall EmptyArg(U,U n) { Check(!n); }
static void __thiscall NewMenu(U self) {
    Check(menuCount<3);
    W(self+4)=menuCount++;
    KeepChild(self);
}
static U __cdecl NewItem(U self,int id,String* label,String* help,U option,U child) {
    Check(!option && !child);
    menus[W(self+4)].push_back({id,label->text,help->text});
    return self;
}
static U __thiscall AppendItem(U self,U item) { Check(item==self);return self; }
static U __thiscall AddMenu(U self,U menu,String* name) {
    Check(self==bar);
    Menu(name->text);
    auto& entries=menus[W(menu+4)];
    for (auto& e:entries) Item(e.id,e.label.c_str(),e.help.c_str());
    entries.clear();
    return 1;
}
static void __thiscall InstallMenu(U self,U menu) { Check(self==frame && menu==bar);std::putchar('M'); }
static U __thiscall NewToolbar(U self,U style,int id,String* name) {
    Check(self==frame);
    Toolbar(id,style,name->text);
    static U handle;
    tool=P(&handle);
    W(tool)=P(toolSlots);
    return tool;
}
static U __thiscall NewBitmap(U self,String* path,int type) { Bitmap(path->text,type);return self; }
static U __thiscall AddTool(U self,int id,String* label,U,U none,U kind,String* help,String* extra,U data,int x,int y) {
    Check(self==tool && none==0x14fe54c && !kind && !*extra->text && !data && x==-1 && y==-1);
    Item(id,label->text,help->text);
    return 1;
}
static void __thiscall Separator(U self) { Check(self==tool);std::putchar('|'); }
static U __thiscall NewInput(U self,U parent,int id,String* value,Point* p,scrwx::Size* s,U style,U validator,String* name) {
    if (parent==dialog) return input=KeepChild(self);
    Check(parent==tool && validator==0x15783d4);
    Control('I',id,value->text,p,s,style,name);
    KeepChild(self);
    return 1;
}
static void __thiscall AddInput(U self,U field) { Check(self==tool && field==W(frame+0x1b0)); }
static void __thiscall Realize(U self) { Check(self==tool);std::putchar('T'); }
static String* __thiscall TextValue(U self,String* out) {
    if (self==input) out->text=scrwx::Keep(std::to_wstring(Line()).c_str());
    else {
        Check(self==W(frame+0x1b0));
        out->text=scrwx::Keep(findText);
    }
    return out;
}
static U __thiscall NewSplit(U self,U parent,int id,Point* p,scrwx::Size* s,U style,String* name) {
    Check((id==101 && parent==split[1]) || (id==102 && parent==frame));
    Check(!style && p->x==-1 && p->y==-1 && s->width==-1 && s->height==-1);
    split[id-101]=KeepChild(self);
    W(self+0x28)=id;
    W(self+0x2c)=P(name->text);
    return 1;
}
static void __thiscall MinimumPane(U self,int n) {
    Splitter(int(W(self+0x28)),reinterpret_cast<const wchar_t*>(W(self+0x2c)),n);
}
static U __thiscall Divide(U self,int orientation,U a,U b,int pos) {
    if (orientation==1) Check(self==split[1] && a==split[0] && b==book);
    else Check(orientation==2 && self==split[0] && a==directory && b==W(frame+0x184));
    Split(int(W(self+0x28)),pos);
    return 1;
}
static U __thiscall NewDirectory(U self,U parent,int id,String* root,Point* p,scrwx::Size* s,U style,
                                String* mask,int index,String* name) {
    Check(parent==split[0]);
    directory=KeepChild(self);
    tree[10]=783;
    W(self+0x150)=P(tree);
    Control('D',id,L"",p,s,style,name);
    Directory(root->text,mask->text,index);
    return 1;
}
static String* __thiscall Selected(U self,String* out) {
    Check(self==directory);out->text=scrwx::Keep(selection);return out;
}
static U __thiscall NewBook(U self,U parent,int id,Point* p,scrwx::Size* s,U style,String* name) {
    if (id==202) {
        Check(parent==split[0]);
        return tabs32::Create(self,parent,id,p,s,style,name);
    }
    Check(parent==split[1]);
    W(self)=P(bookSlots);
    book=KeepChild(self);
    Control('N',id,L"",p,s,style,name);
    return self;
}
static U __thiscall NewStack(U self,U parent,int id,Point* p,scrwx::Size* s,U style,U validator,String* name) {
    Check(parent==book && validator==0x15783d4);
    stack=KeepChild(self);
    W(self+0x28)=U(id);
    Control('S',id,L"",p,s,style,name);
    return 1;
}
static U __thiscall AddPage(U self,U page,String* title,U select,int image) {
    Check(self==book);
    Page(int(W(page+0x28)),title->text,select!=0,image);
    return 1;
}
static void __thiscall StackColumn(U self,int index,String* name,int align,int width) {
    Check(self==stack);
    Column(index,name->text,align,width);
}
static void __thiscall ClearStack(U self) { Check(self==stack);std::putchar('C'); }
static void __thiscall Insert(U self,int row,String* text) {
    Check(self==stack);
    StackCell(row,0,text->text,-1);
}
static void __thiscall SetCell(U self,int row,int column,String* text,int image) {
    Check(self==stack);
    StackCell(row,column,text->text,image);
}
static void __thiscall SetState(U self,int row,int state,int mask) {
    if (self!=stack) { tabs32::Pick(self,row,state,mask);return; }
    Check(!row && state==4 && mask==4);std::putchar('R');
}
static int treeColumn;
static U __stdcall NewTree(U self,U parent,int id,U style,String* label) {
    Check(parent==book);
    Tree(id,style,label->text);
    treeColumn=0;
    W(self+0x28)=U(id);
    return KeepChild(self);
}
static void __fastcall AddColumn(int width,String* label,U,int alignment) {
    Column(treeColumn++,label->text,alignment,width);
}
static U* __thiscall Root(U,U* out,String*,int,int,U) { *out=1;return out; }
static U* __thiscall Append(U,U* out,U*,String* label,int,int,U) {
    *out=Keep(label->text)?2:3;
    if (*out==2) ShowValue(0,label->text);
    return out;
}
static void __thiscall DeleteRows(U self,U*) { TreeDelete(W(self+0x28)); }
static void __thiscall SetData(U,U*,U data) { Call(0x50ea80,{0,data},{1}); }
static void __thiscall SetRowText(U,U* item,int col,String* value) { if (*item==2) ShowValue(col,value->text); }
static void __thiscall Sorted(U,U*) { std::putchar('Z'); }
static void __thiscall Bind(U self,U id,U last,U event,U fn,U data) {
    Check(last==~0u && event==875 && !data);
    if (fn==0x50ee60) Check(W(self+0x28)==id);
    else {
        Check(self==frame && id==783 && fn==0x4f3de0);
        dirHandler=fn;
        std::putchar('D');
    }
}
static void __thiscall SetRect(U self,int x,int y,int w,int h,int flags) {
    Check(self==frame && W(frame+0x178)%256==1);
    Rect(x,y,w,h,flags);
    Geometry();
}
static void __thiscall ClientSize(U self,int* w,int* h) { Check(self==frame);Client(*w,*h); }
static void __thiscall ReadPosition(U self,int* x,int* y) { Check(self==frame);Position(*x,*y); }
static void __thiscall ReadSize(U self,int* w,int* h) { Check(self==frame);Size(*w,*h); }
static void __thiscall SizeEvent(U self,U) { Check(self==frame);std::putchar('H'); }
static int __thiscall GetWidth(U self,int c) { return Width(int(W(self+0x28)),c); }
static void __thiscall Accelerators(U self,int n,const int* values) {
    Check(n==8);
    for (int i=0;i<n;++i) {
        Check(!values[i*4+3]);
        Accelerator(values[i*4],values[i*4+1],values[i*4+2]);
    }
    W(self+4)=0;
}
static void __thiscall DeleteFrame(U self) {
    Check(self==frame);
    Call(0x4f76b0,{0,W(frame+0x184)},{1});
    for (auto h:owned) Call(0xbbc8a0,{},{h});
    owned.clear();
    std::putchar('Q');
}
static U __thiscall NewGoto(U self,U,int,String*,Point*,scrwx::Size*,U,String*) { return dialog=self; }
static U __thiscall Sizer(U self,int) { W(self)=P(sizers);return KeepChild(self); }
static void __thiscall SizerAdd(U,U,int,int,int,U) {}
static U __thiscall Label(U self,U,int,String*,Point*,scrwx::Size*,U,String*) { return KeepChild(self); }
static U __thiscall Button(U self,U,int,String*,Point*,scrwx::Size*,U,U,String*) { return KeepChild(self); }
static void __thiscall Fit(U,U) {}
static void __thiscall SetSizer(U,U,U) {}
static int __thiscall RunGoto(U self) { Check(self==dialog);return Modal(); }
static U __stdcall Handle(U,U,U,U) { return 770; }
static U __stdcall Release(U h) { Check(h==770);return 1; }
static U __stdcall Signal(U h) { Check(h==770);std::putchar('!');return 1; }
static U __stdcall WaitFor(U h,U n) { Check(h==770 && n==~0u);Wait();return 0; }
static void __thiscall Post(U self,U event) {
    Check(self==frame && !pending);
    pending=Call(W(W(event)+16),{0,event});
}
static int __cdecl Trace(U L) {
    Check(L==script->Get());
    pauseActive=true;
    scr::Temp file(PausedFile(mode));
    Call(0x4ea210,{0,0x33},{P(script->wrapper),P(&file),U(PausedLine(mode))});
    pauseActive=false;
    return 0;
}
static void Dispatch() {
    Check(pending!=0);
    Call(W(events+8),{0,frame},{pending});
    Call(W(W(pending)+4),{0,pending},{1});
    pending=0;
}
static void TraceScript() { Check(!script->Run(Script().c_str(),"@first.lua") && !script->Top()); }
static void Inspect() {
    std::printf(" U%u,%u",W(0x18cdce0),unsigned((running[7]>>8)&255));
}
static void Frame(int level) {
    U e[17]{};e[16]=U(level);
    Call(W(events+13*20+8),{0,frame},{P(e)});
}
static void Activate() { Call(dirHandler,{0,frame},{0}); }
static void Geometry() {
    for (U i=14;i<22;++i) {
        U e[16]{};e[14]=U(100+trial+i);
        Call(W(events+i*20+8),{0,frame},{P(e)});
    }
}
static void Command(int id) {
    for (U i=1;i<=12;++i) if (W(events+i*20)==U(id)) {
        Call(W(events+i*20+8),{0,frame},{0});
        return;
    }
    std::abort();
}
static bool Open(const std::string& path) {
    scr::Temp text(path);
    return (Call(0x4f3160,{0,P(&text)},{frame})&255)!=0;
}
static void Begin() {
    menuCount=dialog=input=0;
    running[7]=256;
    W(0x18ca588)=P(running);
    prefs[13]=U(HasFile());
    Call(0x4e8cc0);
    Check(frame && frame==W(0x18ca4bc) && W(frame+0x17c)==901 && W(0x18ca4c0)==901);
    Call(0x4e8cc0);
    Check(menuCount==3);
}
static void End() {
    if (trial%2) {
        Call(0x50ed40,{0,W(frame+0x18c)});
        Call(0x50ed40,{0,W(frame+0x190)});
    }
    Call(0x4f30c0,{0,frame},{1});
    W(0x18ca4bc)=frame=0;
    storage.clear();
    Check(owned.empty() && !pending && !W(0x18cdce0));
}
static void Start() {
    tabs32::PrepareSource();
    SetImport(0x10c5588,Fn(Thread));
    SetImport(0x10c5570,Fn(Handle));
    SetImport(0x10c55bc,Fn(Release));
    SetImport(0x10c55ac,Fn(WaitFor));
    SetImport(0x10c55b4,Fn(Signal));
    HookJump(0xcc65d0,Fn(Post));
    scrfile32::fsTable[4]=P(Fn(ToVirtual));
    W(0x18f1c90)=W(0x18f207c)=P(prefs);
    prefs[0]=P(table);
    table[4]=P(Fn(GetInt));table[8]=P(Fn(GetList));
    table[10]=P(Fn(PutInt));table[14]=P(Fn(PutList));
    HookJump(0xacaa50,Fn(SavePrefs));
    for (U fn:{0x1066100,0x1066110,0x1066120,0x1066130,0x1066140,0x1065f70,0x1065f80,0x1065f90,0x1065fa0,0x1065fb0,0x1065fc0,
               0x1065fd0,0x1065fe0,0x1066000,0x1066010,0x10660f0,0x1066050,0x1066060,
               0x10660a0,0x10660b0,0x10660c0,0x10660d0,0x10660e0}) Call(fn);
    script=std::make_unique<script32::State>();
    U def=Call(0x1065f60);
    W(def+20)=P(Fn(Trace));
    Call(W(W(def)),{0,def},{P(script->wrapper)});
    events=W(Call(0x4f06f0)+4);
    W(0x15783c8)=875;
    U emptyFrames[4]{},emptyRows[4]{};
    Call(0x4f47e0,{P(emptyFrames)});
    Call(0x4f4830,{P(emptyRows)});

    // Skip platform construction at the wx boundary. None of the GUI
    // adapters create a window, image, accelerator table or native handle.
    for (U fn:{0xcf2a90,0xcf3520,0xcc6540,0xcf1190,0xcf9950,0xcfa080,0xccadb0,0x4ef090,
               0xcc5290,0xcfe450,0xce0640,0xcff930,0xd026b0,0xcccfc0,0xce2520})
        HookJump(fn,Fn(Empty));
    for (U fn:{0x42ef10,0xcf6700,0xcde5b0}) HookJump(fn,Fn(EmptyArg));
    HookJump(0xcf3550,Fn(NewFrame));
    HookJump(0xcf3610,Fn(DeleteFrame));
    Set(0x1347a0c+0x7c,Fn(Show));
    HookJump(0xcf7dd0,Fn(NewBar));
    HookJump(0xcf7ad0,Fn(NewMenu));
    HookJump(0xcf5ad0,Fn(NewItem));
    Set(0x12f040c+0x48,Fn(AppendItem));
    barSlots[0x20c/4]=P(Fn(AddMenu));
    HookJump(0xcf30d0,Fn(InstallMenu));
    HookJump(0xcf3b90,Fn(NewToolbar));
    HookJump(0xcccec0,Fn(NewBitmap));
    toolSlots[0x2ac/4]=P(Fn(AddTool));
    toolSlots[0x228/4]=P(Fn(Separator));
    toolSlots[0x21c/4]=P(Fn(AddInput));
    toolSlots[0x240/4]=P(Fn(Realize));
    HookJump(0xcfc260,Fn(NewInput));
    Set(0x12ea50c+0x218,Fn(TextValue));
    HookJump(0xcfd090,Fn(NewSplit));
    HookJump(0xcfe950,Fn(MinimumPane));
    HookJump(0xcfe8e0,Fn(Divide));
    HookJump(0xd01e10,Fn(NewDirectory));
    Set(0x12f1b24+0x228,Fn(Selected));
    HookJump(0xd07640,Fn(NewBook));
    bookSlots[0x250/4]=P(Fn(AddPage));
    HookJump(0xd047d0,Fn(NewStack));
    HookJump(0xd05460,Fn(StackColumn));
    HookJump(0xd056f0,Fn(ClearStack));
    HookJump(0xd05220,Fn(Insert));
    HookJump(0xd04890,Fn(SetCell));
    HookJump(0xd04a40,Fn(SetState));
    HookJump(0x4d00e0,Fn(NewTree));
    HookJump(0x4d0170,Fn(AddColumn));
    HookJump(0xce4ee0,Fn(Root));
    HookJump(0xce9920,Fn(Append));
    HookJump(0xcece80,Fn(DeleteRows));
    HookJump(0xce4c70,Fn(SetData));
    HookJump(0xce9790,Fn(SetRowText));
    HookJump(0xce4f20,Fn(Sorted));
    HookJump(0xcc9270,Fn(Bind));
    Set(0x1347a0c+0x1a0,Fn(SetRect));
    Set(0x1347a0c+0x198,Fn(ClientSize));
    Set(0x1347a0c+0x190,Fn(ReadPosition));
    Set(0x1347a0c+0x194,Fn(ReadSize));
    HookJump(0xcdecf0,Fn(SizeEvent));
    HookJump(0xd02a80,Fn(GetWidth));
    HookJump(0xce4f70,Fn(GetWidth));
    HookJump(0xccd070,Fn(Accelerators));
    sizers[5]=sizers[6]=P(Fn(SizerAdd));
    HookJump(0x4cfe90,Fn(NewGoto));
    HookJump(0xcef750,Fn(Sizer));
    HookJump(0xcf8a70,Fn(Label));
    HookJump(0xcf4710,Fn(Button));
    HookJump(0xcef3e0,Fn(Fit));
    HookJump(0xccea50,Fn(SetSizer));
    Set(0x12ea7d4+0x220,Fn(Empty));
    HookJump(0xce1f60,Fn(RunGoto));
}
static void Stop() {
    script.reset();
    for (U fn:{0x109ba50,0x109ba30,0x109b9f0,0x109b9d0,0x109b9b0,0x109b990,0x109b960}) Call(fn);
}
} // namespace scrframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return scrframe::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
