#include "maui_textures.h"
#include "shape_batch.h"
#include "../mauimovie_fixture.h"

namespace mauitest {
using namespace maui32;
static void __cdecl Log(const char* fmt,...) {
    char text[384];
    va_list ap;
    va_start(ap,fmt);
    std::vsnprintf(text,sizeof(text),fmt,ap);
    va_end(ap);
    std::printf(" {%s}",text);
}
struct Original : TextureState {
    inline static Original* active;
    Sample data;
    bool disabled=false;
    U slots[19]{},players[2]{P(slots),P(slots)},which=0,subtitle[7]{};
    static U __cdecl Create(U* out) {
        Sample::Created();
        *out=P(active->players+(active->which++&1));
        return P(out);
    }
    static U __cdecl Skip(const char* name,U count) {
        Check(!std::strcmp(name,"/nomovie") && !count);
        return active->disabled;
    }
    static U __thiscall ReleasePlayer(void* self,U flag) {
        Check(flag==1);
        Sample::Released();
        return P(self);
    }
    static U __thiscall Open(void*,const char* name,U arg1,int a,int b) {
        return active->data.Open(name,arg1,a,b);
    }
    static void __thiscall Play(void*,int pos) { active->data.Play(pos); }
    static void __thiscall PauseMovie(void*,U value) { active->data.Pause(value); }
    static void __thiscall Restart(void*) { Sample::Restart(); }
    static void __thiscall Stop(void*) { Sample::Stop(); }
    static U __thiscall Loaded(void*) { return active->data.Loaded(); }
    static U __thiscall Finished(void*) { return active->data.Finished(); }
    static void __thiscall Update(void*,U value) { active->data.Update(value); }
    static int __thiscall Width(void*) { return active->data.Width(); }
    static int __thiscall Height(void*) { return active->data.Height(); }
    static int __thiscall Frames(void*) { return active->data.Frames(); }
    static float __thiscall Rate(void*) { return active->data.Rate(); }
    static U __thiscall Title(void*) {
        const auto& s=active->data.Title();
        auto* p=active->subtitle;
        p[5]=s.size();
        if (s.size()<16) {
            p[6]=15;
            std::memcpy(p+1,s.c_str(),s.size()+1);
        } else {
            p[6]=p[5];
            p[1]=P(s.c_str());
        }
        return P(p);
    }
    template<unsigned I> static U __thiscall Plane(void*,U* out) {
        Sample::Plane(I);
        out[0]=0x100+I;
        out[1]=0;
        return P(out);
    }
    static void __fastcall Sheet(U i,U,U ptr,U control) {
        Check(!control && ptr==0x100+i);
    }
    static void __stdcall Override(U text,U yuv) {
        Check((yuv&255)==1 && !std::strcmp(reinterpret_cast<const char*>(text+4),"TYUVMovie"));
    }
    explicit Original(U n):data(n) {
        active=this;
        slots[0]=P(reinterpret_cast<void*>(&ReleasePlayer));
        slots[1]=P(reinterpret_cast<void*>(&Open));
        slots[3]=P(reinterpret_cast<void*>(&Play));
        slots[4]=P(reinterpret_cast<void*>(&PauseMovie));
        slots[5]=P(reinterpret_cast<void*>(&Restart));
        slots[6]=P(reinterpret_cast<void*>(&Stop));
        slots[7]=P(reinterpret_cast<void*>(&Loaded));
        slots[8]=P(reinterpret_cast<void*>(&Finished));
        slots[9]=P(reinterpret_cast<void*>(&Update));
        slots[10]=P(reinterpret_cast<void*>(&Width));
        slots[11]=P(reinterpret_cast<void*>(&Height));
        slots[12]=P(reinterpret_cast<void*>(&Frames));
        slots[13]=P(reinterpret_cast<void*>(&Rate));
        slots[15]=P(reinterpret_cast<void*>(&Title));
        slots[16]=P(reinterpret_cast<void*>(&Plane<0>));
        slots[17]=P(reinterpret_cast<void*>(&Plane<1>));
        slots[18]=P(reinterpret_cast<void*>(&Plane<2>));
    }
    void Disabled(bool value) { disabled=value; }
    void Inspect() {
        U c=FirstChild(),ref[2]{};
        Check(Word(c)==0x13911b4);
        Call(0x9a94f0,{0,c},{P(ref)});
        Check(ref[0]==c && ref[1]==0x18ec280 && Word(ref[1]+8)==0x17c);
        Check(!std::strcmp(reinterpret_cast<char*>(Call(0x9a9590)),"CMauiMovie"));
        Check(Call(0x9aab20)==ref[1]);
        Trace(Word(c+0x130),Byte(c+0x134),Byte(c+0x135),Byte(c+0x136),Byte(c+0x137),Byte(c+0xeb));
    }
    void Frame() { Call(0x9a9a70,{0,FirstChild()},{Bits(.125f)});Inspect(); }
    void Pause(bool value) { Call(0x9a9de0,{0,FirstChild()},{U(value)});Inspect(); }
    void Direct(bool valid) {
        U c=FirstChild();
        Call(0x9a9a40,{c,U(valid)});
        Call(0x9a99f0,{0,0,0,0,c});
        Check(Call(0x9a9a50,{c})==(valid && (data.n&1)));
        if (valid) {
            Check(int(Call(0x9a9dc0,{c}))==data.Frames());
            Check(float(CallF(0x9a9dd0,{c}))==data.Rate());
        }
        Inspect();
    }
    void Draw() {
        U c=FirstChild();
        shapes::Session batch;
        Word(c+0xf8)=0x77334400u+data.n;
        Call(0x9a9ba0,{0,c},{P(&batch),1});
        batch.Flush();
    }
    void Dump() {
        HookJump(0xb7d2b0,reinterpret_cast<void*>(&Log));
        Call(0x9a9e60,{0,FirstChild()});
        HookJump(0xb7d2b0,reinterpret_cast<void*>(&Warning));
    }
    void Temporary() {
        U p=0;
        Call(0x9aaac0,{P(&p)});
        Create(&p);
        Check(Call(0x9aaad0,{P(&p)})==p && Call(0x9aaae0,{P(&p)})==p);
        U raw=Call(0x9aaaf0,{0,P(&p)});
        Check(!p && raw);
        Call(0x9aab00,{0,0,0,0,raw,P(&p)});
        Call(0x9aaac0,{P(&p)});
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareTextures();
    shapes::InitShapes();
    HookJump(0x43abf0,reinterpret_cast<void*>(&mauitest::Original::Sheet));
    HookJump(0x43af40,reinterpret_cast<void*>(&mauitest::Original::Override));
    HookJump(0x41f790,reinterpret_cast<void*>(&mauitest::Original::Skip));
    HookJump(0xa73220,reinterpret_cast<void*>(&mauitest::Original::Create));
    for (unsigned fn:{0x1086cc0,0x1086cd0,0x1086cf0,0x1086d10,0x1086d30,0x1086d40,0x1086d50,
                      0x1086d60,0x1086d70,0x1086d80,0x1086d90,0x1086da0,0x1086db0}) Call(fn);
    Call(0xb661b0);
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18ec280);
    mauitest::Check(Call(0x9a95a0,{0,P(temp)},{0})==P(temp));
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    Call(0x10b9a10);
    Call(0x10b99f0);
    maui32::FinishTextures();
    return status;
}
