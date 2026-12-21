#include "bvser.h"
#include "../particletex_fixture.h"

namespace ptx {
using namespace bvser32;
struct Ref { U obj,type; };
struct String {
    U proxy;
    union { char small[16]; char* heap; };
    U size,cap;
    const char* Text() const { return cap<16 ? small : heap; }
};
struct Texture {
    U vt,count;
    String name;
    Ref sheet;
};
static_assert(sizeof(Texture)==0x2c);
static U texture,pointer,deviceSlots[15],resourceSlots[12];
static U device=P(deviceSlots),resources=P(resourceSlots);
static U control[]{0,1,1};
static U sheet;
static U __cdecl Device() { return P(&device); }
static U __thiscall Resources(void*) { return P(&resources); }
static Ref* __thiscall Load(void*,Ref* out,const char* name,U options,bool fallback) {
    if (LoadSheet(name,options,fallback)) {
        ++control[1];
        *out={P(&sheet),P(control)};
    } else *out={};
    return out;
}

void Info(U t,U size) {
    U name=Call(Slot(t,3),{0,t});
    std::printf("%s %d %d %d %d %d %d %d %d\n",reinterpret_cast<const char*>(name),Word(t+8)==size,
        Word(t+12),Word(t+16)!=0,Word(t+24)!=0,Word(t+20)!=0,Word(t+28)!=0,Word(t+80)!=0,
        Call(0xb5c9c0,{},{name})==t);
}

void Setup() {
    Redirect();
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    deviceSlots[14]=P(reinterpret_cast<void*>(Resources));
    resourceSlots[11]=P(reinterpret_cast<void*>(Load));

    U base[2]{~0u,~0u};
    Call(0x4bd8a0,{P(base)});
    Check(base[0]==0x134572c && !base[1]);
    Call(0x4bd890,{0,P(base)});
    Check(Call(0x4bd870,{0,P(base)},{0})==P(base));
    for (U f:{0x4bb510,0x4bb570,0x73c5b0}) {
        U type[26]{};
        Call(0xb5cb00,{0,P(type)});
        if (f==0x4bb570) Call(f,{0,0,0,0,P(type)});
        else Check(Call(f,{0,P(type)},{0})==P(type));
        Check(type[0]==0x131f4a4);
    }
    for (U f:{0x4bb6b0,0x4bb710,0x4bc030,0x4bb740,0x4bb790,0x4bb7c0,0x4bc090,0x4bb7f0})
        Call(f);
    for (U f:{0x1065160,0x1065180,0x10651b0,0x1077340}) Call(f);
    texture=Call(0x4bc420);
    pointer=Lookup(0x152f338);
    for (int i=0;i<2;++i) {
        if (i) Call(0xb661b0);
        Info(texture,0x2c);
        Info(pointer,4);
    }
    Ref out{1,1};
    Call(0x4bb5c0,{},{P(&out)});
    Check(!out.obj && !out.type);
}

Texture* New(const char* name) {
    auto obj=Call(0xefe00e,{},{sizeof(Texture)});
    Check(Call(0x4bb340,{},{obj,P(name)})==obj);
    Check(Call(0x4bb3c0,{obj})==obj+8 && Word(obj)==0x1345594 && !Word(obj+4));
    auto* t=reinterpret_cast<Texture*>(obj);
    Check(!std::strcmp(t->name.Text(),name));
    t->count=1;
    return t;
}
void Release(Texture* t) {
    if (t && !--t->count) Call(Slot(P(t),0),{0,P(t)},{1});
}

void Test(FILE* f,const char* name,unsigned mode) {
    Texture *source=New(name),*other=New(name),*empty=nullptr;
    U iface=Call(Slot(pointer,7),{0,pointer});
    Check(iface && iface==Call(Slot(pointer,6),{0,pointer}));
    for (auto* p:{&source,&empty}) {
        Ref ref{},item{},compare{};
        Call(0x73c180,{P(p),0,0,0,P(&ref)});
        Call(0x4bc500,{P(*p),0,0,0,P(&compare)});
        Call(Slot(iface,0),{0,iface},{P(&item),P(p),8});
        Check(ref.type==pointer && ref.obj==P(p) && item.type==texture && item.obj==P(*p));
        Check(compare.obj==item.obj && compare.type==item.type);
        if (*p) Check(Call(0x73c890,{},{P(&item)})==item.obj);
        std::printf("%d ",Call(Slot(iface,1),{0,iface},{P(p)}));
        String text{};
        Call(Slot(pointer,4),{0,pointer},{P(&text),P(&ref)});
        ShowLexical(text.Text());
        Call(0x4034a0,{0,P(&text)});
    }
    for (int i=0;i<3;++i) {
        Ref result{};
        Call(0x4bb5c0,{0,P(source)},{P(&result)});
        std::printf("R%d %d ",result.obj!=0,control[1]);
        Call(0x427180,{0,P(&result)});
    }
    {
        Writer a(f);
        if (mode<2) {
            for (auto* p:{&source,&empty,&source,&other}) a.Write(pointer,p);
        } else if (mode==2) {
            U result[]{0,1};
            Call(0x4bb770,{0,P(&a),P(source),0,P(result)});
            std::printf("S%d %d ",result[0],result[1]);
        } else {
            Check(Call(0x73c230,{0,P(source)},{P(&a)})==P(&a));
        }
    }
    TraceFile(f);
    Reader a(f);
    if (mode<2) {
        Texture *one=nullptr,*two=nullptr,*three=nullptr,*four=nullptr;
        if (mode) { two=source; ++two->count; }
        for (auto* p:{&one,&two,&three,&four}) a.Read(pointer,p);
        std::printf("T%d %d %d %d %d %d %d %s",one==three,!two,one!=four,
                    one->count,four->count,source->count,Word(a.data[6]+16),one->name.Text());
        for (auto* t:{one,two,three,four}) Release(t);
    } else if (mode==2) {
        U result[]{0,0,0,0,0,1};
        Call(Word(texture+24),{},{P(&a),0,0,P(result)});
        auto* t=reinterpret_cast<Texture*>(result[0]);
        std::printf("C%d %d %d %s",result[4],result[5],result[1]==texture,t->name.Text());
        Call(Word(texture+80),{},{P(t)});
    } else {
        Texture* t=nullptr;
        Call(0x73c1b0,{0,0,0,0,0,P(&a)},{P(&t)});
        std::printf("P%d %s",Word(a.data[6]+16),t->name.Text());
        Call(Word(texture+80),{},{P(t)});
    }
    Release(source);
    Release(other);
    Check(control[1]==1);
}
void Finish() {
    for (U f:{0x10abcb0,0x10abdd0,0x109aa40,0x109aa10,0x109a9b0}) Call(f);
}
} // namespace ptx

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return ptx::Run(argc,argv,"particletex32.tmp");
}
