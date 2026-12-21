#include "scr_file.h"
#include "../scrfile_fixture.h"
#include <memory>

namespace scrfile {
using namespace scrfile32;
static U prefs[29]{},table[15]{};
static U imageList,bitmap,toggle;
static std::unique_ptr<List> list;
static U __thiscall Create(U self,U parent,int id,Point* p,Size* s,U flags,U validator,String* name) {
    Check(parent==290 && validator==0x15783d4);
    W(self+0x28)=102;
    ListCreated(id,p->x,p->y,s->width,s->height,flags,name->text);
    return 1;
}
static U __thiscall CreateImages(U self,int w,int h,U mask,int n) {
    imageList=self;Images(w,h,bool(mask),n);return 1;
}
static U __thiscall MakeBitmap(U self,String* path,int type) {
    bitmap=self;
    ImagePath(path->text,type);
    return self;
}
static int __thiscall AddImage(U self,U bmp,U mask) {
    Check(self==imageList && bmp==bitmap && mask==0x14fe54c);
    return 0;
}
static void __thiscall SetImages(U,U images,int type) {
    Check(images==imageList && type==1);
}
static int __thiscall AddColumn(U,int index,String* label,int format,int width) {
    Column(index,label->text,format,width);
    return index;
}
static void __thiscall Bind(U,U id,U last,U event,U handler,U data) {
    Check(id==102 && last==~0u && event==1739 && handler==0x4f73c0 && !data);
    toggle=handler;
}
static void __thiscall SetCount(U,int n) { Counted(n); }
static int __thiscall NextItem(U,int first,int geom,int mask) { return Next(first,geom,mask); }
static void __thiscall SetItem(U,int row,int state,int mask) { Select(row,state,mask); }
static void __thiscall Ensure(U,int row) { Visible(row); }
static void __thiscall Refresh(U,int row) { Refreshed(row); }
static void __thiscall ColumnWidth(U,int id,int w) { Width(id,w); }
static void __thiscall WriteList(U self,stats32::Text* key,U links) {
    Check(self==P(prefs));
    std::vector<std::string> items;
    U head=W(links+4);
    for (U n=W(head);n!=head;n=W(n))
        items.push_back(Read(*reinterpret_cast<stats32::Text*>(n+8)));
    Saved(Read(*key),items);
}
struct Font {
    int point,family,style,weight,underline,encoding;
    std::wstring face;
};
static Font font;
static U __thiscall SetFont(U self,int size,int family,int style,int weight,int underline,String* face,int encoding) {
    font={size,family,style,weight,underline,encoding,face->text};
    W(self+4)=P(&font);
    return 1;
}
static void __thiscall CopyFont(U self,U other) { W(self+4)=W(other+4); }
static void __thiscall Color(U self,U r,U g,U b) { W(self)=(r<<16)|(g<<8)|b; }
static void __thiscall CopyColor(U self,U other) { W(self)=W(other); }
static void Start() {
    PrepareFile();
    Call(0x1066060);
    Line line{};
    stats32::Text text{};
    stats32::Init(text,"\ttext\tvalue");
    Call(0x4f5e60,{},{P(&line),120,P(&text)});
    Check(Read(line.number)=="120" && Read(line.source)=="    text    value");
    Call(0x4f5e40,{0,P(&line)},{0});
    Call(0x4034a0,{0,P(&text)});
    table[14]=P(Fn(WriteList));
    prefs[0]=P(table);W(0x18f1c90)=P(prefs);
    W(0x15784cc)=1739;
    HookJump(0xce0640,Fn(Empty));
    HookJump(0xd026b0,Fn(Empty));
    HookJump(0xd047d0,Fn(Create));
    HookJump(0xd07720,Fn(CreateImages));
    HookJump(0xcccec0,Fn(MakeBitmap));
    HookJump(0xd07b50,Fn(AddImage));
    HookJump(0xccadb0,Fn(Empty));
    HookJump(0xd02ee0,Fn(SetImages));
    HookJump(0xd05460,Fn(AddColumn));
    HookJump(0xcc9270,Fn(Bind));
    HookJump(0xd05600,Fn(Empty));
    HookJump(0xd037e0,Fn(SetCount));
    HookJump(0xd02d50,Fn(NextItem));
    HookJump(0xd04a40,Fn(SetItem));
    HookJump(0xd031b0,Fn(Ensure));
    HookJump(0xd03800,Fn(Refresh));
    HookJump(0xd02aa0,Fn(ColumnWidth));
    HookJump(0xcc41a0,Fn(Empty));
    HookJump(0xcc4c60,Fn(SetFont));
    HookJump(0xcc11e0,Fn(CopyFont));
    HookJump(0xcc22f0,Fn(Color));
    HookJump(0xcc2340,Fn(CopyColor));
    HookJump(0xcc2410,Fn(Empty));
    HookJump(0xcc41b0,Fn(Empty));
    list=std::make_unique<List>();
    Call(0x4f60e0,{},{P(list.get()),290});
    Check(toggle && W(0x133f288)==0x152825c && W(W(Call(0x4f60d0)+4)+8)==0x4f7520);
}
static void Finish() {
    list.reset();
    Call(0xbbc8a0,{},{imageList});
    Call(0x109ba50);
    for (U fn:{0x109bb70u,0x109bb80u,0x109bb90u,0x109bba0u}) Call(fn);
}
static void Load(const std::string& path) {
    bytes=data;
    bool ok=list->Load(path);
    std::printf(" load%d:%s",int(ok),list->name.c_str());
    for (int i=0;i<list->Size();++i) {
        for (int c=0;c<=3;++c) {
            String s{};
            Call(0x4f7080,{0,P(list.get())},{P(&s),U(i),U(c)});
            scrfile::Text(s.text);
        }
        auto attr=Call(0x4f7200,{0,P(list.get())},{U(i)});
        Check(W(attr+36)==P(&font));
        Style(W(attr),W(attr+16),font.point,font.family,font.style,font.weight,font.underline!=0,
              font.face.c_str(),font.encoding);
        Call(0xbbc8a0,{},{attr});
    }
    storage.clear();
}
static void Action(unsigned op,int line,const std::string& word) {
    U p=P(list.get()),n=U(list->Size()),event[24]{};
    stats32::Text t{};
    stats32::Init(t,word.c_str());
    switch (op) {
    case 0: Call(0x4f6c20,{0,0,0,0,0,p},{P(&t)});break;
    case 1: Call(0x4f6ca0,{},{p,P(&t)});break;
    case 2: Call(0x4f6d40,{},{p,P(&t)});break;
    case 3: Call(0x4f6dd0,{U(line),0,0,0,0,p});break;
    case 4: std::printf(" M%d",int(Call(0x4f6f80,{U(line),0,0,0,p})&255));break;
    case 5: case 9:
        if (n) { event[16]=U(line)%n;Call(toggle,{0,p},{P(event)}); }
        break;
    case 6: case 7: Call(0x4f6e10,{},{p,U(op==7)});break;
    case 8: Call(0x4f6ff0,{0,p});break;
    case 10: Call(0x4f6e90,{0,p,U(line)});break;
    case 11: event[8]=U(line*100);event[9]=200;Call(0x4f7520,{0,p},{P(event)});break;
    case 12: Call(0x4f6f00,{},{p});break;
    case 13: Call(0x4e8ee0,{},{U(line%2!=0)});break;
    case 14: if (n) Call(toggle,{0,p},{P(event)});break;
    case 15: Call(0x4f6920,{},{p,P(&list->name)});break;
    case 16: Call(0x4e9050);break;
    }
    Call(0x4034a0,{0,P(&t)});
}
static void Show() {
    std::printf(" cur%d",list->current);
    for (int i=0;i<list->Size();++i) std::printf(":%d",int(Call(0x4f7060,{0,P(list.get())},{U(i)})));
}
} // namespace scrfile
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return scrfile::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
