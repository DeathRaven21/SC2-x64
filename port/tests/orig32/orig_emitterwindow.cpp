#include "scr_window.h"
#include "../emitterwindow_fixture.h"

namespace emitterwindow {
using scrwx::Fn;
using scrwx::W;
using scrwx::String;
struct Driver {
    static inline Driver* instance;
    static inline U handles[1024]{},last,slots[156]{},editSlots[136]{},values[1024]{};
    static inline const wchar_t* text[1024];
    static inline bool owned[1024];
    static inline U simSlots[44]{},managerMethods[17]{},methods[18]{},entitySlots[6]{};
    const Trial& t;
    U data[0x260/4]{},self=P(data),driver=P(simSlots),sim[0xb70/4]{};
    U manager=P(managerMethods),effect[16]{P(methods)},loaded[16]{P(methods)},unit[0x1000/4]{},user[0x1d0/4]{};
    U entities[3]{},head[6]{},node[6]{};
    static inline U dialogSlots[144]{},rulesMethods[25]{},bpMethods[6]{},fsMethods[7]{},streamMethods[10]{};
    U fsData[0x60/4]{},world[0x520/4]{},sentinel[7]{};
    U files=P(fsMethods),rules=P(rulesMethods),bp[11]{P(bpMethods)},stream[15]{},streamVt=0;
    std::vector<U> dialogs,errors;
    stats32::Text names[3]{};
    Key one{.5f,1,.125f};
    U input[8]{0,0,Bits(1),0,P(&one),P(&one+1),P(&one+1),0};
    static void __thiscall List(U,const char* root,const char* mask,bool recurse,U out) {
        Catalog(root,mask,recurse);
        const auto& t=instance->t;
        Check(!W(out+4) && !W(out+8) && !W(out+12));
        if (!t.Count()) return;
        U bytes=t.Count()*sizeof(stats32::Text);
        U base=Call(0xefe00e,{},{bytes});
        std::memset(reinterpret_cast<void*>(base),0,bytes);
        W(out+4)=base;
        W(out+8)=W(out+12)=base+bytes;
        for (U i=0;i<t.Count();++i)
            stats32::Init(reinterpret_cast<stats32::Text*>(base)[i],t.Blueprint(i));
    }
    static void __cdecl LogItem(const char* format,const char* path) {
        char buffer[256];
        std::snprintf(buffer,sizeof buffer,format,path);
        Log(buffer);
    }
    static bool __thiscall ShowEmitter(U self,bool show) {
        Check(show && self==instance->self);Event('V');return true;
    }
    static U __thiscall Find(U,const stats32::Text* name) {
        return instance->t.Lookup(name->c_str())?P(instance->bp):0;
    }
    static U __thiscall Beam(U self) { return instance->t.Kind('B')?self:0; }
    static U __thiscall Trail(U self) { return instance->t.Kind('T')?self:0; }
    static U __thiscall Emitter(U self) { return instance->t.Kind('E')?self:0; }
    static U __thiscall GetCurve(U,U) { return P(instance->input); }
    static U __thiscall GetTexture(U,U i) { return P(instance->names+i); }
    static U __cdecl FileSystem() { return P(&instance->files); }
    static stats32::Text* __thiscall Resolve(U,stats32::Text* out,const char* name,U info) {
        Check(!info);
        stats32::Init(*out,ResolvePath(name));
        return out;
    }
    static stats32::Text* __thiscall ToVirtual(U,stats32::Text* out,const char* path) {
        stats32::Init(*out,VirtualPath(path));
        return out;
    }
    static void StringAt(U dst,const wchar_t* value) { Call(0xcbef10,{0,dst},{P(value),0,U(-101)}); }
    static U __thiscall File(U self,U parent,String* title,String* dir,String* file,
                             String* mask,int style,U pos) {
        auto& d=*instance;
        Check(pos==0x14fe578 && !*file->text && parent==d.self);
        W(self)=P(dialogSlots);
        W(self+4)=d.t.Dialog(title->text,dir->text,mask->text,style)?0x13ec:0;
        StringAt(self+0x17c,d.t.directory);
        StringAt(self+0x180,d.t.path.c_str());
        StringAt(self+0x184,d.t.file);
        d.dialogs.push_back(self);
        return self;
    }
    static U __thiscall Message(U self,U parent,String* text,String* caption,int style,U pos) {
        Check(pos==0x14fe578 && parent==instance->self);
        W(self)=P(dialogSlots);W(self+4)=0;
        Popup(text->text,caption->text,style);
        instance->errors.push_back(self);
        return self;
    }
    static U __thiscall Modal(U self) { return W(self+4); }
    static void __thiscall SetTitle(U self,String* title) { Check(self==instance->self);Title(title->text); }
    static U __cdecl Control(U value,U mask) { FloatControl(value,mask);return 0; }
    static U __thiscall DestroyStream(U stream,U free) {
        Check(free==1);
        auto& d=*instance;
        Saved(std::string(reinterpret_cast<char*>(d.stream[4]),d.stream[5]-d.stream[4]));
        W(stream)=d.streamVt;
        Call(W(d.streamVt),{0,stream},{0});
        return stream;
    }
    static U* __cdecl Open(U* result,const char* name) {
        auto& d=*instance;
        *result=0;
        if (emitterwindow::Open(name)) {
            Call(0xb81f30,{0,16},{P(d.stream)});
            d.streamVt=d.stream[0];
            std::memcpy(streamMethods,reinterpret_cast<void*>(d.streamVt),sizeof streamMethods);
            streamMethods[0]=P(Fn(DestroyStream));
            d.stream[0]=P(streamMethods);
            *result=P(d.stream);
        }
        return result;
    }
    static U Id(U object) {
        for (U i=1;i<=last;++i) if (handles[i]==object) return i;
        std::abort();
    }
    static U Track(U target) {
        Check(last<1023);
        handles[++last]=target;
        W(target)=P(slots);
        owned[last]=true;
        return last;
    }
    static U __thiscall Frame(U self,U parent,int id,String* title,scrwx::Point* p,
                              scrwx::Size* size,U style,String* name) {
        Check(!parent);
        W(self+0xb4)=0;W(self+0xcc)=0;
        instance->self=self;
        Window(Track(self),title->text,id,p->x,p->y,size->width,size->height,style,name->text);
        owned[last]=false;
        return self;
    }
    static U __thiscall DestroyFrame(U self) {
        Check(!W(self+0x178));Event('D');return 0;
    }
    static U __thiscall Acquire(U) { Event('A');return P(instance->sim); }
    static void __thiscall Release(U) { Event('R'); }
    static U __thiscall AsUnit(U e) {
        Check(e==P(instance->unit)+8);
        return instance->t.unit?P(instance->unit):0;
    }
    static U __thiscall Create(U,float x,float y,float z,const char* name,int army,bool flag) {
        if (name) std::printf(" n[%s]",name);
        float point[]{x,y,z};
        return instance->t.Create(army,flag,0,point)?P(name?instance->loaded:instance->effect):0;
    }
    static U __thiscall Attach(U,U entity,int bone,const char* name,int army,bool flag) {
        Check(entity==P(instance->unit)+8);
        if (name) std::printf(" n[%s]",name);
        return instance->t.Create(army,flag,bone,nullptr)?P(name?instance->loaded:instance->effect):0;
    }
    static void __thiscall Destroy(U,U effect) { Check(effect==P(instance->effect) || effect==P(instance->loaded));
        Event(effect==P(instance->effect)?'X':'Y'); }
    static void __thiscall Put(U,U i,float value) { Parameter(i,value); }
    static float __thiscall Get(U,U i) { return i==3?instance->t.Tick():i==5?8:1; }
    static void __thiscall SetTexture(U,U i,const char* value) { Texture(i,value); }
    static void __thiscall SetCurve(U,U i,U c) {
        U begin=W(c+0x10),end=W(c+0x14);
        emitterpreview::Curve(i,(end-begin)/12,floats::FromBits(W(c+8)));
        for (U p=begin;p<end;p+=12) Show(*reinterpret_cast<Key*>(p));
    }
    static U __thiscall Menu(U self,int style) { Sizer(Track(self),style);return self; }
    static U __cdecl Item(U menu,int id,String* name,String* help,U kind,U sub) {
        Check(!*help->text && !sub);
        Widget(Id(menu),0,id,name->text,nullptr,int(kind));
        return menu;
    }
    static U __thiscall AppendItem(U menu,U item) { Check(menu==item);return item; }
    static void __thiscall Separator(U menu) { std::printf(" -%u",Id(menu)); }
    static void __thiscall CheckMenu(U menu,int id,bool v) {
        emitterpreview::CheckedItem(Id(menu),id,v);values[U(id)]=v;
    }
    static bool __thiscall IsChecked(U,int id) { return values[U(id)]!=0; }
    static U __thiscall Accelerators(U self,int count,int* a) {
        Check(count==7);
        for (int i=0;i<count;++i,a+=4) { Check(!a[3]);Accelerator(a[0],a[1],a[2]); }
        W(self+4)=0;
        return self;
    }
    static U __thiscall MenuBar(U self) { Sizer(Track(self),-1);return self; }
    static bool __thiscall AppendMenu(U self,U item,String* name) {
        Widget(Id(self),Id(item),-1,name->text);return true;
    }
    static void __thiscall SetMenuBar(U self,U item) { Add('M',Id(self),Id(item),0,0,0); }
    static void __thiscall GetSize(U self,int* width,int* height) {
        auto& trial=instance->t;
        *width=trial.Width(Id(self));*height=trial.Height(Id(self));
    }
    static void __thiscall SetSize(U self,int x,int y,int width,int height,int flags) {
        Check(x==-1 && y==-1);Add('N',Id(self),0,width,flags,height);
    }
    static U __thiscall Combo(U self,U parent,int id,String* initial,U pos,U size,
                              U count,U choices,int style,U validator,String* name) {
        Check(!count && !choices && validator==0x15783d4);
        Label(self,parent,id,initial,pos,size,style,name);
        W(self+0x130)=P(slots);
        return 1;
    }
    static int __thiscall Selection(U sub) { return int(values[Id(sub-0x130)]); }
    static int __thiscall AppendChoice(U sub,String* entry) { Set(Id(sub-0x130),entry->text);return 0; }
    static void __thiscall SetSelection(U self,int value) {
        values[Id(self)]=U(value);emitterpreview::Choice(Id(self),value);
    }
    static U __thiscall CheckBox(U self,U parent,int id,String* title,U pos,U size,int style,
                                 U validator,String* name) {
        Check(validator==0x15783d4);
        Label(self,parent,id,title,pos,size,style,name);
        return 1;
    }
    static U __thiscall Colour(U self,U colour) {
        Check(colour==W(0x157823c));Set(Id(self),reinterpret_cast<const wchar_t*>(0x12f5df0));return 1;
    }
    static U __thiscall NewSlider(U self,U parent,int id,int value,int lo,int hi,
                                  U pos,U size,int style,U validator,String* name) {
        Check(pos==0x14fe578 && size==0x14fe570 && validator==0x15783d4);
        Widget(Track(self),Id(parent),id,name->text,nullptr,style);
        Slider(value);Range(lo,hi);
        return 1;
    }
    static void __thiscall PutSlider(U,int tick) { Slider(tick); }
    static void __thiscall SetRange(U,int low,int high) { Range(low,high); }
    static U __thiscall Notebook(U self,U parent,int id,U pos,U size,int style,String* name) {
        Check(pos==0x14fe578 && size==0x14fe570);
        Widget(Track(self),Id(parent),id,name->text,nullptr,style);
        return self;
    }
    static U __thiscall NotebookSizer(U self,U book) { Sizer(Track(self),int(Id(book)));return self; }
    static U __thiscall AddPage(U book,U page,String* title,bool select,int image) {
        Check(W(page+0xcc)&1);
        Widget(Id(book),Id(page),image,title->text,nullptr,select);return 1;
    }
    static String* __thiscall GetText(U self,String* out) { out->text=text[Id(self)];return out; }
    static U __stdcall Panel(U self,U parent,String* name) {
        Widget(Track(self),Id(parent),-1,name->text);
        return self;
    }
    static U __stdcall Curve(U self,U parent,int id,String* name) {
        owned[Id(parent)]=false;
        W(self+0x28)=U(id);
        Widget(Track(self),Id(parent),id,name->text);
        owned[last]=false;
        return self;
    }
    static U __thiscall ShowWindow(U,bool v) { Check(v);Event('S');return 1; }
    static U __thiscall Process(U self,U event) {
        Check(W(event+8)==self && W(event+12)==W(0x1578158));
        Changed(int(W(event+0x14)));
        return 1;
    }
    static void __thiscall Refresh(U,U erase,U rect) { Check(erase && !rect);Event('F'); }
    static void __thiscall DestroyCurve(U) { Event('X'); }
    static void __thiscall DestroyPanel(U self) {
        U child=W(self+0x134);
        Call(W(W(child)+4),{0,child},{1});
        std::printf(" D%u",Id(self));
    }
    static U __thiscall Box(U self,int o) { Sizer(Track(self),o);return self; }
    static U __thiscall Label(U self,U parent,int id,String* text,U pos,U size,int style,String* name) {
        Check(pos==0x14fe578 && size==0x14fe570);
        Widget(Track(self),Id(parent),id,name->text,text->text,style);
        return self;
    }
    static U __thiscall Field(U self,U parent,int id,String* text,U pos,U size,int style,U validator,String* name) {
        Check(validator==0x15783d4);
        Label(self,parent,id,text,pos,size,style,name);
        Driver::text[last]=scrwx::Keep(text->text);
        W(self)=P(editSlots);
        return self;
    }
    static void __thiscall SetText(U self,String* s) { text[Id(self)]=scrwx::Keep(s->text);Set(Id(self),s->text); }
    static void __thiscall AddSizer(U self,U child,int p,int flags,int border,U extra) {
        Check(!extra);Add('Z',Id(self),Id(child),p,flags,border);
    }
    static void __thiscall AddWindow(U self,U child,int p,int flags,int border,U extra) {
        Check(!extra);Add('W',Id(self),Id(child),p,flags,border);
    }
    static void __thiscall AddSpacer(U self,int w,int h,int p,int flags,int border,U extra) {
        Check(!extra);Add('P',Id(self),U(w*1000+h),p,flags,border);
    }
    static void __thiscall SetSizer(U self,U s,int destroy) { Add('A',Id(self),Id(s),destroy,0,0); }
    __attribute__((regparm(1))) static U AllocationSize(void* p) { return _msize(p); }
    static int __cdecl IgnoreExit(void*) { return 0; }
    static void Setup() {
        HookJump(0xefdfec,Fn(IgnoreExit));
        Check(Call(0x527db0)==0x18cefb0);
        Call(0x10674d0);
        Call(0x1068d70);
        HookJump(0xbbc9d0,Fn(AllocationSize));
        HookJump(0x4ef130,Fn(Frame));
        HookJump(0x4754e0,Fn(FileSystem));
        HookJump(0x475120,Fn(Open));
        HookJump(0xd11ed0,Fn(File));
        HookJump(0xd135c0,Fn(Message));
        HookJump(0xf03fc8,Fn(Control));
        W(0x136fc24+0x30)=P(Fn(SetTitle));
        W(0x136fc24+0x7c)=P(Fn(ShowEmitter));
        HookJump(0xb7d2b0,Fn(LogItem));
        W(0x18ca484)=0xc15730e2;
        fsMethods[6]=P(Fn(List));
        for (U table:{0x1528f7c,0x1528f8c})
            CommandInfo(reinterpret_cast<char*>(W(table+4)),reinterpret_cast<char*>(W(table+8)));
        fsMethods[3]=P(Fn(Resolve));
        fsMethods[4]=P(Fn(ToVirtual));
        slots[0x38/4]=P(Fn(SetText));
        dialogSlots[0x23c/4]=P(Fn(Modal));
        methods[0x14/4]=P(Fn(GetTexture));
        methods[0x28/4]=P(Fn(GetCurve));
        rulesMethods[0x60/4]=P(Fn(Find));
        bpMethods[3]=P(Fn(Trail));
        bpMethods[4]=P(Fn(Beam));
        bpMethods[5]=P(Fn(Emitter));
        HookJump(0xcf3610,Fn(DestroyFrame));
        HookJump(0x4ef650,Fn(Menu));
        HookJump(0xcf5ad0,Fn(Item));
        HookJump(0x4ef520,Fn(Separator));
        HookJump(0xcf6d20,Fn(CheckMenu));
        HookJump(0xcf6d50,Fn(IsChecked));
        HookJump(0xccd070,Fn(Accelerators));
        HookJump(0xcccfc0,Fn(scrwx::Empty));
        HookJump(0xcf7dd0,Fn(MenuBar));
        HookJump(0xcf30d0,Fn(SetMenuBar));
        HookJump(0xce0640,Fn(scrwx::Empty));
        HookJump(0xd0e760,Fn(Combo));
        HookJump(0xd09d90,Fn(CheckBox));
        HookJump(0xd0c910,Fn(NewSlider));
        HookJump(0xd07640,Fn(Notebook));
        HookJump(0xcef810,Fn(NotebookSizer));
        HookJump(0x52cf20,Fn(Panel));
        HookJump(0x7424a0,Fn(Curve));
        HookJump(0xcd09e0,Fn(ShowWindow));
        HookJump(0xce02f0,Fn(Process));
        HookJump(0xcc1150,Fn(scrwx::Empty));
        HookJump(0xce00e0,Fn(DestroyCurve));
        HookJump(0xd0ac40,Fn(DestroyPanel));
        HookJump(0xcef750,Fn(Box));
        HookJump(0x4ef6f0,Fn(Label));
        HookJump(0x4ef7f0,Fn(Field));
        HookJump(0xccea50,Fn(SetSizer));
        slots[0x10/4]=P(Fn(AddSpacer));
        slots[0x14/4]=P(Fn(AddSizer));
        slots[0x18/4]=P(Fn(AddWindow));
        slots[0x20/4]=P(Fn(Selection));
        slots[0x24/4]=P(Fn(AppendChoice));
        slots[0x48/4]=P(Fn(AppendItem));
        slots[0x108/4]=P(Fn(Colour));
        slots[0x20c/4]=P(Fn(AppendMenu));
        slots[0x218/4]=P(Fn(SetSelection));
        slots[0x21c/4]=P(Fn(PutSlider));
        slots[0x220/4]=P(Fn(SetRange));
        slots[0x250/4]=P(Fn(AddPage));
        editSlots[0x194/4]=P(Fn(GetSize));
        editSlots[0x1a0/4]=P(Fn(SetSize));
        editSlots[0x218/4]=P(Fn(GetText));
        editSlots[0x21c/4]=P(Fn(SetText));
        W(0x136f7ec+0xf0)=P(Fn(Refresh));
        W(0x1578158)=321;
        W(0x157823c)=7427;
        simSlots[0xa8/4]=P(Fn(Acquire));
        simSlots[0xac/4]=P(Fn(Release));
        entitySlots[0x14/4]=P(Fn(AsUnit));
        managerMethods[2]=P(Fn(Create));
        managerMethods[3]=P(Fn(Attach));
        managerMethods[0x3c/4]=P(Fn(Destroy));
        methods[0x10/4]=P(Fn(SetTexture));
        methods[0x1c/4]=P(Fn(Get));
        methods[0x30/4]=P(Fn(Put));
        methods[0x38/4]=P(Fn(SetCurve));
        U events[]{0x1578488,0x15780c4,0x15780b0,0x1578140,0x1578064,0x1578158,0x15780f8};
        U calls[]{0x74a350,0x74a3b0,0x74a420,0x74a470,0x74ad50};
        for (U p=W(Call(0x74c750)+4);W(p+8);p+=20) {
            U i=0,j=0;
            while (i<7 && W(p+16)!=events[i]) ++i;
            while (j<5 && W(p+8)!=calls[j]) ++j;
            Check(i<7 && j<5 && !W(p+12));
            Binding(int(W(p)),int(W(p+4)),i,j);
        }
        std::puts("");
    }
    static void Finish() {
        W(0x18f0698)=0;
        Call(0x1098fc0);
        Call(0x109c9c0);
    }
    explicit Driver(const Trial& trial) : t(trial) {
        instance=this;
        last=0;
        scrwx::storage.clear();
        std::memset(values,0,sizeof values);
        W(0x18f0698)=P(&driver);
        sim[0x8c8/4]=P(&manager);
        sim[0x8cc/4]=P(&rules);
        effect[0x3c/4]=loaded[0x3c/4]=P(&manager);
        bp[9]=0x10101;
        stats32::Init(*reinterpret_cast<stats32::Text*>(bp+2),t.Id());
        stats32::Init(names[0],"preview.dds");stats32::Init(names[1],"ramp.dds");stats32::Init(names[2],"");
        sim[0x9cc/4]=P(entities);
        unit[2]=P(entitySlots);
        user[0x1a8/4]=19;
        entities[1]=P(head);
        head[5]=0x100;
        head[1]=t.found?P(node):P(head);
        node[0]=node[1]=node[2]=P(head);
        node[3]=19;node[4]=P(unit)+8;
        if (t.Mode()) {
            W(0x18ca488)=P(fsData);fsData[0x58/4]=P(&files);
            W(0x18ca63c)=P(world);
            std::memcpy(world+0x510/4,t.position,sizeof t.position);
            U end=P(sentinel),entry=0;
            world[0x4d0/4]=end;
            sentinel[0]=sentinel[1]=sentinel[2]=end;
            sentinel[6]=0x101;
            if (t.selected || t.Stale()) {
                entry=Call(0xefe00e,{},{28});
                world[0x4d4/4]=1;
                W(entry)=W(entry+4)=W(entry+8)=end;
                W(entry+12)=19;W(entry+16)=t.selected?P(user)+8:0;
                W(entry+20)=0;W(entry+24)=1;
                sentinel[0]=sentinel[1]=sentinel[2]=entry;
            }
            stats32::Text args[2]{};
            stats32::Init(args[0],t.Mode()==1?"EFX_CreateEmitterWindow":"EFX_SaveTrimmedEmitters");
            stats32::Init(args[1],t.bone?t.bone:"");
            U last=P(args+(t.bone?2:1));
            U vector[]{0,P(args),last,last};
            Call(t.Mode()==1?0x74c7d0:0x74c980,{},{P(vector)});
            for (auto& arg:args) Call(0x4034a0,{0,P(&arg)});
            Check(world[0x4d4/4]==U(t.selected));
            if (t.selected) Call(0xbbc8a0,{},{entry});
        } else {
            Check(Call(0x745450,{0,t.selected?P(user):0},{self,P(t.position),P(t.bone)})==self);
        }
        Check(W(self)==0x136fc24 && (W(self+0xcc)&1));
    }
    void Command(int id) {
        U event[13]{};
        event[0x14/4]=U(id);
        Call(0x74ad50,{0,self},{P(event)});
    }
    void RecordAll() {
        Check((W(self+0x1f4)-W(self+0x1f0))==4*27);
        Check(scrwx::Read(*reinterpret_cast<stats32::Text*>(self+0x20c))==t.ExpectedBone());
        for (U p=W(self+0x1f0);p!=W(self+0x1f4);p+=4) {
            U panel=W(p),e=W(panel+0x134),keys=W(e+0x148);
            Check((W(panel+0xcc)&1) && (W(panel+0x14c)&255));
            Record((W(e+0x14c)-keys)/12,reinterpret_cast<wchar_t*>(W(e+0x18c)),
                reinterpret_cast<wchar_t*>(W(e+0x190)),floats::FromBits(W(e+0x17c)),
                floats::FromBits(W(e+0x184)),floats::FromBits(W(e+0x180)),*reinterpret_cast<Key*>(keys));
        }
        if (t.k%5==2) Call(0x74d1a0,{self+0x1fc,0});
    }
    ~Driver() {
        Call(W(W(self)+4),{0,self},{U(t.Mode()!=0)});
        Call(0x4034a0,{0,P(bp+2)});
        Check(!unit[1] && !effect[1] && !loaded[1]);
        for (auto& name:names) Call(0x4034a0,{0,P(&name)});
        for (U dialog:dialogs) {
            for (U offset:{0x17c,0x180,0x184}) Call(0x426b00,{0,dialog+offset});
            Call(0xbbc8a0,{},{dialog});
        }
        for (U error:errors) Call(0xbbc8a0,{},{error});
        for (U i=1;i<=last;++i) if (owned[i]) Call(0xbbc8a0,{},{handles[i]});
    }
};
} // namespace emitterwindow
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return emitterwindow::Cases<emitterwindow::Driver>(argc,argv);
}
